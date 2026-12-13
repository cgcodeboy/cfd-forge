#include "algorithms/fvm/non_orthogonal.hpp"

#include <cmath>

namespace cfdforge::algorithms {

double non_orthogonal_diffusive_flux(double gamma, const FaceGeometry& face,
                                     double phi_p, double phi_n,
                                     double grad_x, double grad_y) {
    const double length = std::sqrt(face.normal_x * face.normal_x +
                                    face.normal_y * face.normal_y);
    if (length < 1e-30 || face.distance < 1e-30) return 0.0;
    const double nx = face.normal_x / length;
    const double ny = face.normal_y / length;
    const double direction_length = std::sqrt(face.direction_x * face.direction_x +
                                               face.direction_y * face.direction_y);
    const double dx = direction_length > 1e-30 ? face.direction_x / direction_length : nx;
    const double dy = direction_length > 1e-30 ? face.direction_y / direction_length : ny;
    const double projection = grad_x * nx + grad_y * ny;
    const double normal_dot_direction = nx * dx + ny * dy;
    const double correction = gamma * face.area *
        ((grad_x - projection * nx) * (nx - normal_dot_direction * dx) +
         (grad_y - projection * ny) * (ny - normal_dot_direction * dy));
    return gamma * face.area * (phi_n - phi_p) / face.distance + correction;
}

}  // namespace cfdforge::algorithms
