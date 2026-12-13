#include "algorithms/turbulence/k_epsilon.hpp"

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

void fill_transport(const StructuredMesh2D& mesh, const std::vector<double>& u,
                    const std::vector<double>& v, const std::vector<double>& gamma,
                    const std::vector<double>& source,
                    const std::vector<double>& derivative,
                    ScalarTransport& transport) {
    transport = ScalarTransport{};
    transport.mesh = &mesh;
    transport.gamma = gamma;
    transport.u = u;
    transport.v = v;
    transport.density = 1.0;
    transport.scheme = ConvectionScheme::Upwind;
    transport.limiter = LimiterKind::Minmod;
    transport.boundaries = BoundarySet::all_symmetry();
    transport.source = source;
    transport.source_derivative = derivative;
}

double solve_transport(const ScalarTransport& transport, std::vector<double>& field) {
    const ScalarSystem system = assemble_scalar_transport(transport, field);
    linalg::SolverOptions solver_options;
    solver_options.max_iterations = 3000;
    solver_options.tolerance = 1e-10;
    std::vector<double> solution = field;
    const auto result = linalg::bicgstab(system.matrix, system.rhs, solution, solver_options);
    field = solution;
    return result.residual;
}

}  // namespace

KEpsilonResult solve_k_epsilon(const StructuredMesh2D& mesh,
                               const std::vector<double>& u,
                               const std::vector<double>& v,
                               std::vector<double>& k,
                               std::vector<double>& epsilon,
                               const KEpsilonOptions& options) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (u.size() != count || v.size() != count || k.size() != count || epsilon.size() != count) {
        throw std::invalid_argument("k-epsilon field sizes do not match mesh");
    }
    KEpsilonResult result;
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        const auto du = least_squares_gradient(mesh, u);
        const auto dv = least_squares_gradient(mesh, v);
        std::vector<double> mu_t(count, 0.0);
        std::vector<double> production(count, 0.0);
        for (std::size_t p = 0; p < count; ++p) {
            mu_t[p] = k_epsilon_mu_t(options.density, std::max(k[p], options.minimum),
                                     std::max(epsilon[p], options.minimum), options.c_mu);
            const double strain = strain_magnitude(du[p], dv[p]);
            production[p] = mu_t[p] * strain * strain;
        }

        std::vector<double> k_old = k;
        std::vector<double> epsilon_old = epsilon;
        for (std::size_t p = 0; p < count; ++p) {
            k[p] = std::max(k[p], options.minimum);
            epsilon[p] = std::max(epsilon[p], options.minimum);
        }

        std::vector<double> gamma_k(count), gamma_e(count);
        std::vector<double> source_k(count), deriv_k(count);
        std::vector<double> source_e(count), deriv_e(count);
        for (std::size_t p = 0; p < count; ++p) {
            gamma_k[p] = options.molecular_viscosity + mu_t[p] / options.sigma_k;
            gamma_e[p] = options.molecular_viscosity + mu_t[p] / options.sigma_epsilon;
            source_k[p] = production[p];
            if (options.plugin != nullptr && options.plugin->volumetric_source != nullptr) {
                source_k[p] += options.plugin->volumetric_source(
                    mesh.x_center(p % mesh.nx), mesh.y_center(p / mesh.nx), 0.0, k[p]);
            }
            deriv_k[p] = -options.density * epsilon[p] / std::max(k[p], options.minimum);
            source_e[p] = options.c1 * (epsilon[p] / std::max(k[p], options.minimum)) * production[p];
            deriv_e[p] = -options.c2 * options.density * epsilon[p] / std::max(k[p], options.minimum);
        }

        ScalarTransport k_transport;
        fill_transport(mesh, u, v, gamma_k, source_k, deriv_k, k_transport);
        std::vector<double> k_new = k;
        const double k_residual = solve_transport(k_transport, k_new);

        ScalarTransport e_transport;
        fill_transport(mesh, u, v, gamma_e, source_e, deriv_e, e_transport);
        std::vector<double> e_new = epsilon;
        const double e_residual = solve_transport(e_transport, e_new);

        for (std::size_t p = 0; p < count; ++p) {
            k[p] = std::max(options.minimum, k_old[p] + options.relaxation * (k_new[p] - k_old[p]));
            epsilon[p] = std::max(options.minimum,
                                  epsilon_old[p] + options.relaxation * (e_new[p] - epsilon_old[p]));
        }
        result.iterations = iteration;
        result.residual = std::max(k_residual, e_residual);
        if (result.residual <= 1e-8) {
            result.converged = true;
            break;
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
