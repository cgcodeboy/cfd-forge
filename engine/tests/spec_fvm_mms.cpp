#include <cmath>
#include <vector>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"

using namespace cfdforge::algorithms;

namespace {

constexpr double pi = 3.14159265358979323846;

struct Result {
    double error = 0.0;
    double residual = 0.0;
    bool converged = false;
};

Result solve_mms(int nx, int ny) {
    const StructuredMesh2D mesh(nx, ny);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma.assign(count, 1.0);
    transport.u.assign(count, 0.0);
    transport.v.assign(count, 0.0);
    transport.boundaries.west = {BoundaryType::Dirichlet, 0.0};
    transport.boundaries.east = {BoundaryType::Dirichlet, 0.0};
    transport.source.assign(count, 0.0);
    for (int j = 0; j < ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            const double x = mesh.x_center(i);
            const double value = pi * pi * std::sin(pi * x);
            transport.source[static_cast<std::size_t>(mesh.index(i, j))] = value;
        }
    }
    const auto system = assemble_scalar_transport(transport, std::vector<double>(count, 0.0));
    std::vector<double> solution(count, 0.0);
    const auto result = cfdforge::linalg::conjugate_gradient(
        system.matrix, system.rhs, solution, {4000, 1e-12, 30});
    Result output;
    output.converged = result.converged;
    output.residual = result.residual;
    for (int j = 0; j < ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            const double exact = std::sin(pi * mesh.x_center(i));
            output.error = std::max(output.error, std::abs(solution[static_cast<std::size_t>(mesh.index(i, j))] - exact));
        }
    }
    return output;
}

}  // namespace

int main() {
    const auto coarse = solve_mms(20, 4);
    const auto fine = solve_mms(40, 4);
    if (!coarse.converged || !fine.converged) return 1;
    if (!std::isfinite(coarse.error) || !std::isfinite(fine.error)) return 2;
    if (fine.error >= coarse.error) return 3;
    const double order = std::log(coarse.error / fine.error) / std::log(2.0);
    if (order < 1.7) return 4;  // second-order central diffusion on a smooth solution
    return 0;
}
