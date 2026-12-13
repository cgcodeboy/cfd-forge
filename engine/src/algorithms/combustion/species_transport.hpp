#pragma once

#include <vector>

#include "algorithms/combustion/mechanism.hpp"
#include "algorithms/mesh/boundary.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct SpeciesMechanismOptions {
    Mechanism mechanism;
    double density = 1.0;
    double diffusivity = 1e-5;
    std::vector<double> u;
    std::vector<double> v;
    std::vector<double> temperature;
    BoundarySet boundaries;
    int iterations = 5;
    double relaxation = 0.5;
};

struct SpeciesMechanismResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
    std::vector<std::vector<double>> mass_fraction;  // species-major
};

// Segregated multi-species transport coupled to a multi-step Arrhenius
// mechanism. Mass fractions are advanced one species at a time and normalized
// after each sweep. This is a reference mechanism-transport loop, not a
// CHEMKIN/stiff-chemistry implementation.
SpeciesMechanismResult solve_species_mechanism(
    const StructuredMesh2D& mesh,
    const SpeciesMechanismOptions& options,
    const std::vector<std::vector<double>>& initial_mass_fraction);

}  // namespace cfdforge::algorithms
