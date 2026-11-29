#include <cmath>
#include <vector>

#include "algorithms/coupling/external.hpp"

using namespace cfdforge::algorithms;

int main() {
    const std::vector<Point2D> source = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}};
    const std::vector<double> values = {1.0, 1.0, 1.0, 1.0};
    const std::vector<Point2D> target = {{0.5, 0.5}, {0.2, 0.2}};
    const std::vector<double> initial = {0.0, 0.0};
    ExternalCouplingOptions options;
    options.max_iterations = 10;
    options.tolerance = 1e-10;
    const auto result = exchange_external_interface(source, values, target, initial, options);
    if (result.iterations <= 0) return 1;
    for (double value : result.interface_values) {
        if (!std::isfinite(value) || std::abs(value - 1.0) > 1e-5) return 2;
    }
    return 0;
}
