#include "algorithms/mesh/motion.hpp"

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

SixDOFState integrate_six_dof(const SixDOFState& state, double fx, double fy, double fz,
                              double tx, double ty, double tz, double dt) {
    const double mass = std::max(state.mass, 1e-12);
    const double inertia = std::max(state.inertia, 1e-12);
    SixDOFState next = state;
    next.vx += dt * fx / mass;
    next.vy += dt * fy / mass;
    next.vz += dt * fz / mass;
    next.wx += dt * tx / inertia;
    next.wy += dt * ty / inertia;
    next.wz += dt * tz / inertia;
    next.x += dt * next.vx;
    next.y += dt * next.vy;
    next.z += dt * next.vz;
    next.roll += dt * next.wx;
    next.pitch += dt * next.wy;
    next.yaw += dt * next.wz;
    return next;
}

double immersed_boundary_force(double velocity, double target_velocity,
                               double penalty, double dt) {
    return penalty * (target_velocity - velocity) / std::max(dt, 1e-12);
}

}  // namespace cfdforge::algorithms
