#pragma once

#include <functional>
#include <vector>

namespace cfdforge::algorithms {

// Full factorial design: every level in every dimension.
std::vector<std::vector<double>> full_factorial(const std::vector<std::vector<double>>& levels);

// Latin hypercube in [0,1]^dimensions.
std::vector<std::vector<double>> latin_hypercube(int samples, int dimensions, unsigned int seed = 1);

struct OptimizationResult {
    std::vector<double> x;
    double value = 0.0;
    int iterations = 0;
    bool converged = false;
};

// Nelder-Mead simplex minimizer for a user-provided objective.
OptimizationResult nelder_mead(const std::function<double(const std::vector<double>&)>& objective,
                               const std::vector<double>& initial,
                               double tolerance = 1e-8,
                               int max_iterations = 2000);

}  // namespace cfdforge::algorithms
