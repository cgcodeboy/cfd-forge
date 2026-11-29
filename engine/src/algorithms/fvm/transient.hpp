#pragma once

#include <stdexcept>

namespace cfdforge::algorithms {

enum class TimeScheme {
    Euler,
    BDF2,
    CrankNicolson,
};

struct TimeCoefficients {
    double current = 0.0;
    double old = 0.0;
    double older = 0.0;
};

inline TimeCoefficients time_coefficients(TimeScheme scheme, double dt) {
    if (!(dt > 0.0)) throw std::invalid_argument("dt must be positive");
    switch (scheme) {
        case TimeScheme::Euler:
            return {1.0 / dt, -1.0 / dt, 0.0};
        case TimeScheme::BDF2:
            return {1.5 / dt, -2.0 / dt, 0.5 / dt};
        case TimeScheme::CrankNicolson:
            return {0.5 / dt, -0.5 / dt, 0.0};
    }
    return {};
}

}  // namespace cfdforge::algorithms
