#include <cmath>
#include <vector>

#include "algorithms/linalg/multigrid.hpp"

using namespace cfdforge::algorithms;

int main() {
    const int nx = 33, ny = 33;
    const double pi = 3.14159265358979323846;
    std::vector<double> rhs(static_cast<std::size_t>(nx * ny), 0.0);
    std::vector<double> exact(static_cast<std::size_t>(nx * ny), 0.0);
    for (int j = 0; j < ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            const double x = static_cast<double>(i) / (nx - 1);
            const double y = static_cast<double>(j) / (ny - 1);
            exact[static_cast<std::size_t>(j * nx + i)] = std::sin(pi * x) * std::sin(pi * y);
            rhs[static_cast<std::size_t>(j * nx + i)] = 2.0 * pi * pi * exact[static_cast<std::size_t>(j * nx + i)];
        }
    }
    std::vector<double> solution(static_cast<std::size_t>(nx * ny), 0.0);
    const auto result = multigrid_poisson(nx, ny, rhs, solution, 30, 1e-9);
    if (!result.converged) return 1;
    double error = 0.0;
    for (std::size_t i = 0; i < exact.size(); ++i) error = std::max(error, std::abs(solution[i] - exact[i]));
    if (error > 2e-3) return 2;
    return 0;
}
