#include <cmath>
#include <vector>

#include "algorithms/compressible/euler3d.hpp"

using namespace cfdforge::algorithms;

int main() {
    const int nx = 48, ny = 4, nz = 3;
    const std::size_t count = static_cast<std::size_t>(nx * ny * nz);
    Euler3DState state;
    state.density.assign(count, 1.0);
    state.momentum_x.assign(count, 0.0);
    state.momentum_y.assign(count, 0.0);
    state.momentum_z.assign(count, 0.0);
    state.energy.assign(count, 1.0 / (state.gamma - 1.0));
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = nx / 2; i < nx; ++i) {
                const std::size_t p = static_cast<std::size_t>((k * ny + j) * nx + i);
                state.density[p] = 0.125;
                state.energy[p] = 0.1 / (state.gamma - 1.0);
            }
        }
    }
    double mass_before = 0.0, energy_before = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        mass_before += state.density[i];
        energy_before += state.energy[i];
    }

    Euler3DOptions options;
    options.dx = 1.0 / static_cast<double>(nx);
    options.dy = 1.0 / static_cast<double>(ny);
    options.dz = 1.0 / static_cast<double>(nz);
    options.cfl = 0.3;
    options.end_time = 0.12;
    const auto result = advance_euler3d(state, nx, ny, nz, options);
    if (!result.completed) return 1;
    if (result.steps <= 0 || result.minimum_density <= 0.0) return 2;

    double mass_after = 0.0, energy_after = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(state.density[i]) || state.density[i] <= 0.0) return 3;
        mass_after += state.density[i];
        energy_after += state.energy[i];
    }
    if (std::abs(mass_after - mass_before) / mass_before > 1e-7) return 4;
    if (std::abs(energy_after - energy_before) / energy_before > 1e-7) return 5;

    // y/z-uniform initial data must remain uniform.
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                const double base = state.density[static_cast<std::size_t>(i)];
                const double value = state.density[static_cast<std::size_t>((k * ny + j) * nx + i)];
                if (std::abs(base - value) > 1e-9) return 6;
            }
        }
    }

    const double left = state.density[static_cast<std::size_t>(nx / 10)];
    const double right = state.density[static_cast<std::size_t>(9 * nx / 10)];
    if (left < 0.5) return 7;
    if (right < 0.05 || right > 0.2) return 8;
    return 0;
}
