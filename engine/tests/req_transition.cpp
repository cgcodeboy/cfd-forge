#include <cmath>
#include <vector>

#include "algorithms/turbulence/transition_transport.hpp"

using namespace cfdforge::algorithms;

namespace {
TransitionTransportResult run(double strain, std::vector<double>& gamma, std::vector<double>& theta) {
    const StructuredMesh2D mesh(8, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    TransitionTransportOptions options;
    options.u.assign(count, 1.0);
    options.v.assign(count, 0.0);
    options.strain.assign(count, strain);
    options.max_iterations = 25;
    return solve_transition_transport(mesh, options, gamma, theta);
}
}  // namespace

int main() {
    std::vector<double> low_gamma(64, 0.1), low_theta(64, 100.0);
    std::vector<double> high_gamma(64, 0.1), high_theta(64, 100.0);
    const auto low = run(1.0, low_gamma, low_theta);
    const auto high = run(20.0, high_gamma, high_theta);
    if (low.iterations <= 0 || high.iterations <= 0) return 1;
    for (double value : low_gamma) if (!std::isfinite(value) || value < 0.0 || value > 1.0) return 2;
    for (double value : high_gamma) if (!std::isfinite(value) || value < 0.0 || value > 1.0) return 3;
    // Higher strain must raise intermittency and the Re_theta target.
    if (high_gamma[0] <= low_gamma[0]) return 4;
    if (high_theta[0] <= low_theta[0]) return 5;
    return 0;
}
