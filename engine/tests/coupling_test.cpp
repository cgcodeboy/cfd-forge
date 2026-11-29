#include <cmath>
#include <vector>

#include "algorithms/coupling/mapping.hpp"
#include "algorithms/optimization/doe.hpp"

using namespace cfdforge::algorithms;

int main() {
    const std::vector<Point2D> source = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}};
    const std::vector<double> values = {0.0, 1.0, 2.0, 3.0};
    const std::vector<Point2D> target = {{0.0, 0.0}, {0.9, 0.1}, {0.1, 0.9}};
    const auto nearest = nearest_projection(source, values, target);
    if (nearest.size() != target.size()) return 1;
    if (std::abs(nearest[0] - 0.0) > 1e-12) return 2;
    if (std::abs(nearest[1] - 1.0) > 1e-12) return 3;

    const auto rbf = rbf_interpolate(source, values, target, 2.0);
    if (rbf.size() != target.size()) return 4;
    if (std::abs(rbf[0] - 0.0) > 1e-6) return 5;

    const auto omega = aitken_relaxation(0.5, {1.0, 0.0}, {0.5, 0.0});
    if (omega < 0.05 || omega > 1.0) return 6;
    if (interface_heat_flux(1.0, 0.1, 2.0, 0.2, 100.0, 0.0) <= 0.0) return 7;

    const auto factorial = full_factorial({{0.0, 1.0}, {0.0, 1.0}, {0.0, 1.0}});
    if (factorial.size() != 8) return 8;
    const auto lhs = latin_hypercube(20, 3, 42);
    if (lhs.size() != 20) return 9;
    for (const auto& point : lhs) {
        if (point.size() != 3) return 10;
        for (double value : point) if (value < 0.0 || value > 1.0) return 11;
    }

    const auto result = nelder_mead([](const std::vector<double>& x) {
        const double dx = x[0] - 0.5;
        const double dy = x[1] + 0.25;
        return dx * dx + dy * dy;
    }, {0.0, 0.0}, 1e-10, 2000);
    if (std::abs(result.x[0] - 0.5) > 1e-3) return 12;
    if (std::abs(result.x[1] + 0.25) > 1e-3) return 13;
    if (result.value > 1e-8) return 14;
    return 0;
}
