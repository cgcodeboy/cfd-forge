#pragma once

#include <vector>

#include "algorithms/combustion/species.hpp"
#include "algorithms/heat/energy.hpp"

namespace cfdforge::algorithms {

struct ReactingOptions {
    SpeciesTransportOptions species;
    EnergyOptions energy;
    double turbulent_kinetic_energy = 1.0;
    double turbulent_dissipation = 1.0;
    double kinematic_viscosity = 1e-5;
    double fine_fraction = 0.1;
    double fine_time = 1e-3;
    double fine_species = 0.2;
    double heat_release = 1e6;
    int iterations = 5;
    double relaxation = 0.5;
};

struct ReactingResult {
    std::vector<double> fuel;
    std::vector<double> temperature;
};

// Loose EDC/species/energy coupling: reaction rate -> species source ->
// energy heat release, repeated with under-relaxation.
ReactingResult solve_reacting(const StructuredMesh2D& mesh,
                              const ReactingOptions& options,
                              const std::vector<double>& initial_fuel,
                              const std::vector<double>& initial_temperature);

}  // namespace cfdforge::algorithms
