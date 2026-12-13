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
                edge_to_face.emplace(key, static_cast<int>(faces_.size()));
                faces_.push_back(face);
            } else {
                faces_[static_cast<std::size_t>(it->second)].cell_b = cell_id;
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
