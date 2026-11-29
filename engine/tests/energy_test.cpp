#include <cmath>
#include <vector>

#include "algorithms/combustion/species.hpp"
#include "algorithms/heat/energy.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(16, 4);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    EnergyOptions options;
    options.conductivity.assign(count, 1.0);
    options.u.assign(count, 0.0);
    options.v.assign(count, 0.0);
    options.boundaries.west = {BoundaryType::Dirichlet, 0.0};
    options.boundaries.east = {BoundaryType::Dirichlet, 1.0};
    std::vector<double> initial(count, 0.0);
    const auto temperature = solve_energy(mesh, options, initial);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double value = temperature[static_cast<std::size_t>(mesh.index(i, j))];
            if (!std::isfinite(value)) return 1;
            if (std::abs(value - mesh.x_center(i)) > 1e-6) return 2;
        }
    }

    EnergyOptions robin_options = options;
    robin_options.boundaries.west = {BoundaryType::Robin, 0.0, 10.0};
    const auto robin_temperature = solve_energy(mesh, robin_options, initial);
    for (double value : robin_temperature) {
        if (!std::isfinite(value)) return 4;
    }

    SpeciesTransportOptions species;
    species.u.assign(count, 0.0);
    species.v.assign(count, 0.0);
    species.boundaries.west = {BoundaryType::Dirichlet, 0.0};
    species.boundaries.east = {BoundaryType::Dirichlet, 1.0};
    const auto mass_fraction = solve_species(mesh, species, initial);
    for (double value : mass_fraction) {
        if (!std::isfinite(value) || value < -1e-8 || value > 1.0 + 1e-8) return 3;
    }
    return 0;
}
