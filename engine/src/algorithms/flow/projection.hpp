#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct FlowField2D {
    std::vector<double> u;  // cell-centred x velocity
    std::vector<double> v;  // cell-centred y velocity
    std::vector<double> p;  // cell-centred pressure
    std::vector<double> u_face;  // (nx+1)*ny x-face velocities
    std::vector<double> v_face;  // nx*(ny+1) y-face velocities
};

struct ProjectionOptions {
    double dt = 0.001;
    double viscosity = 0.01;
    double density = 1.0;
    bool lid_driven = true;
    double lid_velocity = 1.0;
    int pressure_iterations = 2000;
    double pressure_tolerance = 1e-10;
    int pressure_corrections = 1;
    std::vector<double> body_force_x;  // optional per-cell force
    std::vector<double> body_force_y;  // 1 = projection/SIMPLE-family, 2 = PISO-family
};

// One fractional-step pressure-projection update of the incompressible
// Navier-Stokes equations on a cell-centred Cartesian grid.
FlowField2D projection_step(const StructuredMesh2D& mesh,
                            const FlowField2D& state,
                            const ProjectionOptions& options);

double divergence(const StructuredMesh2D& mesh, const FlowField2D& state);

}  // namespace cfdforge::algorithms
