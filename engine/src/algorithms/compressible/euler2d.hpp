#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct Euler2DState {
    double gamma = 1.4;
    std::vector<double> density;   // nx*ny
    std::vector<double> momentum_x;
    std::vector<double> momentum_y;
    std::vector<double> energy;
};

struct Euler2DOptions {
    double dx = 1.0;
    double dy = 1.0;
    double cfl = 0.4;
    double end_time = 0.2;
    int max_steps = 100000;
};

struct Euler2DResult {
    bool completed = false;
    int steps = 0;
    double time = 0.0;
    double minimum_density = 0.0;
    double maximum_mach = 0.0;
};

// First-order finite-volume 2D Euler solver with HLLC fluxes and SSP-RK2.
// Boundaries are transmissive; the state is cell-centred row-major.
Euler2DResult advance_euler2d(Euler2DState& state, int nx, int ny,
                              const Euler2DOptions& options);

}  // namespace cfdforge::algorithms
