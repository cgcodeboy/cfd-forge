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

StructuredBlock2D repair_aspect_ratio(const StructuredBlock2D& block, double maximum_aspect_ratio) {
    if (!(maximum_aspect_ratio >= 1.0)) throw std::invalid_argument("maximum aspect ratio must be at least 1");
    StructuredBlock2D repaired = block;
    int guard = 0;
    while (block_quality(repaired, maximum_aspect_ratio).maximum_aspect_ratio > maximum_aspect_ratio &&
           guard < 20) {
        if (repaired.dx >= repaired.dy) {
            repaired.nx *= 2;
            repaired.dx *= 0.5;
        } else {
            repaired.ny *= 2;
            repaired.dy *= 0.5;
        }
        ++guard;
    }
    return repaired;
}

MultiBlockQuality multiblock_quality(const MultiBlockMesh2D& mesh, double maximum_aspect_ratio) {
    MultiBlockQuality quality;
    quality.blocks = mesh.block_count();
    if (mesh.blocks().empty()) return quality;
    quality.minimum_aspect_ratio = 1e30;
    quality.maximum_aspect_ratio = 0.0;
    for (const auto& block : mesh.blocks()) {
        const auto block_quality_value = block_quality(block, maximum_aspect_ratio);
        quality.minimum_aspect_ratio = std::min(quality.minimum_aspect_ratio, block_quality_value.minimum_aspect_ratio);
        quality.maximum_aspect_ratio = std::max(quality.maximum_aspect_ratio, block_quality_value.maximum_aspect_ratio);
        quality.acceptable = quality.acceptable && block_quality_value.acceptable;
    }
    return quality;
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
