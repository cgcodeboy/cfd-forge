#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct Euler1DState {
    std::vector<double> density;
    std::vector<double> momentum;
    std::vector<double> energy;
    double gamma = 1.4;
};

struct Euler1DOptions {
    double dx = 1.0;
    double cfl = 0.4;
    double end_time = 0.2;
    int max_steps = 10000;
    bool muscl = true;
};

struct Euler1DResult {
    bool completed = false;
    int steps = 0;
    double time = 0.0;
    double minimum_density = 0.0;
    double maximum_mach = 0.0;
};

// One-dimensional density-based Euler equations with HLLC fluxes, optional
// MUSCL/minmod reconstruction and SSP-RK2 time stepping.
Euler1DResult advance_euler1d(Euler1DState& state, const Euler1DOptions& options);

double euler1d_pressure(double density, double momentum, double energy, double gamma);
double euler1d_sound_speed(double density, double pressure, double gamma);

}  // namespace cfdforge::algorithms
