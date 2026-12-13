#include <cmath>
#include <vector>

#include "algorithms/combustion/mechanism.hpp"

using namespace cfdforge::algorithms;

int main() {
    Mechanism mechanism;
    mechanism.species = {"A", "B", "C"};
    mechanism.molecular_weight = {1.0, 1.0, 1.0};
    Reaction first;
    first.reactants = {0};
    first.products = {1};
    first.pre_exponential = 10.0;
    first.activation_energy = 1000.0;
    first.heat_release = 100.0;
    Reaction second;
    second.reactants = {1};
    second.products = {2};
    second.pre_exponential = 1.0;
    second.activation_energy = 2000.0;
    second.heat_release = 50.0;
    mechanism.reactions = {first, second};

    BatchState state;
    state.mass_fraction = {1.0, 0.0, 0.0};
    state.density = 1.0;
    state.temperature = 1200.0;
    integrate_batch(mechanism, state, 1e-4, 500);

    double total = 0.0;
    for (double value : state.mass_fraction) {
        if (!std::isfinite(value) || value < 0.0) return 1;
        total += value;
    }
    if (std::abs(total - 1.0) > 1e-10) return 2;
    if (state.mass_fraction[0] >= 1.0) return 3;  // fuel must be consumed
    if (state.mass_fraction[2] <= 0.0) return 4;  // final product must form
    if (state.temperature <= 1200.0) return 5;    // exothermic heat release

    // Net rates must have zero total molar production for a closed mechanism.
    const auto rates = net_production_rates(mechanism, state);
    double sum = 0.0;
    for (double rate : rates) sum += rate;
    if (std::abs(sum) > 1e-8) return 6;
    return 0;
}
