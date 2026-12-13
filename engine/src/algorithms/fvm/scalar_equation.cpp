#include "algorithms/fvm/scalar_equation.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>
#include <utility>

#include "algorithms/fvm/gradient.hpp"
#include "algorithms/fvm/non_orthogonal.hpp"

namespace cfdforge::algorithms {
namespace {

void add(std::map<int, double>& row, int column, double value) {
    if (std::abs(value) > 1e-30) row[column] += value;
}

int clamp_index(int value, int limit) {
    return std::max(0, std::min(limit - 1, value));
}

void add_convection(
    std::map<int, double>& row,
    const ScalarTransport& transport,
    const std::vector<double>& phi,
    int p, int d, int u, int uu,
    double mass_flux,
    double sign) {
    if (std::abs(mass_flux) < 1e-30) return;
    const auto coefficients = convection_face_value(
        phi, p, d, u, uu, mass_flux, transport.scheme, transport.limiter);
    for (const auto& coefficient : coefficients) {
        add(row, coefficient.index, sign * mass_flux * coefficient.coefficient);
    }
}

double face_diffusivity(const ScalarTransport& transport, int a, int b) {
    return 0.5 * (transport.gamma[static_cast<std::size_t>(a)] +
                  transport.gamma[static_cast<std::size_t>(b)]);
}

bool fixed_value_boundary(BoundaryType type) {
    return type == BoundaryType::Dirichlet || type == BoundaryType::Inlet;
}

bool zero_flux_boundary(BoundaryType type) {
    return type == BoundaryType::Symmetry || type == BoundaryType::Wall;
}

void add_boundary_convection(std::map<int, double>& row, double& rhs, int cell,
                             double mass_flux, double sign,
                             const BoundarySpec& boundary, double cell_value) {
    const double outward = sign * mass_flux;
    if (std::abs(outward) < 1e-30) return;
    if (fixed_value_boundary(boundary.type)) {
        if (outward >= 0.0) {
            add(row, cell, outward);
        } else {
            rhs -= outward * boundary.value;
        }
    } else {
        // Outlet / Robin / wall: zero-gradient convective treatment.
        add(row, cell, outward);
    }
    (void)cell_value;
}

void add_boundary_diffusion(std::map<int, double>& row, double& rhs, int cell,
                            double conductivity, double area, double half_distance,
                            const BoundarySpec& boundary) {
    if (fixed_value_boundary(boundary.type)) {
        const double conductance = conductivity * area / std::max(half_distance, 1e-30);
        add(row, cell, conductance);
        rhs += conductance * boundary.value;
    } else if (boundary.type == BoundaryType::Neumann || boundary.type == BoundaryType::Outlet) {
        rhs += boundary.value * area;
    } else if (boundary.type == BoundaryType::Robin) {
        // -k dT/dn = h (T - T_inf) at the boundary, discretized at the
        // half-cell distance. The effective conductance is h/(1 + h d/(2k)).
        const double h = boundary.coefficient;
        const double denominator = 1.0 + h * half_distance / std::max(conductivity, 1e-30);
        const double conductance = h * area / std::max(denominator, 1e-30);
        add(row, cell, conductance);
        rhs += conductance * boundary.value;
    } else if (!zero_flux_boundary(boundary.type)) {
        // Unknown boundary type: retain zero flux.
    }
}

}  // namespace

ScalarSystem assemble_scalar_transport(const ScalarTransport& transport, const std::vector<double>& phi) {
    if (transport.mesh == nullptr) throw std::invalid_argument("transport mesh is null");
    const auto& mesh = *transport.mesh;
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (phi.size() != count) throw std::invalid_argument("phi size does not match mesh");
    if (transport.gamma.size() != count || transport.u.size() != count || transport.v.size() != count) {
        throw std::invalid_argument("transport coefficient sizes do not match mesh");
    }

    const double dx = mesh.dx();
    const double dy = mesh.dy();
    const double volume = mesh.volume();
    std::vector<linalg::Triplet> triplets;
    triplets.reserve(count * 9);
    linalg::Vector right_hand_side(count, 0.0);
    std::vector<double> deferred(count, 0.0);
    std::vector<Gradient2D> gradients;
    if (std::abs(transport.non_orthogonality) > 1e-30 ||
        std::abs(transport.non_orthogonality_y) > 1e-30) {
        gradients = least_squares_gradient(mesh, phi);
    }
    const auto cell = [&mesh](int i, int j) {
        return mesh.index(clamp_index(i, mesh.nx), clamp_index(j, mesh.ny));
    };

    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            const double value = phi[static_cast<std::size_t>(p)];
            std::map<int, double> row;
            double rhs = 0.0;
            double diagonal = 0.0;

            // East face.
            {
                const int east = mesh.valid(i + 1, j) ? mesh.index(i + 1, j) : -1;
                const double u_face = 0.5 * (transport.u[static_cast<std::size_t>(p)] +
                                             (east >= 0 ? transport.u[static_cast<std::size_t>(east)]
                                                        : transport.u[static_cast<std::size_t>(p)]));
                const double flux = transport.density * u_face * dy;
                if (east >= 0) {
                    const int west = cell(i - 1, j);
                    const int east2 = cell(i + 2, j);
                    add_convection(row, transport, phi, p, east, west, east2, flux, 1.0);
                    const double diffusivity = face_diffusivity(transport, p, east);
                    const double conductance = diffusivity * dy / dx;
                    diagonal += conductance;
                    add(row, east, -conductance);
                    if (!gradients.empty()) {
                        const double skew = transport.non_orthogonality;
                        const double area = dy * std::sqrt(1.0 + skew * skew);
                        const FaceGeometry face{area, 1.0, skew, dx};
                        const Gradient2D gradient{
                            0.5 * (gradients[static_cast<std::size_t>(p)].dx +
                                   gradients[static_cast<std::size_t>(east)].dx),
                            0.5 * (gradients[static_cast<std::size_t>(p)].dy +
                                   gradients[static_cast<std::size_t>(east)].dy)};
                        const double total = non_orthogonal_diffusive_flux(
                            diffusivity, face, phi[static_cast<std::size_t>(p)],
                            phi[static_cast<std::size_t>(east)], gradient.dx, gradient.dy);
                        const double orthogonal = diffusivity * dy / dx *
                            (phi[static_cast<std::size_t>(east)] - phi[static_cast<std::size_t>(p)]);
                        const double correction = total - orthogonal;
                        deferred[static_cast<std::size_t>(p)] += correction;
                        deferred[static_cast<std::size_t>(east)] -= correction;
                    }
                } else {
                    add_boundary_convection(row, rhs, p, flux, 1.0, transport.boundaries.east, value);
                    add_boundary_diffusion(row, rhs, p, transport.gamma[static_cast<std::size_t>(p)],
                                           dy, dx * 0.5, transport.boundaries.east);
                }
            }

            // West face.
            {
                const int west = mesh.valid(i - 1, j) ? mesh.index(i - 1, j) : -1;
                const double u_face = 0.5 * (transport.u[static_cast<std::size_t>(p)] +
                                             (west >= 0 ? transport.u[static_cast<std::size_t>(west)]
                                                        : transport.u[static_cast<std::size_t>(p)]));
                const double flux = transport.density * u_face * dy;
                if (west >= 0) {
                    const int west2 = cell(i - 2, j);
                    const int east = cell(i + 1, j);
                    add_convection(row, transport, phi, west, p, west2, east, flux, -1.0);
                    const double diffusivity = face_diffusivity(transport, p, west);
                    const double conductance = diffusivity * dy / dx;
                    diagonal += conductance;
                    add(row, west, -conductance);
                } else {
                    add_boundary_convection(row, rhs, p, flux, -1.0, transport.boundaries.west, value);
                    add_boundary_diffusion(row, rhs, p, transport.gamma[static_cast<std::size_t>(p)],
                                           dy, dx * 0.5, transport.boundaries.west);
                }
            }

            // North face.
            {
                const int north = mesh.valid(i, j + 1) ? mesh.index(i, j + 1) : -1;
                const double v_face = 0.5 * (transport.v[static_cast<std::size_t>(p)] +
                                             (north >= 0 ? transport.v[static_cast<std::size_t>(north)]
                                                         : transport.v[static_cast<std::size_t>(p)]));
                const double flux = transport.density * v_face * dx;
                if (north >= 0) {
                    const int south = cell(i, j - 1);
                    const int north2 = cell(i, j + 2);
                    add_convection(row, transport, phi, p, north, south, north2, flux, 1.0);
                    const double diffusivity = face_diffusivity(transport, p, north);
                    const double conductance = diffusivity * dx / dy;
                    diagonal += conductance;
                    add(row, north, -conductance);
                    if (!gradients.empty()) {
                        const double skew = transport.non_orthogonality_y;
                        const double area = dx * std::sqrt(1.0 + skew * skew);
                        const FaceGeometry face{area, skew, 1.0, dy};
                        const Gradient2D gradient{
                            0.5 * (gradients[static_cast<std::size_t>(p)].dx +
                                   gradients[static_cast<std::size_t>(north)].dx),
                            0.5 * (gradients[static_cast<std::size_t>(p)].dy +
                                   gradients[static_cast<std::size_t>(north)].dy)};
                        const double total = non_orthogonal_diffusive_flux(
                            diffusivity, face, phi[static_cast<std::size_t>(p)],
                            phi[static_cast<std::size_t>(north)], gradient.dx, gradient.dy);
                        const double orthogonal = diffusivity * dx / dy *
                            (phi[static_cast<std::size_t>(north)] - phi[static_cast<std::size_t>(p)]);
                        const double correction = total - orthogonal;
                        deferred[static_cast<std::size_t>(p)] += correction;
                        deferred[static_cast<std::size_t>(north)] -= correction;
                    }
                } else {
                    add_boundary_convection(row, rhs, p, flux, 1.0, transport.boundaries.north, value);
                    add_boundary_diffusion(row, rhs, p, transport.gamma[static_cast<std::size_t>(p)],
                                           dx, dy * 0.5, transport.boundaries.north);
                }
            }

            // South face.
            {
                const int south = mesh.valid(i, j - 1) ? mesh.index(i, j - 1) : -1;
                const double v_face = 0.5 * (transport.v[static_cast<std::size_t>(p)] +
                                             (south >= 0 ? transport.v[static_cast<std::size_t>(south)]
                                                         : transport.v[static_cast<std::size_t>(p)]));
                const double flux = transport.density * v_face * dx;
                if (south >= 0) {
                    const int south2 = cell(i, j - 2);
                    const int north = cell(i, j + 1);
                    add_convection(row, transport, phi, south, p, south2, north, flux, -1.0);
                    const double diffusivity = face_diffusivity(transport, p, south);
                    const double conductance = diffusivity * dx / dy;
                    diagonal += conductance;
                    add(row, south, -conductance);
                } else {
                    add_boundary_convection(row, rhs, p, flux, -1.0, transport.boundaries.south, value);
                    add_boundary_diffusion(row, rhs, p, transport.gamma[static_cast<std::size_t>(p)],
                                           dx, dy * 0.5, transport.boundaries.south);
                }
            }

            if (!transport.source.empty()) rhs += transport.source[static_cast<std::size_t>(p)] * volume;
            if (!transport.source_derivative.empty()) {
                diagonal -= transport.source_derivative[static_cast<std::size_t>(p)] * volume;
            }
            add(row, p, diagonal);
            for (const auto& [column, coefficient] : row) {
                triplets.emplace_back(p, column, coefficient);
            }
            right_hand_side[static_cast<std::size_t>(p)] = rhs + deferred[static_cast<std::size_t>(p)];
        }
    }
    return {linalg::from_triplets(mesh.cell_count(), mesh.cell_count(), triplets), std::move(right_hand_side)};
}

}  // namespace cfdforge::algorithms
