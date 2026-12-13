#include "algorithms/flow/projection.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>
#include <utility>

#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {
namespace {

double u_at(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j,
            const ProjectionOptions& options) {
    if (i < 0 || i >= mesh.nx || j < 0 || j >= mesh.ny) {
        if (options.lid_driven && j >= mesh.ny) return options.lid_velocity;
        return 0.0;
    }
    return state.u[static_cast<std::size_t>(mesh.index(i, j))];
}

double v_at(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j) {
    if (i < 0 || i >= mesh.nx || j < 0 || j >= mesh.ny) return 0.0;
    return state.v[static_cast<std::size_t>(mesh.index(i, j))];
}

double p_at(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j) {
    i = std::clamp(i, 0, mesh.nx - 1);
    j = std::clamp(j, 0, mesh.ny - 1);
    return state.p[static_cast<std::size_t>(mesh.index(i, j))];
}

double u_face_east(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j) {
    if (!state.u_face.empty()) return state.u_face[static_cast<std::size_t>(j * (mesh.nx + 1) + i + 1)];
    if (i + 1 >= mesh.nx) return 0.0;
    return 0.5 * (state.u[static_cast<std::size_t>(mesh.index(i, j))] +
                  state.u[static_cast<std::size_t>(mesh.index(i + 1, j))]);
}

double u_face_west(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j) {
    if (!state.u_face.empty()) return state.u_face[static_cast<std::size_t>(j * (mesh.nx + 1) + i)];
    if (i <= 0) return 0.0;
    return 0.5 * (state.u[static_cast<std::size_t>(mesh.index(i - 1, j))] +
                  state.u[static_cast<std::size_t>(mesh.index(i, j))]);
}

double v_face_north(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j) {
    if (!state.v_face.empty()) return state.v_face[static_cast<std::size_t>((j + 1) * mesh.nx + i)];
    if (j + 1 >= mesh.ny) return 0.0;
    return 0.5 * (state.v[static_cast<std::size_t>(mesh.index(i, j))] +
                  state.v[static_cast<std::size_t>(mesh.index(i, j + 1))]);
}

double v_face_south(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j) {
    if (!state.v_face.empty()) return state.v_face[static_cast<std::size_t>(j * mesh.nx + i)];
    if (j <= 0) return 0.0;
    return 0.5 * (state.v[static_cast<std::size_t>(mesh.index(i, j - 1))] +
                  state.v[static_cast<std::size_t>(mesh.index(i, j))]);
}

double divergence_at(const StructuredMesh2D& mesh, const FlowField2D& state, int i, int j) {
    return (u_face_east(mesh, state, i, j) - u_face_west(mesh, state, i, j)) / mesh.dx() +
           (v_face_north(mesh, state, i, j) - v_face_south(mesh, state, i, j)) / mesh.dy();
}


void apply_velocity_boundaries(const StructuredMesh2D& mesh, FlowField2D& state,
                               const ProjectionOptions& options) {
    if (!state.u_face.empty()) {
        for (int j = 0; j < mesh.ny; ++j) {
            state.u_face[static_cast<std::size_t>(j * (mesh.nx + 1))] = 0.0;
            state.u_face[static_cast<std::size_t>(j * (mesh.nx + 1) + mesh.nx)] = 0.0;
        }
    }
    if (!state.v_face.empty()) {
        for (int i = 0; i < mesh.nx; ++i) {
            state.v_face[static_cast<std::size_t>(i)] = 0.0;
            state.v_face[static_cast<std::size_t>(mesh.ny * mesh.nx + i)] = 0.0;
        }
    }
    for (int j = 0; j < mesh.ny; ++j) {
        state.u[static_cast<std::size_t>(mesh.index(0, j))] = 0.0;
        state.u[static_cast<std::size_t>(mesh.index(mesh.nx - 1, j))] = 0.0;
    }
    for (int i = 0; i < mesh.nx; ++i) {
        state.v[static_cast<std::size_t>(mesh.index(i, 0))] = 0.0;
        state.v[static_cast<std::size_t>(mesh.index(i, mesh.ny - 1))] = 0.0;
        state.u[static_cast<std::size_t>(mesh.index(i, 0))] = 0.0;
    }
    if (options.lid_driven) {
        for (int i = 0; i < mesh.nx; ++i) {
            state.u[static_cast<std::size_t>(mesh.index(i, mesh.ny - 1))] = options.lid_velocity;
        }
    }
}

}  // namespace

double divergence(const StructuredMesh2D& mesh, const FlowField2D& state) {
    // Wall cells can carry a tangential-velocity discontinuity; report the
    // interior discrete divergence used by the projection solve.
    double maximum = 0.0;
    for (int j = 1; j + 1 < mesh.ny; ++j) {
        for (int i = 1; i + 1 < mesh.nx; ++i) {
            maximum = std::max(maximum, std::abs(divergence_at(mesh, state, i, j)));
        }
    }
    return maximum;
}

FlowField2D projection_step(const StructuredMesh2D& mesh,
                            const FlowField2D& state,
                            const ProjectionOptions& options) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (state.u.size() != count || state.v.size() != count || state.p.size() != count) {
        throw std::invalid_argument("flow field sizes do not match mesh");
    }
    if (!(options.dt > 0.0) || !(options.viscosity >= 0.0)) {
        throw std::invalid_argument("invalid projection time step or viscosity");
    }
    FlowField2D next = state;
    next.u_face.assign(static_cast<std::size_t>((mesh.nx + 1) * mesh.ny), 0.0);
    next.v_face.assign(static_cast<std::size_t>(mesh.nx * (mesh.ny + 1)), 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i <= mesh.nx; ++i) {
            const double west = i > 0 ? state.u[static_cast<std::size_t>(mesh.index(i - 1, j))] : 0.0;
            const double east = i < mesh.nx ? state.u[static_cast<std::size_t>(mesh.index(i, j))] : 0.0;
            next.u_face[static_cast<std::size_t>(j * (mesh.nx + 1) + i)] = 0.5 * (west + east);
        }
    }
    for (int j = 0; j <= mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double south = j > 0 ? state.v[static_cast<std::size_t>(mesh.index(i, j - 1))] : 0.0;
            const double north = j < mesh.ny ? state.v[static_cast<std::size_t>(mesh.index(i, j))] : 0.0;
            next.v_face[static_cast<std::size_t>(j * mesh.nx + i)] = 0.5 * (south + north);
        }
    }
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double dt = options.dt;

    // Momentum predictor with explicit upwind advection and central diffusion.
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            const double u_p = state.u[static_cast<std::size_t>(p)];
            const double v_p = state.v[static_cast<std::size_t>(p)];
            const double u_e = 0.5 * (u_p + u_at(mesh, state, i + 1, j, options));
            const double u_w = 0.5 * (u_p + u_at(mesh, state, i - 1, j, options));
            const double v_n = 0.5 * (v_p + v_at(mesh, state, i, j + 1));
            const double v_s = 0.5 * (v_p + v_at(mesh, state, i, j - 1));
            const double u_n = u_at(mesh, state, i, j + 1, options);
            const double u_s = u_at(mesh, state, i, j - 1, options);
            const double v_e = v_at(mesh, state, i + 1, j);
            const double v_w = v_at(mesh, state, i - 1, j);
            const double conv_u = (u_e * (u_e > 0.0 ? u_p : u_at(mesh, state, i + 1, j, options)) -
                                   u_w * (u_w > 0.0 ? u_at(mesh, state, i - 1, j, options) : u_p)) / dx +
                                  (v_n * (v_n > 0.0 ? u_p : u_n) -
                                   v_s * (v_s > 0.0 ? u_s : u_p)) / dy;
            const double conv_v = (u_e * (u_e > 0.0 ? v_p : v_e) -
                                   u_w * (u_w > 0.0 ? v_w : v_p)) / dx +
                                  (v_n * (v_n > 0.0 ? v_p : v_at(mesh, state, i, j + 1)) -
                                   v_s * (v_s > 0.0 ? v_at(mesh, state, i, j - 1) : v_p)) / dy;
            const double lap_u = (u_at(mesh, state, i + 1, j, options) - 2.0 * u_p +
                                  u_at(mesh, state, i - 1, j, options)) / (dx * dx) +
                                 (u_n - 2.0 * u_p + u_s) / (dy * dy);
            const double lap_v = (v_e - 2.0 * v_p + v_w) / (dx * dx) +
                                 (v_at(mesh, state, i, j + 1) - 2.0 * v_p +
                                  v_at(mesh, state, i, j - 1)) / (dy * dy);
            const double force_x = options.body_force_x.empty()
                ? 0.0 : options.body_force_x[static_cast<std::size_t>(p)];
            const double force_y = options.body_force_y.empty()
                ? 0.0 : options.body_force_y[static_cast<std::size_t>(p)];
            next.u[static_cast<std::size_t>(p)] = u_p + dt * (-conv_u + options.viscosity * lap_u + force_x);
            next.v[static_cast<std::size_t>(p)] = v_p + dt * (-conv_v + options.viscosity * lap_v + force_y);
        }
    }
    apply_velocity_boundaries(mesh, next, options);

    // Rebuild face velocities from the momentum predictor before taking the
    // divergence used by the pressure Poisson equation.
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i <= mesh.nx; ++i) {
            const double west = i > 0 ? next.u[static_cast<std::size_t>(mesh.index(i - 1, j))] : 0.0;
            const double east = i < mesh.nx ? next.u[static_cast<std::size_t>(mesh.index(i, j))] : 0.0;
            next.u_face[static_cast<std::size_t>(j * (mesh.nx + 1) + i)] = 0.5 * (west + east);
        }
    }
    for (int j = 0; j <= mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double south = j > 0 ? next.v[static_cast<std::size_t>(mesh.index(i, j - 1))] : 0.0;
            const double north = j < mesh.ny ? next.v[static_cast<std::size_t>(mesh.index(i, j))] : 0.0;
            next.v_face[static_cast<std::size_t>(j * mesh.nx + i)] = 0.5 * (south + north);
        }
    }

    // Pressure-correction Poisson operator: -laplacian(p') = -div(u*)/dt,
    // Neumann on walls, with cell 0 pinned.
    std::vector<linalg::Triplet> triplets;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            if (p == 0) {
                triplets.emplace_back(p, p, 1.0);
                continue;
            }
            double diagonal = 0.0;
            if (i > 0) {
                diagonal += 1.0 / (dx * dx);
                triplets.emplace_back(p, mesh.index(i - 1, j), -1.0 / (dx * dx));
            }
            if (i + 1 < mesh.nx) {
                diagonal += 1.0 / (dx * dx);
                triplets.emplace_back(p, mesh.index(i + 1, j), -1.0 / (dx * dx));
            }
            if (j > 0) {
                diagonal += 1.0 / (dy * dy);
                triplets.emplace_back(p, mesh.index(i, j - 1), -1.0 / (dy * dy));
            }
            if (j + 1 < mesh.ny) {
                diagonal += 1.0 / (dy * dy);
                triplets.emplace_back(p, mesh.index(i, j + 1), -1.0 / (dy * dy));
            }
            triplets.emplace_back(p, p, diagonal);
        }
    }
    std::vector<linalg::Triplet> pinned;
    pinned.reserve(triplets.size());
    for (const auto& triplet : triplets) {
        const int row = std::get<0>(triplet);
        const int col = std::get<1>(triplet);
        if (row != 0 && col == 0) continue;
        if (row == 0 && col != 0) continue;
        pinned.push_back(triplet);
    }
    const linalg::CsrMatrix pressure_matrix = linalg::from_triplets(mesh.cell_count(), mesh.cell_count(), pinned);
    linalg::SolverOptions pressure_options;
    pressure_options.max_iterations = options.pressure_iterations;
    pressure_options.tolerance = options.pressure_tolerance;

    const int corrections = std::max(1, options.pressure_corrections);
    for (int correction = 0; correction < corrections; ++correction) {
        linalg::Vector rhs(count, 0.0);
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const int p = mesh.index(i, j);
                rhs[static_cast<std::size_t>(p)] = p == 0 ? 0.0 : -divergence_at(mesh, next, i, j) / dt;
            }
        }
        linalg::Vector pressure(count, 0.0);
        const auto pressure_result = linalg::conjugate_gradient(pressure_matrix, rhs, pressure, pressure_options);
        if (!pressure_result.converged) {
            throw std::runtime_error("pressure correction did not converge");
        }
        for (int p = 0; p < mesh.cell_count(); ++p) {
            next.p[static_cast<std::size_t>(p)] += pressure[static_cast<std::size_t>(p)];
        }

        std::vector<double> corrected_u = next.u_face;
        std::vector<double> corrected_v = next.v_face;
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 0; i <= mesh.nx; ++i) {
                const std::size_t index = static_cast<std::size_t>(j * (mesh.nx + 1) + i);
                if (i == 0 || i == mesh.nx) {
                    corrected_u[index] = 0.0;
                } else {
                    corrected_u[index] -= dt * (pressure[static_cast<std::size_t>(mesh.index(i, j))] -
                                                pressure[static_cast<std::size_t>(mesh.index(i - 1, j))]) / dx;
                }
            }
        }
        for (int j = 0; j <= mesh.ny; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const std::size_t index = static_cast<std::size_t>(j * mesh.nx + i);
                if (j == 0 || j == mesh.ny) {
                    corrected_v[index] = 0.0;
                } else {
                    corrected_v[index] -= dt * (pressure[static_cast<std::size_t>(mesh.index(i, j))] -
                                                pressure[static_cast<std::size_t>(mesh.index(i, j - 1))]) / dy;
                }
            }
        }
        next.u_face = std::move(corrected_u);
        next.v_face = std::move(corrected_v);
    }

    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            next.u[static_cast<std::size_t>(p)] =
                0.5 * (next.u_face[static_cast<std::size_t>(j * (mesh.nx + 1) + i)] +
                       next.u_face[static_cast<std::size_t>(j * (mesh.nx + 1) + i + 1)]);
            next.v[static_cast<std::size_t>(p)] =
                0.5 * (next.v_face[static_cast<std::size_t>(j * mesh.nx + i)] +
                       next.v_face[static_cast<std::size_t>((j + 1) * mesh.nx + i)]);
        }
    }
    apply_velocity_boundaries(mesh, next, options);
    return next;
}

}  // namespace cfdforge::algorithms
