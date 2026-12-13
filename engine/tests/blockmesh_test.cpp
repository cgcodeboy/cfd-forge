#include <cmath>

#include "algorithms/mesh/block_mesh.hpp"

using namespace cfdforge::algorithms;

int main() {
    MultiBlockMesh2D mesh;
    mesh.add_block({"inlet", 4, 3, 0.0, 0.0, 0.1, 0.2});
    mesh.add_block({"main", 6, 3, 0.4, 0.0, 0.1, 0.2});
    if (mesh.block_count() != 2) return 1;
    if (mesh.total_cells() != 30) return 2;
    if (mesh.block_offset(0) != 0 || mesh.block_offset(1) != 12) return 3;
    if (mesh.block_of_cell(12) != 1 || mesh.local_cell(12) != 0) return 4;
    if (mesh.global_cell(1, 0) != 12) return 5;
    if (std::abs(mesh.x_center(0, 0) - 0.05) > 1e-12) return 6;

    const auto coordinates = boundary_layer_spacing(4, 0.01, 1.2);
    if (coordinates.size() != 5) return 7;
    if (coordinates.front() != 0.0 || coordinates.back() <= 0.04) return 8;
    return 0;
}
