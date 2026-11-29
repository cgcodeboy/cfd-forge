#pragma once

namespace cfdforge::algorithms {

enum class BoundaryType {
    Dirichlet,
    Neumann,
    Robin,
    Symmetry,
    Inlet,
    Outlet,
    Wall,
};

struct BoundarySpec {
    BoundaryType type = BoundaryType::Symmetry;
    double value = 0.0;
    double coefficient = 0.0;  // Robin heat-transfer coefficient
};

struct BoundarySet {
    BoundarySpec west;
    BoundarySpec east;
    BoundarySpec south;
    BoundarySpec north;

    static BoundarySet all_symmetry() { return {}; }
};

}  // namespace cfdforge::algorithms
