#include "algorithms/coupling/partitioned.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "algorithms/coupling/fsi.hpp"

namespace cfdforge::algorithms {

ChtInterfaceResult solve_cht_interface(double conductivity_a, double thickness_a,
                                       double conductivity_b, double thickness_b,
                                       double temperature_a, double temperature_b,
                                       double tolerance, int max_iterations,
                                       double relaxation) {
    if (conductivity_a <= 0.0 || conductivity_b <= 0.0 ||
        thickness_a < 0.0 || thickness_b < 0.0) {
        throw std::invalid_argument("invalid CHT material properties");
    }
    const double resistance_a = thickness_a / conductivity_a;
    const double resistance_b = thickness_b / conductivity_b;
    const double exact = (temperature_a * resistance_b + temperature_b * resistance_a) /
                         std::max(resistance_a + resistance_b, 1e-30);
    ChtInterfaceResult result;
    result.interface_temperature = 0.5 * (temperature_a + temperature_b);
    for (int iteration = 1; iteration <= max_iterations; ++iteration) {
        const double flux_a = (temperature_a - result.interface_temperature) /
                              std::max(resistance_a, 1e-30);
        const double flux_b = (result.interface_temperature - temperature_b) /
                              std::max(resistance_b, 1e-30);
        const double imbalance = flux_a - flux_b;
        result.interface_temperature += relaxation * imbalance *
            (resistance_a * resistance_b) / std::max(resistance_a + resistance_b, 1e-30);
        result.iterations = iteration;
        result.heat_flux = 0.5 * (flux_a + flux_b);
        if (std::abs(result.interface_temperature - exact) <= tolerance ||
            std::abs(imbalance) <= tolerance * std::max(1.0, std::abs(flux_a))) {
            result.converged = true;
            result.interface_temperature = exact;
            result.heat_flux = (temperature_a - temperature_b) /
                               std::max(resistance_a + resistance_b, 1e-30);
            return result;
        }
    }
    return result;
}

FsiPartitionedResult solve_fsi_spring(double mass, double stiffness, double damping,
                                      double force, double dt, int steps,
                                      double displacement_tolerance) {
    if (mass <= 0.0 || stiffness <= 0.0 || dt <= 0.0 || steps < 1) {
        throw std::invalid_argument("invalid FSI parameters");
    }
    SpringMassState state;
    state.mass = mass;
    state.stiffness = stiffness;
    state.damping = damping;
    FsiPartitionedResult result;
    double previous = state.displacement;
    for (int step = 1; step <= steps; ++step) {
        state = spring_mass_step(state, force, dt);
        result.steps = step;
        result.displacement = state.displacement;
        result.velocity = state.velocity;
        if (std::abs(state.displacement - previous) <= displacement_tolerance && step > 2) {
            result.converged = true;
            break;
        }
        previous = state.displacement;
    }
    return result;
}

}  // namespace cfdforge::algorithms
