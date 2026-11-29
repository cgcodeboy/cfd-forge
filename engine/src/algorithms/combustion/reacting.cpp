#include "algorithms/combustion/reacting.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "algorithms/combustion/models.hpp"

namespace cfdforge::algorithms {

ReactingResult solve_reacting(const StructuredMesh2D& mesh,
                              const ReactingOptions& options,
                              const std::vector<double>& initial_fuel,
                              const std::vector<double>& initial_temperature) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (initial_fuel.size() != count || initial_temperature.size() != count) {
        throw std::invalid_argument("reacting field sizes do not match mesh");
    }
    ReactingResult result{initial_fuel, initial_temperature};
    for (int iteration = 0; iteration < options.iterations; ++iteration) {
        std::vector<double> fuel_source(count, 0.0);
        std::vector<double> heat_source(count, 0.0);
        for (std::size_t p = 0; p < count; ++p) {
            const double rate = edc_reaction_rate(
                options.species.density,
                options.turbulent_kinetic_energy,
                options.turbulent_dissipation,
                options.kinematic_viscosity,
                options.fine_fraction,
                options.fine_time,
                std::max(result.fuel[p], 0.0),
                options.fine_species);
            fuel_source[p] = -std::max(rate, 0.0);
            heat_source[p] = options.heat_release * std::max(rate, 0.0);
        }
        SpeciesTransportOptions species = options.species;
        species.source = fuel_source;
        const auto fuel = solve_species(mesh, species, result.fuel);
        EnergyOptions energy = options.energy;
        energy.source = heat_source;
        const auto temperature = solve_energy(mesh, energy, result.temperature);
        for (std::size_t p = 0; p < count; ++p) {
            result.fuel[p] = std::max(0.0,
                result.fuel[p] + options.relaxation * (fuel[p] - result.fuel[p]));
            result.temperature[p] = std::max(1.0,
                result.temperature[p] + options.relaxation * (temperature[p] - result.temperature[p]));
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
