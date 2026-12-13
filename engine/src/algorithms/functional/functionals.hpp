#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

enum class BoundarySide {
    West,
    East,
    South,
    North,
};

struct Force2D {
    double x = 0.0;
    double y = 0.0;
};

// Integrated pressure force on one boundary side.
Force2D pressure_force(const StructuredMesh2D& mesh,
                       const std::vector<double>& pressure,
                       BoundarySide side);

// Net pressure force over all four sides.
Force2D net_pressure_force(const StructuredMesh2D& mesh,
                           const std::vector<double>& pressure);

// Integrated mass flux through one boundary side.
double mass_flow(const StructuredMesh2D& mesh,
                 const std::vector<double>& density,
                 const std::vector<double>& u,
                 const std::vector<double>& v,
                 BoundarySide side);

// Aerodynamic force coefficient: C = F / (0.5 rho U^2 A).
double force_coefficient(double force, double density, double velocity,
                         double reference_area);

// Heat flow through one boundary side using the cell-centred temperature.
double heat_flow(const StructuredMesh2D& mesh,
                 const std::vector<double>& conductivity,
                 const std::vector<double>& temperature,
                 BoundarySide side);

}  // namespace cfdforge::algorithms
