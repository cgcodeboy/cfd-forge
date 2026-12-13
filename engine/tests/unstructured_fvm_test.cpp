#include <cmath>
#include <vector>

#include "algorithms/mesh/unstructured_fvm.hpp"
#include "algorithms/linalg/iterative.hpp"

using namespace cfdforge::algorithms;

int main() {
    UnstructuredMesh2D mesh;
    const int a = mesh.add_node(0.0, 0.0);
    const int b = mesh.add_node(1.0, 0.0);
    const int c = mesh.add_node(1.0, 1.0);
    const int d = mesh.add_node(0.0, 1.0);
    mesh.add_cell({a, b, c});
    mesh.add_cell({a, c, d});
    UnstructuredFVM fvm(mesh);
    if (fvm.face_count() != 5 || fvm.boundary_face_count() != 4) return 1;

    const std::vector<double> density(2, 1.0), u(2, 1.0), v(2, 0.0);
    const auto convection = assemble_unstructured_convection(fvm, density, u, v);
    if (convection.rows != 2 || convection.cols != 2) return 4;

    const std::vector<double> conductivity(2, 1.0);
    const std::vector<double> dirichlet(2, 0.0);
    const std::vector<double> source(2, 1.0);
    const auto system = assemble_unstructured_diffusion(fvm, conductivity, dirichlet, source);
    std::vector<double> solution(2, 0.0);
    const auto result = cfdforge::linalg::conjugate_gradient(system.matrix, system.rhs, solution, {2000, 1e-12, 30});
    if (!result.converged) return 2;

    const auto scalar = assemble_unstructured_scalar(fvm, conductivity, dirichlet, density, u, v, source);
    std::vector<double> scalar_solution(2, 0.0);
    const auto scalar_result = cfdforge::linalg::bicgstab(scalar.matrix, scalar.rhs, scalar_solution, {2000, 1e-10, 30});
    if (!scalar_result.converged) return 5;
    for (double value : scalar_solution) {
        if (!std::isfinite(value)) return 6;
    }
    for (double value : solution) {
        if (!std::isfinite(value) || value <= 0.0) return 3;
    }
    return 0;
}
