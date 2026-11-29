#include "algorithms/linalg/amg.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace cfdforge::algorithms {

using linalg::CsrMatrix;
using linalg::SolverOptions;
using linalg::SolverResult;
using linalg::Triplet;
using linalg::Vector;
using linalg::from_triplets;
using linalg::norm;
using linalg::subtract;

namespace {

void gauss_seidel(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, int sweeps) {
    for (int sweep = 0; sweep < sweeps; ++sweep) {
        for (int i = 0; i < matrix.rows; ++i) {
            double sigma = 0.0;
            for (int p = matrix.row_ptr[i]; p < matrix.row_ptr[i + 1]; ++p) {
                if (matrix.col_ind[p] != i) sigma += matrix.values[p] * solution[static_cast<std::size_t>(matrix.col_ind[p])];
            }
            const double diagonal = matrix.diagonal(i);
            if (std::abs(diagonal) > 1e-30) solution[static_cast<std::size_t>(i)] = (rhs[static_cast<std::size_t>(i)] - sigma) / diagonal;
        }
    }
}

std::vector<int> clusters(int n) {
    std::vector<int> cluster(static_cast<std::size_t>(n), 0);
    for (int i = 0; i < n; ++i) cluster[static_cast<std::size_t>(i)] = i / 2;
    return cluster;
}

void coarsen(const CsrMatrix& fine, const std::vector<int>& cluster, int coarse_n,
             CsrMatrix& coarse) {
    std::vector<Triplet> triplets;
    for (int i = 0; i < fine.rows; ++i) {
        for (int p = fine.row_ptr[i]; p < fine.row_ptr[i + 1]; ++p) {
            const int j = fine.col_ind[p];
            triplets.emplace_back(cluster[static_cast<std::size_t>(i)],
                                  cluster[static_cast<std::size_t>(j)], fine.values[p]);
        }
    }
    coarse = from_triplets(coarse_n, coarse_n, triplets);
}

void restrict_rhs(const Vector& fine, const std::vector<int>& cluster, int coarse_n, Vector& coarse) {
    coarse.assign(static_cast<std::size_t>(coarse_n), 0.0);
    for (std::size_t i = 0; i < fine.size(); ++i) coarse[static_cast<std::size_t>(cluster[i])] += fine[i];
}

void prolong_add(const Vector& coarse, const std::vector<int>& cluster, Vector& fine) {
    for (std::size_t i = 0; i < fine.size(); ++i) fine[i] += coarse[static_cast<std::size_t>(cluster[i])];
}

void vcycle(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, int depth) {
    const int n = matrix.rows;
    if (n <= 4 || depth <= 0) {
        gauss_seidel(matrix, rhs, solution, 80);
        return;
    }
    gauss_seidel(matrix, rhs, solution, 2);
    Vector residual = subtract(rhs, matrix.multiply(solution));
    const int coarse_n = (n + 1) / 2;
    const auto cluster = clusters(n);
    CsrMatrix coarse_matrix;
    coarsen(matrix, cluster, coarse_n, coarse_matrix);
    Vector coarse_rhs;
    restrict_rhs(residual, cluster, coarse_n, coarse_rhs);
    Vector coarse_solution(static_cast<std::size_t>(coarse_n), 0.0);
    vcycle(coarse_matrix, coarse_rhs, coarse_solution, depth - 1);
    prolong_add(coarse_solution, cluster, solution);
    gauss_seidel(matrix, rhs, solution, 2);
}

}  // namespace

SolverResult aggregation_amg(const CsrMatrix& matrix, const Vector& rhs,
                             Vector& solution, const SolverOptions& options) {
    SolverResult result;
    result.method = "aggregation-amg";
    if (matrix.rows != matrix.cols || rhs.size() != static_cast<std::size_t>(matrix.rows) ||
        solution.size() != static_cast<std::size_t>(matrix.rows)) {
        return result;
    }
    const double denominator = std::max(1.0, norm(rhs));
    for (int cycle = 1; cycle <= options.max_iterations; ++cycle) {
        vcycle(matrix, rhs, solution, 8);
        result.iterations = cycle;
        result.residual = matrix.residual(solution, rhs) / denominator;
        if (result.residual <= options.tolerance) {
            result.converged = true;
            return result;
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
