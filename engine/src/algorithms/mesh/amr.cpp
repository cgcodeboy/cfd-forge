#include "algorithms/mesh/amr.hpp"

#include <cmath>

namespace cfdforge::algorithms {

std::vector<int> mark_refinement(const std::vector<double>& indicator, double threshold) {
    std::vector<int> marked;
    for (std::size_t i = 0; i < indicator.size(); ++i) {
        if (std::abs(indicator[i]) >= threshold) marked.push_back(static_cast<int>(i));
    }
    return marked;
}

}  // namespace cfdforge::algorithms
