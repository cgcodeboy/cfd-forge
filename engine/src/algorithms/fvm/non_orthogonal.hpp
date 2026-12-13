#pragma once

namespace cfdforge::algorithms {

struct FaceGeometry {
    double area = 1.0;
    double normal_x = 1.0;
    double normal_y = 0.0;
    double distance = 1.0;
    double direction_x = 1.0;  // unit vector from P to N
    double direction_y = 0.0;
};

// Orthogonal plus deferred non-orthogonal diffusive flux:
// gamma A (phi_N - phi_P)/d + gamma A grad(phi) . (n - (n.d_hat) d_hat).
double non_orthogonal_diffusive_flux(double gamma, const FaceGeometry& face,
                                     double phi_p, double phi_n,
                                     double grad_x, double grad_y);

}  // namespace cfdforge::algorithms
