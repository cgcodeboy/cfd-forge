#include "algorithms/flow/simple.hpp"

#include "algorithms/io/checkpoint.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

#include "algorithms/linalg/csr.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {
namespace {

int u_index(const StructuredMesh2D& mesh, int i, int j) { return j * (mesh.nx + 1) + i; }
int v_index(const StructuredMesh2D& mesh, int i, int j) { return j * mesh.nx + i; }

void add(std::vector<linalg::Triplet>& triplets, int row, int column, double value) {
    if (std::abs(value) > 1e-30) triplets.emplace_back(row, column, value);
}

double p_value(const StructuredMesh2D& mesh, const StaggeredFlow2D& state, int i, int j) {
    i = std::clamp(i, 0, mesh.nx - 1);
    j = std::clamp(j, 0, mesh.ny - 1);
    return state.p[static_cast<std::size_t>(mesh.index(i, j))];
}

double u_value(const StructuredMesh2D& mesh, const StaggeredFlow2D& state, int i, int j) {
    if (i <= 0 || i >= mesh.nx || j < 0 || j >= mesh.ny) return 0.0;
    return state.u[static_cast<std::size_t>(u_index(mesh, i, j))];
}

double u_north(const StructuredMesh2D& mesh, const StaggeredFlow2D& state, int i, int j,
               const SimpleOptions& options) {
    if (j + 1 >= mesh.ny) return options.lid_driven ? options.lid_velocity : 0.0;
    return state.u[static_cast<std::size_t>(u_index(mesh, i, j + 1))];
}


double v_north_at_u(const StructuredMesh2D& mesh, const StaggeredFlow2D& state, int i, int j) {
    const int left = std::clamp(i - 1, 0, mesh.nx - 1);
    const int right = std::clamp(i, 0, mesh.nx - 1);
    const int north = std::min(j + 1, mesh.ny);
    const double a = north < mesh.ny ? state.v[static_cast<std::size_t>(v_index(mesh, left, north))] : 0.0;
    const double b = north < mesh.ny ? state.v[static_cast<std::size_t>(v_index(mesh, right, north))] : 0.0;
    return 0.5 * (a + b);
}

double v_south_at_u(const StructuredMesh2D& mesh, const StaggeredFlow2D& state, int i, int j) {
    const int left = std::clamp(i - 1, 0, mesh.nx - 1);
    const int right = std::clamp(i, 0, mesh.nx - 1);
    return 0.5 * (state.v[static_cast<std::size_t>(v_index(mesh, left, j))] +
                  state.v[static_cast<std::size_t>(v_index(mesh, right, j))]);
}

void assemble_momentum(const StructuredMesh2D& mesh, const StaggeredFlow2D& state,
                       const SimpleOptions& options, bool x_momentum,
                       linalg::CsrMatrix& matrix, linalg::Vector& rhs,
                       std::vector<double>& diagonal) {
    const int unknowns = x_momentum ? (mesh.nx + 1) * mesh.ny : mesh.nx * (mesh.ny + 1);
    std::vector<linalg::Triplet> triplets;
    rhs.assign(static_cast<std::size_t>(unknowns), 0.0);
    diagonal.assign(static_cast<std::size_t>(unknowns), 0.0);
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double volume = dx * dy;

    if (!x_momentum) {
        // v faces on south/north walls are fixed; all other v faces are solved.
        for (int j = 0; j < mesh.ny + 1; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const int row = v_index(mesh, i, j);
                if (j == 0 || j == mesh.ny) {
                    add(triplets, row, row, 1.0);
                    diagonal[static_cast<std::size_t>(row)] = 1.0;
                    continue;
                }
                double aP = 0.0;
                double b = 0.0;
                const int south = j - 1;
                const int north = j + 1;
                const double v_p = state.v[static_cast<std::size_t>(row)];
                const double v_s = state.v[static_cast<std::size_t>(v_index(mesh, i, south))];
                const double v_n = north < mesh.ny ? state.v[static_cast<std::size_t>(v_index(mesh, i, north))] : 0.0;
                const double v_w = i > 0 ? state.v[static_cast<std::size_t>(v_index(mesh, i - 1, j))] : 0.0;
                const double v_e = i + 1 < mesh.nx ? state.v[static_cast<std::size_t>(v_index(mesh, i + 1, j))] : 0.0;
                const double u_w = 0.5 * (u_value(mesh, state, i, j - 1) + u_value(mesh, state, i, j));
                const double u_e = 0.5 * (u_value(mesh, state, i + 1, j - 1) + u_value(mesh, state, i + 1, j));
                const double flux_w = options.density * u_w * dy;
                const double flux_e = options.density * u_e * dy;
                if (flux_w >= 0.0) {
                    add(triplets, row, v_index(mesh, i, j), -flux_w);
                    aP += flux_w;
                } else {
                    add(triplets, row, v_index(mesh, i, j - 1), -flux_w);
                }
                if (flux_e >= 0.0) {
                    aP += flux_e;
                    add(triplets, row, v_index(mesh, i, j), flux_e);
                } else {
                    add(triplets, row, v_index(mesh, i, j - 1), flux_e);
                }
                const double flux_s = options.density * v_s * dx;
                const double flux_n = options.density * v_n * dx;
                if (flux_s >= 0.0) {
                    aP += flux_s;
                    add(triplets, row, v_index(mesh, i, j), flux_s);
                } else {
                    b -= flux_s * 0.0;  // south wall value is zero
                }
                if (flux_n >= 0.0) {
                    aP += flux_n;
                    add(triplets, row, v_index(mesh, i, j), flux_n);
                } else {
                    b += flux_n * 0.0;  // north wall value is zero
                }
                const double viscosity_p = options.viscosity_field.empty()
                    ? options.viscosity
                    : options.viscosity_field[static_cast<std::size_t>(row)];
                const double diffusion_x = viscosity_p * dx / dy;
                const double diffusion_y = viscosity_p * dy / dx;
                aP += 2.0 * diffusion_x + 2.0 * diffusion_y;
                add(triplets, row, v_index(mesh, i, j), 2.0 * diffusion_x + 2.0 * diffusion_y);
                add(triplets, row, v_index(mesh, i, j - 1), -diffusion_x);
                add(triplets, row, v_index(mesh, i, j + 1), -diffusion_x);
                add(triplets, row, v_index(mesh, i - 1, j), -diffusion_y);
                add(triplets, row, v_index(mesh, i + 1, j), -diffusion_y);
                b += (p_value(mesh, state, i, j - 1) - p_value(mesh, state, i, j)) * dx;
                b += options.force_x * 0.0 + 0.0;
                (void)volume;
                (void)v_p;
                (void)v_w;
                (void)v_e;
                (void)aP;
                add(triplets, row, row, 0.0);
                rhs[static_cast<std::size_t>(row)] = b;
                diagonal[static_cast<std::size_t>(row)] = aP;
            }
        }
    } else {
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 0; i <= mesh.nx; ++i) {
                const int row = u_index(mesh, i, j);
                if (i == 0 || i == mesh.nx) {
                    add(triplets, row, row, 1.0);
                    diagonal[static_cast<std::size_t>(row)] = 1.0;
                    continue;
                }
                double aP = 0.0;
                double b = 0.0;
                const double u_p = state.u[static_cast<std::size_t>(row)];
                const double u_e = i + 1 < mesh.nx ? state.u[static_cast<std::size_t>(u_index(mesh, i + 1, j))] : 0.0;
                const double u_w = state.u[static_cast<std::size_t>(u_index(mesh, i - 1, j))];
                const double u_n = u_north(mesh, state, i, j, options);
                const double flux_e = options.density * 0.5 * (u_p + u_e) * dy;
                const double flux_w = options.density * 0.5 * (u_w + u_p) * dy;
                const double flux_n = options.density * v_north_at_u(mesh, state, i, j) * dx;
                const double flux_s = options.density * v_south_at_u(mesh, state, i, j) * dx;
                if (flux_e >= 0.0) {
                    aP += flux_e;
                    add(triplets, row, row, flux_e);
                } else {
                    add(triplets, row, u_index(mesh, i + 1, j), flux_e);
                }
                if (flux_w >= 0.0) {
                    add(triplets, row, u_index(mesh, i - 1, j), -flux_w);
                } else {
                    aP -= flux_w;
                    add(triplets, row, row, -flux_w);
                }
                if (flux_n >= 0.0) {
                    aP += flux_n;
                    add(triplets, row, row, flux_n);
                } else {
                    b += flux_n * u_n;
                }
                if (flux_s >= 0.0) {
                    add(triplets, row, u_index(mesh, i, j - 1), -flux_s);
                } else {
                    aP -= flux_s;
                    add(triplets, row, row, -flux_s);
                }
                const double viscosity_p = options.viscosity_field.empty()
                    ? options.viscosity
                    : options.viscosity_field[static_cast<std::size_t>(row)];
                const double diffusion_x = viscosity_p * dy / dx;
                const double diffusion_y = viscosity_p * dx / dy;
                aP += 2.0 * diffusion_x + 2.0 * diffusion_y;
                add(triplets, row, row, 2.0 * diffusion_x + 2.0 * diffusion_y);
                add(triplets, row, u_index(mesh, i - 1, j), -diffusion_x);
                add(triplets, row, u_index(mesh, i + 1, j), -diffusion_x);
                if (j > 0) add(triplets, row, u_index(mesh, i, j - 1), -diffusion_y);
                if (j + 1 < mesh.ny) {
                    add(triplets, row, u_index(mesh, i, j + 1), -diffusion_y);
                } else {
                    b += diffusion_y * options.lid_velocity;
                }
                b += (p_value(mesh, state, i - 1, j) - p_value(mesh, state, i, j)) * dy;
                b += options.force_x * volume;
                rhs[static_cast<std::size_t>(row)] = b;
                diagonal[static_cast<std::size_t>(row)] = aP;
            }
        }
    }
    matrix = linalg::from_triplets(unknowns, unknowns, triplets);
}

}  // namespace

double continuity_residual(const StructuredMesh2D& mesh, const StaggeredFlow2D& state) {
    double maximum = 0.0;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double east = state.u[static_cast<std::size_t>(u_index(mesh, i + 1, j))];
            const double west = state.u[static_cast<std::size_t>(u_index(mesh, i, j))];
            const double north = state.v[static_cast<std::size_t>(v_index(mesh, i, j + 1))];
            const double south = state.v[static_cast<std::size_t>(v_index(mesh, i, j))];
            maximum = std::max(maximum, std::abs((east - west) * mesh.dy() + (north - south) * mesh.dx()));
        }
    }
    return maximum;
}

SimpleResult solve_simple(const StructuredMesh2D& mesh,
                          StaggeredFlow2D& state,
                          const SimpleOptions& options) {
    const std::size_t u_count = static_cast<std::size_t>((mesh.nx + 1) * mesh.ny);
    const std::size_t v_count = static_cast<std::size_t>(mesh.nx * (mesh.ny + 1));
    const std::size_t p_count = static_cast<std::size_t>(mesh.cell_count());
    if (state.u.size() != u_count || state.v.size() != v_count || state.p.size() != p_count) {
        throw std::invalid_argument("staggered field sizes do not match mesh");
    }
    SimpleResult result;
    if (!options.restart_path.empty()) {
        std::vector<FieldSnapshot> snapshots;
        if (!read_checkpoint(options.restart_path, snapshots) || snapshots.size() != 3) {
            throw std::runtime_error("cannot read SIMPLE checkpoint: " + options.restart_path);
        }
        if (snapshots[0].values.size() != u_count ||
            snapshots[1].values.size() != v_count ||
            snapshots[2].values.size() != p_count) {
            throw std::runtime_error("SIMPLE checkpoint dimensions do not match mesh");
        }
        state.u = snapshots[0].values;
        state.v = snapshots[1].values;
        state.p = snapshots[2].values;
    }
    linalg::SolverOptions linear_options;
    linear_options.max_iterations = 1000;
    linear_options.tolerance = 1e-8;

    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        linalg::CsrMatrix u_matrix, v_matrix;
        linalg::Vector u_rhs, v_rhs;
        std::vector<double> u_diag, v_diag;
        assemble_momentum(mesh, state, options, true, u_matrix, u_rhs, u_diag);
        assemble_momentum(mesh, state, options, false, v_matrix, v_rhs, v_diag);

        linalg::Vector u_new = state.u;
        linalg::Vector v_new = state.v;
        const auto u_result = linalg::sor(u_matrix, u_rhs, u_new, linear_options, 1.2);
        const auto v_result = linalg::sor(v_matrix, v_rhs, v_new, linear_options, 1.2);
        if (!u_result.converged || !v_result.converged) {
            // Continue with the partially converged momentum fields; SIMPLE
            // tolerates inexact inner solves.
        }
        for (std::size_t i = 0; i < u_count; ++i) {
            state.u[i] += options.alpha_u * (u_new[i] - state.u[i]);
        }
        for (std::size_t i = 0; i < v_count; ++i) {
            state.v[i] += options.alpha_u * (v_new[i] - state.v[i]);
        }

        // Pressure-correction equation.
        const double dx = mesh.dx();
        const double dy = mesh.dy();
        std::vector<linalg::Triplet> p_triplets;
        linalg::Vector p_rhs(p_count, 0.0);
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const int row = mesh.index(i, j);
                if (row == 0) {
                    p_triplets.emplace_back(row, row, 1.0);
                    continue;
                }
                const double east_flux = options.density * state.u[static_cast<std::size_t>(u_index(mesh, i + 1, j))] * dy;
                const double west_flux = options.density * state.u[static_cast<std::size_t>(u_index(mesh, i, j))] * dy;
                const double north_flux = options.density * state.v[static_cast<std::size_t>(v_index(mesh, i, j + 1))] * dx;
                const double south_flux = options.density * state.v[static_cast<std::size_t>(v_index(mesh, i, j))] * dx;
                const double imbalance = east_flux - west_flux + north_flux - south_flux;
                double aP = 0.0;
                const double d_e = dy / std::max(1e-12, u_diag[static_cast<std::size_t>(u_index(mesh, i + 1, j))]);
                const double d_w = dy / std::max(1e-12, u_diag[static_cast<std::size_t>(u_index(mesh, i, j))]);
                const double d_n = dx / std::max(1e-12, v_diag[static_cast<std::size_t>(v_index(mesh, i, j + 1))]);
                const double d_s = dx / std::max(1e-12, v_diag[static_cast<std::size_t>(v_index(mesh, i, j))]);
                const double a_e = options.density * d_e * dy;
                const double a_w = options.density * d_w * dy;
                const double a_n = options.density * d_n * dx;
                const double a_s = options.density * d_s * dx;
                aP = a_e + a_w + a_n + a_s;
                if (i + 1 < mesh.nx) {
                    p_triplets.emplace_back(row, mesh.index(i + 1, j), -a_e);
                } else {
                    p_rhs[static_cast<std::size_t>(row)] += a_e * 0.0;
                }
                if (i > 0) {
                    p_triplets.emplace_back(row, mesh.index(i - 1, j), -a_w);
                }
                if (j + 1 < mesh.ny) {
                    p_triplets.emplace_back(row, mesh.index(i, j + 1), -a_n);
                }
                if (j > 0) {
                    p_triplets.emplace_back(row, mesh.index(i, j - 1), -a_s);
                }
                p_triplets.emplace_back(row, row, aP);
                p_rhs[static_cast<std::size_t>(row)] = -imbalance;
            }
        }
        std::vector<linalg::Triplet> pinned;
        pinned.reserve(p_triplets.size());
        for (const auto& triplet : p_triplets) {
            const int row = std::get<0>(triplet);
            const int col = std::get<1>(triplet);
            if (row != 0 && col == 0) continue;
            if (row == 0 && col != 0) continue;
            pinned.push_back(triplet);
        }
        linalg::CsrMatrix p_matrix = linalg::from_triplets(mesh.cell_count(), mesh.cell_count(), pinned);
        linalg::Vector p_correction(p_count, 0.0);
        const auto p_result = linalg::conjugate_gradient(p_matrix, p_rhs, p_correction, linear_options);
        if (!p_result.converged) {
            // Keep the correction from the last iterate.
        }
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const int p = mesh.index(i, j);
                state.p[static_cast<std::size_t>(p)] += options.alpha_p * p_correction[static_cast<std::size_t>(p)];
            }
        }
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 1; i < mesh.nx; ++i) {
                const double d_u = dy / std::max(1e-12, u_diag[static_cast<std::size_t>(u_index(mesh, i, j))]);
                state.u[static_cast<std::size_t>(u_index(mesh, i, j))] -=
                    d_u * (p_correction[static_cast<std::size_t>(mesh.index(i, j))] -
                           p_correction[static_cast<std::size_t>(mesh.index(i - 1, j))]);
            }
        }
        for (int j = 1; j < mesh.ny; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const double d_v = dx / std::max(1e-12, v_diag[static_cast<std::size_t>(v_index(mesh, i, j))]);
                state.v[static_cast<std::size_t>(v_index(mesh, i, j))] -=
                    d_v * (p_correction[static_cast<std::size_t>(mesh.index(i, j))] -
                           p_correction[static_cast<std::size_t>(mesh.index(i, j - 1))]);
            }
        }
        // Enforce fixed wall velocities.
        for (int j = 0; j < mesh.ny; ++j) {
            state.u[static_cast<std::size_t>(u_index(mesh, 0, j))] = 0.0;
            state.u[static_cast<std::size_t>(u_index(mesh, mesh.nx, j))] = 0.0;
        }
        for (int i = 0; i < mesh.nx; ++i) {
            state.v[static_cast<std::size_t>(v_index(mesh, i, 0))] = 0.0;
            state.v[static_cast<std::size_t>(v_index(mesh, i, mesh.ny))] = 0.0;
        }

        result.iterations = iteration;
        result.continuity = continuity_residual(mesh, state);
        if (result.continuity <= options.tolerance) {
            result.converged = true;
            break;
        }
    }
    if (!options.checkpoint_path.empty()) {
        std::vector<FieldSnapshot> snapshots = {
            {"u", mesh.nx + 1, mesh.ny, state.u},
            {"v", mesh.nx, mesh.ny + 1, state.v},
            {"p", mesh.nx, mesh.ny, state.p},
        };
        if (!write_checkpoint(options.checkpoint_path, snapshots)) {
            throw std::runtime_error("cannot write SIMPLE checkpoint: " + options.checkpoint_path);
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
