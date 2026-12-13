#include "algorithms/multiphase/vof.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace cfdforge::algorithms {
namespace {

double face_alpha(double left, double right, double velocity, double compression) {
    const double upwind = velocity >= 0.0 ? left : right;
    const double downwind = velocity >= 0.0 ? right : left;
    if (compression <= 0.0) return upwind;
    const double value = upwind + compression * (1.0 - upwind) * (upwind - downwind);
    return std::clamp(value, 0.0, 1.0);
}

}  // namespace

std::vector<double> vof_advect(const StructuredMesh2D& mesh,
                               const std::vector<double>& alpha,
                               const std::vector<double>& u,
                               const std::vector<double>& v,
                               double dt,
                               const VofOptions& options) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (alpha.size() != count || u.size() != count || v.size() != count) {
        throw std::invalid_argument("VOF field sizes do not match mesh");
    }
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double volume = mesh.volume();
    const double compression = std::clamp(options.compression, 0.0, 1.0);

    // Shared face fluxes make the update telescoping; this is what guarantees
    // conservation rather than independently upwinding each cell.
    std::vector<double> flux_x(static_cast<std::size_t>((mesh.nx + 1) * mesh.ny), 0.0);
    std::vector<double> flux_y(static_cast<std::size_t>(mesh.nx * (mesh.ny + 1)), 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int face = 0; face <= mesh.nx; ++face) {
            if (options.closed_boundaries && (face == 0 || face == mesh.nx)) continue;
            const int left = std::max(0, face - 1);
            const int right = std::min(mesh.nx - 1, face);
            const double velocity = 0.5 * (u[static_cast<std::size_t>(mesh.index(left, j))] +
                                           u[static_cast<std::size_t>(mesh.index(right, j))]);
            const double scalar = face_alpha(
                alpha[static_cast<std::size_t>(mesh.index(left, j))],
                alpha[static_cast<std::size_t>(mesh.index(right, j))], velocity, compression);
            flux_x[static_cast<std::size_t>(j * (mesh.nx + 1) + face)] = velocity * dy * scalar;
        }
    }
    for (int j = 0; j <= mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            if (options.closed_boundaries && (j == 0 || j == mesh.ny)) continue;
            const int south = std::max(0, j - 1);
            const int north = std::min(mesh.ny - 1, j);
            const double velocity = 0.5 * (v[static_cast<std::size_t>(mesh.index(i, south))] +
                                           v[static_cast<std::size_t>(mesh.index(i, north))]);
            const double scalar = face_alpha(
                alpha[static_cast<std::size_t>(mesh.index(i, south))],
                alpha[static_cast<std::size_t>(mesh.index(i, north))], velocity, compression);
            flux_y[static_cast<std::size_t>(j * mesh.nx + i)] = velocity * dx * scalar;
        }
    }

    std::vector<double> next = alpha;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double west = flux_x[static_cast<std::size_t>(j * (mesh.nx + 1) + i)];
            const double east = flux_x[static_cast<std::size_t>(j * (mesh.nx + 1) + i + 1)];
            const double south = flux_y[static_cast<std::size_t>(j * mesh.nx + i)];
            const double north = flux_y[static_cast<std::size_t>((j + 1) * mesh.nx + i)];
            const double net_flux = east - west + north - south;
            const int p = mesh.index(i, j);
            next[static_cast<std::size_t>(p)] = std::clamp(
                alpha[static_cast<std::size_t>(p)] - dt * net_flux / volume, 0.0, 1.0);
        }
    }
    return next;
}

}  // namespace cfdforge::algorithms
