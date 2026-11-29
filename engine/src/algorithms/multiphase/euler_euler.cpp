#include "algorithms/multiphase/euler_euler.hpp"

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

double two_fluid_drag_source(const TwoFluidState& state, double mu_continuous, double c_d) {
    const double slip = state.u_dispersed - state.u_continuous;
    const double reynolds = state.rho_continuous * std::abs(slip) * state.diameter /
                            std::max(mu_continuous, 1e-30);
    double drag_coefficient = c_d;
    if (reynolds > 1e-6 && reynolds < 1000.0) {
        drag_coefficient = 24.0 / reynolds * (1.0 + 0.15 * std::pow(reynolds, 0.687));
    }
    const double area_density = 6.0 * std::max(state.alpha, 0.0) / std::max(state.diameter, 1e-12);
    return 0.5 * drag_coefficient * state.rho_continuous * area_density *
           std::abs(slip) * slip;
}

double euler_euler_mixture_density(const TwoFluidState& state) {
    const double alpha = std::clamp(state.alpha, 0.0, 1.0);
    return alpha * state.rho_dispersed + (1.0 - alpha) * state.rho_continuous;
}

}  // namespace cfdforge::algorithms
