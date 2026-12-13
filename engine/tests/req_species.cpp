#include <cmath>
#include <vector>

#include "algorithms/combustion/species_transport.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(8, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    SpeciesMechanismOptions options;
    options.mechanism.species = {"A", "B"};
    options.mechanism.molecular_weight = {1.0, 1.0};
    Reaction reaction;
    reaction.reactants = {0};
    reaction.products = {1};
    reaction.pre_exponential = 1e4;
    reaction.activation_energy = 1000.0;
    options.mechanism.reactions = {reaction};
    options.u.assign(count, 0.0);
    options.v.assign(count, 0.0);
    options.temperature.assign(count, 1200.0);
    options.iterations = 10;
    options.boundaries.west = {BoundaryType::Dirichlet, 1.0};
    options.boundaries.east = {BoundaryType::Dirichlet, 0.0};
    std::vector<std::vector<double>> initial = {std::vector<double>(count, 1.0),
                                                std::vector<double>(count, 0.0)};
    const auto result = solve_species_mechanism(mesh, options, initial);
    if (result.iterations <= 0) return 1;
    for (std::size_t p = 0; p < count; ++p) {
        const double total = result.mass_fraction[0][p] + result.mass_fraction[1][p];
        if (std::abs(total - 1.0) > 1e-8) return 2;
        if (result.mass_fraction[0][p] < 0.0 || result.mass_fraction[1][p] < 0.0) return 3;
    }
    return 0;
}
