#pragma once

namespace cfdforge::algorithms {

struct SpringMassState {
    double displacement = 0.0;
    double velocity = 0.0;
    double mass = 1.0;
    double stiffness = 1.0;
    double damping = 0.0;
};

// Explicit spring-mass update driven by a fluid force.
SpringMassState spring_mass_step(const SpringMassState& state, double force, double dt);

// Added-mass force for a body accelerating in a dense fluid.
double added_mass_force(double added_mass, double acceleration);

}  // namespace cfdforge::algorithms
