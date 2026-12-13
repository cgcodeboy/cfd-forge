#include "algorithms/mesh/unstructured_mesh.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

int UnstructuredMesh2D::add_node(double x, double y) {
    nodes_.push_back({x, y});
    return static_cast<int>(nodes_.size()) - 1;
}

int UnstructuredMesh2D::add_cell(const std::vector<int>& nodes) {
    if (nodes.size() < 3) throw std::invalid_argument("cell needs at least three nodes");
    double twice_area = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const int current = nodes[i];
        const int next = nodes[(i + 1) % nodes.size()];
        if (current < 0 || current >= node_count() || next < 0 || next >= node_count()) {
            throw std::out_of_range("cell references an invalid node");
        }
        const auto& a = nodes_[static_cast<std::size_t>(current)];
        const auto& b = nodes_[static_cast<std::size_t>(next)];
        const double cross = a.x * b.y - b.x * a.y;
        twice_area += cross;
        cx += (a.x + b.x) * cross;
        cy += (a.y + b.y) * cross;
    }
    UnstructuredCell2D cell;
    cell.nodes = nodes;
    cell.area = 0.5 * twice_area;
    if (std::abs(cell.area) < 1e-30) throw std::invalid_argument("cell has zero area");
    cell.center_x = cx / (6.0 * cell.area);
    cell.center_y = cy / (6.0 * cell.area);
    cell.area = std::abs(cell.area);
    cells_.push_back(std::move(cell));
    return static_cast<int>(cells_.size()) - 1;
}

const Node2D& UnstructuredMesh2D::node(int id) const {
    if (id < 0 || id >= node_count()) throw std::out_of_range("node id outside range");
    return nodes_[static_cast<std::size_t>(id)];
}

const UnstructuredCell2D& UnstructuredMesh2D::cell(int id) const {
    if (id < 0 || id >= cell_count()) throw std::out_of_range("cell id outside range");
    return cells_[static_cast<std::size_t>(id)];
}

double UnstructuredMesh2D::cell_area(int id) const { return cell(id).area; }
double UnstructuredMesh2D::cell_center_x(int id) const { return cell(id).center_x; }
double UnstructuredMesh2D::cell_center_y(int id) const { return cell(id).center_y; }

}  // namespace cfdforge::algorithms
