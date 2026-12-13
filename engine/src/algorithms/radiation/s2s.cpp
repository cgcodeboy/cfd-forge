#include "algorithms/radiation/s2s.hpp"

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

double parallel_plate_view_factor(double width, double height, double distance) {
    const double x = std::max(width, 1e-12) / std::max(distance, 1e-12);
    const double y = std::max(height, 1e-12) / std::max(distance, 1e-12);
    if (x <= 0.0 || y <= 0.0) return 0.0;
    const double root = std::sqrt(1.0 + x * x + y * y);
    const double term_x = x / std::sqrt(1.0 + y * y);
    const double term_y = y / std::sqrt(1.0 + x * x);
    const double value = (2.0 / (3.14159265358979323846 * x * y)) *
        (std::log(std::sqrt((1.0 + x * x) * (1.0 + y * y) / (1.0 + x * x + y * y))) +
         x * std::sqrt(1.0 + y * y) * std::atan(term_x) +
         y * std::sqrt(1.0 + x * x) * std::atan(term_y) -
         x * std::atan(x) - y * std::atan(y));
    return std::clamp(value, 0.0, 1.0);
}

double gray_surface_exchange(double emissivity, double sigma, double area,
                             double temperature_a, double temperature_b) {
    const double ea = std::max(emissivity, 1e-6);
    const double ta = std::max(temperature_a, 0.0);
    const double tb = std::max(temperature_b, 0.0);
    return ea * sigma * area * (std::pow(ta, 4.0) - std::pow(tb, 4.0));
}

}  // namespace cfdforge::algorithms
