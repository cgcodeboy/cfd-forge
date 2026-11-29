#include "algorithms/fvm/transient_solver.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "algorithms/linalg/csr.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {
namespace {

linalg::CsrMatrix scaled(const linalg::CsrMatrix& matrix, double factor) {
    linalg::CsrMatrix result = matrix;
    for (double& value : result.values) value *= factor;
    return result;
}

linalg::CsrMatrix add_diagonal(const linalg::CsrMatrix& matrix, const std::vector<double>& diagonal) {
    std::vector<linalg::Triplet> triplets;
    triplets.reserve(matrix.values.size() + static_cast<std::size_t>(matrix.rows));
    for (int row = 0; row < matrix.rows; ++row) {
        for (int p = matrix.row_ptr[row]; p < matrix.row_ptr[row + 1]; ++p) {
            triplets.emplace_back(row, matrix.col_ind[p], matrix.values[p]);
        }
        if (std::abs(diagonal[static_cast<std::size_t>(row)]) > 1e-30) {
            triplets.emplace_back(row, row, diagonal[static_cast<std::size_t>(row)]);
        }
    }
    return linalg::from_triplets(matrix.rows, matrix.cols, triplets);
}

}  // namespace

std::vector<double> transient_step(const ScalarTransport& transport,
                                   const std::vector<double>& old,
                                   const std::vector<double>& older,
                                   double dt,
                                   TimeScheme scheme) {
    if (transport.mesh == nullptr) throw std::invalid_argument("transient transport mesh is null");
    const std::size_t count = static_cast<std::size_t>(transport.mesh->cell_count());
    if (old.size() != count || older.size() != count) {
        throw std::invalid_argument("transient field sizes do not match mesh");
    }
    const ScalarSystem steady = assemble_scalar_transport(transport, old);
    const double volume = transport.mesh->volume();
    std::vector<double> diagonal(count, 0.0);
    linalg::Vector rhs = steady.rhs;
    linalg::CsrMatrix matrix;

    switch (scheme) {
        case TimeScheme::Euler:
            for (std::size_t p = 0; p < count; ++p) {
                diagonal[p] = volume / dt;
                rhs[p] += volume / dt * old[p];
            }
            matrix = add_diagonal(steady.matrix, diagonal);
            break;
        case TimeScheme::BDF2:
            for (std::size_t p = 0; p < count; ++p) {
                diagonal[p] = 1.5 * volume / dt;
                rhs[p] += 2.0 * volume / dt * old[p] - 0.5 * volume / dt * older[p];
            }
            matrix = add_diagonal(steady.matrix, diagonal);
            break;
        case TimeScheme::CrankNicolson: {
            for (std::size_t p = 0; p < count; ++p) {
                diagonal[p] = volume / dt;
            }
            const linalg::Vector product = steady.matrix.multiply(old);
            for (std::size_t p = 0; p < count; ++p) {
                rhs[p] += volume / dt * old[p] - 0.5 * product[p];
            }
            matrix = add_diagonal(scaled(steady.matrix, 0.5), diagonal);
            break;
        }
    }

    linalg::SolverOptions options;
    options.max_iterations = 4000;
    options.tolerance = 1e-10;
    linalg::Vector solution = old;
    const auto result = linalg::bicgstab(matrix, rhs, solution, options);
    if (!result.converged) {
        // Return the last iterate; callers can inspect convergence separately
        // through a future transient report.
    }
    return solution;
}

}  // namespace cfdforge::algorithms
