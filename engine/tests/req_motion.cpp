#include <cmath>
#include <vector>

#include "algorithms/mesh/amr.hpp"
#include "algorithms/mesh/motion.hpp"

using namespace cfdforge::algorithms;

int main() {
    SixDOFState state;
    state.mass = 2.0;
    state.inertia = 2.0;
    const auto moved = integrate_six_dof(state, 4.0, 0.0, 0.0, 0.0, 0.0, 2.0, 0.1);
    if (std::abs(moved.vx - 0.2) > 1e-12) return 1;
    if (std::abs(moved.x - 0.02) > 1e-12) return 2;
    if (std::abs(moved.wz - 0.1) > 1e-12) return 3;
    if (std::abs(moved.yaw - 0.01) > 1e-12) return 4;

    if (std::abs(immersed_boundary_force(1.0, 1.0, 10.0, 0.1)) > 1e-12) return 5;
    if (immersed_boundary_force(1.0, 0.0, 10.0, 0.1) >= 0.0) return 6;

    std::vector<int> levels(5 * 5, 0);
    levels[12] = 2;
    const auto balanced = balance_refinement(levels, 5, 5);
    if (balanced[12] != 2) return 7;
    if (balanced[7] != 1 || balanced[11] != 1 || balanced[13] != 1 || balanced[17] != 1) return 8;
    if (balanced[0] != 0) return 9;
    return 0;
}
