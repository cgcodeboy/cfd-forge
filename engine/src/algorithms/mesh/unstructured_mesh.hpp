#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct Node2D {
    double x = 0.0;
    double y = 0.0;
};

struct UnstructuredCell2D {
    std::vector<int> nodes;
    double area = 0.0;
    double center_x = 0.0;
    double center_y = 0.0;
};

class UnstructuredMesh2D;

struct UnstructuredQuality {
    double minimum_area = 0.0;
    double maximum_area = 0.0;
    double maximum_edge_ratio = 1.0;
    bool acceptable = true;
};

// Quality summary for a polygon mesh. Edge ratio is max edge / min edge.
UnstructuredQuality unstructured_quality(const UnstructuredMesh2D& mesh);

// Minimal 2D unstructured mesh: nodes plus polygon cells. Faces are implicit
// in the cell node lists; this is a reference container, not a full topology
// engine yet.
class UnstructuredMesh2D {
public:
    int add_node(double x, double y);
    int add_cell(const std::vector<int>& nodes);

    int node_count() const { return static_cast<int>(nodes_.size()); }
    int cell_count() const { return static_cast<int>(cells_.size()); }
    const Node2D& node(int id) const;
    const UnstructuredCell2D& cell(int id) const;

    double cell_area(int id) const;
    double cell_center_x(int id) const;
    double cell_center_y(int id) const;

private:
    std::vector<Node2D> nodes_;
    std::vector<UnstructuredCell2D> cells_;
};

}  // namespace cfdforge::algorithms
