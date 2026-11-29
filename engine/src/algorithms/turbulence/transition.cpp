#include "algorithms/turbulence/transition.hpp"

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

TransitionDiagnostics transition_diagnostics(double momentum_thickness_reynolds,
                                             double critical_reynolds,
                                             double length_scale) {
    const double critical = std::max(critical_reynolds, 1.0);
    const double re = std::max(momentum_thickness_reynolds, 0.0);
    const double transition_width = 80.0;
    const double intermittency = std::clamp((re - critical) / transition_width, 0.0, 1.0);
    return {intermittency, re, std::max(length_scale, 1e-6)};
}

double transition_production_factor(double intermittency) {
    const double gamma = std::clamp(intermittency, 0.0, 1.0);
    return gamma * gamma * gamma;
}

}  // namespace cfdforge::algorithms
