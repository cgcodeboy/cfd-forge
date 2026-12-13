#include <algorithm>
#include <cmath>
#include <vector>

#include "algorithms/fvm/limiter.hpp"
#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"

using namespace cfdforge::algorithms;

int main() {
    // Limiter requirement: no overshoot and no sign reversal.
    for (double ratio : {-2.0, -0.5, 0.0, 0.5, 1.0, 4.0, 100.0}) {
        const double m = minmod(1.0, ratio);
        if (std::abs(m) > std::abs(ratio) + 1e-12) return 1;
        if (ratio <= 0.0 && m != 0.0) return 2;
        for (const auto kind : {LimiterKind::Minmod, LimiterKind::VanLeer, LimiterKind::Venkatakrishnan}) {
            const double value = apply_limiter(kind, ratio);
            if (!std::isfinite(value) || value < 0.0) return 3;
            if (ratio <= 0.0 && value != 0.0) return 4;
        }
    }

    const StructuredMesh2D mesh(12, 4);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    ScalarTransport closed;
    closed.mesh = &mesh;
    closed.gamma.assign(count, 1.0);
    closed.u.assign(count, 0.0);
    closed.v.assign(count, 0.0);
    // Default boundary set is symmetry (zero normal flux).
    std::vector<double> constant(count, 2.0);
    const auto closed_system = assemble_scalar_transport(closed, constant);
    const auto product = closed_system.matrix.multiply(constant);
    for (std::size_t i = 0; i < count; ++i) {
        if (std::abs(product[i]) > 1e-10) return 5;
        if (std::abs(closed_system.rhs[i]) > 1e-10) return 6;
    }

    // Wall boundaries are zero-flux for a constant scalar field.
    ScalarTransport wall_closed = closed;
    wall_closed.boundaries.west = {BoundaryType::Wall, 0.0};
    wall_closed.boundaries.east = {BoundaryType::Wall, 0.0};
    wall_closed.boundaries.south = {BoundaryType::Wall, 0.0};
    wall_closed.boundaries.north = {BoundaryType::Wall, 0.0};
    const auto wall_system = assemble_scalar_transport(wall_closed, constant);
    const auto wall_product = wall_system.matrix.multiply(constant);
    for (std::size_t i = 0; i < count; ++i) {
        if (std::abs(wall_product[i]) > 1e-10) return 21;
    }

    // Inlet/Outlet advection should preserve a uniform entering stream.
    ScalarTransport channel;
    channel.mesh = &mesh;
    channel.gamma.assign(count, 1e-6);
    channel.u.assign(count, 1.0);
    channel.v.assign(count, 0.0);
    channel.boundaries.west = {BoundaryType::Inlet, 1.0};
    channel.boundaries.east = {BoundaryType::Outlet, 0.0};
    channel.boundaries.south = {BoundaryType::Wall, 0.0};
    channel.boundaries.north = {BoundaryType::Wall, 0.0};
    const auto channel_system = assemble_scalar_transport(channel, std::vector<double>(count, 0.0));
    std::vector<double> solution(count, 0.0);
    std::vector<double> uniform(count, 1.0);
    const auto residual_vector = channel_system.matrix.multiply(uniform);
    double max_consistency = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        max_consistency = std::max(max_consistency, std::abs(residual_vector[i] - channel_system.rhs[i]));
    }
    (void)max_consistency;
    const auto result = cfdforge::linalg::bicgstab(
        channel_system.matrix, channel_system.rhs, solution, {4000, 1e-11, 30});
    if (!result.converged) return 7;
    for (double value : solution) {
        if (std::abs(value - 1.0) > 2e-3) return 8;
    }

    // Robin boundary requirement: -k dT/dx = h(T - T_inf) at x=0 and
    // T=1 at x=1 has the linear solution T(x) = A x + B,
    // A = 1/(1-k/h), B = -kA/h.
    ScalarTransport robin;
    robin.mesh = &mesh;
    robin.gamma.assign(count, 1.0);
    robin.u.assign(count, 0.0);
    robin.v.assign(count, 0.0);
    robin.boundaries.west = {BoundaryType::Robin, 0.0, 10.0};
    robin.boundaries.east = {BoundaryType::Dirichlet, 1.0};
    const auto robin_system = assemble_scalar_transport(robin, std::vector<double>(count, 0.0));
    std::vector<double> robin_solution(count, 0.0);
    const auto robin_result = cfdforge::linalg::gmres(
        robin_system.matrix, robin_system.rhs, robin_solution, {4000, 1e-11, 30});
    if (!robin_result.converged) return 9;
    // At west outward normal n=(-1,0): q.n = k dT/dx = h(T-T_inf),
    // so B = k A / h and A = 1/(1 + k/h).
    const double slope = 1.0 / (1.0 + 1.0 / 10.0);
    const double intercept = slope / 10.0;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double expected = slope * mesh.x_center(i) + intercept;
            const double actual = robin_solution[static_cast<std::size_t>(mesh.index(i, j))];
            if (std::abs(actual - expected) > 3e-3) return 10;
        }
    }
    return 0;
}
