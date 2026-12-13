#include <cmath>
#include <vector>

#include "algorithms/flow/simple.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(20, 20);
    StaggeredFlow2D state;
    state.u.assign(static_cast<std::size_t>((mesh.nx + 1) * mesh.ny), 0.0);
    state.v.assign(static_cast<std::size_t>(mesh.nx * (mesh.ny + 1)), 0.0);
    state.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    SimpleOptions options;
    options.viscosity = 0.01;
    options.alpha_u = 0.3;
    options.alpha_p = 0.1;
    options.max_iterations = 300;
    options.tolerance = 1e-5;
    const auto result = solve_simple(mesh, state, options);
    if (!std::isfinite(result.continuity)) return 1;
    for (double value : state.u) if (!std::isfinite(value)) return 2;
    for (double value : state.v) if (!std::isfinite(value)) return 3;
    for (double value : state.p) if (!std::isfinite(value)) return 4;
    if (!result.converged) return 5;
    if (result.continuity > 1e-4) return 6;
    double maximum_u = 0.0;
    for (double value : state.u) maximum_u = std::max(maximum_u, value);
    // A lid-driven cavity must generate positive horizontal velocity.
    if (maximum_u < 0.1) return 7;
    return 0;
}
