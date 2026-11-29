#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

// Schiller-Naumann drag coefficient for a sphere.
inline double schiller_naumann_cd(double reynolds) {
    if (reynolds < 1e-6) return 24.0 / 1e-6;
    if (reynolds < 1000.0) return 24.0 / reynolds * (1.0 + 0.15 * std::pow(reynolds, 0.687));
    return 0.44;
}

// Drag force magnitude on a particle (N).
inline double particle_drag_force(double rho_continuous, double diameter, double velocity_slip,
                                  double reynolds) {
    const double area = 3.14159265358979323846 * diameter * diameter * 0.25;
    return 0.5 * schiller_naumann_cd(reynolds) * rho_continuous * area *
           std::abs(velocity_slip) * velocity_slip;
}

struct Particle {
    double x = 0.0;
    double y = 0.0;
    double u = 0.0;
    double v = 0.0;
    double diameter = 1e-4;
    double density = 1000.0;
};

// Semi-implicit spherical particle update with linear drag.
inline Particle advance_particle(const Particle& particle, double u_fluid, double v_fluid,
                                 double rho_fluid, double mu_fluid, double dt) {
    const double du = particle.u - u_fluid;
    const double dv = particle.v - v_fluid;
    const double slip = std::sqrt(du * du + dv * dv);
    const double re = rho_fluid * slip * particle.diameter / std::max(mu_fluid, 1e-30);
    const double cd = schiller_naumann_cd(re);
    const double area = 3.14159265358979323846 * particle.diameter * particle.diameter * 0.25;
    const double mass = particle.density * 3.14159265358979323846 *
                        particle.diameter * particle.diameter * particle.diameter / 6.0;
    const double coefficient = 0.5 * cd * rho_fluid * area * slip / std::max(mass, 1e-30);
    const double relaxation = std::max(1e-12, 1.0 + coefficient * dt);
    Particle next = particle;
    next.u = (particle.u + dt * coefficient * u_fluid) / relaxation;
    next.v = (particle.v + dt * coefficient * v_fluid) / relaxation;
    next.x = particle.x + dt * next.u;
    next.y = particle.y + dt * next.v;
    return next;
}

// Continuum surface force (CSF) surface-tension acceleration in 2D.
struct SurfaceTensionForce {
    double x = 0.0;
    double y = 0.0;
};

inline SurfaceTensionForce csf_surface_tension(const std::vector<double>& alpha,
                                               const StructuredMesh2D& mesh, int i, int j,
                                               double sigma) {
    const int p = mesh.index(i, j);
    const auto at = [&](int ii, int jj) {
        return alpha[static_cast<std::size_t>(mesh.index(
            std::clamp(ii, 0, mesh.nx - 1), std::clamp(jj, 0, mesh.ny - 1)))];
    };
    const double nx = (at(i + 1, j) - at(i - 1, j)) / (2.0 * mesh.dx());
    const double ny = (at(i, j + 1) - at(i, j - 1)) / (2.0 * mesh.dy());
    const double curvature = (at(i + 1, j) + at(i - 1, j) + at(i, j + 1) + at(i, j - 1) -
                              4.0 * alpha[static_cast<std::size_t>(p)]) /
                             (mesh.dx() * mesh.dy());
    // The gradient of alpha is the interface normal; the force is sigma*kappa*n.
    return {sigma * curvature * nx, sigma * curvature * ny};
}

// Mixture density from volume fractions.
inline double mixture_density(double alpha, double rho_dispersed, double rho_continuous) {
    return alpha * rho_dispersed + (1.0 - alpha) * rho_continuous;
}

// Droplet evaporation mass flow: m_dot = h_m A (Y_surface - Y_infinity).
inline double evaporation_rate(double area, double mass_transfer_coefficient,
                               double surface_vapor_mass_fraction,
                               double ambient_vapor_mass_fraction) {
    return mass_transfer_coefficient * area *
           (surface_vapor_mass_fraction - ambient_vapor_mass_fraction);
}

// Kelvin-Helmholtz/Rayleigh-Taylor breakup time scale (reference form).
inline double breakup_time(double diameter, double density_dispersed, double density_continuous,
                           double surface_tension, double slip_velocity) {
    const double weber = density_continuous * slip_velocity * slip_velocity * diameter /
                         std::max(surface_tension, 1e-30);
    if (weber <= 0.0) return 1e30;
    return 0.5 * diameter / std::max(slip_velocity, 1e-30) *
           std::sqrt(std::max(density_dispersed / std::max(density_continuous, 1e-30), 1e-12));
}

}  // namespace cfdforge::algorithms
