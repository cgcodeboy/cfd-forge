#include "algorithms/combustion/mechanism.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

std::vector<double> net_production_rates(const Mechanism& mechanism,
                                         const BatchState& state) {
    const std::size_t species_count = mechanism.species.size();
    if (mechanism.molecular_weight.size() != species_count ||
        state.mass_fraction.size() != species_count) {
        throw std::invalid_argument("mechanism species sizes do not match");
    }
    std::vector<double> concentrations(species_count, 0.0);
    for (std::size_t i = 0; i < species_count; ++i) {
        concentrations[i] = std::max(state.mass_fraction[i], 0.0) * state.density /
                            std::max(mechanism.molecular_weight[i], 1e-30);
    }
    std::vector<double> rates(species_count, 0.0);
    for (const auto& reaction : mechanism.reactions) {
        double rate = reaction.pre_exponential *
                      std::pow(std::max(state.temperature, 1.0), reaction.temperature_exponent) *
                      std::exp(-reaction.activation_energy /
                               (std::max(mechanism.gas_constant, 1e-30) *
                                std::max(state.temperature, 1.0)));
        for (int index : reaction.reactants) {
            if (index < 0 || static_cast<std::size_t>(index) >= species_count) {
                throw std::out_of_range("reaction reactant index");
            }
            rate *= concentrations[static_cast<std::size_t>(index)];
        }
        for (std::size_t i = 0; i < species_count; ++i) {
            const int produced = std::count(reaction.products.begin(), reaction.products.end(),
                                            static_cast<int>(i));
            const int consumed = std::count(reaction.reactants.begin(), reaction.reactants.end(),
                                            static_cast<int>(i));
            rates[i] += static_cast<double>(produced - consumed) * rate;
        }
    }
    return rates;
}

void integrate_batch(const Mechanism& mechanism, BatchState& state,
                     double dt, int steps) {
    if (dt <= 0.0 || steps < 0) throw std::invalid_argument("invalid batch integration parameters");
    if (state.mass_fraction.size() != mechanism.species.size()) {
        throw std::invalid_argument("batch state size does not match mechanism");
    }
    for (int step = 0; step < steps; ++step) {
        const std::vector<double> rates = net_production_rates(mechanism, state);
        double heat_release = 0.0;
        for (const auto& reaction : mechanism.reactions) {
            double rate = reaction.pre_exponential *
                          std::pow(std::max(state.temperature, 1.0), reaction.temperature_exponent) *
                          std::exp(-reaction.activation_energy /
                                   (std::max(mechanism.gas_constant, 1e-30) *
                                    std::max(state.temperature, 1.0)));
            for (int index : reaction.reactants) {
                rate *= std::max(state.mass_fraction[static_cast<std::size_t>(index)], 0.0) *
                        state.density /
                        std::max(mechanism.molecular_weight[static_cast<std::size_t>(index)], 1e-30);
            }
            heat_release += reaction.heat_release * rate;
        }
        for (std::size_t i = 0; i < state.mass_fraction.size(); ++i) {
            state.mass_fraction[i] = std::max(
                0.0, state.mass_fraction[i] +
                     dt * rates[i] * mechanism.molecular_weight[i] /
                     std::max(state.density, 1e-30));
        }
        state.temperature = std::max(1.0, state.temperature +
            dt * heat_release / std::max(state.density * state.specific_heat, 1e-30));
    }
}

}  // namespace cfdforge::algorithms
