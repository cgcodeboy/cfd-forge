#include "algorithms/compressible/euler1d.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace cfdforge::algorithms {
namespace {

struct Primitive {
    double rho = 0.0;
    double u = 0.0;
    double p = 0.0;
};

struct Conserved {
    double rho = 0.0;
    double mom = 0.0;
    double energy = 0.0;
};

double pressure_of(double rho, double mom, double energy, double gamma) {
    return (gamma - 1.0) * (energy - 0.5 * mom * mom / std::max(rho, 1e-30));
}

Primitive to_primitive(const Conserved& value, double gamma) {
    const double rho = std::max(value.rho, 1e-30);
    const double u = value.mom / rho;
    return {rho, u, pressure_of(rho, value.mom, value.energy, gamma)};
}

Conserved to_conserved(const Primitive& value, double gamma) {
    const double rho = std::max(value.rho, 1e-30);
    return {rho, rho * value.u,
            value.p / (gamma - 1.0) + 0.5 * rho * value.u * value.u};
}

std::array<double, 3> physical_flux(const Conserved& value, double gamma) {
    const Primitive primitive = to_primitive(value, gamma);
    return {value.rho * primitive.u,
            value.rho * primitive.u * primitive.u + primitive.p,
            primitive.u * (value.energy + primitive.p)};
}

double minmod(double a, double b) {
    if (a * b <= 0.0) return 0.0;
    return std::abs(a) < std::abs(b) ? a : b;
}

std::array<double, 3> hllc_flux(const Conserved& left, const Conserved& right, double gamma) {
    const Primitive pl = to_primitive(left, gamma);
    const Primitive pr = to_primitive(right, gamma);
    const double cl = std::sqrt(std::max(gamma * pl.p / pl.rho, 1e-30));
    const double cr = std::sqrt(std::max(gamma * pr.p / pr.rho, 1e-30));
    const double sl = std::min(pl.u - cl, pr.u - cr);
    const double sr = std::max(pl.u + cl, pr.u + cr);
    const std::array<double, 3> fl = physical_flux(left, gamma);
    const std::array<double, 3> fr = physical_flux(right, gamma);
    if (sl >= 0.0) return fl;
    if (sr <= 0.0) return fr;

    const double denominator = pl.rho * (sl - pl.u) - pr.rho * (sr - pr.u);
    if (std::abs(denominator) < 1e-12) {
        return {0.5 * (fl[0] + fr[0]), 0.5 * (fl[1] + fr[1]), 0.5 * (fl[2] + fr[2])};
    }
    const double sm = (pr.p - pl.p + pl.rho * pl.u * (sl - pl.u) -
                       pr.rho * pr.u * (sr - pr.u)) / denominator;

    const auto star = [&](const Conserved& value, const Primitive& primitive,
                          double speed, double side_speed) {
        const double velocity_difference = side_speed - primitive.u;
        const double wave_difference = side_speed - sm;
        if (std::abs(velocity_difference) < 1e-14 || std::abs(wave_difference) < 1e-14) {
            return value;
        }
        const double factor = primitive.rho * velocity_difference / wave_difference;
        const double energy_star = value.energy / primitive.rho +
            (sm - primitive.u) * (sm + primitive.p /
            (primitive.rho * velocity_difference));
        return Conserved{factor, factor * sm, factor * energy_star};
    };
    if (sm >= 0.0) {
        const Conserved star_left = star(left, pl, sl, sl);
        return {fl[0] + sl * (star_left.rho - left.rho),
                fl[1] + sl * (star_left.mom - left.mom),
                fl[2] + sl * (star_left.energy - left.energy)};
    }
    const Conserved star_right = star(right, pr, sr, sr);
    return {fr[0] + sr * (star_right.rho - right.rho),
            fr[1] + sr * (star_right.mom - right.mom),
            fr[2] + sr * (star_right.energy - right.energy)};
}

Conserved reconstruct(const Conserved& left, const Conserved& center, const Conserved& right,
                      double gamma, bool left_face) {
    Primitive pl = to_primitive(left, gamma);
    Primitive pc = to_primitive(center, gamma);
    Primitive pr = to_primitive(right, gamma);
    Primitive result = pc;
    result.rho = pc.rho + (left_face ? 0.5 : -0.5) * minmod(pc.rho - pl.rho, pr.rho - pc.rho);
    result.u = pc.u + (left_face ? 0.5 : -0.5) * minmod(pc.u - pl.u, pr.u - pc.u);
    result.p = pc.p + (left_face ? 0.5 : -0.5) * minmod(pc.p - pl.p, pr.p - pc.p);
    result.rho = std::max(result.rho, 1e-10);
    result.p = std::max(result.p, 1e-10);
    return to_conserved(result, gamma);
}

std::vector<Conserved> flux_at_faces(const std::vector<Conserved>& cells, double gamma,
                                     bool muscl) {
    const int n = static_cast<int>(cells.size());
    std::vector<Conserved> fluxes(static_cast<std::size_t>(n + 1));
    for (int face = 0; face <= n; ++face) {
        Conserved left;
        Conserved right;
        if (face == 0) {
            left = cells[0];
            right = cells[0];
        } else if (face == n) {
            left = cells[static_cast<std::size_t>(n - 1)];
            right = cells[static_cast<std::size_t>(n - 1)];
        } else {
            left = cells[static_cast<std::size_t>(face - 1)];
            right = cells[static_cast<std::size_t>(face)];
        }
        if (muscl && face > 1 && face < n - 1) {
            const Conserved& left_left = cells[static_cast<std::size_t>(face - 2)];
            const Conserved& left_center = cells[static_cast<std::size_t>(face - 1)];
            const Conserved& right_center = cells[static_cast<std::size_t>(face)];
            const Conserved& right_right = cells[static_cast<std::size_t>(face + 1)];
            left = reconstruct(left_left, left_center, right_center, gamma, false);
            right = reconstruct(left_center, right_center, right_right, gamma, true);
        }
        const auto flux = hllc_flux(left, right, gamma);
        fluxes[static_cast<std::size_t>(face)] = {flux[0], flux[1], flux[2]};
    }
    return fluxes;
}

std::vector<Conserved> derivative(const std::vector<Conserved>& cells, double dx,
                                  double gamma, bool muscl) {
    const auto fluxes = flux_at_faces(cells, gamma, muscl);
    std::vector<Conserved> result(cells.size());
    for (std::size_t i = 0; i < cells.size(); ++i) {
        result[i] = {(fluxes[i].rho - fluxes[i + 1].rho) / dx,
                     (fluxes[i].mom - fluxes[i + 1].mom) / dx,
                     (fluxes[i].energy - fluxes[i + 1].energy) / dx};
    }
    return result;
}

}  // namespace

double euler1d_pressure(double density, double momentum, double energy, double gamma) {
    return pressure_of(density, momentum, energy, gamma);
}

double euler1d_sound_speed(double density, double pressure, double gamma) {
    return std::sqrt(std::max(gamma * pressure / std::max(density, 1e-30), 1e-30));
}

Euler1DResult advance_euler1d(Euler1DState& state, const Euler1DOptions& options) {
    if (state.density.size() != state.momentum.size() ||
        state.density.size() != state.energy.size() || state.density.empty()) {
        throw std::invalid_argument("Euler state sizes do not match");
    }
    const int n = static_cast<int>(state.density.size());
    std::vector<Conserved> cells(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        cells[static_cast<std::size_t>(i)] = {state.density[static_cast<std::size_t>(i)],
                                              state.momentum[static_cast<std::size_t>(i)],
                                              state.energy[static_cast<std::size_t>(i)]};
    }
    Euler1DResult result;
    double time = 0.0;
    for (int step = 0; step < options.max_steps && time < options.end_time; ++step) {
        double maximum_speed = 1e-12;
        for (int i = 0; i < n; ++i) {
            const Primitive p = to_primitive(cells[static_cast<std::size_t>(i)], state.gamma);
            maximum_speed = std::max(maximum_speed,
                                     std::abs(p.u) + euler1d_sound_speed(p.rho, p.p, state.gamma));
        }
        const double dt = std::min(options.cfl * options.dx / maximum_speed,
                                   options.end_time - time);
        if (dt <= 0.0) break;
        const auto k1 = derivative(cells, options.dx, state.gamma, options.muscl);
        std::vector<Conserved> first(cells.size());
        for (std::size_t i = 0; i < cells.size(); ++i) {
            first[i] = {cells[i].rho + dt * k1[i].rho,
                        cells[i].mom + dt * k1[i].mom,
                        cells[i].energy + dt * k1[i].energy};
        }
        const auto k2 = derivative(first, options.dx, state.gamma, options.muscl);
        for (std::size_t i = 0; i < cells.size(); ++i) {
            cells[i] = {0.5 * cells[i].rho + 0.5 * (first[i].rho + dt * k2[i].rho),
                        0.5 * cells[i].mom + 0.5 * (first[i].mom + dt * k2[i].mom),
                        0.5 * cells[i].energy + 0.5 * (first[i].energy + dt * k2[i].energy)};
            if (cells[i].rho <= 0.0 || !std::isfinite(cells[i].rho)) {
                return result;
            }
        }
        time += dt;
        result.steps = step + 1;
        result.time = time;
    }
    result.completed = true;
    double min_density = 1e30;
    double max_mach = 0.0;
    for (int i = 0; i < n; ++i) {
        const Primitive p = to_primitive(cells[static_cast<std::size_t>(i)], state.gamma);
        min_density = std::min(min_density, p.rho);
        max_mach = std::max(max_mach, std::abs(p.u) / euler1d_sound_speed(p.rho, p.p, state.gamma));
        state.density[static_cast<std::size_t>(i)] = cells[static_cast<std::size_t>(i)].rho;
        state.momentum[static_cast<std::size_t>(i)] = cells[static_cast<std::size_t>(i)].mom;
        state.energy[static_cast<std::size_t>(i)] = cells[static_cast<std::size_t>(i)].energy;
    }
    result.minimum_density = min_density;
    result.maximum_mach = max_mach;
    return result;
}

}  // namespace cfdforge::algorithms
