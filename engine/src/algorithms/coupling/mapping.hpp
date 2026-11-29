#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct Point2D {
    double x = 0.0;
    double y = 0.0;
};

// Nearest-projection interpolation.
std::vector<double> nearest_projection(const std::vector<Point2D>& source_points,
                                       const std::vector<double>& source_values,
                                       const std::vector<Point2D>& target_points);

// Gaussian radial-basis interpolation with dense weights.
std::vector<double> rbf_interpolate(const std::vector<Point2D>& source_points,
                                    const std::vector<double>& source_values,
                                    const std::vector<Point2D>& target_points,
                                    double epsilon = 1.0);

// Aitken dynamic under-relaxation. Returns a bounded relaxation factor.
double aitken_relaxation(double previous_omega,
                         const std::vector<double>& previous_residual,
                         const std::vector<double>& current_residual,
                         double minimum = 0.05,
                         double maximum = 1.0);

// Series thermal resistance across an interface.
double interface_heat_flux(double conductivity_a, double thickness_a,
                           double conductivity_b, double thickness_b,
                           double temperature_a, double temperature_b);

}  // namespace cfdforge::algorithms
