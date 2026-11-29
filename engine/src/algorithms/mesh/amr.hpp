#pragma once

#include <vector>

namespace cfdforge::algorithms {

// Cell-based refinement marker from a scalar error indicator.
std::vector<int> mark_refinement(const std::vector<double>& indicator, double threshold);

}  // namespace cfdforge::algorithms

namespace cfdforge::algorithms {

std::vector<double> bilinear_prolongate(const std::vector<double>& coarse,
                                        int coarse_nx, int coarse_ny,
                                        int fine_nx, int fine_ny);

std::vector<double> restrict_average(const std::vector<double>& fine,
                                     int fine_nx, int fine_ny,
                                     int coarse_nx, int coarse_ny);

}  // namespace cfdforge::algorithms
