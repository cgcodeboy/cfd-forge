#pragma once

#include <vector>

#include "algorithms/coupling/mapping.hpp"

namespace cfdforge::algorithms {

struct ExternalCouplingOptions {
    int max_iterations = 20;
    double tolerance = 1e-8;
    double rbf_epsilon = 2.0;
    double minimum_relaxation = 0.05;
    double maximum_relaxation = 1.0;
};

struct ExternalCouplingResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
    std::vector<double> interface_values;
};

// Reference partitioned-coupling loop: map the partner interface, apply an
// Aitken under-relaxation and iterate until the interface increment is small.
ExternalCouplingResult exchange_external_interface(
    const std::vector<Point2D>& source_points,
    const std::vector<double>& source_values,
    const std::vector<Point2D>& target_points,
    const std::vector<double>& initial_values,
    const ExternalCouplingOptions& options);

}  // namespace cfdforge::algorithms
