#include <cmath>
#include <vector>

#include "algorithms/turbulence/sst.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(10, 10);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> u(count, 0.0), v(count, 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            u[static_cast<std::size_t>(mesh.index(i, j))] = mesh.y_center(j);
        }
    }
    std::vector<double> k(count, 1.0), omega(count, 10.0);
    SSTOptions options;
    options.max_iterations = 5;
    const auto result = solve_sst(mesh, u, v, k, omega, options);
    if (result.iterations <= 0) return 1;
    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(k[i]) || k[i] <= 0.0) return 2;
        if (!std::isfinite(omega[i]) || omega[i] <= 0.0) return 3;
    }

    // Homogeneous decaying turbulence: k and omega must stay positive and k
    // must decrease when there is no mean strain.
    std::vector<double> decay_k(count, 1.0), decay_omega(count, 10.0);
    std::vector<double> zero(count, 0.0);
    SSTOptions decay_options;
    decay_options.max_iterations = 30;
    decay_options.relaxation = 0.3;
    const auto decay = solve_sst(mesh, zero, zero, decay_k, decay_omega, decay_options);
    if (decay.iterations <= 0) return 4;
    if (decay_k[0] <= 0.0 || decay_omega[0] <= 0.0) return 5;
    if (decay_k[0] >= 1.0) return 6;
    return 0;
}
