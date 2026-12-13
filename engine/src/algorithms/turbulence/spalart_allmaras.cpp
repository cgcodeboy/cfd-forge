#include "algorithms/turbulence/spalart_allmaras.hpp"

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

double solve_transport(const ScalarTransport& transport, std::vector<double>& field,
                       linalg::SolverResult& solver) {
    const ScalarSystem system = assemble_scalar_transport(transport, field);
    linalg::SolverOptions options;
    options.max_iterations = 3000;
    options.tolerance = 1e-10;
    std::vector<double> solution = field;
    solver = linalg::bicgstab(system.matrix, system.rhs, solution, options);
    field = solution;
    return solver.residual;
}

}  // namespace

SpalartAllmarasResult solve_spalart_allmaras(
    const StructuredMesh2D& mesh,
    const std::vector<double>& u,
    const std::vector<double>& v,
    std::vector<double>& nu_tilde,
    const SpalartAllmarasOptions& options) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (u.size() != count || v.size() != count || nu_tilde.size() != count) {
        throw std::invalid_argument("Spalart-Allmaras field sizes do not match mesh");
    }
    SpalartAllmarasResult result;
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        for (double& value : nu_tilde) value = std::max(value, options.minimum);
        const auto du = least_squares_gradient(mesh, u);
        const auto dv = least_squares_gradient(mesh, v);
        std::vector<double> gamma(count), source(count), derivative(count);
        for (std::size_t p = 0; p < count; ++p) {
            const double strain = strain_magnitude(du[p], dv[p]);
            const auto terms = spalart_allmaras_source(
                options.density, options.molecular_viscosity, nu_tilde[p], strain,
                1.0 / std::sqrt(std::max(mesh.volume(), 1e-30)),
                options.cb1, options.cw1, options.kappa);
            gamma[p] = options.molecular_viscosity + nu_tilde[p] / options.sigma;
            source[p] = terms.production;
            derivative[p] = -terms.destruction / std::max(nu_tilde[p], options.minimum);
        }
        ScalarTransport transport;
        transport.mesh = &mesh;
        transport.gamma = gamma;
        transport.u = u;
        transport.v = v;
        transport.density = options.density;
        transport.boundaries = BoundarySet::all_symmetry();
        transport.source = source;
        transport.source_derivative = derivative;

        std::vector<double> candidate = nu_tilde;
        linalg::SolverResult solver;
        const double residual = solve_transport(transport, candidate, solver);
        for (std::size_t p = 0; p < count; ++p) {
            nu_tilde[p] = std::max(options.minimum,
                nu_tilde[p] + options.relaxation * (candidate[p] - nu_tilde[p]));
        }
        result.iterations = iteration;
        result.residual = residual;
        if (solver.converged && residual <= 1e-8) {
            result.converged = true;
            break;
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
