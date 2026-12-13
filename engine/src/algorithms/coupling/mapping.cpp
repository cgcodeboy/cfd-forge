#include "algorithms/coupling/mapping.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {
namespace {

double distance_squared(const Point2D& a, const Point2D& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

std::vector<double> solve_dense(std::vector<double> matrix, std::vector<double> rhs, int n) {
    for (int col = 0; col < n; ++col) {
        int pivot = col;
        for (int row = col + 1; row < n; ++row) {
            if (std::abs(matrix[static_cast<std::size_t>(row * n + col)]) >
                std::abs(matrix[static_cast<std::size_t>(pivot * n + col)])) {
                pivot = row;
            }
        }
        if (std::abs(matrix[static_cast<std::size_t>(pivot * n + col)]) < 1e-14) {
            throw std::runtime_error("singular RBF system");
        }
        if (pivot != col) {
            for (int k = 0; k < n; ++k) {
                std::swap(matrix[static_cast<std::size_t>(col * n + k)],
                          matrix[static_cast<std::size_t>(pivot * n + k)]);
            }
            std::swap(rhs[static_cast<std::size_t>(col)], rhs[static_cast<std::size_t>(pivot)]);
        }
        const double diagonal = matrix[static_cast<std::size_t>(col * n + col)];
        for (int k = col; k < n; ++k) matrix[static_cast<std::size_t>(col * n + k)] /= diagonal;
        rhs[static_cast<std::size_t>(col)] /= diagonal;
        for (int row = 0; row < n; ++row) {
            if (row == col) continue;
            const double factor = matrix[static_cast<std::size_t>(row * n + col)];
            if (std::abs(factor) < 1e-30) continue;
            for (int k = col; k < n; ++k) {
                matrix[static_cast<std::size_t>(row * n + k)] -=
                    factor * matrix[static_cast<std::size_t>(col * n + k)];
            }
            rhs[static_cast<std::size_t>(row)] -= factor * rhs[static_cast<std::size_t>(col)];
        }
    }
    return rhs;
}

}  // namespace

std::vector<double> nearest_projection(const std::vector<Point2D>& source_points,
                                       const std::vector<double>& source_values,
                                       const std::vector<Point2D>& target_points) {
    if (source_points.size() != source_values.size() || source_points.empty()) {
        throw std::invalid_argument("invalid nearest-projection source");
    }
    std::vector<double> result;
    result.reserve(target_points.size());
    for (const Point2D& target : target_points) {
        std::size_t best = 0;
        double best_distance = distance_squared(source_points[0], target);
        for (std::size_t i = 1; i < source_points.size(); ++i) {
            const double distance = distance_squared(source_points[i], target);
            if (distance < best_distance) {
                best_distance = distance;
                best = i;
            }
        }
        result.push_back(source_values[best]);
    }
    return result;
}

std::vector<double> rbf_interpolate(const std::vector<Point2D>& source_points,
                                    const std::vector<double>& source_values,
                                    const std::vector<Point2D>& target_points,
                                    double epsilon) {
    const int n = static_cast<int>(source_points.size());
    if (n == 0 || source_values.size() != source_points.size()) {
        throw std::invalid_argument("invalid RBF source");
    }
    // Augment the Gaussian RBF with a linear polynomial so that constant and
    // linear fields are reproduced exactly (rigid-body / uniform mapping).
    const int polynomial = 3;  // 1, x, y
    const int size = n + polynomial;
    std::vector<double> matrix(static_cast<std::size_t>(size * size), 0.0);
    std::vector<double> rhs(static_cast<std::size_t>(size), 0.0);
    for (int row = 0; row < n; ++row) {
        const auto& point = source_points[static_cast<std::size_t>(row)];
        for (int col = 0; col < n; ++col) {
            const double r2 = distance_squared(point, source_points[static_cast<std::size_t>(col)]);
            matrix[static_cast<std::size_t>(row * size + col)] = std::exp(-epsilon * epsilon * r2);
        }
        matrix[static_cast<std::size_t>(row * size + row)] += 1e-12;
        matrix[static_cast<std::size_t>(row * size + n)] = 1.0;
        matrix[static_cast<std::size_t>(row * size + n + 1)] = point.x;
        matrix[static_cast<std::size_t>(row * size + n + 2)] = point.y;
        matrix[static_cast<std::size_t>(n * size + row)] = 1.0;
        matrix[static_cast<std::size_t>((n + 1) * size + row)] = point.x;
        matrix[static_cast<std::size_t>((n + 2) * size + row)] = point.y;
        rhs[static_cast<std::size_t>(row)] = source_values[static_cast<std::size_t>(row)];
    }
    const std::vector<double> coefficients = solve_dense(matrix, rhs, size);
    std::vector<double> result;
    result.reserve(target_points.size());
    for (const Point2D& target : target_points) {
        double value = coefficients[static_cast<std::size_t>(n)] +
                       coefficients[static_cast<std::size_t>(n + 1)] * target.x +
                       coefficients[static_cast<std::size_t>(n + 2)] * target.y;
        for (int i = 0; i < n; ++i) {
            const double r2 = distance_squared(source_points[static_cast<std::size_t>(i)], target);
            value += coefficients[static_cast<std::size_t>(i)] * std::exp(-epsilon * epsilon * r2);
        }
        result.push_back(value);
    }
    return result;
}

double aitken_relaxation(double previous_omega,
                         const std::vector<double>& previous_residual,
                         const std::vector<double>& current_residual,
                         double minimum,
                         double maximum) {
    if (previous_residual.size() != current_residual.size() || previous_residual.empty()) {
        return previous_omega;
    }
    std::vector<double> difference(current_residual.size());
    double numerator = 0.0;
    double denominator = 0.0;
    for (std::size_t i = 0; i < difference.size(); ++i) {
        difference[i] = current_residual[i] - previous_residual[i];
        numerator += previous_residual[i] * difference[i];
        denominator += difference[i] * difference[i];
    }
    if (denominator < 1e-30) return previous_omega;
    const double omega = -previous_omega * numerator / denominator;
    return std::clamp(omega, minimum, maximum);
}

double interface_heat_flux(double conductivity_a, double thickness_a,
                           double conductivity_b, double thickness_b,
                           double temperature_a, double temperature_b) {
    const double resistance = std::max(thickness_a, 1e-12) / std::max(conductivity_a, 1e-12) +
                              std::max(thickness_b, 1e-12) / std::max(conductivity_b, 1e-12);
    return (temperature_a - temperature_b) / resistance;
}

}  // namespace cfdforge::algorithms
