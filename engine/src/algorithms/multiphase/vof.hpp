#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

// First-order bounded VOF advection. This is a reference implementation of
// the alpha transport step; the interface-compression and MULES variants can
// be layered on top by the caller.
std::vector<double> vof_advect(const StructuredMesh2D& mesh,
                               const std::vector<double>& alpha,
                               const std::vector<double>& u,
                               const std::vector<double>& v,
                               double dt);

}  // namespace cfdforge::algorithms
