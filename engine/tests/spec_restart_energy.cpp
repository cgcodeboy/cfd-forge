#include <cmath>
#include <filesystem>
#include <vector>

#include "algorithms/heat/energy.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto output = std::filesystem::temp_directory_path() / "cfdforge-energy-restart";
    std::filesystem::remove_all(output);
    std::filesystem::create_directories(output);
    const StructuredMesh2D mesh(12, 6);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    EnergyOptions options;
    options.conductivity.assign(count, 1.0);
    options.u.assign(count, 0.0);
    options.v.assign(count, 0.0);
    options.boundaries.west = {BoundaryType::Dirichlet, 0.0};
    options.boundaries.east = {BoundaryType::Dirichlet, 1.0};
    options.checkpoint_path = (output / "checkpoint.bin").string();
    const std::vector<double> initial(count, 0.0);
    const auto first = solve_energy(mesh, options, initial);
    if (!std::filesystem::exists(options.checkpoint_path)) return 1;

    EnergyOptions restarted = options;
    restarted.restart_path = options.checkpoint_path;
    restarted.checkpoint_path.clear();
    const auto second = solve_energy(mesh, restarted, initial);
    for (std::size_t i = 0; i < count; ++i) {
        if (std::abs(first[i] - second[i]) > 1e-10) return 2;
    }
    std::filesystem::remove_all(output);
    return 0;
}
