#pragma once

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

inline double safe(double value, double fallback = 1e-12) {
    return std::abs(value) < 1e-30 ? fallback : value;
}

// k-epsilon eddy viscosity: mu_t = rho C_mu k^2 / epsilon.
inline double k_epsilon_mu_t(double rho, double k, double epsilon, double c_mu = 0.09) {
    return rho * c_mu * k * k / std::max(epsilon, 1e-30);
}

// Spalart-Allmaras production/destruction source terms for nu_tilde.
struct SpalartAllmarasSource {
    double production = 0.0;
    double destruction = 0.0;
    double eddy_viscosity = 0.0;
};

inline SpalartAllmarasSource spalart_allmaras_source(
    double rho, double nu, double nu_tilde, double strain, double wall_distance,
    double cb1 = 0.1355, double cw1 = 3.239, double kappa = 0.41) {
    const double chi = nu_tilde / std::max(nu, 1e-30);
    const double chi3 = chi * chi * chi;
    const double fv1 = chi3 / (chi3 + 7.1 * 7.1 * 7.1);
    const double fv2 = 1.0 - chi / (1.0 + chi * fv1);
    const double production = cb1 * strain * nu_tilde * (1.0 - fv2);
    const double destruction = cw1 * (nu_tilde / std::max(wall_distance, 1e-12)) *
                               (nu_tilde / std::max(wall_distance, 1e-12));
    return {production, destruction, nu_tilde * fv1};
}

// Menter SST blending and eddy viscosity. Only the algebraic/diagnostic part
// is returned here; the k and omega transport equations are assembled by the
// caller through the scalar transport module.
struct SSTResult {
    double f1 = 0.0;
    double f2 = 0.0;
    double mu_t = 0.0;
    double production = 0.0;
};

inline SSTResult sst_diagnostics(
    double rho, double mu, double k, double omega, double strain, double wall_distance,
    double cross_diffusion = 1e-10, double a1 = 0.31, double beta_star = 0.09,
    double sigma_omega2 = 0.856) {
    k = std::max(k, 1e-16);
    omega = std::max(omega, 1e-16);
    const double d = std::max(wall_distance, 1e-12);
    const double arg1_first = std::max(
        std::sqrt(k) / (beta_star * omega * d),
        500.0 * mu / (rho * d * d * omega));
    const double arg1_second = 4.0 * rho * k /
        (sigma_omega2 * std::max(cross_diffusion, 1e-30) * d * d);
    const double arg1 = std::min(arg1_first, arg1_second);
    const double f1 = std::tanh(std::pow(arg1, 4.0));
    const double arg2 = std::max(2.0 * std::sqrt(k) / (beta_star * omega * d),
                                 500.0 * mu / (rho * d * d * omega));
    const double f2 = std::tanh(arg2 * arg2);
    const double mu_t = rho * a1 * k / std::max(a1 * omega, strain * f2);
    return {f1, f2, mu_t, mu_t * strain * strain};
}

// Smagorinsky LES: mu_t = rho (Cs Delta)^2 |S|.
inline double smagorinsky_mu_t(double rho, double delta, double strain_rate, double cs = 0.17) {
    const double length = cs * delta;
    return rho * length * length * std::abs(strain_rate);
}

// WALE LES: mu_t = rho (Cw Delta)^2 (Sd:Sd)^(3/2) /
//                    ((S:S)^(5/2) + (Sd:Sd)^(5/4)).
inline double wale_mu_t(double rho, double delta, double strain_norm, double traceless_strain_norm,
                        double cw = 0.325) {
    const double sd = std::max(traceless_strain_norm, 1e-30);
    const double s = std::max(strain_norm, 1e-30);
    const double numerator = rho * cw * cw * delta * delta * std::pow(sd, 1.5);
    const double denominator = std::pow(s, 2.5) + std::pow(sd, 1.25);
    return numerator / std::max(denominator, 1e-30);
}

// Logarithmic wall function; returns u+ from y+.
inline double wall_function_u_plus(double y_plus, double kappa = 0.41, double b = 5.2) {
    return y_plus < 11.6 ? y_plus : std::log(std::max(y_plus, 1e-12)) / kappa + b;
}

// Van Driest damping for the mixing length near a wall.
inline double van_driest_damping(double y_plus, double a_plus = 26.0) {
    return 1.0 - std::exp(-y_plus / a_plus);
}

struct TwoEquationSources {
    double k_production = 0.0;
    double k_destruction = 0.0;
    double epsilon_production = 0.0;
    double epsilon_destruction = 0.0;
};

inline TwoEquationSources k_epsilon_sources(double rho, double k, double epsilon,
                                            double production,
                                            double c1 = 1.44, double c2 = 1.92,
                                            double sigma_k = 1.0) {
    (void)sigma_k;
    const double destruction = rho * epsilon;
    const double epsilon_production = c1 * (epsilon / std::max(k, 1e-16)) * production;
    const double epsilon_destruction = c2 * rho * epsilon * epsilon / std::max(k, 1e-16);
    return {production, destruction, epsilon_production, epsilon_destruction};
}

// DES length-scale switch between RANS and LES.
inline double des_length_scale(double c_des, double delta, double k, double epsilon) {
    const double rans = std::sqrt(std::max(k, 1e-16)) / std::max(epsilon, 1e-16);
    return std::min(c_des * delta, rans);
}

// Approximate wall shear stress from a log-law wall function.
inline double wall_shear_stress(double rho, double u_tau, double u_plus) {
    return rho * u_tau * u_tau * std::max(u_plus, 1e-12);
}

struct SSTSources {
    double k_production = 0.0;
    double k_destruction = 0.0;
    double omega_production = 0.0;
    double omega_destruction = 0.0;
    double cross_diffusion = 0.0;
};

// k and omega source terms with the standard SST blending constants. The
// cross-diffusion term is linearised through the supplied scalar.
inline SSTSources sst_sources(double rho, double mu, double k, double omega,
                              double strain, double wall_distance,
                              double cross_diffusion_scalar,
                              double a1 = 0.31, double beta_star = 0.09) {
    const auto diagnostics = sst_diagnostics(rho, mu, k, omega, strain, wall_distance,
                                              1e-10, a1, beta_star);
    const double f1 = diagnostics.f1;
    const double beta = f1 * 0.075 + (1.0 - f1) * 0.0828;
    const double gamma = f1 * (5.0 / 9.0) + (1.0 - f1) * 0.44;
    const double sigma_omega2 = 0.856;
    const double k_production = std::min(diagnostics.production,
                                         10.0 * beta_star * rho * k * omega);
    const double k_destruction = beta_star * rho * k * omega;
    const double omega_production = gamma * rho * strain * strain;
    const double omega_destruction = beta * rho * omega * omega;
    const double cross = (1.0 - f1) * 2.0 * rho * sigma_omega2 / std::max(omega, 1e-16) *
                         cross_diffusion_scalar;
    return {k_production, k_destruction, omega_production, omega_destruction, cross};
}

}  // namespace cfdforge::algorithms
