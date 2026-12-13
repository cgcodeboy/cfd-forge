#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct Euler3DState {
    double gamma = 1.4;
    std::vector<double> density;
    std::vector<double> momentum_x;
    std::vector<double> momentum_y;
    std::vector<double> momentum_z;
    std::vector<double> energy;
};

struct Euler3DOptions {
    double dx = 1.0;
    double dy = 1.0;
    double dz = 1.0;
    double cfl = 0.3;
    double end_time = 0.1;
    int max_steps = 100000;
};

struct Euler3DResult {
    bool completed = false;
    int steps = 0;
    double time = 0.0;
    double minimum_density = 0.0;
    double maximum_mach = 0.0;
};

// First-order finite-volume 3D Euler solver with HLLC fluxes and SSP-RK2.
Euler3DResult advance_euler3d(Euler3DState& state, int nx, int ny, int nz,
                              const Euler3DOptions& options);

}  // namespace cfdforge::algorithms
