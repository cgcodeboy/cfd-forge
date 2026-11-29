#include <cmath>
#include <vector>

#include "algorithms/heat/radiation_energy.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(8, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    RadiationEnergyOptions options;
    options.energy.conductivity.assign(count, 0.1);
    options.energy.u.assign(count, 0.0);
    options.energy.v.assign(count, 0.0);
    options.energy.boundaries.west = {BoundaryType::Dirichlet, 300.0};
    options.energy.boundaries.east = {BoundaryType::Dirichlet, 300.0};
    options.energy.boundaries.south = {BoundaryType::Dirichlet, 300.0};
    options.energy.boundaries.north = {BoundaryType::Dirichlet, 300.0};
    options.radiation.absorption = 0.5;
    options.radiation.scattering = 0.0;
    options.iterations = 3;
    std::vector<double> initial(count, 1000.0);
    const auto temperature = solve_radiation_energy(mesh, options, initial);
    for (double value : temperature) {
        if (!std::isfinite(value) || value <= 0.0) return 1;
    }
    if (temperature[0] >= 1000.0) return 2;
    return 0;
}
