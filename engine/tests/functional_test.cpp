#include <cmath>
#include <vector>

#include "algorithms/functional/functionals.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(10, 4);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> pressure(count, 2.0);
    const auto west = pressure_force(mesh, pressure, BoundarySide::West);
    const auto east = pressure_force(mesh, pressure, BoundarySide::East);
    const auto south = pressure_force(mesh, pressure, BoundarySide::South);
    const auto north = pressure_force(mesh, pressure, BoundarySide::North);
    if (std::abs(west.x + 2.0) > 1e-12 || std::abs(east.x - 2.0) > 1e-12) return 1;
    if (std::abs(south.y + 2.0) > 1e-12 || std::abs(north.y - 2.0) > 1e-12) return 2;
    const auto net = net_pressure_force(mesh, pressure);
    if (std::abs(net.x) > 1e-12 || std::abs(net.y) > 1e-12) return 3;

    std::vector<double> density(count, 1.0), u(count, 2.0), v(count, 0.0);
    if (std::abs(mass_flow(mesh, density, u, v, BoundarySide::East) - 2.0) > 1e-12) return 4;
    if (std::abs(mass_flow(mesh, density, u, v, BoundarySide::West) + 2.0) > 1e-12) return 5;

    if (std::abs(force_coefficient(2.0, 1.0, 2.0, 1.0) - 1.0) > 1e-12) return 6;

    std::vector<double> conductivity(count, 1.0), temperature(count, 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            temperature[static_cast<std::size_t>(mesh.index(i, j))] = mesh.x_center(i);
        }
    }
    const double flow = heat_flow(mesh, conductivity, temperature, BoundarySide::East);
    if (!std::isfinite(flow)) return 7;
    return 0;
}
