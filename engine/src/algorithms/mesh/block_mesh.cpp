#include "algorithms/mesh/block_mesh.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

void MultiBlockMesh2D::add_block(StructuredBlock2D block) {
    if (block.nx < 1 || block.ny < 1) throw std::invalid_argument("block must have at least one cell");
    if (block.dx <= 0.0 || block.dy <= 0.0) throw std::invalid_argument("block spacing must be positive");
    if (block.name.empty()) block.name = "block" + std::to_string(blocks_.size());
    for (const auto& existing : blocks_) {
        if (existing.name == block.name) throw std::invalid_argument("duplicate block name: " + block.name);
    }
    offsets_.push_back(total_cells());
    blocks_.push_back(std::move(block));
}

int MultiBlockMesh2D::total_cells() const {
    int total = 0;
    for (const auto& block : blocks_) total += block.nx * block.ny;
    return total;
}

int MultiBlockMesh2D::block_offset(int block) const {
    if (block < 0 || block >= block_count()) throw std::out_of_range("block index outside range");
    return offsets_[static_cast<std::size_t>(block)];
}

int MultiBlockMesh2D::block_of_cell(int global_cell) const {
    if (global_cell < 0 || global_cell >= total_cells()) throw std::out_of_range("global cell outside range");
    for (int block = block_count() - 1; block >= 0; --block) {
        if (global_cell >= offsets_[static_cast<std::size_t>(block)]) return block;
    }
    return 0;
}

int MultiBlockMesh2D::local_cell(int global_cell) const {
    const int block = block_of_cell(global_cell);
    return global_cell - offsets_[static_cast<std::size_t>(block)];
}

int MultiBlockMesh2D::global_cell(int block, int local_cell) const {
    if (block < 0 || block >= block_count()) throw std::out_of_range("block index outside range");
    const auto& b = blocks_[static_cast<std::size_t>(block)];
    if (local_cell < 0 || local_cell >= b.nx * b.ny) throw std::out_of_range("local cell outside range");
    return offsets_[static_cast<std::size_t>(block)] + local_cell;
}

double MultiBlockMesh2D::x_center(int block, int i) const {
    const auto& b = blocks_[static_cast<std::size_t>(block)];
    return b.x0 + (static_cast<double>(i) + 0.5) * b.dx;
}

double MultiBlockMesh2D::y_center(int block, int j) const {
    const auto& b = blocks_[static_cast<std::size_t>(block)];
    return b.y0 + (static_cast<double>(j) + 0.5) * b.dy;
}

std::vector<double> boundary_layer_spacing(int count, double first_height, double ratio) {
    if (count < 1) throw std::invalid_argument("boundary layer count must be positive");
    if (!(first_height > 0.0)) throw std::invalid_argument("first layer height must be positive");
    if (!(ratio > 0.0)) throw std::invalid_argument("growth ratio must be positive");
    std::vector<double> heights(static_cast<std::size_t>(count), 0.0);
    double current = first_height;
    for (int i = 0; i < count; ++i) {
        heights[static_cast<std::size_t>(i)] = current;
        current *= ratio;
    }
    std::vector<double> coordinates(static_cast<std::size_t>(count + 1), 0.0);
    for (int i = 0; i < count; ++i) {
        coordinates[static_cast<std::size_t>(i + 1)] =
            coordinates[static_cast<std::size_t>(i)] + heights[static_cast<std::size_t>(i)];
    }
    return coordinates;
}

}  // namespace cfdforge::algorithms
