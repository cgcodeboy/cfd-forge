#include <cmath>
#include <vector>

#include "algorithms/compressible/euler2d.hpp"

using namespace cfdforge::algorithms;

int main() {
    const int nx = 120;
    const int ny = 6;
    Euler2DState state;
    const std::size_t count = static_cast<std::size_t>(nx * ny);
    state.density.assign(count, 1.0);
    state.momentum_x.assign(count, 0.0);
    state.momentum_y.assign(count, 0.0);
    state.energy.assign(count, 1.0 / (state.gamma - 1.0));
    for (int j = 0; j < ny; ++j) {
        for (int i = nx / 2; i < nx; ++i) {
            const std::size_t p = static_cast<std::size_t>(j * nx + i);
            state.density[p] = 0.125;
            state.energy[p] = 0.1 / (state.gamma - 1.0);
        }
    }
    double mass_before = 0.0, energy_before = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        mass_before += state.density[i];
        energy_before += state.energy[i];
    }

    Euler2DOptions options;
    options.dx = 1.0 / static_cast<double>(nx);
    options.dy = 1.0 / static_cast<double>(ny);
    options.cfl = 0.35;
    options.end_time = 0.2;
    const auto result = advance_euler2d(state, nx, ny, options);
    if (!result.completed) return 1;
    if (result.steps <= 0) return 2;
    if (result.minimum_density <= 0.0) return 3;

    double mass_after = 0.0, energy_after = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(state.density[i]) || state.density[i] <= 0.0) return 4;
        mass_after += state.density[i];
        energy_after += state.energy[i];
    }
    if (std::abs(mass_after - mass_before) / mass_before > 1e-7) return 5;
    if (std::abs(energy_after - energy_before) / energy_before > 1e-7) return 6;

    // The initial data is y-uniform, so the 2D solution must remain y-uniform.
    for (int j = 1; j < ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            const double base = state.density[static_cast<std::size_t>(i)];
            const double row = state.density[static_cast<std::size_t>(j * nx + i)];
            if (std::abs(base - row) > 1e-9) return 7;
        }
    }

    const double left = state.density[static_cast<std::size_t>(nx / 10)];
    const double right = state.density[static_cast<std::size_t>(9 * nx / 10)];
    if (left < 0.5) return 8;
    if (right < 0.05 || right > 0.2) return 9;
    return 0;
}
