#include <cmath>
#include <vector>

#include "algorithms/flow/projection.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(20, 20);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    FlowField2D state;
    state.u.assign(count, 0.0);
    state.v.assign(count, 0.0);
    state.p.assign(count, 0.0);

    ProjectionOptions options;
    options.dt = 0.01;
    options.viscosity = 0.01;
    options.lid_velocity = 1.0;
    options.pressure_iterations = 4000;
    options.pressure_tolerance = 1e-11;

    for (int step = 0; step < 20; ++step) {
        state = projection_step(mesh, state, options);
        const double max_divergence = divergence(mesh, state);
        if (!std::isfinite(max_divergence)) return 1;
        if (max_divergence > 1e-6) return 2;
    }

    // PISO-family: two pressure corrections per outer step.
    ProjectionOptions piso = options;
    piso.pressure_corrections = 2;
    for (int step = 0; step < 5; ++step) {
        state = projection_step(mesh, state, piso);
        if (divergence(mesh, state) > 1e-6) return 5;
    }

    double maximum_u = 0.0;
    for (double value : state.u) {
        if (!std::isfinite(value)) return 3;
        maximum_u = std::max(maximum_u, value);
    }
    if (maximum_u < 0.1) return 4;
    return 0;
}
