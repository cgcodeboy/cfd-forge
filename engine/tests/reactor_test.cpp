#include <cmath>

#include "algorithms/combustion/reactor.hpp"

using namespace cfdforge::algorithms;

int main() {
    PerfectlyStirredReactorState state;
    ReactorOptions options;
    for (int i = 0; i < 100; ++i) {
        state = advance_reactor(state, 1e-4, options);
    }
    if (!std::isfinite(state.fuel) || state.fuel < 0.0 || state.fuel > 0.1) return 1;
    if (!std::isfinite(state.temperature) || state.temperature < 1000.0) return 2;
    if (state.products < 0.0) return 3;
    return 0;
}
