#include <cmath>

#include "algorithms/mesh/refine.hpp"

using namespace cfdforge::algorithms;

int main() {
    StructuredBlock2D block{"main", 8, 4, 0.0, 0.0, 0.1, 0.2};
    const auto quality = block_quality(block);
    if (std::abs(quality.maximum_aspect_ratio - 2.0) > 1e-12) return 1;
    if (!quality.acceptable) return 2;

    const auto refined = refine_block(block, 2);
    if (refined.nx != 16 || refined.ny != 8) return 3;
    if (std::abs(refined.dx - 0.05) > 1e-12 || std::abs(refined.dy - 0.1) > 1e-12) return 4;

    const auto repaired = repair_aspect_ratio({"wide", 8, 4, 0.0, 0.0, 0.2, 0.1}, 1.5);
    if (block_quality(repaired, 1.5).maximum_aspect_ratio > 1.5) return 7;

    MultiBlockMesh2D multi;
    multi.add_block(block);
    const auto multi_quality = multiblock_quality(multi);
    if (multi_quality.blocks != 1 || !multi_quality.acceptable) return 8;

    const auto coarse = coarsen_block(refined, 2);
    if (coarse.nx != block.nx || coarse.ny != block.ny) return 5;
    if (std::abs(coarse.dx - block.dx) > 1e-12) return 6;
    return 0;
}
