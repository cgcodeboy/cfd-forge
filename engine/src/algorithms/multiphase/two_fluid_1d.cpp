#include "algorithms/multiphase/two_fluid_1d.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace cfdforge::algorithms {
namespace {

std::vector<double> solve_tridiagonal(std::vector<double> lower,
                                      std::vector<double> diagonal,
                                      std::vector<double> upper,
                                      std::vector<double> rhs) {
    const int n = static_cast<int>(diagonal.size());
    for (int i = 1; i < n; ++i) {
        const double factor = lower[static_cast<std::size_t>(i)] /
                              std::max(diagonal[static_cast<std::size_t>(i - 1)], 1e-30);
        diagonal[static_cast<std::size_t>(i)] -= factor * upper[static_cast<std::size_t>(i - 1)];
        rhs[static_cast<std::size_t>(i)] -= factor * rhs[static_cast<std::size_t>(i - 1)];
    }
    std::vector<double> solution(static_cast<std::size_t>(n), 0.0);
    solution[static_cast<std::size_t>(n - 1)] =
        rhs[static_cast<std::size_t>(n - 1)] / std::max(diagonal[static_cast<std::size_t>(n - 1)], 1e-30);
    for (int i = n - 2; i >= 0; --i) {
        solution[static_cast<std::size_t>(i)] =
            (rhs[static_cast<std::size_t>(i)] -
             upper[static_cast<std::size_t>(i)] * solution[static_cast<std::size_t>(i + 1)]) /
            std::max(diagonal[static_cast<std::size_t>(i)], 1e-30);
    }
    return solution;
}

double divergence(const std::vector<double>& q, double dx) {
    double maximum = 0.0;
    for (std::size_t i = 0; i < q.size(); ++i) {
        const double east = q[std::min(i + 1, q.size() - 1)];
        const double west = q[i == 0 ? 0 : i - 1];
        maximum = std::max(maximum, std::abs((east - west) / dx));
    }
    return maximum;
}

}  // namespace

TwoFluid1DResult advance_two_fluid_1d(TwoFluid1DState& state,
                                      const TwoFluid1DOptions& options) {
    const int n = static_cast<int>(state.alpha.size());
    if (n < 2 || state.gas_velocity.size() != static_cast<std::size_t>(n) ||
        state.liquid_velocity.size() != static_cast<std::size_t>(n) ||
        state.pressure.size() != static_cast<std::size_t>(n)) {
        throw std::invalid_argument("two-fluid 1D state sizes do not match");
    }
    if (options.dx <= 0.0 || options.dt <= 0.0 || options.steps < 1) {
        throw std::invalid_argument("invalid two-fluid 1D options");
    }
    TwoFluid1DResult result;
    for (int step = 0; step < options.steps; ++step) {
        // Drag relaxation toward velocity equilibrium.
        for (int i = 0; i < n; ++i) {
            const double slip = state.liquid_velocity[static_cast<std::size_t>(i)] -
                                state.gas_velocity[static_cast<std::size_t>(i)];
            const double relaxation = std::clamp(options.drag * options.dt, 0.0, 1.0);
            state.gas_velocity[static_cast<std::size_t>(i)] += relaxation * slip;
            state.liquid_velocity[static_cast<std::size_t>(i)] -= relaxation * slip * 0.01;
        }

        // Volume flux q = alpha*u_g + (1-alpha)*u_l.
        std::vector<double> q(static_cast<std::size_t>(n), 0.0);
        for (int i = 0; i < n; ++i) {
            const double a = std::clamp(state.alpha[static_cast<std::size_t>(i)], 0.0, 1.0);
            q[static_cast<std::size_t>(i)] =
                a * state.gas_velocity[static_cast<std::size_t>(i)] +
                (1.0 - a) * state.liquid_velocity[static_cast<std::size_t>(i)];
        }
        std::vector<double> rhs(static_cast<std::size_t>(n), 0.0);
        for (int i = 1; i + 1 < n; ++i) {
            const double div = (q[static_cast<std::size_t>(i + 1)] -
                                q[static_cast<std::size_t>(i - 1)]) / (2.0 * options.dx);
            rhs[static_cast<std::size_t>(i)] =
                -div * options.dx * options.dx / options.dt;
        }
        std::vector<double> lower(static_cast<std::size_t>(n), -1.0);
        std::vector<double> diagonal(static_cast<std::size_t>(n), 2.0);
        std::vector<double> upper(static_cast<std::size_t>(n), -1.0);
        diagonal[0] = 1.0;
        upper[0] = 0.0;
        lower[0] = 0.0;
        diagonal[static_cast<std::size_t>(n - 1)] = 1.0;
        lower[static_cast<std::size_t>(n - 1)] = 0.0;
        upper[static_cast<std::size_t>(n - 1)] = 0.0;
        const auto pressure = solve_tridiagonal(lower, diagonal, upper, rhs);
        state.pressure = pressure;

        for (int i = 0; i < n; ++i) {
            const double dpdx = i == 0
                ? (pressure[1] - pressure[0]) / options.dx
                : (i == n - 1 ? (pressure[static_cast<std::size_t>(n - 1)] -
                                 pressure[static_cast<std::size_t>(n - 2)]) / options.dx
                              : (pressure[static_cast<std::size_t>(i + 1)] -
                                 pressure[static_cast<std::size_t>(i - 1)]) / (2.0 * options.dx));
            state.gas_velocity[static_cast<std::size_t>(i)] -= options.dt * dpdx;
            state.liquid_velocity[static_cast<std::size_t>(i)] -= options.dt * dpdx;
        }

        // Upwind gas-fraction transport.
        std::vector<double> updated_alpha = state.alpha;
        for (int i = 0; i < n; ++i) {
            const double a = std::clamp(state.alpha[static_cast<std::size_t>(i)], 0.0, 1.0);
            const double flux_east = i + 1 < n
                ? (state.gas_velocity[static_cast<std::size_t>(i)] >= 0.0
                       ? a * state.gas_velocity[static_cast<std::size_t>(i)]
                       : std::clamp(state.alpha[static_cast<std::size_t>(i + 1)], 0.0, 1.0) *
                             state.gas_velocity[static_cast<std::size_t>(i + 1)])
                : a * state.gas_velocity[static_cast<std::size_t>(i)];
            const double flux_west = i > 0
                ? (state.gas_velocity[static_cast<std::size_t>(i - 1)] >= 0.0
                       ? std::clamp(state.alpha[static_cast<std::size_t>(i - 1)], 0.0, 1.0) *
                             state.gas_velocity[static_cast<std::size_t>(i - 1)]
                       : a * state.gas_velocity[static_cast<std::size_t>(i)])
                : 0.0;
            updated_alpha[static_cast<std::size_t>(i)] = std::clamp(
                a - options.dt * (flux_east - flux_west) / options.dx, 0.0, 1.0);
        }
        state.alpha = std::move(updated_alpha);
    }

    result.completed = true;
    std::vector<double> q(static_cast<std::size_t>(n), 0.0);
    for (int i = 0; i < n; ++i) {
        q[static_cast<std::size_t>(i)] =
            state.alpha[static_cast<std::size_t>(i)] * state.gas_velocity[static_cast<std::size_t>(i)] +
            (1.0 - state.alpha[static_cast<std::size_t>(i)]) *
                state.liquid_velocity[static_cast<std::size_t>(i)];
        result.minimum_alpha = std::min(result.minimum_alpha, state.alpha[static_cast<std::size_t>(i)]);
        result.maximum_alpha = std::max(result.maximum_alpha, state.alpha[static_cast<std::size_t>(i)]);
    }
    result.maximum_divergence = divergence(q, options.dx);
    return result;
}

}  // namespace cfdforge::algorithms
