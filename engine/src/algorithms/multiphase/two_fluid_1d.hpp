#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct TwoFluid1DState {
    double gas_density = 1.0;
    double liquid_density = 1000.0;
    std::vector<double> alpha;   // gas volume fraction, 0..1
    std::vector<double> gas_velocity;
    std::vector<double> liquid_velocity;
    std::vector<double> pressure;
};

struct TwoFluid1DOptions {
    double dx = 1.0;
    double dt = 1e-4;
    int steps = 10;
    double drag = 100.0;  // momentum coupling rate
};

struct TwoFluid1DResult {
    bool completed = false;
    double maximum_divergence = 0.0;
    double minimum_alpha = 1.0;
    double maximum_alpha = 0.0;
};

// 1D pressure-coupled two-fluid reference: explicit drag, pressure projection
// enforcing volume-flux continuity, and upwind gas-fraction transport.
TwoFluid1DResult advance_two_fluid_1d(TwoFluid1DState& state,
                                      const TwoFluid1DOptions& options);

}  // namespace cfdforge::algorithms
