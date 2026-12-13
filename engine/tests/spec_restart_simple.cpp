#include <cmath>
#include <filesystem>
#include <vector>

#include "algorithms/flow/simple.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto output = std::filesystem::temp_directory_path() / "cfdforge-simple-restart";
    std::filesystem::remove_all(output);
    std::filesystem::create_directories(output);
    const StructuredMesh2D mesh(10, 10);
    StaggeredFlow2D state;
    state.u.assign(static_cast<std::size_t>((mesh.nx + 1) * mesh.ny), 0.0);
    state.v.assign(static_cast<std::size_t>(mesh.nx * (mesh.ny + 1)), 0.0);
    state.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    SimpleOptions options;
    options.max_iterations = 300;
    options.tolerance = 1e-6;
    options.checkpoint_path = (output / "checkpoint.bin").string();
    const auto first = solve_simple(mesh, state, options);
    if (!first.converged) return 1;
    if (!std::filesystem::exists(options.checkpoint_path)) return 2;

    StaggeredFlow2D restarted;
    restarted.u.assign(state.u.size(), 0.0);
    restarted.v.assign(state.v.size(), 0.0);
    restarted.p.assign(state.p.size(), 0.0);
    options.restart_path = options.checkpoint_path;
    options.checkpoint_path.clear();
    options.max_iterations = 1;
    const auto second = solve_simple(mesh, restarted, options);
    if (second.iterations != 1) return 3;
    double difference = 0.0;
    for (std::size_t i = 0; i < state.u.size(); ++i) difference += std::abs(state.u[i] - restarted.u[i]);
    if (difference > 1e-3) return 4;
    std::filesystem::remove_all(output);
    return 0;
}
