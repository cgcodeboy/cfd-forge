#include <cmath>
#include <vector>

#include "algorithms/multiphase/two_fluid_1d.hpp"

using namespace cfdforge::algorithms;

int main() {
    const int n = 24;
    TwoFluid1DState state;
    state.alpha.assign(static_cast<std::size_t>(n), 0.3);
    state.gas_velocity.assign(static_cast<std::size_t>(n), 0.0);
    state.liquid_velocity.assign(static_cast<std::size_t>(n), 0.0);
    state.pressure.assign(static_cast<std::size_t>(n), 0.0);

    TwoFluid1DOptions options;
    options.dx = 1.0 / static_cast<double>(n);
    options.dt = 1e-6;
    options.steps = 20;
    const auto quiescent = advance_two_fluid_1d(state, options);
    if (!quiescent.completed) return 1;
    for (double alpha : state.alpha) {
        if (std::abs(alpha - 0.3) > 1e-10) return 2;
    }
    if (quiescent.maximum_divergence > 1e-8) return 3;

    // Uniform drag coupling must reduce the phase slip without creating
    // negative alpha or non-finite velocities.
    for (int i = 0; i < n; ++i) {
        state.alpha[static_cast<std::size_t>(i)] = 0.3;
        state.gas_velocity[static_cast<std::size_t>(i)] = 0.1;
        state.liquid_velocity[static_cast<std::size_t>(i)] = 0.0;
    }
    const double initial_slip = 0.1;
    const auto coupled = advance_two_fluid_1d(state, options);
    if (!coupled.completed) return 4;
    if (coupled.minimum_alpha < -1e-12 || coupled.maximum_alpha > 1.0 + 1e-12) return 5;
    const double final_slip = std::abs(state.gas_velocity[0] - state.liquid_velocity[0]);
    if (final_slip >= initial_slip) return 6;

    // A compressive initial velocity field must be made nearly volume
    // conservative by the pressure projection while alpha stays bounded.
    for (int i = 0; i < n; ++i) {
        state.alpha[static_cast<std::size_t>(i)] = 0.3;
        state.gas_velocity[static_cast<std::size_t>(i)] = (i < n / 2) ? 0.1 : -0.1;
        state.liquid_velocity[static_cast<std::size_t>(i)] = 0.0;
    }
    options.steps = 20;
    const auto compressed = advance_two_fluid_1d(state, options);
    if (!compressed.completed) return 7;
    if (compressed.minimum_alpha < -1e-12 || compressed.maximum_alpha > 1.0 + 1e-12) return 8;
    if (compressed.maximum_divergence > 0.5) return 9;
    return 0;
}
