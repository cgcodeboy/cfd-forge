#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct Donor {
    int index = -1;
    double distance = 1e30;
};

// Nearest-cell donor search used by an overset/Chimera acceptor.
Donor nearest_donor(const StructuredMesh2D& mesh, const std::vector<double>& active,
                    double x, double y);

}  // namespace cfdforge::algorithms

namespace cfdforge::algorithms {

double overset_interpolate(const StructuredMesh2D& mesh,
                           const std::vector<double>& field,
                           const std::vector<double>& active,
                           double x, double y);

}  // namespace cfdforge::algorithms
