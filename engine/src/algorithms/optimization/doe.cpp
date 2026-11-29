#include "algorithms/optimization/doe.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>

namespace cfdforge::algorithms {

std::vector<std::vector<double>> full_factorial(const std::vector<std::vector<double>>& levels) {
    std::vector<std::vector<double>> result{{}};
    for (const auto& dimension : levels) {
        if (dimension.empty()) return {};
        std::vector<std::vector<double>> next;
        next.reserve(result.size() * dimension.size());
        for (const auto& prefix : result) {
            for (const double value : dimension) {
                auto point = prefix;
                point.push_back(value);
                next.push_back(std::move(point));
            }
        }
        result = std::move(next);
    }
    return result;
}

std::vector<std::vector<double>> latin_hypercube(int samples, int dimensions, unsigned int seed) {
    if (samples <= 0 || dimensions <= 0) return {};
    std::mt19937 generator(seed);
    std::uniform_real_distribution<double> distribution(0.0, 1.0);
    std::vector<std::vector<double>> result(static_cast<std::size_t>(samples),
                                            std::vector<double>(static_cast<std::size_t>(dimensions), 0.0));
    for (int dimension = 0; dimension < dimensions; ++dimension) {
        std::vector<int> permutation(static_cast<std::size_t>(samples));
        std::iota(permutation.begin(), permutation.end(), 0);
        std::shuffle(permutation.begin(), permutation.end(), generator);
        for (int sample = 0; sample < samples; ++sample) {
            const double offset = distribution(generator);
            result[static_cast<std::size_t>(sample)][static_cast<std::size_t>(dimension)] =
                (static_cast<double>(permutation[static_cast<std::size_t>(sample)]) + offset) /
                static_cast<double>(samples);
        }
    }
    return result;
}

OptimizationResult nelder_mead(const std::function<double(const std::vector<double>&)>& objective,
                               const std::vector<double>& initial,
                               double tolerance,
                               int max_iterations) {
    const int n = static_cast<int>(initial.size());
    if (n == 0) return {};
    std::vector<std::vector<double>> simplex(static_cast<std::size_t>(n + 1), initial);
    for (int i = 0; i < n; ++i) simplex[static_cast<std::size_t>(i + 1)][static_cast<std::size_t>(i)] +=
        (initial[static_cast<std::size_t>(i)] == 0.0 ? 0.00025 : 0.05 * std::abs(initial[static_cast<std::size_t>(i)]));
    std::vector<double> values(static_cast<std::size_t>(n + 1), 0.0);
    for (int i = 0; i <= n; ++i) values[static_cast<std::size_t>(i)] = objective(simplex[static_cast<std::size_t>(i)]);

    OptimizationResult result;
    for (int iteration = 0; iteration < max_iterations; ++iteration) {
        std::vector<int> order(static_cast<std::size_t>(n + 1));
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return values[static_cast<std::size_t>(a)] < values[static_cast<std::size_t>(b)];
        });
        std::vector<std::vector<double>> sorted;
        sorted.reserve(static_cast<std::size_t>(n + 1));
        for (int index : order) sorted.push_back(simplex[static_cast<std::size_t>(index)]);
        simplex = std::move(sorted);
        for (int i = 0; i <= n; ++i) {
            // Values were not sorted with the simplex; recompute to keep the
            // ordering and the objective consistent.
            values[static_cast<std::size_t>(i)] = objective(simplex[static_cast<std::size_t>(i)]);
        }
        const double spread = std::abs(values[static_cast<std::size_t>(n)] - values[0]);
        if (spread <= tolerance) {
            result.x = simplex[0];
            result.value = values[0];
            result.iterations = iteration;
            result.converged = true;
            return result;
        }

        std::vector<double> centroid(static_cast<std::size_t>(n), 0.0);
        for (int i = 0; i < n; ++i) {
            for (int d = 0; d < n; ++d) centroid[static_cast<std::size_t>(d)] += simplex[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)] / static_cast<double>(n);
        }
        const std::vector<double>& worst = simplex[static_cast<std::size_t>(n)];
        std::vector<double> reflected(static_cast<std::size_t>(n));
        for (int d = 0; d < n; ++d) reflected[static_cast<std::size_t>(d)] = centroid[static_cast<std::size_t>(d)] + (centroid[static_cast<std::size_t>(d)] - worst[static_cast<std::size_t>(d)]);
        const double reflected_value = objective(reflected);
        if (reflected_value < values[0]) {
            std::vector<double> expanded(static_cast<std::size_t>(n));
            for (int d = 0; d < n; ++d) expanded[static_cast<std::size_t>(d)] = centroid[static_cast<std::size_t>(d)] + 2.0 * (reflected[static_cast<std::size_t>(d)] - centroid[static_cast<std::size_t>(d)]);
            const double expanded_value = objective(expanded);
            if (expanded_value < reflected_value) {
                simplex[static_cast<std::size_t>(n)] = expanded;
                values[static_cast<std::size_t>(n)] = expanded_value;
            } else {
                simplex[static_cast<std::size_t>(n)] = reflected;
                values[static_cast<std::size_t>(n)] = reflected_value;
            }
        } else if (reflected_value < values[static_cast<std::size_t>(n - 1)]) {
            simplex[static_cast<std::size_t>(n)] = reflected;
            values[static_cast<std::size_t>(n)] = reflected_value;
        } else {
            std::vector<double> contracted(static_cast<std::size_t>(n));
            for (int d = 0; d < n; ++d) contracted[static_cast<std::size_t>(d)] = centroid[static_cast<std::size_t>(d)] + 0.5 * (worst[static_cast<std::size_t>(d)] - centroid[static_cast<std::size_t>(d)]);
            const double contracted_value = objective(contracted);
            if (contracted_value < values[static_cast<std::size_t>(n)]) {
                simplex[static_cast<std::size_t>(n)] = contracted;
                values[static_cast<std::size_t>(n)] = contracted_value;
            } else {
                for (int i = 1; i <= n; ++i) {
                    for (int d = 0; d < n; ++d) {
                        simplex[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)] =
                            0.5 * (simplex[static_cast<std::size_t>(i)][static_cast<std::size_t>(d)] + simplex[0][static_cast<std::size_t>(d)]);
                    }
                    values[static_cast<std::size_t>(i)] = objective(simplex[static_cast<std::size_t>(i)]);
                }
            }
        }
        result.x = simplex[0];
        result.value = values[0];
        result.iterations = iteration + 1;
    }
    result.x = simplex[0];
    result.value = values[0];
    return result;
}

}  // namespace cfdforge::algorithms
