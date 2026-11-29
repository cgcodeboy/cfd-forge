#pragma once

namespace cfdforge::algorithms {

struct TwoFluidState {
    double alpha = 0.1;
    double dispersed_velocity = 0.0;
    double continuous_velocity = 1.0;
    double dispersed_density = 1000.0;
    double continuous_density = 1.0;
    double diameter = 1e-4;
};

struct TwoFluidOptions {
    double continuous_viscosity = 1e-3;
    double drag_coefficient = 0.44;
    double pressure_gradient = 0.0;
};

// 0D drag-coupled two-fluid momentum update.
TwoFluidState advance_two_fluid(const TwoFluidState& state, double dt,
                                const TwoFluidOptions& options);

}  // namespace cfdforge::algorithms
