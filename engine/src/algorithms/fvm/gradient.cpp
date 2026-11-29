#include "algorithms/fvm/gradient.hpp"

#include <cmath>

namespace cfdforge::algorithms {
namespace {

double boundary_face_value(BoundaryType type, double value, double cell_value) {
    return type == BoundaryType::Dirichlet ? value : cell_value;
}

}  // namespace

std::vector<Gradient2D> green_gauss_gradient(
    const StructuredMesh2D& mesh,
    const std::vector<double>& phi,
    const BoundarySet& boundaries) {
    std::vector<Gradient2D> gradients(static_cast<std::size_t>(mesh.cell_count()));
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            const double value = phi[static_cast<std::size_t>(p)];
            const double east = i + 1 < mesh.nx
                                    ? 0.5 * (value + phi[static_cast<std::size_t>(mesh.index(i + 1, j))])
                                    : boundary_face_value(boundaries.east.type, boundaries.east.value, value);
            const double west = i > 0
                                    ? 0.5 * (value + phi[static_cast<std::size_t>(mesh.index(i - 1, j))])
                                    : boundary_face_value(boundaries.west.type, boundaries.west.value, value);
            const double north = j + 1 < mesh.ny
                                     ? 0.5 * (value + phi[static_cast<std::size_t>(mesh.index(i, j + 1))])
                                     : boundary_face_value(boundaries.north.type, boundaries.north.value, value);
            const double south = j > 0
                                     ? 0.5 * (value + phi[static_cast<std::size_t>(mesh.index(i, j - 1))])
                                     : boundary_face_value(boundaries.south.type, boundaries.south.value, value);
            gradients[static_cast<std::size_t>(p)] = {(east - west) / dx, (north - south) / dy};
        }
    }
    return gradients;
}

std::vector<Gradient2D> least_squares_gradient(
    const StructuredMesh2D& mesh,
    const std::vector<double>& phi) {
    std::vector<Gradient2D> gradients(static_cast<std::size_t>(mesh.cell_count()));
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            double sxx = 0.0, sxy = 0.0, syy = 0.0, bx = 0.0, by = 0.0;
            const int p = mesh.index(i, j);
            const double value = phi[static_cast<std::size_t>(p)];
            const int offsets[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (const auto& offset : offsets) {
                const int ni = i + offset[0];
                const int nj = j + offset[1];
                if (!mesh.valid(ni, nj)) continue;
                const double rx = static_cast<double>(offset[0]) * dx;
                const double ry = static_cast<double>(offset[1]) * dy;
                const double delta = phi[static_cast<std::size_t>(mesh.index(ni, nj))] - value;
                sxx += rx * rx;
                sxy += rx * ry;
                syy += ry * ry;
                bx += rx * delta;
                by += ry * delta;
            }
            const double determinant = sxx * syy - sxy * sxy;
            if (std::abs(determinant) > 1e-30) {
                gradients[static_cast<std::size_t>(p)] = {(bx * syy - by * sxy) / determinant,
                                                          (by * sxx - bx * sxy) / determinant};
            }
        }
    }
    return gradients;
}

}  // namespace cfdforge::algorithms
