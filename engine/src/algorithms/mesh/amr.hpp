#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

// Cell-based refinement marker from a scalar error indicator.
std::vector<int> mark_refinement(const std::vector<double>& indicator, double threshold);

// Enforces a 2:1 refinement-level jump limit on a structured grid.
std::vector<int> balance_refinement(std::vector<int> levels, int nx, int ny);

// Central-difference gradient magnitude used as a refinement indicator.
std::vector<double> gradient_refinement_indicator(const StructuredMesh2D& mesh,
                                                  const std::vector<double>& field);

}  // namespace cfdforge::algorithms

namespace cfdforge::algorithms {

std::vector<double> bilinear_prolongate(const std::vector<double>& coarse,
                                        int coarse_nx, int coarse_ny,
                                        int fine_nx, int fine_ny);

std::vector<double> restrict_average(const std::vector<double>& fine,
                                     int fine_nx, int fine_ny,
                                     int coarse_nx, int coarse_ny);

}  // namespace cfdforge::algorithms
