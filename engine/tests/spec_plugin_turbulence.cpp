#include <cmath>
#include <vector>

#include "algorithms/turbulence/k_epsilon.hpp"
#include "cfdforge/plugin/plugin.h"

using namespace cfdforge::algorithms;

namespace {
double source(double, double, double, double) { return 50.0; }
}  // namespace

int main() {
    const StructuredMesh2D mesh(8, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> u(count, 0.0), v(count, 0.0);
    std::vector<double> k0(count, 1.0), e0(count, 1.0);
    std::vector<double> k1(count, 1.0), e1(count, 1.0);
    KEpsilonOptions options;
    options.max_iterations = 3;
    const auto baseline = solve_k_epsilon(mesh, u, v, k0, e0, options);
    if (baseline.iterations <= 0) return 1;
    const cfdforge_plugin_v1 plugin{
        CFDFORGE_PLUGIN_ABI_VERSION, "test.source", "unit", "0.1.0", "fixture", &source,
    };
    options.plugin = &plugin;
    const auto heated = solve_k_epsilon(mesh, u, v, k1, e1, options);
    if (heated.iterations <= 0) return 2;
    if (std::abs(k1[0] - k0[0]) < 1e-10) return 3;
    for (double value : k1) if (!std::isfinite(value) || value <= 0.0) return 4;
    return 0;
}
