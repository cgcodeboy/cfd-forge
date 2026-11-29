#pragma once

#include <vector>

namespace cfdforge::algorithms {

// Cell-based refinement marker from a scalar error indicator.
std::vector<int> mark_refinement(const std::vector<double>& indicator, double threshold);

}  // namespace cfdforge::algorithms
