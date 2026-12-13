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

    // With no mean strain and no inflow, homogeneous turbulence must decay:
    // both k and epsilon should drop from their initial value of one.
    std::vector<double> decay_k(count, 1.0), decay_epsilon(count, 1.0);
    std::vector<double> zero(count, 0.0);
    KEpsilonOptions decay_options;
    decay_options.max_iterations = 30;
    decay_options.relaxation = 0.3;
    const auto decay = solve_k_epsilon(mesh, zero, zero, decay_k, decay_epsilon, decay_options);
    if (decay.iterations <= 0) return 4;
    if (decay_k[0] >= 1.0 || decay_epsilon[0] >= 1.0) return 5;
    if (decay_k[0] <= 0.0 || decay_epsilon[0] <= 0.0) return 6;
    return 0;
}
