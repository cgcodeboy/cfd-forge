#include <cmath>
#include <vector>

#include "algorithms/mesh/amr.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(12, 12);
    std::vector<double> constant(static_cast<std::size_t>(mesh.cell_count()), 3.0);
    const auto constant_indicator = gradient_refinement_indicator(mesh, constant);
    for (double value : constant_indicator) if (value > 1e-12) return 1;

    std::vector<double> bump(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double x = mesh.x_center(i);
            const double y = mesh.y_center(j);
            bump[static_cast<std::size_t>(mesh.index(i, j))] =
                std::exp(-100.0 * ((x - 0.5) * (x - 0.5) + (y - 0.5) * (y - 0.5)));
        }
    }
    const auto indicator = gradient_refinement_indicator(mesh, bump);
    const int centre = mesh.index(mesh.nx / 2, mesh.ny / 2);
    const int corner = mesh.index(0, 0);
    if (indicator[static_cast<std::size_t>(centre)] <= indicator[static_cast<std::size_t>(corner)]) return 2;
    const auto marked = mark_refinement(indicator, 0.5 * indicator[static_cast<std::size_t>(centre)]);
    if (marked.empty()) return 3;
    return 0;
}
