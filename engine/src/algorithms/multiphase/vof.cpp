#include "algorithms/multiphase/vof.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {
namespace {

double compressed_alpha(double upwind, double downwind, double compression) {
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
    std::vector<double> next = alpha;
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double volume = mesh.volume();
    const double compression = std::clamp(options.compression, 0.0, 1.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            const int east = mesh.valid(i + 1, j) ? mesh.index(i + 1, j) : p;
            const int west = mesh.valid(i - 1, j) ? mesh.index(i - 1, j) : p;
            const int north = mesh.valid(i, j + 1) ? mesh.index(i, j + 1) : p;
            const int south = mesh.valid(i, j - 1) ? mesh.index(i, j - 1) : p;
            const double u_e = 0.5 * (u[static_cast<std::size_t>(p)] + u[static_cast<std::size_t>(east)]);
            const double u_w = 0.5 * (u[static_cast<std::size_t>(p)] + u[static_cast<std::size_t>(west)]);
            const double v_n = 0.5 * (v[static_cast<std::size_t>(p)] + v[static_cast<std::size_t>(north)]);
            const double v_s = 0.5 * (v[static_cast<std::size_t>(p)] + v[static_cast<std::size_t>(south)]);
            const double alpha_e = compressed_alpha(
                u_e >= 0.0 ? alpha[static_cast<std::size_t>(p)] : alpha[static_cast<std::size_t>(east)],
                u_e >= 0.0 ? alpha[static_cast<std::size_t>(east)] : alpha[static_cast<std::size_t>(p)],
                compression);
            const double alpha_w = compressed_alpha(
                u_w >= 0.0 ? alpha[static_cast<std::size_t>(west)] : alpha[static_cast<std::size_t>(p)],
                u_w >= 0.0 ? alpha[static_cast<std::size_t>(p)] : alpha[static_cast<std::size_t>(west)],
                compression);
            const double alpha_n = compressed_alpha(
                v_n >= 0.0 ? alpha[static_cast<std::size_t>(p)] : alpha[static_cast<std::size_t>(north)],
                v_n >= 0.0 ? alpha[static_cast<std::size_t>(north)] : alpha[static_cast<std::size_t>(p)],
                compression);
            const double alpha_s = compressed_alpha(
                v_s >= 0.0 ? alpha[static_cast<std::size_t>(south)] : alpha[static_cast<std::size_t>(p)],
                v_s >= 0.0 ? alpha[static_cast<std::size_t>(p)] : alpha[static_cast<std::size_t>(south)],
                compression);
            const double net_flux = u_e * dy * alpha_e - u_w * dy * alpha_w +
                                    v_n * dx * alpha_n - v_s * dx * alpha_s;
            next[static_cast<std::size_t>(p)] = std::clamp(
                alpha[static_cast<std::size_t>(p)] - dt * net_flux / volume, 0.0, 1.0);
        }
    }
    return next;
}

}  // namespace cfdforge::algorithms
