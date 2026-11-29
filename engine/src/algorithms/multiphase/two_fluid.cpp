#include "algorithms/multiphase/two_fluid.hpp"

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

TwoFluidState advance_two_fluid(const TwoFluidState& state, double dt,
                                const TwoFluidOptions& options) {
    const double alpha = std::clamp(state.alpha, 0.0, 1.0);
    const double slip = state.continuous_velocity - state.dispersed_velocity;
    const double reynolds = state.continuous_density * std::abs(slip) * state.diameter /
                            std::max(options.continuous_viscosity, 1e-30);
    double cd = options.drag_coefficient;
    if (reynolds > 1e-6 && reynolds < 1000.0) {
        cd = 24.0 / reynolds * (1.0 + 0.15 * std::pow(reynolds, 0.687));
    }
    const double area = 3.14159265358979323846 * state.diameter * state.diameter * 0.25;
    const double drag = 0.5 * cd * state.continuous_density * area *
                        std::abs(slip) * slip;
    const double dispersed_mass = state.dispersed_density * 3.14159265358979323846 *
                                  state.diameter * state.diameter * state.diameter / 6.0;
    const double continuous_mass = std::max(1e-12, state.continuous_density / std::max(alpha, 1e-6));
    TwoFluidState next = state;
    next.dispersed_velocity += dt * (drag / std::max(dispersed_mass, 1e-30) -
                                     options.pressure_gradient / std::max(state.dispersed_density, 1e-30));
    next.continuous_velocity -= dt * drag / continuous_mass;
    return next;
}

}  // namespace cfdforge::algorithms
