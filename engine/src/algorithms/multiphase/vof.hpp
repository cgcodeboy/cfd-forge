#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct VofOptions {
    double compression = 0.0;  // interface-compression coefficient in [0,1]
    bool closed_boundaries = false;  // zero normal flux at domain boundaries
};

// Bounded VOF advection. With compression > 0, an interface-compression
// contribution is added to the upwind face alpha.
std::vector<double> vof_advect(const StructuredMesh2D& mesh,
                               const std::vector<double>& alpha,
                               const std::vector<double>& u,
                               const std::vector<double>& v,
                               double dt,
                               const VofOptions& options = {});

}  // namespace cfdforge::algorithms
