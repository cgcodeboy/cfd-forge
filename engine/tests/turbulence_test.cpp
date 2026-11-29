#include <cmath>
#include <vector>

#include "algorithms/turbulence/k_epsilon.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(12, 12);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> u(count, 0.0), v(count, 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            u[static_cast<std::size_t>(mesh.index(i, j))] = mesh.y_center(j);
        }
    }
    std::vector<double> k(count, 1.0), epsilon(count, 1.0);
    KEpsilonOptions options;
    options.max_iterations = 5;
    options.relaxation = 0.3;
    const auto result = solve_k_epsilon(mesh, u, v, k, epsilon, options);
    if (result.iterations <= 0) return 1;
    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(k[i]) || k[i] <= 0.0) return 2;
        if (!std::isfinite(epsilon[i]) || epsilon[i] <= 0.0) return 3;
    }
    return 0;
}
