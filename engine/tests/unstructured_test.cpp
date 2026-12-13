#include <cmath>

#include "algorithms/mesh/unstructured_mesh.hpp"

using namespace cfdforge::algorithms;

int main() {
    UnstructuredMesh2D mesh;
    const int a = mesh.add_node(0.0, 0.0);
    const int b = mesh.add_node(1.0, 0.0);
    const int c = mesh.add_node(0.0, 1.0);
    const int d = mesh.add_node(1.0, 1.0);
    const int left = mesh.add_cell({a, b, c});
    const int right = mesh.add_cell({b, d, c});
    if (mesh.node_count() != 4 || mesh.cell_count() != 2) return 1;
    if (std::abs(mesh.cell_area(left) - 0.5) > 1e-12) return 2;
    if (std::abs(mesh.cell_center_x(left) - 1.0 / 3.0) > 1e-12) return 3;
    if (std::abs(mesh.cell_center_y(right) - 2.0 / 3.0) > 1e-12) return 4;
    return 0;
}
