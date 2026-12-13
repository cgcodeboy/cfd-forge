#include <cmath>
#include <vector>

#include "algorithms/coupling/fsi.hpp"
#include "algorithms/coupling/mapping.hpp"

using namespace cfdforge::algorithms;

int main() {
    const std::vector<Point2D> source = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}};
    const std::vector<double> values = {0.0, 2.0, 3.0, 5.0};  // 2x + 3y

    const std::vector<Point2D> targets = {{0.25, 0.25}, {0.75, 0.25}, {0.1, 0.9}};
    const auto nearest = nearest_projection(source, values, targets);
    if (std::abs(nearest[0] - 0.0) > 1e-12) return 1;
    if (std::abs(nearest[1] - 2.0) > 1e-12) return 2;

    const auto rbf = rbf_interpolate(source, values, targets, 2.0);
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const double expected = 2.0 * targets[i].x + 3.0 * targets[i].y;
        if (std::abs(rbf[i] - expected) > 1e-6) return 3;
    }

    const double omega = aitken_relaxation(0.5, {1.0, 0.0}, {0.5, 0.0});
    if (omega < 0.05 || omega > 1.0) return 4;

    // Series resistance: q = ΔT / (t_a/k_a + t_b/k_b).
    const double flux = interface_heat_flux(1.0, 0.1, 2.0, 0.2, 100.0, 0.0);
    const double expected_flux = 100.0 / (0.1 / 1.0 + 0.2 / 2.0);
    if (std::abs(flux - expected_flux) > 1e-12) return 5;

    const SpringMassState state{0.0, 0.0, 1.0, 1.0, 0.0};
    const auto updated = spring_mass_step(state, 1.0, 0.01);
    if (updated.displacement <= 0.0 || updated.velocity <= 0.0) return 6;
    if (std::abs(added_mass_force(2.0, 3.0) - 6.0) > 1e-12) return 7;
    return 0;
}
