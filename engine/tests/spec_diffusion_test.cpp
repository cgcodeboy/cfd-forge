#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "solver/diffusion_solver.hpp"

int main() {
    const auto output = std::filesystem::temp_directory_path() / "cfdforge-diffusion-spec";
    std::filesystem::remove_all(output);

    DiffusionCase config;
    config.job_id = "spec-1d";
    config.nx = 48;
    config.ny = 6;
    config.conductivity = 1.0;
    config.left_value = 1.0;
    config.right_value = 0.0;
    config.max_iterations = 50000;
    config.tolerance = 1e-12;
    config.output_dir = output.string();

    std::ostringstream log;
    DiffusionSolver solver(config, nullptr);
    const DiffusionResult result = solver.Run(log);
    if (result.residual > 1e-9) return 1;

    std::ifstream field(result.field_path);
    if (!field) return 2;
    std::string line;
    std::getline(field, line);  // header
    double maximum_error = 0.0;
    double previous = 2.0;
    double last_x = -1.0;
    int samples = 0;
    while (std::getline(field, line)) {
        std::stringstream row(line);
        std::string xs, ys, ts;
        std::getline(row, xs, ',');
        std::getline(row, ys, ',');
        std::getline(row, ts, ',');
        const double x = std::stod(xs);
        const double temperature = std::stod(ts);
        if (x < last_x) previous = 2.0;  // new row
        last_x = x;
        const double expected = 1.0 - x;  // steady 1D conduction, no source
        maximum_error = std::max(maximum_error, std::abs(temperature - expected));
        if (temperature > previous + 1e-9) return 3;  // must decrease monotonically
        previous = temperature;
        ++samples;
    }
    if (samples != config.nx * config.ny) return 4;
    if (maximum_error > 2e-3) return 5;  // discretization + iterative tolerance budget
    if (result.min_temperature < -1e-9 || result.max_temperature > 1.0 + 1e-9) return 6;

    std::filesystem::remove_all(output);
    return 0;
}
