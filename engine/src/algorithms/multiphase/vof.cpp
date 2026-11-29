#include "algorithms/multiphase/vof.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

std::vector<double> vof_advect(const StructuredMesh2D& mesh,
                               const std::vector<double>& alpha,
                               const std::vector<double>& u,
                               const std::vector<double>& v,
                               double dt) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (alpha.size() != count || u.size() != count || v.size() != count) {
        throw std::invalid_argument("VOF field sizes do not match mesh");
    }
    std::vector<double> next = alpha;
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double volume = mesh.volume();
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            double net_flux = 0.0;
            const int east = mesh.valid(i + 1, j) ? mesh.index(i + 1, j) : p;
            const int west = mesh.valid(i - 1, j) ? mesh.index(i - 1, j) : p;
            const int north = mesh.valid(i, j + 1) ? mesh.index(i, j + 1) : p;
            const int south = mesh.valid(i, j - 1) ? mesh.index(i, j - 1) : p;
            const double u_east = 0.5 * (u[static_cast<std::size_t>(p)] + u[static_cast<std::size_t>(east)]);
            const double u_west = 0.5 * (u[static_cast<std::size_t>(p)] + u[static_cast<std::size_t>(west)]);
            const double v_north = 0.5 * (v[static_cast<std::size_t>(p)] + v[static_cast<std::size_t>(north)]);
            const double v_south = 0.5 * (v[static_cast<std::size_t>(p)] + v[static_cast<std::size_t>(south)]);
            const double alpha_east = u_east >= 0.0 ? alpha[static_cast<std::size_t>(p)] : alpha[static_cast<std::size_t>(east)];
            const double alpha_west = u_west >= 0.0 ? alpha[static_cast<std::size_t>(west)] : alpha[static_cast<std::size_t>(p)];
            const double alpha_north = v_north >= 0.0 ? alpha[static_cast<std::size_t>(p)] : alpha[static_cast<std::size_t>(north)];
            const double alpha_south = v_south >= 0.0 ? alpha[static_cast<std::size_t>(south)] : alpha[static_cast<std::size_t>(p)];
            net_flux += u_east * dy * alpha_east;
            net_flux -= u_west * dy * alpha_west;
            net_flux += v_north * dx * alpha_north;
            net_flux -= v_south * dx * alpha_south;
            next[static_cast<std::size_t>(p)] = std::clamp(
                alpha[static_cast<std::size_t>(p)] - dt * net_flux / volume, 0.0, 1.0);
        }
    }
    return next;
}

}  // namespace cfdforge::algorithms
