#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace cfdforge::algorithms {

// Arrhenius reaction rate constant.
inline double arrhenius_rate(double pre_exponential, double activation_energy,
                             double gas_constant, double temperature) {
    return pre_exponential * std::exp(-activation_energy /
        (std::max(gas_constant, 1e-30) * std::max(temperature, 1.0)));
}

// Eddy dissipation concept (Magnussen) reference rate:
// R = rho * gamma^2 / (tau* (1 - gamma^3)) * (Y* - Y).
inline double edc_reaction_rate(double rho, double k, double epsilon, double nu,
                                double fine_fraction, double fine_time, double species,
                                double fine_species) {
    const double gamma = std::clamp(fine_fraction, 1e-6, 0.999);
    const double tau = std::max(fine_time, 1e-12);
    (void)k;
    (void)epsilon;
    (void)nu;
    return rho * gamma * gamma / (tau * (1.0 - gamma * gamma * gamma)) *
           (fine_species - species);
}

// One-step irreversible fuel oxidation: fuel + oxidizer -> products.
struct SpeciesState {
    double fuel = 0.0;
    double oxidizer = 0.0;
    double products = 0.0;
};

inline SpeciesState consume_fuel(const SpeciesState& state, double rate, double dt) {
    const double consumed = std::max(0.0, rate * dt);
    const double fuel = std::max(0.0, state.fuel - consumed);
    const double oxidizer = std::max(0.0, state.oxidizer - consumed * 1.0);
    return {fuel, oxidizer, state.products + consumed};
}

}  // namespace cfdforge::algorithms

// One-dimensional flamelet/progress-variable table lookup with linear
// interpolation and clamped endpoints.
inline double flamelet_lookup(const std::vector<double>& mixture_fraction,
                              const std::vector<double>& values,
                              double z) {
    if (mixture_fraction.size() != values.size() || mixture_fraction.empty()) return 0.0;
    if (z <= mixture_fraction.front()) return values.front();
    if (z >= mixture_fraction.back()) return values.back();
    for (std::size_t i = 1; i < mixture_fraction.size(); ++i) {
        if (z <= mixture_fraction[i]) {
            const double weight = (z - mixture_fraction[i - 1]) /
                                  std::max(mixture_fraction[i] - mixture_fraction[i - 1], 1e-30);
            return values[i - 1] + weight * (values[i] - values[i - 1]);
        }
    }
    return values.back();
}
