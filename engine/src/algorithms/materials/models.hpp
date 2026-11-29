#pragma once

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

// Power-law non-Newtonian viscosity: mu = K * gamma_dot^(n-1).
inline double power_law_viscosity(double consistency, double index, double shear_rate) {
    return consistency * std::pow(std::max(shear_rate, 1e-12), index - 1.0);
}

// Sutherland's law for air-like dynamic viscosity.
inline double sutherland_viscosity(double temperature, double mu_ref = 1.716e-5,
                                   double t_ref = 273.15, double sutherland = 110.4) {
    const double t = std::max(temperature, 1.0);
    return mu_ref * (t / t_ref) * std::sqrt(t / t_ref) * (t_ref + sutherland) / (t + sutherland);
}

// Darcy-Forchheimer pressure-gradient source: dP/dx = -(mu/K) u - beta rho |u| u.
inline double porous_pressure_gradient(double mu, double permeability, double beta,
                                       double rho, double velocity) {
    return -(mu / std::max(permeability, 1e-30)) * velocity -
           beta * rho * std::abs(velocity) * velocity;
}

// Moving-reference-frame Coriolis source per unit mass for a rotating frame.
struct Vector3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

inline Vector3 coriolis_acceleration(const Vector3& omega, const Vector3& velocity) {
    return {
        -2.0 * (omega.y * velocity.z - omega.z * velocity.y),
        -2.0 * (omega.z * velocity.x - omega.x * velocity.z),
        -2.0 * (omega.x * velocity.y - omega.y * velocity.x),
    };
}

// Centrifugal acceleration in a rotating frame.
inline Vector3 centrifugal_acceleration(const Vector3& omega, const Vector3& position) {
    const double ox = omega.y * position.z - omega.z * position.y;
    const double oy = omega.z * position.x - omega.x * position.z;
    const double oz = omega.x * position.y - omega.y * position.x;
    return {-(omega.y * oz - omega.z * oy), -(omega.z * ox - omega.x * oz),
            -(omega.x * oy - omega.y * ox)};
}

}  // namespace cfdforge::algorithms
