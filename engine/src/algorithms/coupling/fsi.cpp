#include "algorithms/coupling/fsi.hpp"

#include <algorithm>

namespace cfdforge::algorithms {

SpringMassState spring_mass_step(const SpringMassState& state, double force, double dt) {
    const double mass = std::max(state.mass, 1e-12);
    const double acceleration = (force - state.stiffness * state.displacement -
                                  state.damping * state.velocity) / mass;
    SpringMassState next = state;
    next.velocity += acceleration * dt;
    next.displacement += next.velocity * dt;
    return next;
}

double added_mass_force(double added_mass, double acceleration) {
    return added_mass * acceleration;
}

}  // namespace cfdforge::algorithms
