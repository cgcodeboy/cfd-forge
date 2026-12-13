#pragma once

#include <string>
#include <vector>

namespace cfdforge::algorithms {

struct Reaction {
    std::vector<int> reactants;
    std::vector<int> products;
    double pre_exponential = 1.0;
    double temperature_exponent = 0.0;
    double activation_energy = 0.0;
    double heat_release = 0.0;
};

struct Mechanism {
    std::vector<std::string> species;
    std::vector<double> molecular_weight;
    std::vector<double> initial_mass_fraction;
    std::vector<Reaction> reactions;
    double gas_constant = 8.314;
};

struct BatchState {
    std::vector<double> mass_fraction;
    double density = 1.0;
    double temperature = 1000.0;
    double specific_heat = 1000.0;
};

// Multi-step Arrhenius mechanism: net molar production rates and a 0D
// constant-volume batch integration. This is a reference mechanism engine,
// not a CHEMKIN parser or a multi-dimensional species transport solver.
std::vector<double> net_production_rates(const Mechanism& mechanism,
                                         const BatchState& state);
void integrate_batch(const Mechanism& mechanism, BatchState& state,
                     double dt, int steps);

}  // namespace cfdforge::algorithms
