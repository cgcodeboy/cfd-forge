#pragma once

#include <vector>

#include "algorithms/fvm/limiter.hpp"

namespace cfdforge::algorithms {

enum class ConvectionScheme {
    Upwind,
    Central,
    Quick,
    Muscl,
};

struct FaceCoefficient {
    int index = 0;
    double coefficient = 0.0;
};

// Returns coefficients for the face value in terms of the four cells:
// p (current side), d (downstream side), u (upstream side), uu (far upstream).
std::vector<FaceCoefficient> convection_face_value(
    const std::vector<double>& phi,
    int p,
    int d,
    int u,
    int uu,
    double mass_flux,
    ConvectionScheme scheme,
    LimiterKind limiter);

}  // namespace cfdforge::algorithms
