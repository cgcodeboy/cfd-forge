#pragma once

#include <vector>

namespace cfdforge::algorithms {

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
