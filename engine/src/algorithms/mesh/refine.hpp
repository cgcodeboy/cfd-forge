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

// Refines the coarse direction until the aspect ratio is at most the target.
StructuredBlock2D repair_aspect_ratio(const StructuredBlock2D& block, double maximum_aspect_ratio);

struct MultiBlockQuality {
    int blocks = 0;
    double minimum_aspect_ratio = 1.0;
    double maximum_aspect_ratio = 1.0;
    bool acceptable = true;
};

MultiBlockQuality multiblock_quality(const MultiBlockMesh2D& mesh, double maximum_aspect_ratio = 5.0);

}  // namespace cfdforge::algorithms
