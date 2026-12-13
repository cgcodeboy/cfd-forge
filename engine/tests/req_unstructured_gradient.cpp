#include <cmath>
#include <vector>

#include "algorithms/mesh/unstructured_fvm.hpp"

using namespace cfdforge::algorithms;

int main() {
    UnstructuredMesh2D mesh;
    const int a = mesh.add_node(0.0, 0.0);
    const int b = mesh.add_node(1.0, 0.0);
    const int c = mesh.add_node(1.0, 1.0);
    const int d = mesh.add_node(0.0, 1.0);
    const int mid = mesh.add_node(0.5, 0.5);
    mesh.add_cell({a, b, mid});
    mesh.add_cell({b, c, mid});
    mesh.add_cell({c, d, mid});
    mesh.add_cell({d, a, mid});
    UnstructuredFVM fvm(mesh);
    std::vector<double> field(static_cast<std::size_t>(mesh.cell_count()));
    for (int cell = 0; cell < mesh.cell_count(); ++cell) {
        field[static_cast<std::size_t>(cell)] =
            2.0 * mesh.cell_center_x(cell) + 3.0 * mesh.cell_center_y(cell);
    }
    const auto gradients = unstructured_gradient(fvm, field);
    for (const auto& gradient : gradients) {
        if (std::abs(gradient.dx - 2.0) > 1e-10) return 1;
        if (std::abs(gradient.dy - 3.0) > 1e-10) return 2;
    }
    return 0;
}
