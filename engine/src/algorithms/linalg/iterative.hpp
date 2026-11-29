#pragma once

#include <string>

#include "algorithms/linalg/csr.hpp"

namespace cfdforge::linalg {

struct SolverOptions {
    int max_iterations = 500;
    double tolerance = 1e-8;
    int restart = 30;
};

struct SolverResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
    std::string method;
};

SolverResult jacobi(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options);
SolverResult sor(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options, double omega);
SolverResult conjugate_gradient(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options);
SolverResult bicgstab(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options);
SolverResult gmres(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options);

}  // namespace cfdforge::linalg
