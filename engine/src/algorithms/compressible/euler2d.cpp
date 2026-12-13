#include "algorithms/compressible/euler2d.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace cfdforge::algorithms {
namespace {

struct Conserved4 {
    double rho = 0.0;
    double mx = 0.0;
    double my = 0.0;
    double energy = 0.0;
};

struct Primitive4 {
    double rho = 0.0;
    double u = 0.0;
    double v = 0.0;
    double p = 0.0;
};

Primitive4 primitive(const Conserved4& value, double gamma) {
    const double rho = std::max(value.rho, 1e-30);
    const double u = value.mx / rho;
    const double v = value.my / rho;
    const double pressure = (gamma - 1.0) *
        (value.energy - 0.5 * rho * (u * u + v * v));
    return {rho, u, v, std::max(pressure, 1e-30)};
}

std::array<double, 4> physical_flux_x(const Conserved4& value, double gamma) {
    const auto p = primitive(value, gamma);
    return {p.rho * p.u,
            p.rho * p.u * p.u + p.p,
            p.rho * p.u * p.v,
            p.u * (value.energy + p.p)};
}

std::array<double, 4> physical_flux_y(const Conserved4& value, double gamma) {
    const auto p = primitive(value, gamma);
    return {p.rho * p.v,
            p.rho * p.u * p.v,
            p.rho * p.v * p.v + p.p,
            p.v * (value.energy + p.p)};
}

Conserved4 star_state(const Conserved4& value, const Primitive4& p,
                      double side_speed, double contact_speed) {
    const double denominator = side_speed - contact_speed;
    if (std::abs(denominator) < 1e-14) return value;
    const double factor = p.rho * (side_speed - p.u) / denominator;
    const double energy_specific = value.energy / p.rho +
        (contact_speed - p.u) * (contact_speed +
        p.p / (p.rho * (side_speed - p.u)));
    return {factor, factor * contact_speed, factor * p.v, factor * energy_specific};
}

std::array<double, 4> hllc_x(const Conserved4& left, const Conserved4& right, double gamma) {
    const auto pl = primitive(left, gamma);
    const auto pr = primitive(right, gamma);
    const double cl = std::sqrt(gamma * pl.p / pl.rho);
    const double cr = std::sqrt(gamma * pr.p / pr.rho);
    const double sl = std::min(pl.u - cl, pr.u - cr);
    const double sr = std::max(pl.u + cl, pr.u + cr);
    const auto fl = physical_flux_x(left, gamma);
    const auto fr = physical_flux_x(right, gamma);
    if (sl >= 0.0) return fl;
    if (sr <= 0.0) return fr;
    const double denominator = pl.rho * (sl - pl.u) - pr.rho * (sr - pr.u);
    if (std::abs(denominator) < 1e-12) {
        return {0.5 * (fl[0] + fr[0]), 0.5 * (fl[1] + fr[1]),
                0.5 * (fl[2] + fr[2]), 0.5 * (fl[3] + fr[3])};
    }
    const double sm = (pr.p - pl.p + pl.rho * pl.u * (sl - pl.u) -
                       pr.rho * pr.u * (sr - pr.u)) / denominator;
    if (sm >= 0.0) {
        const auto star = star_state(left, pl, sl, sm);
        return {fl[0] + sl * (star.rho - left.rho),
                fl[1] + sl * (star.mx - left.mx),
                fl[2] + sl * (star.my - left.my),
                fl[3] + sl * (star.energy - left.energy)};
    }
    const auto star = star_state(right, pr, sr, sm);
    return {fr[0] + sr * (star.rho - right.rho),
            fr[1] + sr * (star.mx - right.mx),
            fr[2] + sr * (star.my - right.my),
            fr[3] + sr * (star.energy - right.energy)};
}

std::array<double, 4> hllc_y(const Conserved4& left, const Conserved4& right, double gamma) {
    // Rotate the x-HLLC by swapping the normal/tangential roles.
    Conserved4 left_rot{left.rho, left.my, left.mx, left.energy};
    Conserved4 right_rot{right.rho, right.my, right.mx, right.energy};
    const auto flux = hllc_x(left_rot, right_rot, gamma);
    return {flux[0], flux[2], flux[1], flux[3]};
}

Conserved4 add_scaled(const Conserved4& value, double scale,
                      const Conserved4& derivative) {
    return {value.rho + scale * derivative.rho,
            value.mx + scale * derivative.mx,
            value.my + scale * derivative.my,
            value.energy + scale * derivative.energy};
}

}  // namespace

Euler2DResult advance_euler2d(Euler2DState& state, int nx, int ny,
                              const Euler2DOptions& options) {
    if (nx < 2 || ny < 2) throw std::invalid_argument("2D Euler grid must be at least 2x2");
    const std::size_t count = static_cast<std::size_t>(nx * ny);
    if (state.density.size() != count || state.momentum_x.size() != count ||
        state.momentum_y.size() != count || state.energy.size() != count) {
        throw std::invalid_argument("2D Euler state sizes do not match grid");
    }
    if (options.dx <= 0.0 || options.dy <= 0.0) throw std::invalid_argument("grid spacing must be positive");
    if (options.cfl <= 0.0) throw std::invalid_argument("CFL must be positive");

    std::vector<Conserved4> cells(count);
    for (std::size_t i = 0; i < count; ++i) {
        cells[i] = {state.density[i], state.momentum_x[i], state.momentum_y[i], state.energy[i]};
    }
    const auto index = [nx](int i, int j) { return static_cast<std::size_t>(j * nx + i); };

    const auto derivative = [&](const std::vector<Conserved4>& field) {
        std::vector<Conserved4> result(count);
        std::vector<std::array<double, 4>> flux_x(static_cast<std::size_t>((nx + 1) * ny));
        std::vector<std::array<double, 4>> flux_y(static_cast<std::size_t>(nx * (ny + 1)));
        for (int j = 0; j < ny; ++j) {
            for (int face = 0; face <= nx; ++face) {
                const int left_index = std::max(0, face - 1);
                const int right_index = std::min(nx - 1, face);
                flux_x[static_cast<std::size_t>(j * (nx + 1) + face)] =
                    hllc_x(field[index(left_index, j)], field[index(right_index, j)], state.gamma);
            }
        }
        for (int j = 0; j <= ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                const int south = std::max(0, j - 1);
                const int north = std::min(ny - 1, j);
                flux_y[static_cast<std::size_t>(j * nx + i)] =
                    hllc_y(field[index(i, south)], field[index(i, north)], state.gamma);
            }
        }
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                const auto west = flux_x[static_cast<std::size_t>(j * (nx + 1) + i)];
                const auto east = flux_x[static_cast<std::size_t>(j * (nx + 1) + i + 1)];
                const auto south = flux_y[static_cast<std::size_t>(j * nx + i)];
                const auto north = flux_y[static_cast<std::size_t>((j + 1) * nx + i)];
                result[index(i, j)] = {
                    (west[0] - east[0]) / options.dx + (south[0] - north[0]) / options.dy,
                    (west[1] - east[1]) / options.dx + (south[1] - north[1]) / options.dy,
                    (west[2] - east[2]) / options.dx + (south[2] - north[2]) / options.dy,
                    (west[3] - east[3]) / options.dx + (south[3] - north[3]) / options.dy,
                };
            }
        }
        return result;
    };

    Euler2DResult result;
    double time = 0.0;
    for (int step = 0; step < options.max_steps && time < options.end_time; ++step) {
        double maximum_speed = 1e-12;
        for (const auto& cell : cells) {
            const auto p = primitive(cell, state.gamma);
            const double sound = std::sqrt(state.gamma * p.p / p.rho);
            maximum_speed = std::max(maximum_speed,
                                     (std::abs(p.u) + sound) / options.dx +
                                     (std::abs(p.v) + sound) / options.dy);
        }
        const double dt = std::min(options.cfl / maximum_speed, options.end_time - time);
        if (dt <= 0.0) break;
        const auto k1 = derivative(cells);
        std::vector<Conserved4> first(count);
        for (std::size_t i = 0; i < count; ++i) first[i] = add_scaled(cells[i], dt, k1[i]);
        const auto k2 = derivative(first);
        for (std::size_t i = 0; i < count; ++i) {
            const Conserved4 second = add_scaled(first[i], dt, k2[i]);
            cells[i] = {0.5 * (cells[i].rho + second.rho),
                        0.5 * (cells[i].mx + second.mx),
                        0.5 * (cells[i].my + second.my),
                        0.5 * (cells[i].energy + second.energy)};
            if (cells[i].rho <= 0.0 || !std::isfinite(cells[i].rho)) return result;
        }
        time += dt;
        result.steps = step + 1;
        result.time = time;
    }

    result.completed = true;
    double min_density = 1e30;
    double max_mach = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto p = primitive(cells[i], state.gamma);
        min_density = std::min(min_density, p.rho);
        const double sound = std::sqrt(state.gamma * p.p / p.rho);
        max_mach = std::max(max_mach, std::sqrt(p.u * p.u + p.v * p.v) / sound);
        state.density[i] = cells[i].rho;
        state.momentum_x[i] = cells[i].mx;
        state.momentum_y[i] = cells[i].my;
        state.energy[i] = cells[i].energy;
    }
    result.minimum_density = min_density;
    result.maximum_mach = max_mach;
    return result;
}

}  // namespace cfdforge::algorithms
