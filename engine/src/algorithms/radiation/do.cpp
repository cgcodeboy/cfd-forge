#include "algorithms/radiation/do.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

std::vector<DiscreteOrdinate> s2_quadrature() {
    const double w = 0.25;
    return {{0.7071067811865476, 0.7071067811865476, w},
            {-0.7071067811865476, 0.7071067811865476, w},
            {0.7071067811865476, -0.7071067811865476, w},
            {-0.7071067811865476, -0.7071067811865476, w}};
}

DiscreteOrdinatesResult solve_discrete_ordinates(
    const StructuredMesh2D& mesh,
    double absorption,
    double blackbody_radiance,
    const std::vector<DiscreteOrdinate>& directions) {
    if (directions.empty()) throw std::invalid_argument("empty angular quadrature");
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    DiscreteOrdinatesResult result;
    result.incident.assign(count, 0.0);
    result.source.assign(count, 0.0);
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double kappa = std::max(absorption, 1e-12);
    const double emission = 4.0 * 3.14159265358979323846 * kappa * blackbody_radiance;

    for (const auto& direction : directions) {
        std::vector<double> intensity(count, 0.0);
        const bool positive_x = direction.mu >= 0.0;
        const bool positive_y = direction.eta >= 0.0;
        // Sweep along the characteristic direction.
        for (int jj = 0; jj < mesh.ny; ++jj) {
            const int j = positive_y ? jj : mesh.ny - 1 - jj;
            for (int ii = 0; ii < mesh.nx; ++ii) {
                const int i = positive_x ? ii : mesh.nx - 1 - ii;
                const int p = mesh.index(i, j);
                const int upwind_x = positive_x ? (i > 0 ? mesh.index(i - 1, j) : -1)
                                                : (i + 1 < mesh.nx ? mesh.index(i + 1, j) : -1);
                const int upwind_y = positive_y ? (j > 0 ? mesh.index(i, j - 1) : -1)
                                                : (j + 1 < mesh.ny ? mesh.index(i, j + 1) : -1);
                const double ax = std::abs(direction.mu) / dx;
                const double ay = std::abs(direction.eta) / dy;
                double numerator = emission;
                if (upwind_x >= 0) numerator += ax * intensity[static_cast<std::size_t>(upwind_x)];
                if (upwind_y >= 0) numerator += ay * intensity[static_cast<std::size_t>(upwind_y)];
                intensity[static_cast<std::size_t>(p)] = numerator / (kappa + ax + ay);
            }
        }
        for (std::size_t p = 0; p < count; ++p) {
            result.incident[p] += direction.weight * intensity[p];
        }
    }
    for (std::size_t p = 0; p < count; ++p) {
        result.source[p] = emission - kappa * result.incident[p];
    }
    return result;
}

}  // namespace cfdforge::algorithms
