#include "algorithms/functional/functionals.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

Force2D pressure_force(const StructuredMesh2D& mesh,
                       const std::vector<double>& pressure,
                       BoundarySide side) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (pressure.size() != count) throw std::invalid_argument("pressure size does not match mesh");
    Force2D force;
    if (side == BoundarySide::West || side == BoundarySide::East) {
        for (int j = 0; j < mesh.ny; ++j) {
            const int i = side == BoundarySide::West ? 0 : mesh.nx - 1;
            const double value = pressure[static_cast<std::size_t>(mesh.index(i, j))] * mesh.dy();
            if (side == BoundarySide::West) force.x -= value;
            else force.x += value;
        }
    } else {
        for (int i = 0; i < mesh.nx; ++i) {
            const int j = side == BoundarySide::South ? 0 : mesh.ny - 1;
            const double value = pressure[static_cast<std::size_t>(mesh.index(i, j))] * mesh.dx();
            if (side == BoundarySide::South) force.y -= value;
            else force.y += value;
        }
    }
    return force;
}

Force2D net_pressure_force(const StructuredMesh2D& mesh,
                           const std::vector<double>& pressure) {
    const Force2D west = pressure_force(mesh, pressure, BoundarySide::West);
    const Force2D east = pressure_force(mesh, pressure, BoundarySide::East);
    const Force2D south = pressure_force(mesh, pressure, BoundarySide::South);
    const Force2D north = pressure_force(mesh, pressure, BoundarySide::North);
    return {west.x + east.x + south.x + north.x,
            west.y + east.y + south.y + north.y};
}

double mass_flow(const StructuredMesh2D& mesh,
                 const std::vector<double>& density,
                 const std::vector<double>& u,
                 const std::vector<double>& v,
                 BoundarySide side) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (density.size() != count || u.size() != count || v.size() != count) {
        throw std::invalid_argument("mass-flow field sizes do not match mesh");
    }
    double flow = 0.0;
    if (side == BoundarySide::West || side == BoundarySide::East) {
        for (int j = 0; j < mesh.ny; ++j) {
            const int i = side == BoundarySide::West ? 0 : mesh.nx - 1;
            const int p = mesh.index(i, j);
            const double flux = density[static_cast<std::size_t>(p)] *
                                u[static_cast<std::size_t>(p)] * mesh.dy();
            flow += side == BoundarySide::West ? -flux : flux;
        }
    } else {
        for (int i = 0; i < mesh.nx; ++i) {
            const int j = side == BoundarySide::South ? 0 : mesh.ny - 1;
            const int p = mesh.index(i, j);
            const double flux = density[static_cast<std::size_t>(p)] *
                                v[static_cast<std::size_t>(p)] * mesh.dx();
            flow += side == BoundarySide::South ? -flux : flux;
        }
    }
    return flow;
}

double force_coefficient(double force, double density, double velocity,
                         double reference_area) {
    const double dynamic_pressure = 0.5 * density * velocity * velocity * reference_area;
    return dynamic_pressure > 1e-30 ? force / dynamic_pressure : 0.0;
}

double heat_flow(const StructuredMesh2D& mesh,
                 const std::vector<double>& conductivity,
                 const std::vector<double>& temperature,
                 BoundarySide side) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (conductivity.size() != count || temperature.size() != count) {
        throw std::invalid_argument("heat-flow field sizes do not match mesh");
    }
    double flow = 0.0;
    if (side == BoundarySide::West || side == BoundarySide::East) {
        const int boundary = side == BoundarySide::West ? 0 : mesh.nx - 1;
        const int neighbour = side == BoundarySide::West ? 1 : mesh.nx - 2;
        for (int j = 0; j < mesh.ny; ++j) {
            const int p = mesh.index(boundary, j);
            const int q = mesh.index(neighbour, j);
            const double gradient = (temperature[static_cast<std::size_t>(p)] -
                                     temperature[static_cast<std::size_t>(q)]) / mesh.dx();
            const double flux = -conductivity[static_cast<std::size_t>(p)] * gradient * mesh.dy();
            flow += side == BoundarySide::West ? -flux : flux;
        }
    } else {
        const int boundary = side == BoundarySide::South ? 0 : mesh.ny - 1;
        const int neighbour = side == BoundarySide::South ? 1 : mesh.ny - 2;
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, boundary);
            const int q = mesh.index(i, neighbour);
            const double gradient = (temperature[static_cast<std::size_t>(p)] -
                                     temperature[static_cast<std::size_t>(q)]) / mesh.dy();
            const double flux = -conductivity[static_cast<std::size_t>(p)] * gradient * mesh.dx();
            flow += side == BoundarySide::South ? -flux : flux;
        }
    }
    return flow;
}

}  // namespace cfdforge::algorithms
