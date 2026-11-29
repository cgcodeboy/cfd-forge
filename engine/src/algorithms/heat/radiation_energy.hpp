#pragma once

#include <vector>

#include "algorithms/heat/energy.hpp"
#include "algorithms/radiation/p1.hpp"

namespace cfdforge::algorithms {

struct RadiationEnergyOptions {
    EnergyOptions energy;
    P1Radiation radiation;
    int iterations = 5;
    double relaxation = 0.5;
    double stefan_boltzmann = 5.670374419e-8;
};

// Loose coupling of P1 radiation and the energy equation. Each iteration:
// T -> blackbody radiance -> G -> radiative source -> energy solve.
std::vector<double> solve_radiation_energy(const StructuredMesh2D& mesh,
                                           const RadiationEnergyOptions& options,
                                           const std::vector<double>& initial_temperature);

}  // namespace cfdforge::algorithms
