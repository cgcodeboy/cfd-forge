#include <cmath>

#include "algorithms/fvm/non_orthogonal.hpp"

using namespace cfdforge::algorithms;

int main() {
    FaceGeometry orthogonal;
    orthogonal.area = 1.0;
    orthogonal.normal_x = 1.0;
    orthogonal.normal_y = 0.0;
    orthogonal.distance = 0.1;
    if (std::abs(non_orthogonal_diffusive_flux(1.0, orthogonal, 0.0, 1.0, 10.0, 0.0) - 10.0) > 1e-12) return 1;

    FaceGeometry skew;
    skew.area = 2.0;
    skew.normal_x = 0.8;
    skew.normal_y = 0.6;
    skew.distance = 0.1;
    skew.direction_x = 1.0;
    skew.direction_y = 0.0;
    const double flux = non_orthogonal_diffusive_flux(1.0, skew, 0.0, 1.0, 1.0, 0.0);
    if (std::abs(flux - 19.424) > 1e-3) return 2;

    // A gradient parallel to the face normal has no non-orthogonal correction.
    const double aligned = non_orthogonal_diffusive_flux(1.0, skew, 0.0, 1.0, 0.8, 0.6);
    if (std::abs(aligned - 20.0) > 1e-9) return 3;
    return 0;
}
