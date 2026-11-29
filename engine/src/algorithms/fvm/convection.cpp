#include "algorithms/fvm/convection.hpp"

#include <cmath>

namespace cfdforge::algorithms {

std::vector<FaceCoefficient> convection_face_value(
    const std::vector<double>& phi,
    int p,
    int d,
    int u,
    int uu,
    double mass_flux,
    ConvectionScheme scheme,
    LimiterKind limiter) {
    const bool positive = mass_flux >= 0.0;
    const int up = positive ? p : d;
    const int down = positive ? d : p;
    const int far = positive ? u : uu;
    if (up == down) return {{up, 1.0}};

    switch (scheme) {
        case ConvectionScheme::Upwind:
            return {{up, 1.0}};
        case ConvectionScheme::Central:
            return {{up, 0.5}, {down, 0.5}};
        case ConvectionScheme::Quick:
            return {{up, 0.75}, {down, 0.375}, {far, -0.125}};
        case ConvectionScheme::Muscl: {
            const double delta = phi[static_cast<std::size_t>(down)] - phi[static_cast<std::size_t>(up)];
            if (std::abs(delta) < 1e-30) return {{up, 1.0}};
            const double upstream_delta = phi[static_cast<std::size_t>(up)] - phi[static_cast<std::size_t>(far)];
            const double ratio = upstream_delta / delta;
            const double limited = apply_limiter(limiter, ratio);
            return {{up, 1.0 - 0.5 * limited}, {down, 0.5 * limited}};
        }
    }
    return {{up, 1.0}};
}

}  // namespace cfdforge::algorithms
