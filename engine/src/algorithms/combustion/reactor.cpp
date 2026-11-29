#include "algorithms/combustion/reactor.hpp"

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {
namespace {

double rate(const PerfectlyStirredReactorState& state, const ReactorOptions& options) {
    const double k = options.pre_exponential * std::exp(
        -options.activation_energy / (options.gas_constant * std::max(state.temperature, 1.0)));
    return k * std::max(state.fuel, 0.0) * std::max(state.oxidizer, 0.0);
}

PerfectlyStirredReactorState derivative_step(const PerfectlyStirredReactorState& state,
                                             double dt, const ReactorOptions& options) {
    const double reaction = rate(state, options) * dt;
    PerfectlyStirredReactorState next = state;
    next.fuel = std::max(0.0, state.fuel - reaction);
    next.oxidizer = std::max(0.0, state.oxidizer - reaction * options.oxidizer_stoichiometry);
    next.products = state.products + (state.fuel - next.fuel);
    next.temperature = state.temperature + options.heat_release * (state.fuel - next.fuel) /
                                            std::max(options.density_cp, 1e-12);
    return next;
}

}  // namespace

PerfectlyStirredReactorState advance_reactor(const PerfectlyStirredReactorState& state,
                                             double dt,
                                             const ReactorOptions& options) {
    if (dt <= 0.0) return state;
    // Two explicit half steps (RK2).
    const auto first = derivative_step(state, 0.5 * dt, options);
    const auto second = derivative_step(first, dt, options);
    PerfectlyStirredReactorState result;
    result.fuel = 0.5 * state.fuel + 0.5 * second.fuel;
    result.oxidizer = 0.5 * state.oxidizer + 0.5 * second.oxidizer;
    result.products = 0.5 * state.products + 0.5 * second.products;
    result.temperature = 0.5 * state.temperature + 0.5 * second.temperature;
    return result;
}

}  // namespace cfdforge::algorithms
