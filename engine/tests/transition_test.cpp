#include "algorithms/turbulence/transition.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto laminar = transition_diagnostics(100.0);
    if (laminar.intermittency != 0.0) return 1;
    const auto turbulent = transition_diagnostics(300.0);
    if (turbulent.intermittency <= 0.0 || turbulent.intermittency > 1.0) return 2;
    if (transition_production_factor(0.5) <= 0.0) return 3;
    return 0;
}
