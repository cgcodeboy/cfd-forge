#include "algorithms/mesh/unstructured_fvm.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>

namespace cfdforge::algorithms {
namespace {

std::uint64_t edge_key(int a, int b) {
    const std::uint32_t low = static_cast<std::uint32_t>(std::min(a, b));
    const std::uint32_t high = static_cast<std::uint32_t>(std::max(a, b));
    return (static_cast<std::uint64_t>(low) << 32) | high;
}

}  // namespace

UnstructuredFVM::UnstructuredFVM(const UnstructuredMesh2D& mesh) : mesh_(&mesh) {
    std::unordered_map<std::uint64_t, int> edge_to_face;
    for (int cell_id = 0; cell_id < mesh.cell_count(); ++cell_id) {
        const auto& cell = mesh.cell(cell_id);
        for (std::size_t i = 0; i < cell.nodes.size(); ++i) {
            const int a = cell.nodes[i];
            const int b = cell.nodes[(i + 1) % cell.nodes.size()];
            const std::uint64_t key = edge_key(a, b);
            const auto it = edge_to_face.find(key);
            if (it == edge_to_face.end()) {
                UnstructuredFace face;
                face.cell_a = cell_id;
                const auto& pa = mesh.node(a);
                const auto& pb = mesh.node(b);
                face.length = std::hypot(pb.x - pa.x, pb.y - pa.y);
                face.center_x = 0.5 * (pa.x + pb.x);
                face.center_y = 0.5 * (pa.y + pb.y);
                face.normal_x = -(pb.y - pa.y) / std::max(face.length, 1e-30);
                face.normal_y = (pb.x - pa.x) / std::max(face.length, 1e-30);
                const double outward = face.normal_x * (face.center_x - mesh.cell_center_x(cell_id)) +
                                       face.normal_y * (face.center_y - mesh.cell_center_y(cell_id));
                if (outward < 0.0) {
                    face.normal_x = -face.normal_x;
                    face.normal_y = -face.normal_y;
                }
                edge_to_face.emplace(key, static_cast<int>(faces_.size()));
                faces_.push_back(face);
            } else {
                auto& face = faces_[static_cast<std::size_t>(it->second)];
                face.cell_b = cell_id;
                const double direction = face.normal_x *
                    (mesh.cell_center_x(cell_id) - mesh.cell_center_x(face.cell_a)) +
                    face.normal_y * (mesh.cell_center_y(cell_id) - mesh.cell_center_y(face.cell_a));
                if (direction < 0.0) {
                    face.normal_x = -face.normal_x;
                    face.normal_y = -face.normal_y;
                }
            }
        }
    }
}

int UnstructuredFVM::boundary_face_count() const {
    int count = 0;
    for (const auto& face : faces_) {
        if (face.cell_b < 0) ++count;
    }
    return count;
}

linalg::CsrMatrix assemble_unstructured_convection(
    const UnstructuredFVM& fvm,
    const std::vector<double>& density,
    const std::vector<double>& u,
    const std::vector<double>& v) {
    const auto& mesh = fvm.mesh();
    const int cells = mesh.cell_count();
    if (density.size() != static_cast<std::size_t>(cells) ||
        u.size() != static_cast<std::size_t>(cells) ||
        v.size() != static_cast<std::size_t>(cells)) {
        throw std::invalid_argument("convection field sizes do not match mesh");
    }
    std::vector<linalg::Triplet> triplets;
    for (const auto& face : fvm.faces()) {
        const int a = face.cell_a;
        const int b = face.cell_b;
        const double xa = mesh.cell_center_x(a);
        const double ya = mesh.cell_center_y(a);
        double nx = face.center_x - xa;
        double ny = face.center_y - ya;
        const double normal_length = std::hypot(nx, ny);
        if (normal_length < 1e-30) continue;
        nx /= normal_length;
        ny /= normal_length;
        const double face_u = b >= 0 ? 0.5 * (u[static_cast<std::size_t>(a)] + u[static_cast<std::size_t>(b)])
                                     : u[static_cast<std::size_t>(a)];
        const double face_v = b >= 0 ? 0.5 * (v[static_cast<std::size_t>(a)] + v[static_cast<std::size_t>(b)])
                                     : v[static_cast<std::size_t>(a)];
        const double rho = b >= 0 ? 0.5 * (density[static_cast<std::size_t>(a)] + density[static_cast<std::size_t>(b)])
                                  : density[static_cast<std::size_t>(a)];
        const double mass_flux = rho * (face_u * nx + face_v * ny) * face.length;
        if (b < 0) {
            // Transmissive boundary: use the interior cell value.
            triplets.emplace_back(a, a, mass_flux);
            continue;
        }
        if (mass_flux >= 0.0) {
            triplets.emplace_back(a, a, mass_flux);
            triplets.emplace_back(b, a, -mass_flux);
        } else {
            triplets.emplace_back(a, b, mass_flux);
            triplets.emplace_back(b, b, -mass_flux);
        }
    }
    return linalg::from_triplets(cells, cells, triplets);
}

std::vector<UnstructuredGradient> unstructured_gradient(
    const UnstructuredFVM& fvm, const std::vector<double>& field) {
    const auto& mesh = fvm.mesh();
    const int cells = mesh.cell_count();
    if (field.size() != static_cast<std::size_t>(cells)) {
        throw std::invalid_argument("field size does not match mesh");
    }
    std::vector<std::vector<int>> neighbors(static_cast<std::size_t>(cells));
    for (const auto& face : fvm.faces()) {
        if (face.cell_b < 0) continue;
        neighbors[static_cast<std::size_t>(face.cell_a)].push_back(face.cell_b);
        neighbors[static_cast<std::size_t>(face.cell_b)].push_back(face.cell_a);
    }
    std::vector<UnstructuredGradient> gradients(static_cast<std::size_t>(cells));
    for (int cell = 0; cell < cells; ++cell) {
        double a = 0.0, b = 0.0, c = 0.0, rx = 0.0, ry = 0.0;
        for (int neighbor : neighbors[static_cast<std::size_t>(cell)]) {
            const double dx = mesh.cell_center_x(neighbor) - mesh.cell_center_x(cell);
            const double dy = mesh.cell_center_y(neighbor) - mesh.cell_center_y(cell);
            const double delta = field[static_cast<std::size_t>(neighbor)] -
                                 field[static_cast<std::size_t>(cell)];
            a += dx * dx;
            b += dx * dy;
            c += dy * dy;
            rx += dx * delta;
            ry += dy * delta;
        }
        const double determinant = a * c - b * b;
        if (std::abs(determinant) < 1e-30) continue;
        gradients[static_cast<std::size_t>(cell)].dx = (c * rx - b * ry) / determinant;
        gradients[static_cast<std::size_t>(cell)].dy = (a * ry - b * rx) / determinant;
    }
    return gradients;
}

UnstructuredScalarSystem assemble_unstructured_diffusion_nonorth(
    const UnstructuredFVM& fvm,
    const std::vector<double>& conductivity,
    const std::vector<double>& dirichlet,
    const std::vector<double>& phi,
    const std::vector<double>& source) {
    const auto& mesh = fvm.mesh();
    const int cells = mesh.cell_count();
    if (phi.size() != static_cast<std::size_t>(cells)) {
        throw std::invalid_argument("phi size does not match mesh");
    }
    const auto base = assemble_unstructured_diffusion(fvm, conductivity, dirichlet, source);
    const auto gradients = unstructured_gradient(fvm, phi);
    linalg::Vector rhs = base.rhs;
    for (const auto& face : fvm.faces()) {
        const int a = face.cell_a;
        const int b = face.cell_b;
        const double target_x = b >= 0 ? mesh.cell_center_x(b) : face.center_x;
        const double target_y = b >= 0 ? mesh.cell_center_y(b) : face.center_y;
        const double dx = target_x - mesh.cell_center_x(a);
        const double dy = target_y - mesh.cell_center_y(a);
        const double distance = std::max(std::hypot(dx, dy), 1e-12);
        const double dhat_x = dx / distance;
        const double dhat_y = dy / distance;
        const double gamma = b >= 0
            ? 2.0 * conductivity[static_cast<std::size_t>(a)] *
              conductivity[static_cast<std::size_t>(b)] /
              std::max(conductivity[static_cast<std::size_t>(a)] +
                       conductivity[static_cast<std::size_t>(b)], 1e-30)
            : conductivity[static_cast<std::size_t>(a)];
        const double nx = face.normal_x;
        const double ny = face.normal_y;
        const double normal_dot_direction = nx * dhat_x + ny * dhat_y;
        const double gx = b >= 0
            ? 0.5 * (gradients[static_cast<std::size_t>(a)].dx +
                     gradients[static_cast<std::size_t>(b)].dx)
            : gradients[static_cast<std::size_t>(a)].dx;
        const double gy = b >= 0
            ? 0.5 * (gradients[static_cast<std::size_t>(a)].dy +
                     gradients[static_cast<std::size_t>(b)].dy)
            : gradients[static_cast<std::size_t>(a)].dy;
        const double correction = gamma * face.length *
            (gx * (nx - normal_dot_direction * dhat_x) +
             gy * (ny - normal_dot_direction * dhat_y));
        rhs[static_cast<std::size_t>(a)] += correction;
        if (b >= 0) rhs[static_cast<std::size_t>(b)] -= correction;
    }
    return {base.matrix, rhs};
}

UnstructuredScalarSystem assemble_unstructured_scalar(
    const UnstructuredFVM& fvm,
    const std::vector<double>& conductivity,
    const std::vector<double>& dirichlet,
    const std::vector<double>& density,
    const std::vector<double>& u,
    const std::vector<double>& v,
    const std::vector<double>& source) {
    const auto diffusion = assemble_unstructured_diffusion(fvm, conductivity, dirichlet, source);
    const auto convection = assemble_unstructured_convection(fvm, density, u, v);
    std::vector<linalg::Triplet> triplets;
    const int cells = diffusion.matrix.rows;
    for (int row = 0; row < cells; ++row) {
        for (int p = diffusion.matrix.row_ptr[row]; p < diffusion.matrix.row_ptr[row + 1]; ++p) {
            triplets.emplace_back(row, diffusion.matrix.col_ind[p], diffusion.matrix.values[p]);
        }
        for (int p = convection.row_ptr[row]; p < convection.row_ptr[row + 1]; ++p) {
            triplets.emplace_back(row, convection.col_ind[p], convection.values[p]);
        }
    }
    return {linalg::from_triplets(cells, cells, triplets), diffusion.rhs};
}

UnstructuredDiffusionSystem assemble_unstructured_diffusion(
    const UnstructuredFVM& fvm,
    const std::vector<double>& conductivity,
    const std::vector<double>& dirichlet,
    const std::vector<double>& source) {
    const auto& mesh = fvm.mesh();
    const int cells = mesh.cell_count();
    if (conductivity.size() != static_cast<std::size_t>(cells)) {
        throw std::invalid_argument("conductivity size does not match mesh");
    }
    if (!dirichlet.empty() && dirichlet.size() != static_cast<std::size_t>(cells)) {
        throw std::invalid_argument("dirichlet size does not match mesh");
    }
    if (!source.empty() && source.size() != static_cast<std::size_t>(cells)) {
        throw std::invalid_argument("source size does not match mesh");
    }
    std::vector<linalg::Triplet> triplets;
    linalg::Vector rhs(static_cast<std::size_t>(cells), 0.0);
    for (const auto& face : fvm.faces()) {
        const int a = face.cell_a;
        const int b = face.cell_b;
        if (b >= 0) {
            const double dx = mesh.cell_center_x(a) - mesh.cell_center_x(b);
            const double dy = mesh.cell_center_y(a) - mesh.cell_center_y(b);
            const double distance = std::max(std::hypot(dx, dy), 1e-12);
            const double k = 2.0 * conductivity[static_cast<std::size_t>(a)] *
                             conductivity[static_cast<std::size_t>(b)] /
                             std::max(conductivity[static_cast<std::size_t>(a)] +
                                      conductivity[static_cast<std::size_t>(b)], 1e-30);
            const double conductance = k * face.length / distance;
            triplets.emplace_back(a, a, conductance);
            triplets.emplace_back(b, b, conductance);
            triplets.emplace_back(a, b, -conductance);
            triplets.emplace_back(b, a, -conductance);
        } else if (!dirichlet.empty()) {
            const double dx = mesh.cell_center_x(a) - face.center_x;
            const double dy = mesh.cell_center_y(a) - face.center_y;
            const double distance = std::max(std::hypot(dx, dy), 1e-12);
            const double conductance = conductivity[static_cast<std::size_t>(a)] * face.length / distance;
            triplets.emplace_back(a, a, conductance);
            rhs[static_cast<std::size_t>(a)] += conductance * dirichlet[static_cast<std::size_t>(a)];
        }
    }
    if (!source.empty()) {
        for (int cell = 0; cell < cells; ++cell) {
            rhs[static_cast<std::size_t>(cell)] += source[static_cast<std::size_t>(cell)] * mesh.cell_area(cell);
        }
    }
    return {linalg::from_triplets(cells, cells, triplets), rhs};
}

}  // namespace cfdforge::algorithms
