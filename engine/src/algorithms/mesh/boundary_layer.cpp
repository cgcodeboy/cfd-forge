#include "algorithms/mesh/boundary_layer.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

BoundaryLayerCurve generate_polyline_layer(const std::vector<BoundaryPoint2D>& wall,
                                           double height, int layers,
                                           double first_height, double growth_ratio) {
    if (wall.size() < 2) throw std::invalid_argument("polyline needs at least two points");
    if (layers < 1 || height <= 0.0 || first_height <= 0.0 || growth_ratio <= 0.0) {
        throw std::invalid_argument("invalid polyline boundary-layer parameters");
    }
    std::vector<double> spacing(static_cast<std::size_t>(layers), 0.0);
    double current = first_height;
    double total = 0.0;
    for (int layer = 0; layer < layers; ++layer) {
        spacing[static_cast<std::size_t>(layer)] = current;
        total += current;
        current *= growth_ratio;
    }
    std::vector<double> offsets(static_cast<std::size_t>(layers + 1), 0.0);
    for (int layer = 0; layer < layers; ++layer) {
        offsets[static_cast<std::size_t>(layer + 1)] =
            offsets[static_cast<std::size_t>(layer)] +
            height * spacing[static_cast<std::size_t>(layer)] / total;
    }
    std::vector<double> normal_x(wall.size(), 0.0), normal_y(wall.size(), 0.0);
    for (std::size_t i = 0; i < wall.size(); ++i) {
        const std::size_t previous = i == 0 ? i : i - 1;
        const std::size_t next = i + 1 < wall.size() ? i + 1 : i;
        const double dx = wall[next].x - wall[previous].x;
        const double dy = wall[next].y - wall[previous].y;
        const double length = std::sqrt(dx * dx + dy * dy);
        if (length < 1e-30) throw std::invalid_argument("polyline has zero-length segment");
        normal_x[i] = -dy / length;
        normal_y[i] = dx / length;
    }
    BoundaryLayerCurve curve;
    curve.wall_points = static_cast<int>(wall.size());
    curve.layers = layers;
    curve.x.resize(wall.size() * static_cast<std::size_t>(layers + 1));
    curve.y.resize(curve.x.size());
    for (std::size_t i = 0; i < wall.size(); ++i) {
        for (int layer = 0; layer <= layers; ++layer) {
            const std::size_t index = i * static_cast<std::size_t>(layers + 1) +
                                      static_cast<std::size_t>(layer);
            curve.x[index] = wall[i].x + normal_x[i] * offsets[static_cast<std::size_t>(layer)];
            curve.y[index] = wall[i].y + normal_y[i] * offsets[static_cast<std::size_t>(layer)];
        }
    }
    return curve;
}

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
