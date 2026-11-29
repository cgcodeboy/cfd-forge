#pragma once

#include <algorithm>
#include <cmath>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct MeshQuality {
    double aspect_ratio = 1.0;
    double skewness = 0.0;
    double non_orthogonality_degrees = 0.0;
};

inline MeshQuality structured_quality(const StructuredMesh2D& mesh) {
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double aspect = std::max(dx, dy) / std::max(1e-30, std::min(dx, dy));
    // Cartesian cells are orthogonal; skewness is zero by construction.
    return {aspect, 0.0, 0.0};
}

struct RigidBodyState {
    double angle = 0.0;
    double x = 0.0;
    double y = 0.0;
    double u = 0.0;
    double v = 0.0;
    double omega = 0.0;
};

inline RigidBodyState advance_rigid_body(const RigidBodyState& state, double dt) {
    RigidBodyState next = state;
    next.x += dt * state.u;
    next.y += dt * state.v;
    next.angle += dt * state.omega;
    return next;
}

}  // namespace cfdforge::algorithms
