#include <cmath>
#include <vector>

#include "algorithms/flow/simple.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(10, 10);
    StaggeredFlow2D constant;
    constant.u.assign(static_cast<std::size_t>((mesh.nx + 1) * mesh.ny), 0.0);
    constant.v.assign(static_cast<std::size_t>(mesh.nx * (mesh.ny + 1)), 0.0);
    constant.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    SimpleOptions base;
    base.viscosity = 0.01;
    base.max_iterations = 300;
    base.tolerance = 1e-7;
    const auto constant_result = solve_simple(mesh, constant, base);
    if (!constant_result.converged) return 1;

    StaggeredFlow2D variable;
    variable.u.assign(static_cast<std::size_t>((mesh.nx + 1) * mesh.ny), 0.0);
    variable.v.assign(static_cast<std::size_t>(mesh.nx * (mesh.ny + 1)), 0.0);
    variable.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    SimpleOptions options = base;
    options.viscosity_field.assign(static_cast<std::size_t>(mesh.cell_count()), 0.01);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            options.viscosity_field[static_cast<std::size_t>(mesh.index(i, j))] =
                (j > mesh.ny / 2) ? 0.05 : 0.005;
        }
    }
    const auto variable_result = solve_simple(mesh, variable, options);
    if (!variable_result.converged) return 2;
    double difference = 0.0;
    for (std::size_t i = 0; i < constant.u.size(); ++i) {
        difference += std::abs(constant.u[i] - variable.u[i]);
    }
    if (difference <= 1e-8) return 3;  // per-cell viscosity must affect momentum
    return 0;
}
