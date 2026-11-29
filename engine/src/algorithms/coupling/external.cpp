#include "algorithms/coupling/external.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

ExternalCouplingResult exchange_external_interface(
    const std::vector<Point2D>& source_points,
    const std::vector<double>& source_values,
    const std::vector<Point2D>& target_points,
    const std::vector<double>& initial_values,
    const ExternalCouplingOptions& options) {
    if (source_points.size() != source_values.size() ||
        target_points.size() != initial_values.size() || target_points.empty()) {
        throw std::invalid_argument("invalid external coupling interface");
    }
    ExternalCouplingResult result;
    result.interface_values = initial_values;
    std::vector<double> residual_vector(target_points.size(), 0.0);
    std::vector<double> previous_residual;
    double omega = 1.0;
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        const auto mapped = rbf_interpolate(source_points, source_values, target_points,
                                            options.rbf_epsilon);
        double residual = 0.0;
        for (std::size_t i = 0; i < mapped.size(); ++i) {
            residual_vector[i] = mapped[i] - result.interface_values[i];
            residual = std::max(residual, std::abs(residual_vector[i]));
        }
        if (residual <= options.tolerance) {
            result.converged = true;
            result.iterations = iteration;
            result.residual = residual;
            return result;
        }
        if (!previous_residual.empty()) {
            omega = aitken_relaxation(omega, previous_residual, residual_vector,
                                      options.minimum_relaxation, options.maximum_relaxation);
        }
        for (std::size_t i = 0; i < mapped.size(); ++i) {
            result.interface_values[i] += omega * residual_vector[i];
        }
        previous_residual = residual_vector;
        result.iterations = iteration;
        result.residual = residual;
    }
    return result;
}

}  // namespace cfdforge::algorithms
