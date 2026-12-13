#include <cmath>
#include <iostream>
#include <vector>

#include "algorithms/compressible/euler1d.hpp"

using namespace cfdforge::algorithms;

int main() {
    const int n = 200;
    const double gamma = 1.4;
    Euler1DState state;
    state.gamma = gamma;
    state.density.assign(static_cast<std::size_t>(n), 1.0);
    state.momentum.assign(static_cast<std::size_t>(n), 0.0);
    state.energy.assign(static_cast<std::size_t>(n), 1.0 / (gamma - 1.0));
    for (int i = n / 2; i < n; ++i) {
        state.density[static_cast<std::size_t>(i)] = 0.125;
        state.energy[static_cast<std::size_t>(i)] = 0.1 / (gamma - 1.0);
    }
    double mass_before = 0.0;
    double energy_before = 0.0;
    for (int i = 0; i < n; ++i) {
        mass_before += state.density[static_cast<std::size_t>(i)];
        energy_before += state.energy[static_cast<std::size_t>(i)];
    }
    Euler1DOptions options;
    options.dx = 1.0 / static_cast<double>(n);
    options.cfl = 0.4;
    options.end_time = 0.2;
    const auto result = advance_euler1d(state, options);
    if (!result.completed) return 1;
    if (result.steps <= 0) return 2;
    if (!std::isfinite(result.minimum_density) || result.minimum_density <= 0.0) return 3;
    for (double value : state.density) {
        if (!std::isfinite(value) || value <= 0.0) return 4;
    }
    const double left = state.density[static_cast<std::size_t>(n / 10)];
    const double right = state.density[static_cast<std::size_t>(9 * n / 10)];
    if (left < 0.5) return 5;
    if (right < 0.05 || right > 0.2) return 6;

    // The waves do not reach the boundaries before t=0.2, so mass and energy
    // must be conserved by the finite-volume update. Momentum is intentionally
    // not asserted: the transmissive boundary carries a pressure flux.
    double mass_after = 0.0;
    double energy_after = 0.0;
    for (int i = 0; i < n; ++i) {
        mass_after += state.density[static_cast<std::size_t>(i)];
        energy_after += state.energy[static_cast<std::size_t>(i)];
    }
    const auto relative = [](double before, double after) {
        return std::abs(after - before) / std::max(std::abs(before), 1e-30);
    };
    if (relative(mass_before, mass_after) > 1e-8) {
        return 7;
    }
    if (relative(energy_before, energy_after) > 1e-8) {
        return 9;
    }
    return 0;
}
