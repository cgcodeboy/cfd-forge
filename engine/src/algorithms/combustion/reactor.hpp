#pragma once

namespace cfdforge::algorithms {

struct PerfectlyStirredReactorState {
    double fuel = 0.1;
    double oxidizer = 0.23;
    double products = 0.0;
    double temperature = 1000.0;
};

struct ReactorOptions {
    double pre_exponential = 1e6;
    double activation_energy = 1e5;
    double gas_constant = 8.314;
    double heat_release = 1e6;
    double density_cp = 1e3;
    double oxidizer_stoichiometry = 1.0;
};

// Advances a 0D perfectly stirred reactor with one Arrhenius reaction.
PerfectlyStirredReactorState advance_reactor(const PerfectlyStirredReactorState& state,
                                             double dt,
                                             const ReactorOptions& options);

}  // namespace cfdforge::algorithms
