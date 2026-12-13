#include <cmath>
#include <vector>

#include "algorithms/flow/projection.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(16, 16);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    FlowField2D state;
    state.u.assign(count, 0.0);
    state.v.assign(count, 0.0);
    state.p.assign(count, 0.0);

    ProjectionOptions options;
    options.dt = 0.01;
    options.viscosity = 0.01;
    options.lid_driven = false;
    options.pressure_iterations = 2000;
    options.pressure_tolerance = 1e-11;
    for (int step = 0; step < 10; ++step) state = projection_step(mesh, state, options);

    // With no lid and no body force, a quiescent field must stay quiescent.
    for (double value : state.u) if (std::abs(value) > 1e-12) return 1;
    for (double value : state.v) if (std::abs(value) > 1e-12) return 2;
    if (divergence(mesh, state) > 1e-12) return 3;

    // A uniform, divergence-free velocity field must remain divergence-free.
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            state.u[static_cast<std::size_t>(mesh.index(i, j))] = 0.25;
            state.v[static_cast<std::size_t>(mesh.index(i, j))] = 0.0;
        }
    }
    state = projection_step(mesh, state, options);
    if (divergence(mesh, state) > 1e-9) return 4;
    return 0;
}
