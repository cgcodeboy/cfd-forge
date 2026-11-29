#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct TwoFluidState {
    double alpha = 0.0;
    double u_dispersed = 0.0;
    double u_continuous = 0.0;
    double rho_dispersed = 1.0;
    double rho_continuous = 1.0;
    double diameter = 1e-4;
};

// Momentum exchange from the dispersed to the continuous phase (per volume).
double two_fluid_drag_source(const TwoFluidState& state, double mu_continuous,
                             double c_d = 0.44);

// Pressure-equilibrium mixture density.
double euler_euler_mixture_density(const TwoFluidState& state);

}  // namespace cfdforge::algorithms
