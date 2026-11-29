#include <cmath>
#include <vector>

#include "algorithms/turbulence/transition_transport.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(8, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    TransitionTransportOptions options;
    options.u.assign(count, 1.0);
    options.v.assign(count, 0.0);
    options.strain.assign(count, 10.0);
    std::vector<double> gamma(count, 0.1), theta(count, 100.0);
    options.max_iterations = 3;
    const auto result = solve_transition_transport(mesh, options, gamma, theta);
    if (result.iterations <= 0 || result.iterations > 3) return 1;
    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(gamma[i]) || gamma[i] < 0.0 || gamma[i] > 1.0) return 2;
        if (!std::isfinite(theta[i]) || theta[i] < 0.0) return 3;
    }
    return 0;
}
