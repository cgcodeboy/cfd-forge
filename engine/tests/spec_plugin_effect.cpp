#include <cmath>
#include <sstream>

#include "solver/diffusion_solver.hpp"

namespace {

double unit_source(double, double, double, double) { return 1.0; }

}  // namespace

int main() {
    DiffusionCase config;
    config.job_id = "plugin-effect";
    config.nx = 20;
    config.ny = 8;
    config.left_value = 0.0;
    config.right_value = 0.0;
    config.max_iterations = 20000;
    config.tolerance = 1e-11;

    std::ostringstream log_without;
    DiffusionSolver without(config, nullptr);
    const auto baseline = without.Run(log_without);

    const cfdforge_plugin_v1 plugin{
        CFDFORGE_PLUGIN_ABI_VERSION, "test.source", "unit source", "0.1.0", "fixture", &unit_source,
    };
    std::ostringstream log_with;
    DiffusionSolver with(config, &plugin);
    const auto heated = with.Run(log_with);

    if (heated.iterations <= 0) return 1;
    if (heated.max_temperature <= baseline.max_temperature) return 2;
    if (heated.max_temperature - baseline.max_temperature < 0.05) return 3;
    if (!std::isfinite(heated.min_temperature) || heated.min_temperature < -1e-9) return 4;
    return 0;
}
