#include "algorithms/mesh/refine.hpp"

#include <algorithm>
#include <stdexcept>

namespace cfdforge::algorithms {

BlockQuality block_quality(const StructuredBlock2D& block, double maximum_aspect_ratio) {
    const double minimum = std::min(block.dx, block.dy);
    const double maximum = std::max(block.dx, block.dy);
    BlockQuality quality;
    quality.minimum_aspect_ratio = minimum / std::max(maximum, 1e-30);
    quality.maximum_aspect_ratio = maximum / std::max(minimum, 1e-30);
    quality.cell_volume = block.dx * block.dy;
    quality.acceptable = quality.maximum_aspect_ratio <= maximum_aspect_ratio;
    return quality;
}

StructuredBlock2D refine_block(const StructuredBlock2D& block, int factor) {
    if (factor < 1) throw std::invalid_argument("refinement factor must be positive");
    StructuredBlock2D refined = block;
    refined.nx = block.nx * factor;
    refined.ny = block.ny * factor;
    refined.dx = block.dx / static_cast<double>(factor);
    refined.dy = block.dy / static_cast<double>(factor);
    return refined;
}

StructuredBlock2D coarsen_block(const StructuredBlock2D& block, int factor) {
    if (factor < 1) throw std::invalid_argument("coarsening factor must be positive");
    if (block.nx % factor != 0 || block.ny % factor != 0) {
        throw std::invalid_argument("block counts must be divisible by coarsening factor");
    }
    StructuredBlock2D coarse = block;
    coarse.nx = block.nx / factor;
    coarse.ny = block.ny / factor;
    coarse.dx = block.dx * static_cast<double>(factor);
    coarse.dy = block.dy * static_cast<double>(factor);
    return coarse;
}

}  // namespace cfdforge::algorithms
