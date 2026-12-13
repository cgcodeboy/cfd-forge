#include <cmath>
#include <vector>

#include "algorithms/flow/simple.hpp"

using namespace cfdforge::algorithms;

namespace {
int u_index(const StructuredMesh2D& mesh, int i, int j) { return j * (mesh.nx + 1) + i; }
}  // namespace

int main() {
    const int n = 20;
    const StructuredMesh2D mesh(n, n);
    StaggeredFlow2D state;
    state.u.assign(static_cast<std::size_t>((n + 1) * n), 0.0);
    state.v.assign(static_cast<std::size_t>(n * (n + 1)), 0.0);
    state.p.assign(static_cast<std::size_t>(n * n), 0.0);

    SimpleOptions options;
    options.viscosity = 0.01;  // Re = 100 for the unit cavity
    options.max_iterations = 2000;
    options.tolerance = 1e-7;
    const auto result = solve_simple(mesh, state, options);
    if (!result.converged) return 1;

    // Ghia et al. (1982) Re=100 centreline u-velocity at x=0.5.
    // A reference solver should be within a few percent of these values.
    const struct Reference { double y; double u; } references[] = {
        {0.5, -0.20581}, {0.75, -0.06000}, {0.9688, 0.78871},
    };
    for (const auto& reference : references) {
        int nearest = 0;
        double best = 1e30;
        for (int j = 0; j < n; ++j) {
            const double distance = std::abs(mesh.y_center(j) - reference.y);
            if (distance < best) {
                best = distance;
                nearest = j;
            }
        }
        const double actual = state.u[static_cast<std::size_t>(u_index(mesh, n / 2, nearest))];
        if (std::abs(actual - reference.u) > 0.03) return 2;
    }
    return 0;
}
