#include "algorithms/verification/vv.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

ConvergenceStudy convergence_study(double coarse, double medium, double fine, double ratio) {
    if (ratio <= 1.0) throw std::invalid_argument("refinement ratio must exceed 1");
    const double denominator = std::log(ratio);
    const double order = (std::abs(coarse - medium) > 0.0 && std::abs(medium - fine) > 0.0)
        ? std::log(std::abs((coarse - medium) / (medium - fine))) / denominator
        : 0.0;
    const double richardson = fine + (fine - medium) / (std::pow(ratio, order) - 1.0);
    const double relative_error = std::abs((fine - medium) / std::max(std::abs(fine), 1e-30));
    const double gci = 1.25 * relative_error / std::max(std::pow(ratio, order) - 1.0, 1e-12) * 100.0;
    return {order, richardson, gci};
}

double mms_diffusion_source(double x, double conductivity) {
    const double pi = 3.14159265358979323846;
    // -d/dx(k dT/dx) = k pi^2 sin(pi x) for T=sin(pi x).
    return conductivity * pi * pi * std::sin(pi * x);
}

}  // namespace cfdforge::algorithms
