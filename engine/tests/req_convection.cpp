#include <cmath>
#include <vector>

#include "algorithms/fvm/convection.hpp"

using namespace cfdforge::algorithms;

namespace {
double face_value(const std::vector<double>& phi, ConvectionScheme scheme) {
    const auto coefficients = convection_face_value(phi, 1, 2, 0, 0, 1.0, scheme, LimiterKind::Minmod);
    double value = 0.0;
    for (const auto& coefficient : coefficients) value += coefficient.coefficient * phi[coefficient.index];
    return value;
}
}  // namespace

int main() {
    const std::vector<double> linear = {0.0, 1.0, 2.0, 3.0};
    if (std::abs(face_value(linear, ConvectionScheme::Upwind) - 1.0) > 1e-12) return 1;
    if (std::abs(face_value(linear, ConvectionScheme::Central) - 1.5) > 1e-12) return 2;
    if (std::abs(face_value(linear, ConvectionScheme::Quick) - 1.5) > 1e-12) return 3;
    if (std::abs(face_value(linear, ConvectionScheme::Muscl) - 1.5) > 1e-12) return 4;

    const std::vector<double> uniform = {2.0, 2.0, 2.0, 2.0};
    for (const auto scheme : {ConvectionScheme::Upwind, ConvectionScheme::Central,
                              ConvectionScheme::Quick, ConvectionScheme::Muscl}) {
        if (std::abs(face_value(uniform, scheme) - 2.0) > 1e-12) return 5;
    }
    return 0;
}
