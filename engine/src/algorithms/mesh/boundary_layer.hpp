#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct BoundaryPoint2D {
    double x = 0.0;
    double y = 0.0;
};

struct BoundaryLayerCurve {
    int wall_points = 0;
    int layers = 0;
    std::vector<double> x;  // (wall_points) * (layers+1)
    std::vector<double> y;
};

// Extrudes a polyline along averaged segment normals with geometric spacing.
BoundaryLayerCurve generate_polyline_layer(const std::vector<BoundaryPoint2D>& wall,
                                           double height, int layers,
                                           double first_height, double growth_ratio);

struct BoundaryLayerMesh2D {
    int nx = 0;
    int ny = 0;
    std::vector<double> x;
    std::vector<double> y;
};

// Generates a flat-plate boundary-layer block with geometric wall-normal
// spacing. The spacing profile is normalized to the requested height.
BoundaryLayerMesh2D generate_flat_plate_layer(double length, double height,
                                              int nx, int ny,
                                              double first_height, double growth_ratio);

}  // namespace cfdforge::algorithms
