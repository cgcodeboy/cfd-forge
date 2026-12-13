#include <cmath>

#include "algorithms/multiphase/two_fluid.hpp"

using namespace cfdforge::algorithms;

int main() {
    TwoFluidState state;
    state.dispersed_velocity = 0.0;
    state.continuous_velocity = 1.0;
    TwoFluidOptions options;
    for (int i = 0; i < 100; ++i) state = advance_two_fluid(state, 1e-4, options);
    if (!std::isfinite(state.dispersed_velocity) || !std::isfinite(state.continuous_velocity)) return 1;
    if (state.dispersed_velocity < 0.0) return 2;
    if (state.dispersed_velocity > state.continuous_velocity + 1e-6) return 3;
    // Drag must reduce the initial unit slip.
    if (state.continuous_velocity - state.dispersed_velocity >= 1.0) return 4;
    return 0;
}
