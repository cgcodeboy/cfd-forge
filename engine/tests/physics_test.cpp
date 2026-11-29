#include <cmath>
#include <vector>

#include "algorithms/combustion/models.hpp"
#include "algorithms/materials/models.hpp"
#include "algorithms/multiphase/models.hpp"
#include "algorithms/multiphase/vof.hpp"
#include "algorithms/radiation/p1.hpp"
#include "algorithms/radiation/do.hpp"
#include "algorithms/radiation/s2s.hpp"
#include "algorithms/turbulence/models.hpp"

using namespace cfdforge::algorithms;

int main() {
    if (k_epsilon_mu_t(1.0, 1.0, 1.0) <= 0.0) return 1;
    const auto sst = sst_diagnostics(1.0, 1e-5, 1.0, 10.0, 5.0, 0.01, 1e-6);
    if (sst.f1 < 0.0 || sst.f1 > 1.0 || sst.f2 < 0.0 || sst.f2 > 1.0) return 2;
    if (sst.mu_t < 0.0 || sst.production < 0.0) return 3;
    if (smagorinsky_mu_t(1.0, 0.01, 10.0) <= 0.0) return 4;
    if (wale_mu_t(1.0, 0.01, 1.0, 0.5) <= 0.0) return 5;
    if (std::abs(wall_function_u_plus(5.0) - 5.0) > 1e-12) return 6;
    if (power_law_viscosity(1.0, 0.5, 4.0) <= 0.0) return 7;
    if (sutherland_viscosity(300.0) <= 0.0) return 8;
    if (porous_pressure_gradient(1.0, 1e-6, 1.0, 1.0, 1.0) >= 0.0) return 9;
    const auto force = coriolis_acceleration({0.0, 0.0, 1.0}, {1.0, 0.0, 0.0});
    if (std::abs(force.y + 2.0) > 1e-12) return 10;
    if (arrhenius_rate(1e6, 1e5, 8.314, 1000.0) <= 0.0) return 11;
    if (edc_reaction_rate(1.0, 1.0, 1.0, 1e-5, 0.1, 0.01, 0.1, 0.2) <= 0.0) return 12;
    const auto consumed = consume_fuel({1.0, 1.0, 0.0}, 0.1, 1.0);
    if (consumed.fuel < 0.0 || consumed.fuel > 1.0) return 13;
    if (schiller_naumann_cd(100.0) <= 0.0) return 14;
    if (evaporation_rate(1.0, 0.1, 0.2, 0.0) <= 0.0) return 29;
    if (breakup_time(1e-4, 1000.0, 1.0, 0.07, 10.0) <= 0.0) return 30;

    const auto particle = advance_particle({0.0, 0.0, 0.0, 0.0, 1e-4, 1000.0}, 1.0, 0.0, 1.0, 1e-3, 1e-4);
    if (particle.u <= 0.0) return 15;

    const StructuredMesh2D mesh(8, 8);
    const std::vector<double> alpha(static_cast<std::size_t>(mesh.cell_count()), 0.3);
    const auto advected = vof_advect(mesh, alpha, std::vector<double>(alpha.size(), 0.0),
                                     std::vector<double>(alpha.size(), 0.0), 0.01);
    std::vector<double> step(alpha.size(), 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = mesh.nx / 2; i < mesh.nx; ++i) step[static_cast<std::size_t>(mesh.index(i, j))] = 1.0;
    }
    const auto compressed = vof_advect(mesh, step, std::vector<double>(step.size(), 1.0),
                                       std::vector<double>(step.size(), 0.0), 0.005, {1.0});
    for (double value : compressed) if (value < 0.0 || value > 1.0) return 28;
    for (double value : advected) {
        if (value < 0.0 || value > 1.0) return 16;
        if (std::abs(value - 0.3) > 1e-12) return 17;
    }

    P1Radiation radiation;
    radiation.absorption = 1.0;
    radiation.blackbody_radiance = 1.0;
    const auto incident = solve_p1_radiation(mesh, radiation);
    for (double value : incident) {
        if (!std::isfinite(value)) return 18;
        if (std::abs(value - 4.0 * 3.14159265358979323846) > 0.2) return 19;
    }
    const auto sources = k_epsilon_sources(1.0, 1.0, 1.0, 0.5);
    if (sources.k_production < 0.0 || sources.epsilon_destruction < 0.0) return 22;
    const auto sst_src = sst_sources(1.0, 1e-5, 1.0, 10.0, 5.0, 0.01, 0.0);
    if (sst_src.k_production < 0.0 || sst_src.omega_destruction < 0.0) return 27;
    if (des_length_scale(0.61, 0.01, 1.0, 1.0) <= 0.0) return 23;
    if (flamelet_lookup({0.0, 0.5, 1.0}, {0.0, 2.0, 0.0}, 0.25) < 0.9) return 24;
    if (parallel_plate_view_factor(1.0, 1.0, 1.0) < 0.0 || parallel_plate_view_factor(1.0, 1.0, 1.0) > 1.0) return 25;
    if (gray_surface_exchange(0.8, 5.67e-8, 1.0, 500.0, 300.0) <= 0.0) return 26;

    const auto do_result = solve_discrete_ordinates(mesh, 1.0, 1.0, s2_quadrature());
    for (double value : do_result.incident) {
        if (!std::isfinite(value) || value < 0.0) return 20;
    }
    for (double value : do_result.source) {
        if (!std::isfinite(value)) return 21;
    }
    return 0;
}
