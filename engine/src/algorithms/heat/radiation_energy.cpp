#include "algorithms/heat/radiation_energy.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

std::vector<double> solve_radiation_energy(const StructuredMesh2D& mesh,
                                           const RadiationEnergyOptions& options,
                                           const std::vector<double>& initial_temperature) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (initial_temperature.size() != count) {
        throw std::invalid_argument("initial temperature size does not match mesh");
    }
    std::vector<double> temperature = initial_temperature;
    const double pi = 3.14159265358979323846;
    for (int iteration = 0; iteration < options.iterations; ++iteration) {
        P1Radiation radiation = options.radiation;
        radiation.blackbody.resize(count);
        for (std::size_t p = 0; p < count; ++p) {
            const double t = std::max(temperature[p], 1.0);
            radiation.blackbody[p] = options.stefan_boltzmann * std::pow(t, 4.0) / pi;
        }
        const auto incident = solve_p1_radiation(mesh, radiation);
        EnergyOptions energy = options.energy;
        energy.source.assign(count, 0.0);
        for (std::size_t p = 0; p < count; ++p) {
            const double blackbody = radiation.blackbody[p];
            energy.source[p] = radiation.absorption *
                (incident[p] - 4.0 * pi * blackbody);
        }
        const auto updated = solve_energy(mesh, energy, temperature);
        for (std::size_t p = 0; p < count; ++p) {
            temperature[p] = std::max(1.0,
                temperature[p] + options.relaxation * (updated[p] - temperature[p]));
        }
    }
    return temperature;
}

}  // namespace cfdforge::algorithms
