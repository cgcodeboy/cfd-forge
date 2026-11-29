#include <cmath>
#include <vector>

#include "algorithms/combustion/reacting.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(8, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    ReactingOptions options;
    options.species.u.assign(count, 0.0);
    options.species.v.assign(count, 0.0);
    options.species.boundaries.west = {BoundaryType::Dirichlet, 0.1};
    options.energy.conductivity.assign(count, 0.1);
    options.energy.u.assign(count, 0.0);
    options.energy.v.assign(count, 0.0);
    options.energy.boundaries.west = {BoundaryType::Dirichlet, 1000.0};
    options.energy.boundaries.east = {BoundaryType::Dirichlet, 1000.0};
    options.energy.boundaries.south = {BoundaryType::Dirichlet, 1000.0};
    options.energy.boundaries.north = {BoundaryType::Dirichlet, 1000.0};
    options.iterations = 3;
    std::vector<double> fuel(count, 0.1), temperature(count, 1000.0);
    const auto result = solve_reacting(mesh, options, fuel, temperature);
    if (result.fuel.size() != count) return 1;
    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(result.fuel[i]) || result.fuel[i] < 0.0) return 2;
        if (!std::isfinite(result.temperature[i])) return 3;
    }
    return 0;
}
