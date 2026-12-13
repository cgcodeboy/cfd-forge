#include "algorithms/compressible/euler3d.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace cfdforge::algorithms {
namespace {

struct Conserved5 {
    double rho = 0.0;
    std::array<double, 3> momentum{0.0, 0.0, 0.0};
    double energy = 0.0;
};

struct Primitive5 {
    double rho = 0.0;
    std::array<double, 3> velocity{0.0, 0.0, 0.0};
    double pressure = 0.0;
};

Primitive5 primitive(const Conserved5& value, double gamma) {
    const double rho = std::max(value.rho, 1e-30);
    std::array<double, 3> velocity{
        value.momentum[0] / rho, value.momentum[1] / rho, value.momentum[2] / rho};
    const double kinetic = 0.5 * rho *
        (velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
    return {rho, velocity, std::max((gamma - 1.0) * (value.energy - kinetic), 1e-30)};
}

std::array<double, 5> physical_flux(const Conserved5& value, double gamma, int axis) {
    const auto p = primitive(value, gamma);
    const double normal = p.velocity[static_cast<std::size_t>(axis)];
    std::array<double, 5> flux{};
    flux[0] = p.rho * normal;
    for (int component = 0; component < 3; ++component) {
        flux[static_cast<std::size_t>(1 + component)] =
            p.rho * normal * p.velocity[static_cast<std::size_t>(component)];
    }
    flux[static_cast<std::size_t>(1 + axis)] += p.pressure;
    flux[4] = normal * (value.energy + p.pressure);
    return flux;
}

Conserved5 star_state(const Conserved5& value, const Primitive5& p,
                      double side_speed, double contact_speed, int axis) {
    const double normal = p.velocity[static_cast<std::size_t>(axis)];
    const double denominator = side_speed - contact_speed;
    if (std::abs(denominator) < 1e-14) return value;
    const double factor = p.rho * (side_speed - normal) / denominator;
    Conserved5 star;
    star.rho = factor;
    for (int component = 0; component < 3; ++component) {
        star.momentum[static_cast<std::size_t>(component)] =
            factor * (component == axis ? contact_speed : p.velocity[static_cast<std::size_t>(component)]);
    }
    star.energy = factor * (value.energy / p.rho +
        (contact_speed - normal) * (contact_speed +
        p.pressure / (p.rho * (side_speed - normal))));
    return star;
}

std::array<double, 5> hllc(const Conserved5& left, const Conserved5& right,
                          double gamma, int axis) {
    const auto pl = primitive(left, gamma);
    const auto pr = primitive(right, gamma);
    const double nl = pl.velocity[static_cast<std::size_t>(axis)];
    const double nr = pr.velocity[static_cast<std::size_t>(axis)];
    const double cl = std::sqrt(gamma * pl.pressure / pl.rho);
    const double cr = std::sqrt(gamma * pr.pressure / pr.rho);
    const double sl = std::min(nl - cl, nr - cr);
    const double sr = std::max(nl + cl, nr + cr);
    const auto fl = physical_flux(left, gamma, axis);
    const auto fr = physical_flux(right, gamma, axis);
    if (sl >= 0.0) return fl;
    if (sr <= 0.0) return fr;
    const double denominator = pl.rho * (sl - nl) - pr.rho * (sr - nr);
    if (std::abs(denominator) < 1e-12) {
        std::array<double, 5> average{};
        for (std::size_t i = 0; i < average.size(); ++i) average[i] = 0.5 * (fl[i] + fr[i]);
        return average;
    }
    const double sm = (pr.pressure - pl.pressure + pl.rho * nl * (sl - nl) -
                       pr.rho * nr * (sr - nr)) / denominator;
    if (sm >= 0.0) {
        const auto star = star_state(left, pl, sl, sm, axis);
        std::array<double, 5> flux{};
        flux[0] = fl[0] + sl * (star.rho - left.rho);
        for (int c = 0; c < 3; ++c) {
            flux[static_cast<std::size_t>(1 + c)] =
                fl[static_cast<std::size_t>(1 + c)] + sl * (star.momentum[static_cast<std::size_t>(c)] -
                left.momentum[static_cast<std::size_t>(c)]);
        }
        flux[4] = fl[4] + sl * (star.energy - left.energy);
        return flux;
    }
    const auto star = star_state(right, pr, sr, sm, axis);
    std::array<double, 5> flux{};
    flux[0] = fr[0] + sr * (star.rho - right.rho);
    for (int c = 0; c < 3; ++c) {
        flux[static_cast<std::size_t>(1 + c)] =
            fr[static_cast<std::size_t>(1 + c)] + sr * (star.momentum[static_cast<std::size_t>(c)] -
            right.momentum[static_cast<std::size_t>(c)]);
    }
    flux[4] = fr[4] + sr * (star.energy - right.energy);
    return flux;
}

Conserved5 add_scaled(const Conserved5& value, double scale, const Conserved5& derivative) {
    Conserved5 result;
    result.rho = value.rho + scale * derivative.rho;
    for (int c = 0; c < 3; ++c) {
        result.momentum[static_cast<std::size_t>(c)] =
            value.momentum[static_cast<std::size_t>(c)] + scale * derivative.momentum[static_cast<std::size_t>(c)];
    }
    result.energy = value.energy + scale * derivative.energy;
    return result;
}

}  // namespace

Euler3DResult advance_euler3d(Euler3DState& state, int nx, int ny, int nz,
                              const Euler3DOptions& options) {
    if (nx < 2 || ny < 2 || nz < 2) throw std::invalid_argument("3D Euler grid must be at least 2x2x2");
    const std::size_t count = static_cast<std::size_t>(nx * ny * nz);
    if (state.density.size() != count || state.momentum_x.size() != count ||
        state.momentum_y.size() != count || state.momentum_z.size() != count ||
        state.energy.size() != count) {
        throw std::invalid_argument("3D Euler state sizes do not match grid");
    }
    if (options.dx <= 0.0 || options.dy <= 0.0 || options.dz <= 0.0) {
        throw std::invalid_argument("grid spacing must be positive");
    }
    if (options.cfl <= 0.0) throw std::invalid_argument("CFL must be positive");

    std::vector<Conserved5> cells(count);
    for (std::size_t i = 0; i < count; ++i) {
        cells[i].rho = state.density[i];
        cells[i].momentum = {state.momentum_x[i], state.momentum_y[i], state.momentum_z[i]};
        cells[i].energy = state.energy[i];
    }
    const auto index = [nx, ny](int i, int j, int k) {
        return static_cast<std::size_t>((k * ny + j) * nx + i);
    };
    const std::array<double, 3> spacing{options.dx, options.dy, options.dz};

    const auto derivative = [&](const std::vector<Conserved5>& field) {
        std::vector<Conserved5> result(count);
        // Use a direct face-flux accumulation to keep the stencil explicit.
        std::vector<std::array<double, 5>> flux_x(static_cast<std::size_t>((nx + 1) * ny * nz));
        std::vector<std::array<double, 5>> flux_y(static_cast<std::size_t>(nx * (ny + 1) * nz));
        std::vector<std::array<double, 5>> flux_z(static_cast<std::size_t>(nx * ny * (nz + 1)));
        for (int k = 0; k < nz; ++k) {
            for (int j = 0; j < ny; ++j) {
                for (int face = 0; face <= nx; ++face) {
                    const int a = std::max(0, face - 1);
                    const int b = std::min(nx - 1, face);
                    flux_x[static_cast<std::size_t>((k * ny + j) * (nx + 1) + face)] =
                        hllc(field[index(a, j, k)], field[index(b, j, k)], state.gamma, 0);
                }
            }
        }
        for (int k = 0; k < nz; ++k) {
            for (int face = 0; face <= ny; ++face) {
                const int a = std::max(0, face - 1);
                const int b = std::min(ny - 1, face);
                for (int i = 0; i < nx; ++i) {
                    flux_y[static_cast<std::size_t>((k * (ny + 1) + face) * nx + i)] =
                        hllc(field[index(i, a, k)], field[index(i, b, k)], state.gamma, 1);
                }
            }
        }
        for (int face = 0; face <= nz; ++face) {
            const int a = std::max(0, face - 1);
            const int b = std::min(nz - 1, face);
            for (int j = 0; j < ny; ++j) {
                for (int i = 0; i < nx; ++i) {
                    flux_z[static_cast<std::size_t>((face * ny + j) * nx + i)] =
                        hllc(field[index(i, j, a)], field[index(i, j, b)], state.gamma, 2);
                }
            }
        }
        for (int k = 0; k < nz; ++k) {
            for (int j = 0; j < ny; ++j) {
                for (int i = 0; i < nx; ++i) {
                    const auto west = flux_x[static_cast<std::size_t>((k * ny + j) * (nx + 1) + i)];
                    const auto east = flux_x[static_cast<std::size_t>((k * ny + j) * (nx + 1) + i + 1)];
                    const auto south = flux_y[static_cast<std::size_t>((k * (ny + 1) + j) * nx + i)];
                    const auto north = flux_y[static_cast<std::size_t>((k * (ny + 1) + j + 1) * nx + i)];
                    const auto bottom = flux_z[static_cast<std::size_t>((k * ny + j) * nx + i)];
                    const auto top = flux_z[static_cast<std::size_t>(((k + 1) * ny + j) * nx + i)];
                    Conserved5 value;
                    value.rho = (west[0] - east[0]) / spacing[0] +
                                (south[0] - north[0]) / spacing[1] +
                                (bottom[0] - top[0]) / spacing[2];
                    for (int c = 0; c < 3; ++c) {
                        value.momentum[static_cast<std::size_t>(c)] =
                            (west[static_cast<std::size_t>(1 + c)] - east[static_cast<std::size_t>(1 + c)]) / spacing[0] +
                            (south[static_cast<std::size_t>(1 + c)] - north[static_cast<std::size_t>(1 + c)]) / spacing[1] +
                            (bottom[static_cast<std::size_t>(1 + c)] - top[static_cast<std::size_t>(1 + c)]) / spacing[2];
                    }
                    value.energy = (west[4] - east[4]) / spacing[0] +
                                   (south[4] - north[4]) / spacing[1] +
                                   (bottom[4] - top[4]) / spacing[2];
                    result[index(i, j, k)] = value;
                }
            }
        }
        return result;
    };

    Euler3DResult result;
    double time = 0.0;
    for (int step = 0; step < options.max_steps && time < options.end_time; ++step) {
        double maximum_speed = 1e-12;
        for (const auto& cell : cells) {
            const auto p = primitive(cell, state.gamma);
            const double sound = std::sqrt(state.gamma * p.pressure / p.rho);
            double spectral = 0.0;
            for (int c = 0; c < 3; ++c) {
                spectral += (std::abs(p.velocity[static_cast<std::size_t>(c)]) + sound) /
                            spacing[static_cast<std::size_t>(c)];
            }
            maximum_speed = std::max(maximum_speed, spectral);
        }
        const double dt = std::min(options.cfl / maximum_speed, options.end_time - time);
        if (dt <= 0.0) break;
        const auto k1 = derivative(cells);
        std::vector<Conserved5> first(count);
        for (std::size_t i = 0; i < count; ++i) first[i] = add_scaled(cells[i], dt, k1[i]);
        const auto k2 = derivative(first);
        for (std::size_t i = 0; i < count; ++i) {
            const auto second = add_scaled(first[i], dt, k2[i]);
            cells[i].rho = 0.5 * (cells[i].rho + second.rho);
            for (int c = 0; c < 3; ++c) {
                cells[i].momentum[static_cast<std::size_t>(c)] =
                    0.5 * (cells[i].momentum[static_cast<std::size_t>(c)] +
                           second.momentum[static_cast<std::size_t>(c)]);
            }
            cells[i].energy = 0.5 * (cells[i].energy + second.energy);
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
        const double speed = std::sqrt(p.velocity[0] * p.velocity[0] +
                                       p.velocity[1] * p.velocity[1] +
                                       p.velocity[2] * p.velocity[2]);
        max_mach = std::max(max_mach, speed / std::sqrt(state.gamma * p.pressure / p.rho));
        state.density[i] = cells[i].rho;
        state.momentum_x[i] = cells[i].momentum[0];
        state.momentum_y[i] = cells[i].momentum[1];
        state.momentum_z[i] = cells[i].momentum[2];
        state.energy[i] = cells[i].energy;
    }
    result.minimum_density = min_density;
    result.maximum_mach = max_mach;
    return result;
}

}  // namespace cfdforge::algorithms
