#pragma once

namespace cfdforge::algorithms {

enum class BoundaryType {
    Dirichlet,
    Neumann,
    Symmetry,
};

struct BoundarySpec {
    BoundaryType type = BoundaryType::Symmetry;
    double value = 0.0;
};

struct BoundarySet {
    BoundarySpec west;
    BoundarySpec east;
    BoundarySpec south;
    BoundarySpec north;

    static BoundarySet all_symmetry() { return {}; }
};

}  // namespace cfdforge::algorithms
