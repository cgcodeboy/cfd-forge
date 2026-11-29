#pragma once

#include <vector>

#include "algorithms/mesh/boundary.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct Gradient2D {
    double dx = 0.0;
    double dy = 0.0;
};

std::vector<Gradient2D> green_gauss_gradient(
    const StructuredMesh2D& mesh,
    const std::vector<double>& phi,
    const BoundarySet& boundaries);

std::vector<Gradient2D> least_squares_gradient(
    const StructuredMesh2D& mesh,
    const std::vector<double>& phi);

}  // namespace cfdforge::algorithms
