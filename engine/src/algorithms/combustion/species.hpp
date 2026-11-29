#pragma once

#include <vector>

#include "algorithms/mesh/boundary.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct SpeciesTransportOptions {
    double density = 1.0;
    double diffusivity = 1e-5;
    std::vector<double> u;
    std::vector<double> v;
    std::vector<double> source;
    BoundarySet boundaries;
};

// Solves one passive/reactive species mass fraction with a frozen velocity
// field and an optional volumetric source.
std::vector<double> solve_species(const StructuredMesh2D& mesh,
                                  const SpeciesTransportOptions& options,
                                  const std::vector<double>& initial_mass_fraction);

}  // namespace cfdforge::algorithms
