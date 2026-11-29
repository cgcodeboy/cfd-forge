#pragma once

namespace cfdforge::algorithms {

struct SixDOFState {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double vx = 0.0;
    double vy = 0.0;
    double vz = 0.0;
    double roll = 0.0;
    double pitch = 0.0;
    double yaw = 0.0;
    double wx = 0.0;
    double wy = 0.0;
    double wz = 0.0;
    double mass = 1.0;
    double inertia = 1.0;
};

// Explicit rigid-body 6DOF update driven by force and torque.
SixDOFState integrate_six_dof(const SixDOFState& state, double fx, double fy, double fz,
                              double tx, double ty, double tz, double dt);

// Penalty force for an immersed boundary target velocity.
double immersed_boundary_force(double velocity, double target_velocity,
                               double penalty, double dt);

}  // namespace cfdforge::algorithms
