#include <cmath>
#include <vector>

#include "algorithms/mesh/amr.hpp"
#include "algorithms/mesh/overset.hpp"
#include "algorithms/parallel/partition.hpp"
#include "algorithms/mesh/quality.hpp"
#include "algorithms/mesh/unstructured_mesh.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

using namespace cfdforge::algorithms;

int main() {
    const StructuredMesh2D mesh(8, 4, 1.0, 1.0);
    if (std::abs(mesh.cell_count() * mesh.volume() - 1.0) > 1e-12) return 1;
    if (std::abs(mesh.x_center(0) - 0.0625) > 1e-12) return 2;
    if (std::abs(mesh.y_center(0) - 0.125) > 1e-12) return 3;
    const auto quality = structured_quality(mesh);
    if (std::abs(quality.aspect_ratio - 2.0) > 1e-12) return 4;
    if (quality.skewness != 0.0 || quality.non_orthogonality_degrees != 0.0) return 5;

    const auto partition = block_partition(10, 3);
    int covered = 0;
    for (int rank = 0; rank < 3; ++rank) {
        if (partition.begin[static_cast<std::size_t>(rank)] != covered) return 6;
        covered = partition.end[static_cast<std::size_t>(rank)];
    }
    if (covered != 10) return 7;

    const std::vector<int> ranks = greedy_partition({1.0, 2.0, 3.0, 4.0}, 2);
    if (ranks.size() != 4) return 8;
    double load0 = 0.0, load1 = 0.0;
    for (std::size_t i = 0; i < ranks.size(); ++i) {
        if (ranks[i] < 0 || ranks[i] > 1) return 9;
        (ranks[i] == 0 ? load0 : load1) += static_cast<double>(i + 1);
    }
    if (std::abs(load0 - load1) > 3.0) return 10;  // not perfect, but balanced enough for 1,2,3,4

    const std::vector<int> marked = mark_refinement({0.1, 0.5, 1.0}, 0.4);
    if (marked.size() != 2 || marked[0] != 1 || marked[1] != 2) return 11;

    const std::vector<double> coarse = {2.0, 2.0, 2.0, 2.0};
    const auto fine = bilinear_prolongate(coarse, 2, 2, 4, 4);
    for (double value : fine) if (std::abs(value - 2.0) > 1e-12) return 12;
    const auto restricted = restrict_average(fine, 4, 4, 2, 2);
    for (double value : restricted) if (std::abs(value - 2.0) > 1e-12) return 13;

    const StructuredMesh2D donor_mesh(10, 10);
    std::vector<double> field(static_cast<std::size_t>(donor_mesh.cell_count()));
    std::vector<double> active(static_cast<std::size_t>(donor_mesh.cell_count()), 1.0);
    for (int j = 0; j < donor_mesh.ny; ++j) {
        for (int i = 0; i < donor_mesh.nx; ++i) {
            field[static_cast<std::size_t>(donor_mesh.index(i, j))] =
                2.0 * donor_mesh.x_center(i) + 3.0 * donor_mesh.y_center(j);
        }
    }
    const double x = donor_mesh.x_center(3);
    const double y = donor_mesh.y_center(4);
    const auto hole = cut_circular_hole(donor_mesh, 0.5, 0.5, 0.2);
    int inactive = 0;
    for (double value : hole) if (value == 0.0) ++inactive;
    if (inactive == 0) return 16;
    if (hole[static_cast<std::size_t>(donor_mesh.index(5, 5))] != 0.0) return 17;
    if (hole[static_cast<std::size_t>(donor_mesh.index(0, 0))] != 1.0) return 18;

    UnstructuredMesh2D polygon;
    const int p0 = polygon.add_node(0.0, 0.0);
    const int p1 = polygon.add_node(1.0, 0.0);
    const int p2 = polygon.add_node(1.0, 1.0);
    const int p3 = polygon.add_node(0.0, 1.0);
    polygon.add_cell({p0, p1, p2});
    polygon.add_cell({p0, p2, p3});
    const auto polygon_quality = unstructured_quality(polygon);
    if (polygon_quality.minimum_area != 0.5) return 19;
    if (polygon_quality.maximum_edge_ratio > 2.0) return 20;

    const auto donor = nearest_donor(donor_mesh, active, x, y);
    if (donor.index < 0) return 14;
    const double interpolated = overset_interpolate(donor_mesh, field, active, x, y);
    if (std::abs(interpolated - (2.0 * x + 3.0 * y)) > 1e-12) return 15;
    return 0;
}
