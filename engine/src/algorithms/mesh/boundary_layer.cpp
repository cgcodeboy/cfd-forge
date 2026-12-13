#include "algorithms/mesh/boundary_layer.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

BoundaryLayerMesh2D generate_flat_plate_layer(double length, double height,
                                              int nx, int ny,
                                              double first_height, double growth_ratio) {
    if (length <= 0.0 || height <= 0.0) throw std::invalid_argument("layer extents must be positive");
    if (nx < 1 || ny < 1) throw std::invalid_argument("layer counts must be positive");
    if (first_height <= 0.0 || growth_ratio <= 0.0) throw std::invalid_argument("layer spacing must be positive");
    std::vector<double> heights(static_cast<std::size_t>(ny), 0.0);
    double current = first_height;
    double total = 0.0;
    for (int j = 0; j < ny; ++j) {
        heights[static_cast<std::size_t>(j)] = current;
        total += current;
        current *= growth_ratio;
    }
    BoundaryLayerMesh2D mesh;
    mesh.nx = nx;
    mesh.ny = ny;
    mesh.x.resize(static_cast<std::size_t>(nx + 1));
    mesh.y.resize(static_cast<std::size_t>(ny + 1));
    for (int i = 0; i <= nx; ++i) {
        mesh.x[static_cast<std::size_t>(i)] = length * static_cast<double>(i) / static_cast<double>(nx);
    }
    mesh.y[0] = 0.0;
    for (int j = 0; j < ny; ++j) {
        mesh.y[static_cast<std::size_t>(j + 1)] =
            mesh.y[static_cast<std::size_t>(j)] + height * heights[static_cast<std::size_t>(j)] / total;
    }
    return mesh;
}

}  // namespace cfdforge::algorithms
