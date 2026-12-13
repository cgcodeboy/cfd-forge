#include <cmath>
#include <vector>

#include "algorithms/heat/energy.hpp"
#include "cfdforge/plugin/plugin.h"

using namespace cfdforge::algorithms;

namespace {
double unit_source(double, double, double, double) { return 1.0; }
}  // namespace

int main() {
    const StructuredMesh2D mesh(8, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    EnergyOptions options;
    options.conductivity.assign(count, 1.0);
    options.u.assign(count, 0.0);
    options.v.assign(count, 0.0);
    options.boundaries.west = {BoundaryType::Dirichlet, 0.0};
    options.boundaries.east = {BoundaryType::Dirichlet, 0.0};
    const std::vector<double> initial(count, 0.0);
    const auto baseline = solve_energy(mesh, options, initial);
    for (double value : baseline) if (std::abs(value) > 1e-10) return 1;

    const cfdforge_plugin_v1 plugin{
        CFDFORGE_PLUGIN_ABI_VERSION, "test.source", "unit", "0.1.0", "fixture", &unit_source,
    };
    options.plugin = &plugin;
    const auto heated = solve_energy(mesh, options, initial);
    for (double value : heated) {
        if (!std::isfinite(value) || value <= 0.0) return 2;
    }
    return 0;
}
