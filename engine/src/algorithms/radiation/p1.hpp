#pragma once

#include <vector>

#include "algorithms/mesh/boundary.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct P1Radiation {
    double absorption = 1.0;
    double scattering = 0.0;
    double blackbody_radiance = 1.0;
    // Optional per-cell blackbody radiance; when non-empty it overrides the
    // scalar blackbody_radiance.
    std::vector<double> blackbody;
    BoundarySet boundaries;
};

// Solves the P1 diffusion approximation:
//   -div(1/(3(kappa+sigma_s)) grad G) + kappa G = 4 pi kappa Ib.
// The returned vector is the incident radiation G.
std::vector<double> solve_p1_radiation(const StructuredMesh2D& mesh, const P1Radiation& radiation);

}  // namespace cfdforge::algorithms
