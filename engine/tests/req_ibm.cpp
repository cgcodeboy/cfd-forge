#include <cmath>
#include <vector>

#include "algorithms/flow/projection.hpp"
#include "algorithms/mesh/motion.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(16, 16);
    FlowField2D still;
    still.u.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    still.v.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    still.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    ProjectionOptions options;
    options.lid_driven = false;
    options.dt = 0.001;
    options.pressure_iterations = 2000;
    options.pressure_tolerance = 1e-11;
    for (int step = 0; step < 3; ++step) still = projection_step(mesh, still, options);
    for (double value : still.u) if (std::abs(value) > 1e-12) return 1;

    FlowField2D forced;
    forced.u.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    forced.v.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    forced.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    options.body_force_x.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    options.body_force_y.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            options.body_force_x[static_cast<std::size_t>(mesh.index(i, j))] =
                10.0 * std::sin(2.0 * 3.14159265358979323846 * mesh.y_center(j));
        }
    }
    for (int step = 0; step < 8; ++step) forced = projection_step(mesh, forced, options);
    double maximum = 0.0;
    for (double value : forced.u) maximum = std::max(maximum, std::abs(value));
    if (maximum <= 1e-4) return 2;
    if (divergence(mesh, forced) > 1e-8) return 3;

    // Penalty force must oppose motion toward a zero target.
    if (immersed_boundary_force(1.0, 0.0, 10.0, 0.1) >= 0.0) return 4;
    return 0;
}
