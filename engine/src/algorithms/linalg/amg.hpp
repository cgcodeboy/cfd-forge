#pragma once

#include "algorithms/linalg/csr.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {

// Two-level aggregation algebraic multigrid reference. Aggregates adjacent
// unknowns in pairs, forms the coarse matrix by summing fine coefficients and
// applies a V-cycle with Gauss-Seidel smoothing.
linalg::SolverResult aggregation_amg(const linalg::CsrMatrix& matrix, const linalg::Vector& rhs,
                                     linalg::Vector& solution, const linalg::SolverOptions& options);

}  // namespace cfdforge::algorithms
