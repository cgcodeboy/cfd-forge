#include <cmath>
#include <vector>

#include "algorithms/equation/equation_system.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(12, 4);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    ScalarTransport temperature;
    temperature.mesh = &mesh;
    temperature.gamma.assign(count, 1.0);
    temperature.u.assign(count, 0.0);
    temperature.v.assign(count, 0.0);
    temperature.boundaries.west = {BoundaryType::Dirichlet, 0.0};
    temperature.boundaries.east = {BoundaryType::Dirichlet, 1.0};

    ScalarTransport species = temperature;
    species.gamma.assign(count, 0.1);
    species.u.assign(count, 0.0);

    EquationSystem system;
    system.add("temperature", temperature);
    system.add("species", species);
    if (system.size() != 2 || !system.contains("temperature")) return 1;
    if (system.names().size() != 2) return 2;

    std::vector<double> initial(count, 0.0);
    const auto temperature_result = system.solve("temperature", initial, {4000, 1e-10, 30});
    if (!temperature_result.converged) return 3;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double value = temperature_result.field[static_cast<std::size_t>(mesh.index(i, j))];
            if (std::abs(value - mesh.x_center(i)) > 1e-6) return 4;
        }
    }

    const auto species_result = system.solve("species", initial, {4000, 1e-10, 30});
    if (!species_result.converged) return 5;
    for (double value : species_result.field) {
        if (!std::isfinite(value) || value < -1e-8 || value > 1.0 + 1e-8) return 6;
    }
    return 0;
}
