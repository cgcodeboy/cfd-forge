#include "algorithms/turbulence/transition_transport.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"
#include "algorithms/turbulence/transition.hpp"

namespace cfdforge::algorithms {
namespace {

ScalarTransport make_transport(const StructuredMesh2D& mesh, const TransitionTransportOptions& options,
                               const std::vector<double>& gamma,
                               const std::vector<double>& source,
                               const std::vector<double>& derivative) {
    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma = gamma;
    transport.u = options.u;
    transport.v = options.v;
    transport.density = options.density;
    transport.scheme = ConvectionScheme::Upwind;
    transport.boundaries = BoundarySet::all_symmetry();
    transport.source = source;
    transport.source_derivative = derivative;
    return transport;
}

double solve_field(const ScalarTransport& transport, std::vector<double>& field) {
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

TransitionTransportResult solve_transition_transport(
    const StructuredMesh2D& mesh,
    const TransitionTransportOptions& options,
    std::vector<double>& intermittency,
    std::vector<double>& re_theta) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (options.u.size() != count || options.v.size() != count || options.strain.size() != count ||
        intermittency.size() != count || re_theta.size() != count) {
        throw std::invalid_argument("transition transport field sizes do not match mesh");
    }
    TransitionTransportResult result;
    std::vector<double> gamma_diffusivity(count), theta_diffusivity(count);
    for (std::size_t p = 0; p < count; ++p) {
        gamma_diffusivity[p] = options.molecular_viscosity / options.sigma_gamma;
        theta_diffusivity[p] = options.molecular_viscosity / options.sigma_retheta;
    }
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        const std::vector<double> old_gamma = intermittency;
        const std::vector<double> old_theta = re_theta;
        std::vector<double> gamma_source(count), gamma_derivative(count);
        std::vector<double> theta_source(count), theta_derivative(count);
        for (std::size_t p = 0; p < count; ++p) {
            const double gamma = std::clamp(old_gamma[p], 0.0, 1.0);
            const double theta = std::max(old_theta[p], 0.0);
            const auto diagnostics = transition_diagnostics(theta, options.critical_reynolds,
                                                             options.length_scale);
            const double production = options.length_scale * options.density * options.strain[p] *
                                      gamma * (1.0 - gamma);
            const double destruction = options.density * gamma * options.strain[p] * 0.1;
            gamma_source[p] = production - destruction;
            gamma_derivative[p] = -options.density * options.strain[p] * 0.1;
            const double theta_target = options.critical_reynolds * (1.0 + options.strain[p]);
            theta_source[p] = options.density * (theta_target - theta) /
                              std::max(options.length_scale, 1e-12);
            theta_derivative[p] = -options.density / std::max(options.length_scale, 1e-12);
            (void)diagnostics;
        }
        std::vector<double> new_gamma = old_gamma;
        std::vector<double> new_theta = old_theta;
        const double gamma_residual = solve_field(
            make_transport(mesh, options, gamma_diffusivity, gamma_source, gamma_derivative), new_gamma);
        const double theta_residual = solve_field(
            make_transport(mesh, options, theta_diffusivity, theta_source, theta_derivative), new_theta);
        for (std::size_t p = 0; p < count; ++p) {
            intermittency[p] = std::clamp(old_gamma[p] + options.relaxation * (new_gamma[p] - old_gamma[p]), 0.0, 1.0);
            re_theta[p] = std::max(0.0, old_theta[p] + options.relaxation * (new_theta[p] - old_theta[p]));
        }
        result.iterations = iteration;
        result.residual = std::max(gamma_residual, theta_residual);
        if (result.residual <= 1e-8) {
            result.converged = true;
            break;
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
