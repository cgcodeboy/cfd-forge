#pragma once

#include "algorithms/mesh/block_mesh.hpp"

namespace cfdforge::algorithms {

struct BlockQuality {
    double minimum_aspect_ratio = 1.0;
    double maximum_aspect_ratio = 1.0;
    double cell_volume = 0.0;
    bool acceptable = true;
};

// Returns mesh quality metrics for a structured block.
BlockQuality block_quality(const StructuredBlock2D& block, double maximum_aspect_ratio = 5.0);

// Uniformly refines a block by an integer factor, preserving its extents.
StructuredBlock2D refine_block(const StructuredBlock2D& block, int factor);

// Uniformly coarsens a block by an integer factor; counts must be divisible.
StructuredBlock2D coarsen_block(const StructuredBlock2D& block, int factor);

}  // namespace cfdforge::algorithms
