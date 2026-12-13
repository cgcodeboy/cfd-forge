#pragma once

#include <string>
#include <vector>

namespace cfdforge::algorithms {

struct StructuredBlock2D {
    std::string name;
    int nx = 0;
    int ny = 0;
    double x0 = 0.0;
    double y0 = 0.0;
    double dx = 1.0;
    double dy = 1.0;
};

// Multi-block structured mesh with a stable global cell offset per block.
class MultiBlockMesh2D {
public:
    void add_block(StructuredBlock2D block);
    const std::vector<StructuredBlock2D>& blocks() const { return blocks_; }
    int block_count() const { return static_cast<int>(blocks_.size()); }
    int total_cells() const;

    int block_offset(int block) const;
    int block_of_cell(int global_cell) const;
    int local_cell(int global_cell) const;
    int global_cell(int block, int local_cell) const;

    double x_center(int block, int i) const;
    double y_center(int block, int j) const;

private:
    std::vector<StructuredBlock2D> blocks_;
    std::vector<int> offsets_;
};

// Generates ny+1 geometric or linear spacing values for a boundary layer.
std::vector<double> boundary_layer_spacing(int count, double first_height, double ratio);

}  // namespace cfdforge::algorithms
