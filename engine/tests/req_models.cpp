#include <cmath>
#include <vector>

#include "algorithms/combustion/reactor.hpp"
#include "algorithms/multiphase/euler_euler.hpp"
#include "algorithms/multiphase/models.hpp"

using namespace cfdforge::algorithms;

int main() {
    TwoFluidState mixture;
    mixture.alpha = 0.25;
    mixture.rho_dispersed = 1000.0;
    mixture.rho_continuous = 1.0;
    const double density = euler_euler_mixture_density(mixture);
    if (std::abs(density - (0.25 * 1000.0 + 0.75 * 1.0)) > 1e-9) return 1;

    TwoFluidState slip;
    slip.alpha = 0.1;
    slip.u_dispersed = 1.0;
    slip.u_continuous = 0.0;
    const double drag = two_fluid_drag_source(slip, 1e-3);
    if (drag <= 0.0) return 2;  // positive slip -> positive exchange
    slip.u_dispersed = -1.0;
    if (two_fluid_drag_source(slip, 1e-3) >= 0.0) return 3;

    Particle particle;
    particle.u = 0.0;
    particle.diameter = 1e-4;
    particle.density = 1000.0;
    for (int i = 0; i < 2000; ++i) {
        particle = advance_particle(particle, 1.0, 0.0, 1.0, 1e-3, 1e-4);
    }
    if (!std::isfinite(particle.u) || particle.u <= 0.0 || particle.u >= 1.0) return 4;
    if (particle.x <= 0.0) return 5;

    if (particle_drag_force(1.0, 1e-4, 1.0, 100.0) <= 0.0) return 6;
    if (evaporation_rate(1.0, 0.1, 0.2, 0.1) <= 0.0) return 7;
    if (evaporation_rate(1.0, 0.1, 0.1, 0.2) >= 0.0) return 8;
    if (breakup_time(1e-4, 1000.0, 1.0, 0.07, 10.0) <= 0.0) return 9;

    PerfectlyStirredReactorState reactor;
    const auto burned = advance_reactor(reactor, 1e-4, {});
    if (burned.fuel > reactor.fuel) return 10;
    if (burned.temperature < reactor.temperature) return 11;
    if (burned.products < reactor.products) return 12;
    return 0;
}
