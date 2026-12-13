#include <cmath>
#include <vector>

#include "algorithms/turbulence/spalart_allmaras.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(10, 10);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> u(count, 0.0), v(count, 0.0), nu_tilde(count, 1e-4);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            u[static_cast<std::size_t>(mesh.index(i, j))] = 2.0 * mesh.y_center(j);
        }
    }
    SpalartAllmarasOptions options;
    options.max_iterations = 20;
    options.relaxation = 0.3;
    const auto result = solve_spalart_allmaras(mesh, u, v, nu_tilde, options);
    if (result.iterations <= 0) return 1;
    for (double value : nu_tilde) {
        if (!std::isfinite(value) || value < 0.0) return 2;
    }

    // Zero strain and zero working variable must stay non-negative and not
    // create turbulence from nothing.
    std::vector<double> zero_u(count, 0.0), zero_v(count, 0.0);
    std::vector<double> zero_nu(count, 0.0);
    const auto quiescent = solve_spalart_allmaras(mesh, zero_u, zero_v, zero_nu, options);
    if (quiescent.iterations <= 0) return 3;
    for (double value : zero_nu) {
        if (!std::isfinite(value) || value < 0.0) return 4;
    }
    return 0;
}
