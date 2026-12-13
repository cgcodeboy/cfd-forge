#include <algorithm>
#include <cmath>
#include <vector>

#include "algorithms/combustion/models.hpp"
#include "algorithms/materials/models.hpp"
#include "algorithms/multiphase/two_fluid.hpp"
#include "algorithms/multiphase/vof.hpp"
#include "algorithms/radiation/p1.hpp"
#include "algorithms/radiation/s2s.hpp"
#include "algorithms/turbulence/models.hpp"

using namespace cfdforge::algorithms;

int main() {
    // Non-Newtonian requirement: shear-thinning and Newtonian limits.
    const double shear_thinning_1 = power_law_viscosity(1.0, 0.5, 1.0);
    const double shear_thinning_4 = power_law_viscosity(1.0, 0.5, 4.0);
    if (shear_thinning_4 >= shear_thinning_1) return 1;
    if (std::abs(power_law_viscosity(2.0, 1.0, 10.0) - 2.0) > 1e-12) return 2;

    // Sutherland viscosity must increase with temperature for air.
    if (sutherland_viscosity(400.0) <= sutherland_viscosity(300.0)) return 3;

    // Porous media: pressure gradient opposes flow and is negative.
    if (porous_pressure_gradient(1e-3, 1e-12, 0.0, 1.0, 1.0) >= 0.0) return 4;
    if (porous_pressure_gradient(1e-3, 1e-12, 0.0, 1.0, -1.0) <= 0.0) return 5;

    // Rotating frame: Coriolis force is perpendicular to velocity.
    const Vector3 force = coriolis_acceleration({0.0, 0.0, 1.0}, {1.0, 0.0, 0.0});
    if (std::abs(force.z) > 1e-12 || std::abs(force.y + 2.0) > 1e-12) return 6;

    // Arrhenius rate increases with temperature.
    if (arrhenius_rate(1e6, 1e5, 8.314, 400.0) <= arrhenius_rate(1e6, 1e5, 8.314, 300.0)) return 7;

    // Flamelet lookup: exact endpoints and linear interior interpolation.
    const std::vector<double> z = {0.0, 0.5, 1.0};
    const std::vector<double> values = {0.0, 2.0, 4.0};
    if (flamelet_lookup(z, values, -1.0) != 0.0 || flamelet_lookup(z, values, 2.0) != 4.0) return 8;
    if (std::abs(flamelet_lookup(z, values, 0.25) - 1.0) > 1e-12) return 9;

    // One-step reaction consumes fuel and oxidizer while conserving products.
    const auto burned = consume_fuel({1.0, 1.0, 0.0}, 0.1, 1.0);
    if (std::abs(burned.fuel - 0.9) > 1e-12 || std::abs(burned.oxidizer - 0.9) > 1e-12) return 10;
    if (std::abs(burned.products - 0.1) > 1e-12) return 11;

    // P1 radiation must be linear in blackbody radiance.
    const StructuredMesh2D mesh(8, 8);
    P1Radiation radiation;
    radiation.absorption = 1.0;
    radiation.blackbody_radiance = 1.0;
    const auto p1_one = solve_p1_radiation(mesh, radiation);
    radiation.blackbody_radiance = 2.0;
    const auto p1_two = solve_p1_radiation(mesh, radiation);
    for (std::size_t i = 0; i < p1_one.size(); ++i) {
        if (std::abs(p1_two[i] - 2.0 * p1_one[i]) > 1e-8) return 12;
    }

    // View factor and gray exchange physical limits.
    const double view = parallel_plate_view_factor(1.0, 1.0, 1.0);
    if (view <= 0.0 || view >= 1.0) return 13;
    if (std::abs(view - 0.199825) > 1e-3) return 18;  // standard equal-square view factor
    if (parallel_plate_view_factor(1.0, 1.0, 10.0) >= view) return 14;
    if (std::abs(gray_surface_exchange(0.8, 5.67e-8, 1.0, 500.0, 500.0)) > 1e-12) return 15;

    // VOF: uniform alpha must remain unchanged and bounded.
    std::vector<double> uniform(static_cast<std::size_t>(mesh.cell_count()), 0.3);
    const auto advected = vof_advect(mesh, uniform,
                                     std::vector<double>(uniform.size(), 0.0),
                                     std::vector<double>(uniform.size(), 0.0), 0.01);
    for (double value : advected) {
        if (std::abs(value - 0.3) > 1e-12) return 16;
    }
    // Free-stream preservation: uniform alpha under a divergence-free uniform
    // velocity must not create spurious interfaces.
    std::vector<double> stream_u(uniform.size(), 0.2);
    const auto streaming = vof_advect(mesh, uniform, stream_u,
                                      std::vector<double>(uniform.size(), 0.0), 0.01);
    for (double value : streaming) {
        if (std::abs(value - 0.3) > 1e-10) return 19;
    }

    // Eddy-viscosity scaling: mu_t is proportional to k^2/epsilon.
    const double mu_t_base = k_epsilon_mu_t(1.0, 1.0, 1.0);
    if (std::abs(k_epsilon_mu_t(1.0, 2.0, 1.0) - 4.0 * mu_t_base) > 1e-12) return 20;
    if (std::abs(k_epsilon_mu_t(1.0, 1.0, 2.0) - 0.5 * mu_t_base) > 1e-12) return 21;

    // Smagorinsky scales with length squared and strain magnitude.
    const double les_base = smagorinsky_mu_t(1.0, 1.0, 1.0);
    if (std::abs(smagorinsky_mu_t(1.0, 2.0, 1.0) - 4.0 * les_base) > 1e-12) return 22;
    if (std::abs(smagorinsky_mu_t(1.0, 1.0, 2.0) - 2.0 * les_base) > 1e-12) return 23;

    // DES length scale must switch between RANS and LES without becoming
    // negative or vanishing.
    const double des_small = des_length_scale(0.61, 0.01, 1.0, 10.0);
    const double des_large = des_length_scale(0.61, 10.0, 1.0, 10.0);
    if (des_small <= 0.0 || des_large <= 0.0) return 26;
    if (des_small > des_large + 1e-12) return 27;

    // Wall function must approach the log law for y+ > 30.
    const double u_plus_100 = wall_function_u_plus(100.0);
    const double log_law = std::log(100.0) / 0.41 + 5.2;
    if (std::abs(u_plus_100 - log_law) > 1e-12) return 24;

    // SA source terms must be non-negative and eddy viscosity positive.
    const auto sa = spalart_allmaras_source(1.0, 1.5e-5, 1e-4, 10.0, 0.01);
    if (sa.production < 0.0 || sa.destruction < 0.0 || sa.eddy_viscosity < 0.0) return 25;

    // Two-fluid drag: slip must monotonically decrease.
    TwoFluidState state;
    const double initial_slip = state.continuous_velocity - state.dispersed_velocity;
    for (int i = 0; i < 100; ++i) state = advance_two_fluid(state, 1e-4, {});
    const double final_slip = state.continuous_velocity - state.dispersed_velocity;
    if (final_slip >= initial_slip || final_slip < 0.0) return 17;
    return 0;
}

namespace {
double alpha_sum(const std::vector<double>& values) {
    double sum = 0.0;
    for (double value : values) sum += value;
    return sum;
}
}  // namespace

int test_vof_conservation() {
    const StructuredMesh2D mesh(12, 8);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> alpha(count, 0.0), u(count, 0.2), v(count, 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            alpha[static_cast<std::size_t>(mesh.index(i, j))] = i < mesh.nx / 2 ? 1.0 : 0.0;
        }
    }
    VofOptions options;
    options.closed_boundaries = true;
    const double before = alpha_sum(alpha);
    const auto after = vof_advect(mesh, alpha, u, v, 0.01, options);
    const double after_sum = alpha_sum(after);
    if (std::abs(after_sum - before) > 1e-10) return 30;
    for (double value : after) if (value < -1e-12 || value > 1.0 + 1e-12) return 31;
    const int vof_status = test_vof_conservation();
    if (vof_status != 0) return vof_status;
    return 0;
}
