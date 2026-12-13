#include <cmath>
#include <vector>

#include "algorithms/fvm/transient_solver.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(12, 4);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma.assign(count, 1.0);
    transport.u.assign(count, 0.0);
    transport.v.assign(count, 0.0);
    transport.boundaries.west = {BoundaryType::Dirichlet, 0.0};
    transport.boundaries.east = {BoundaryType::Dirichlet, 1.0};

    std::vector<double> old(count, 0.0);
    std::vector<double> older(count, 0.0);
    for (int step = 0; step < 2000; ++step) {
        const std::vector<double> next = transient_step(transport, old, older, 1e-3, TimeScheme::Euler);
        older = old;
        old = next;
    }
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double value = old[static_cast<std::size_t>(mesh.index(i, j))];
            if (!std::isfinite(value)) return 1;
            if (value < -1e-8 || value > 1.0 + 1e-8) return 2;
        }
    }
    const double center = old[static_cast<std::size_t>(mesh.index(mesh.nx / 2, 0))];
    if (std::abs(center - mesh.x_center(mesh.nx / 2)) > 1e-2) return 3;

    // A steady linear solution must be preserved by every time scheme.
    std::vector<double> steady(count, 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            steady[static_cast<std::size_t>(mesh.index(i, j))] = mesh.x_center(i);
        }
    }
    for (const auto scheme : {TimeScheme::Euler, TimeScheme::BDF2, TimeScheme::CrankNicolson}) {
        const auto preserved = transient_step(transport, steady, steady, 1e-3, scheme);
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const double expected = mesh.x_center(i);
                const double actual = preserved[static_cast<std::size_t>(mesh.index(i, j))];
                if (std::abs(actual - expected) > 1e-8) return 5;
            }
        }
    }

    // BDF2 and Crank-Nicolson must also produce finite, bounded fields.
    for (const auto scheme : {TimeScheme::BDF2, TimeScheme::CrankNicolson}) {
        const auto next = transient_step(transport, old, older, 1e-3, scheme);
        for (double value : next) {
            if (!std::isfinite(value) || value < -1e-8 || value > 1.0 + 1e-8) return 4;
        }
    }
    return 0;
}
