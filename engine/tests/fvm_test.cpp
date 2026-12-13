#include <cmath>
#include <vector>

#include "algorithms/fvm/gradient.hpp"
#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/fvm/transient.hpp"
#include "algorithms/linalg/iterative.hpp"

using namespace cfdforge::algorithms;

namespace {

double max_error(const std::vector<double>& a, const std::vector<double>& b) {
    double error = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) error = std::max(error, std::abs(a[i] - b[i]));
    return error;
}

}  // namespace

int main() {
    const StructuredMesh2D mesh(20, 4);
    std::vector<double> linear(static_cast<std::size_t>(mesh.cell_count()));
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            linear[static_cast<std::size_t>(mesh.index(i, j))] =
                2.0 * mesh.x_center(i) + 3.0 * mesh.y_center(j);
        }
    }

    BoundarySet boundaries;
    boundaries.west = {BoundaryType::Dirichlet, 0.0};
    boundaries.east = {BoundaryType::Dirichlet, 1.0};

    const auto green = green_gauss_gradient(mesh, linear, boundaries);
    const auto least = least_squares_gradient(mesh, linear);
    for (int j = 1; j + 1 < mesh.ny; ++j) {
        for (int i = 1; i + 1 < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            if (std::abs(green[static_cast<std::size_t>(p)].dx - 2.0) > 1e-10) return 1;
            if (std::abs(green[static_cast<std::size_t>(p)].dy - 3.0) > 1e-10) return 1;
            if (std::abs(least[static_cast<std::size_t>(p)].dx - 2.0) > 1e-10) return 2;
            if (std::abs(least[static_cast<std::size_t>(p)].dy - 3.0) > 1e-10) return 2;
        }
    }

    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma.assign(static_cast<std::size_t>(mesh.cell_count()), 1.0);
    transport.u.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    transport.v.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    transport.boundaries = boundaries;

    std::vector<double> initial(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    const ScalarSystem system = assemble_scalar_transport(transport, initial);
    std::vector<double> solution(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    const auto result = cfdforge::linalg::conjugate_gradient(
        system.matrix, system.rhs, solution, {2000, 1e-12, 30});
    if (!result.converged) return 3;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            if (std::abs(solution[static_cast<std::size_t>(p)] - mesh.x_center(i)) > 1e-8) return 4;
        }
    }

    // Deferred non-orthogonal correction on x-faces.
    transport.non_orthogonality = 0.5;
    transport.non_orthogonality_y = 0.3;
    const ScalarSystem skewed_system = assemble_scalar_transport(transport, initial);
    std::vector<double> skewed_solution(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    const auto skewed_result = cfdforge::linalg::bicgstab(
        skewed_system.matrix, skewed_system.rhs, skewed_solution, {4000, 1e-10, 30});
    if (!skewed_result.converged) return 10;
    for (double value : skewed_solution) if (!std::isfinite(value)) return 11;
    transport.non_orthogonality = 0.0;
    transport.non_orthogonality_y = 0.0;

    // Convection-diffusion with a uniform velocity must assemble and solve
    // without losing the boundary conditions.
    for (double& value : transport.u) value = 1.0;
    transport.scheme = ConvectionScheme::Upwind;
    transport.boundaries.east = {BoundaryType::Dirichlet, 0.0};
    transport.boundaries.west = {BoundaryType::Dirichlet, 1.0};
    transport.gamma.assign(static_cast<std::size_t>(mesh.cell_count()), 0.05);
    const ScalarSystem convective = assemble_scalar_transport(transport, initial);
    solution.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    const auto convective_result = cfdforge::linalg::bicgstab(
        convective.matrix, convective.rhs, solution, {4000, 1e-11, 30});
    if (!convective_result.converged) return 5;
    if (!std::isfinite(solution[0])) return 6;

    const auto euler = time_coefficients(TimeScheme::Euler, 0.1);
    const auto bdf2 = time_coefficients(TimeScheme::BDF2, 0.1);
    if (std::abs(euler.current - 10.0) > 1e-12) return 7;
    if (std::abs(bdf2.current - 15.0) > 1e-12) return 8;

    // Ensure a QUICK/MUSCL face stencil sums to one for a uniform field.
    const std::vector<double> uniform(static_cast<std::size_t>(mesh.cell_count()), 2.0);
    for (const auto scheme : {ConvectionScheme::Upwind, ConvectionScheme::Central, ConvectionScheme::Quick, ConvectionScheme::Muscl}) {
        const auto face = convection_face_value(uniform, 0, 1, 0, 1, 1.0, scheme, LimiterKind::Minmod);
        double sum = 0.0;
        for (const auto& coefficient : face) sum += coefficient.coefficient;
        if (std::abs(sum - 1.0) > 1e-12) return 9;
    }
    return 0;
}
