#include <cmath>
#include <vector>

#include "algorithms/linalg/iterative.hpp"

using cfdforge::linalg::CsrMatrix;
using cfdforge::linalg::ILU0;
using cfdforge::linalg::SolverOptions;
using cfdforge::linalg::Triplet;
using cfdforge::linalg::Vector;
using cfdforge::linalg::from_triplets;

namespace {

CsrMatrix poisson_1d(int n) {
    std::vector<Triplet> triplets;
    for (int i = 0; i < n; ++i) {
        triplets.emplace_back(i, i, 2.0);
        if (i > 0) triplets.emplace_back(i, i - 1, -1.0);
        if (i + 1 < n) triplets.emplace_back(i, i + 1, -1.0);
    }
    return from_triplets(n, n, triplets);
}

bool converged(const cfdforge::linalg::SolverResult& result, double tolerance) {
    return result.converged && result.residual <= tolerance;
}

}  // namespace

int main() {
    const int n = 40;
    const CsrMatrix matrix = poisson_1d(n);
    const Vector rhs(static_cast<std::size_t>(n), 1.0);
    const SolverOptions options{4000, 1e-10, 30};

    Vector expected(static_cast<std::size_t>(n), 0.0);
    for (int i = 0; i < n; ++i) {
        expected[static_cast<std::size_t>(i)] = 0.5 * static_cast<double>((i + 1) * (n - i));
    }
    Vector x(static_cast<std::size_t>(n), 0.0);
    const auto cg = cfdforge::linalg::conjugate_gradient(matrix, rhs, x, options);
    if (!converged(cg, 1e-9)) return 1;
    double cg_error = 0.0;
    for (int i = 0; i < n; ++i) {
        cg_error = std::max(cg_error, std::abs(x[static_cast<std::size_t>(i)] - expected[static_cast<std::size_t>(i)]));
    }
    if (cg_error > 1e-8) return 11;

    x.assign(static_cast<std::size_t>(n), 0.0);
    const auto bicg = cfdforge::linalg::bicgstab(matrix, rhs, x, options);
    if (!converged(bicg, 1e-9)) return 2;

    x.assign(static_cast<std::size_t>(n), 0.0);
    const auto gmres = cfdforge::linalg::gmres(matrix, rhs, x, options);
    if (!converged(gmres, 1e-9)) return 3;

    x.assign(static_cast<std::size_t>(n), 0.0);
    const auto sor = cfdforge::linalg::sor(matrix, rhs, x, options, 1.8);
    if (!converged(sor, 1e-9)) return 4;

    x.assign(static_cast<std::size_t>(n), 0.0);
    const SolverOptions jacobi_options{200000, 1e-8, 30};
    const auto jacobi = cfdforge::linalg::jacobi(matrix, rhs, x, jacobi_options);
    if (!converged(jacobi, 1e-8)) return 5;

    Vector exact;
    ILU0 ilu;
    if (!ilu.factorize(matrix)) return 6;
    ilu.solve(rhs, exact);
    if (matrix.residual(exact, rhs) > 1e-8) return 7;
    for (int i = 0; i < n; ++i) {
        if (std::abs(exact[static_cast<std::size_t>(i)] - 0.5 * static_cast<double>((i + 1) * (n - i))) > 1e-8) return 12;
    }

    // A non-symmetric convection-diffusion style matrix should still work
    // with BiCGStab/GMRES (CG is intentionally not used here).
    std::vector<Triplet> nonsymmetric;
    for (int i = 0; i < n; ++i) {
        nonsymmetric.emplace_back(i, i, 2.0);
        if (i > 0) nonsymmetric.emplace_back(i, i - 1, -1.5);
        if (i + 1 < n) nonsymmetric.emplace_back(i, i + 1, -0.5);
    }
    const CsrMatrix convection = from_triplets(n, n, nonsymmetric);
    x.assign(static_cast<std::size_t>(n), 0.0);
    const auto nonsymmetric_result = cfdforge::linalg::bicgstab(convection, rhs, x, options);
    if (!converged(nonsymmetric_result, 1e-9)) return 8;

    return 0;
}
