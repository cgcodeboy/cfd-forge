#include <cmath>
#include <filesystem>
#include <sstream>

#include "solver/diffusion_solver.hpp"

int main() {
    const auto output = std::filesystem::temp_directory_path() / "cfdforge-restart-spec";
    std::filesystem::remove_all(output);
    DiffusionCase first;
    first.nx = 16;
    first.ny = 8;
    first.left_value = 1.0;
    first.right_value = 0.0;
    first.max_iterations = 2000;
    first.tolerance = 1e-10;
    first.output_dir = output.string();
    std::ostringstream log;
    DiffusionSolver solver(first, nullptr);
    const auto result = solver.Run(log);
    if (result.residual > 1e-8) return 1;
    const auto checkpoint = output / "checkpoint.bin";
    if (!std::filesystem::exists(checkpoint)) return 2;

    DiffusionCase restarted = first;
    restarted.restart_path = checkpoint.string();
    restarted.max_iterations = 1;
    std::ostringstream restart_log;
    DiffusionSolver restarted_solver(restarted, nullptr);
    const auto restart_result = restarted_solver.Run(restart_log);
    if (restart_result.iterations != 1) return 3;
    if (restart_result.min_temperature < -1e-9 || restart_result.max_temperature > 1.0 + 1e-9) return 4;
    std::filesystem::remove_all(output);
    return 0;
}
