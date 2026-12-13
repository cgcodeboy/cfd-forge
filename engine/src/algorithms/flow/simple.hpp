#pragma once

#include <string>
#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct StaggeredFlow2D {
    std::vector<double> u;  // (nx+1)*ny x-face velocities
    std::vector<double> v;  // nx*(ny+1) y-face velocities
    std::vector<double> p;  // nx*ny cell pressures
};

struct SimpleOptions {
    double density = 1.0;
    double viscosity = 0.01;
    std::vector<double> viscosity_field;  // optional per-cell effective viscosity
    double alpha_u = 0.3;
    double alpha_p = 0.1;
    double lid_velocity = 1.0;
    bool lid_driven = true;
    int max_iterations = 500;
    double tolerance = 1e-6;
    double force_x = 0.0;
    std::string restart_path;
    std::string checkpoint_path;
};

struct SimpleResult {
    bool converged = false;
    int iterations = 0;
    double continuity = 0.0;
};

// Staggered-grid SIMPLE reference: momentum predictor, pressure-correction
// Poisson solve, velocity/pressure correction and under-relaxation.
SimpleResult solve_simple(const StructuredMesh2D& mesh,
                          StaggeredFlow2D& state,
                          const SimpleOptions& options);

double continuity_residual(const StructuredMesh2D& mesh, const StaggeredFlow2D& state);

}  // namespace cfdforge::algorithms
