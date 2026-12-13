#include "algorithms/turbulence/sst.hpp"

#include "cfdforge/plugin/plugin.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "algorithms/fvm/gradient.hpp"
#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"
#include "algorithms/turbulence/models.hpp"

namespace cfdforge::algorithms {
namespace {

double strain_magnitude(const Gradient2D& du, const Gradient2D& dv) {
    const double s11 = du.dx;
    const double s22 = dv.dy;
    const double s12 = 0.5 * (du.dy + dv.dx);
    return std::sqrt(2.0 * (s11 * s11 + s22 * s22 + 2.0 * s12 * s12));
}

ScalarTransport transport_for(const StructuredMesh2D& mesh, const std::vector<double>& u,
                              const std::vector<double>& v, const std::vector<double>& gamma,
                              const std::vector<double>& source,
                              const std::vector<double>& derivative) {
    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma = gamma;
    transport.u = u;
    transport.v = v;
    transport.density = 1.0;
    transport.scheme = ConvectionScheme::Upwind;
    transport.boundaries = BoundarySet::all_symmetry();
    transport.source = source;
    transport.source_derivative = derivative;
    return transport;
}

double solve_transport(const ScalarTransport& transport, std::vector<double>& field) {
    const ScalarSystem system = assemble_scalar_transport(transport, field);
    linalg::SolverOptions options;
    options.max_iterations = 3000;
    options.tolerance = 1e-10;
    std::vector<double> solution = field;
    const auto result = linalg::bicgstab(system.matrix, system.rhs, solution, options);
    field = solution;
    return result.residual;
}

}  // namespace

SSTSolveResult solve_sst(const StructuredMesh2D& mesh,
                    const std::vector<double>& u,
                    const std::vector<double>& v,
                    std::vector<double>& k,
                    std::vector<double>& omega,
                    const SSTOptions& options) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (u.size() != count || v.size() != count || k.size() != count || omega.size() != count) {
        throw std::invalid_argument("SST field sizes do not match mesh");
    }
    SSTSolveResult result;
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        const auto du = least_squares_gradient(mesh, u);
        const auto dv = least_squares_gradient(mesh, v);
        std::vector<double> k_old = k;
        std::vector<double> omega_old = omega;
        std::vector<double> gamma_k(count), gamma_w(count);
        std::vector<double> source_k(count), derivative_k(count);
        std::vector<double> source_w(count), derivative_w(count);

        for (std::size_t p = 0; p < count; ++p) {
            k[p] = std::max(k[p], options.minimum);
            omega[p] = std::max(omega[p], options.minimum);
            const double strain = strain_magnitude(du[p], dv[p]);
            const auto diagnostics = sst_diagnostics(options.density, options.molecular_viscosity,
                                                     k[p], omega[p], strain, 0.01, 1e-10,
                                                     options.a1, options.beta_star);
            const auto sources = sst_sources(options.density, options.molecular_viscosity,
                                             k[p], omega[p], strain, 0.01, 0.0,
                                             options.a1, options.beta_star);
            const double f1 = diagnostics.f1;
            const double sigma_k = f1 * 0.85 + (1.0 - f1) * 1.0;
            const double sigma_w = f1 * 0.5 + (1.0 - f1) * 0.856;
            gamma_k[p] = options.molecular_viscosity + diagnostics.mu_t / sigma_k;
            gamma_w[p] = options.molecular_viscosity + diagnostics.mu_t / sigma_w;
            source_k[p] = sources.k_production;
            if (options.plugin != nullptr && options.plugin->volumetric_source != nullptr) {
                source_k[p] += options.plugin->volumetric_source(
                    mesh.x_center(p % mesh.nx), mesh.y_center(p / mesh.nx), 0.0, k[p]);
            }
            derivative_k[p] = -sources.k_destruction / std::max(k[p], options.minimum);
            source_w[p] = sources.omega_production + sources.cross_diffusion;
            derivative_w[p] = -2.0 * sources.omega_destruction / std::max(omega[p], options.minimum);
        }

        std::vector<double> k_new = k;
        std::vector<double> w_new = omega;
        const double k_residual = solve_transport(transport_for(mesh, u, v, gamma_k, source_k, derivative_k), k_new);
        const double w_residual = solve_transport(transport_for(mesh, u, v, gamma_w, source_w, derivative_w), w_new);
        for (std::size_t p = 0; p < count; ++p) {
            k[p] = std::max(options.minimum, k_old[p] + options.relaxation * (k_new[p] - k_old[p]));
            omega[p] = std::max(options.minimum,
                                omega_old[p] + options.relaxation * (w_new[p] - omega_old[p]));
        }
        result.iterations = iteration;
        result.residual = std::max(k_residual, w_residual);
        if (result.residual <= 1e-8) {
            result.converged = true;
            break;
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
