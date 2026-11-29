#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct DiscreteOrdinate {
    double mu = 0.0;   // x direction cosine
    double eta = 0.0;  // y direction cosine
    double weight = 0.0;
};

struct DiscreteOrdinatesResult {
    std::vector<double> incident;  // G = sum w I
    std::vector<double> source;    // kappa (4 pi Ib - G)
};

// A small S2/S4-like discrete-ordinates reference on a Cartesian grid.
// Each direction is solved with an upwind sweep and absorption only.
DiscreteOrdinatesResult solve_discrete_ordinates(
    const StructuredMesh2D& mesh,
    double absorption,
    double blackbody_radiance,
    const std::vector<DiscreteOrdinate>& directions);

std::vector<DiscreteOrdinate> s2_quadrature();

}  // namespace cfdforge::algorithms
