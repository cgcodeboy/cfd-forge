#include <cmath>
#include <filesystem>
#include <sstream>

#include "solver/diffusion_solver.hpp"

int main() {
    DiffusionCase config;
    config.job_id = "test";
    config.nx = 12;
    config.ny = 12;
    config.max_iterations = 2000;
    config.tolerance = 1e-8;
    config.output_dir = (std::filesystem::temp_directory_path() / "cfdforge-solver-test").string();

    std::ostringstream log;
    DiffusionSolver solver(config, nullptr);
    const DiffusionResult result = solver.Run(log);

    if (result.residual > 1e-6) {
        return 1;
    }
    if (result.min_temperature < -1e-9 || result.max_temperature > 1.0 + 1e-9) {
        return 2;
    }
    if (!std::filesystem::exists(result.field_path)) {
        return 3;
    }
    if (!std::filesystem::exists(result.summary_path)) {
        return 4;
    }

    std::filesystem::remove_all(std::filesystem::path(config.output_dir));
    return 0;
}
