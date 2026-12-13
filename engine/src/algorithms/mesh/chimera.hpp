#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct ChimeraBlock2D {
    StructuredMesh2D mesh;
    std::vector<double> active;  // 1 = solve/interpolate, 0 = hole
    std::vector<double> field;   // cell-centred scalar
    double offset_x = 0.0;       // component origin in background coordinates
    double offset_y = 0.0;
};

struct ChimeraResult {
    std::vector<double> field;
    int interpolated_cells = 0;
    int background_cells = 0;
};

// Overlays an active component block onto a background block. Cells covered
// by an active component cell receive the component field; holes fall back to
// the background field. This is the reference donor/overlay step, not a
// transient multi-body Chimera life-cycle manager.
ChimeraResult assemble_chimera(const ChimeraBlock2D& background,
                               const ChimeraBlock2D& component);

// Advances a component by (vx,vy)*dt and re-assembles the overlay. This is the
// reference moving-body overset update; hole cutting is re-applied by the
// caller when the body geometry changes.
ChimeraResult advance_chimera(const ChimeraBlock2D& background,
                              ChimeraBlock2D& component,
                              double vx, double vy, double dt);

ChimeraResult assemble_chimera_blocks(const ChimeraBlock2D& background,
                                      const std::vector<ChimeraBlock2D>& components);

// Rebuilds the component hole mask from a body position expressed in
// background coordinates.
void update_circular_hole(ChimeraBlock2D& component,
                          double body_x, double body_y, double radius);

}  // namespace cfdforge::algorithms
