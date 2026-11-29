#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct ConvergenceStudy {
    double observed_order = 0.0;
    double richardson_value = 0.0;
    double gci_fine_percent = 0.0;
};

// Three-grid convergence study with constant refinement ratio.
ConvergenceStudy convergence_study(double coarse, double medium, double fine, double ratio);

// Method of manufactured solutions helper for a 1D diffusion operator:
// returns the source required for T(x)=sin(pi x).
double mms_diffusion_source(double x, double conductivity);

}  // namespace cfdforge::algorithms
