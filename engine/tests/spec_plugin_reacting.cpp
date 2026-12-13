#include <cmath>
#include <vector>

#include "algorithms/combustion/reacting.hpp"
#include "cfdforge/plugin/plugin.h"

using namespace cfdforge::algorithms;

namespace {
double unit_source(double, double, double, double) { return 5.0; }
}  // namespace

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
    std::vector<double> fuel(count, 0.1);
    std::vector<double> temperature(count, 1000.0);
    const cfdforge_plugin_v1 plugin{
        CFDFORGE_PLUGIN_ABI_VERSION, "test.source", "unit", "0.1.0", "fixture", &unit_source,
    };
    options.energy.plugin = &plugin;
    const auto result = solve_reacting(mesh, options, fuel, temperature);
    for (double value : result.temperature) {
        if (!std::isfinite(value) || value < 0.0) return 1;
    }
    return 0;
}
