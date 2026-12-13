#include <cmath>
#include <vector>

#include "algorithms/linalg/iterative.hpp"
#include "algorithms/mesh/unstructured_fvm.hpp"

using namespace cfdforge::algorithms;

int main() {
    UnstructuredMesh2D mesh;
    const int a = mesh.add_node(0.0, 0.0);
    const int b = mesh.add_node(1.0, 0.0);
    const int c = mesh.add_node(1.0, 1.0);
    const int d = mesh.add_node(0.0, 1.0);
    const int mid = mesh.add_node(0.5, 0.5);
    mesh.add_cell({a, b, mid});
    mesh.add_cell({b, c, mid});
    mesh.add_cell({c, d, mid});
    mesh.add_cell({d, a, mid});
    UnstructuredFVM fvm(mesh);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> conductivity(count, 1.0);
    std::vector<double> dirichlet(count, 1.0);
    std::vector<double> exact(count, 1.0);
    const auto system = assemble_unstructured_diffusion_nonorth(
        fvm, conductivity, dirichlet, exact);
    std::vector<double> solution = exact;
    const auto result = cfdforge::linalg::bicgstab(
        system.matrix, system.rhs, solution, {4000, 1e-12, 30});
    if (!result.converged) return 1;
    for (double value : solution) {
        if (std::abs(value - 1.0) > 1e-9) return 2;
    }
    return 0;
}
