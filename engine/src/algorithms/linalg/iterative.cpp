#include "algorithms/linalg/iterative.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace cfdforge::linalg {
namespace {

double relative_residual(const CsrMatrix& matrix, const Vector& solution, const Vector& rhs) {
    const double denominator = std::max(1.0, norm(rhs));
    return matrix.residual(solution, rhs) / denominator;
}

bool check_dimensions(const CsrMatrix& matrix, const Vector& rhs, const Vector& solution) {
    return matrix.rows == matrix.cols && rhs.size() == static_cast<std::size_t>(matrix.rows) &&
           solution.size() == static_cast<std::size_t>(matrix.rows);
}

}  // namespace

SolverResult jacobi(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options) {
    SolverResult result;
    result.method = "jacobi";
    if (!check_dimensions(matrix, rhs, solution)) return result;
    Vector next(solution.size());
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        for (int i = 0; i < matrix.rows; ++i) {
            double sigma = 0.0;
            for (int p = matrix.row_ptr[i]; p < matrix.row_ptr[i + 1]; ++p) {
                if (matrix.col_ind[p] != i) sigma += matrix.values[p] * solution[matrix.col_ind[p]];
            }
            const double diagonal = matrix.diagonal(i);
            if (std::abs(diagonal) < 1e-30) return result;
            next[i] = (rhs[i] - sigma) / diagonal;
        }
        solution = next;
        result.iterations = iteration;
        result.residual = relative_residual(matrix, solution, rhs);
        if (result.residual <= options.tolerance) {
            result.converged = true;
            return result;
        }
    }
    return result;
}

SolverResult sor(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options, double omega) {
    SolverResult result;
    result.method = "sor";
    if (!check_dimensions(matrix, rhs, solution)) return result;
    if (!(omega > 0.0 && omega < 2.0)) return result;
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        for (int i = 0; i < matrix.rows; ++i) {
            double sigma = 0.0;
            for (int p = matrix.row_ptr[i]; p < matrix.row_ptr[i + 1]; ++p) {
                if (matrix.col_ind[p] != i) sigma += matrix.values[p] * solution[matrix.col_ind[p]];
            }
            const double diagonal = matrix.diagonal(i);
            if (std::abs(diagonal) < 1e-30) return result;
            const double gauss_seidel = (rhs[i] - sigma) / diagonal;
            solution[i] += omega * (gauss_seidel - solution[i]);
        }
        result.iterations = iteration;
        result.residual = relative_residual(matrix, solution, rhs);
        if (result.residual <= options.tolerance) {
            result.converged = true;
            return result;
        }
    }
    return result;
}

SolverResult conjugate_gradient(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options) {
    SolverResult result;
    result.method = "cg";
    if (!check_dimensions(matrix, rhs, solution)) return result;
    Vector residual = subtract(rhs, matrix.multiply(solution));
    Vector direction = residual;
    double residual_norm = dot(residual, residual);
    result.residual = std::sqrt(residual_norm) / std::max(1.0, norm(rhs));
    if (result.residual <= options.tolerance) {
        result.converged = true;
        return result;
    }
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        const Vector product = matrix.multiply(direction);
        const double denominator = dot(direction, product);
        if (std::abs(denominator) < 1e-30) return result;
        const double alpha = residual_norm / denominator;
        solution = add_scaled(solution, alpha, direction);
        residual = add_scaled(residual, -alpha, product);
        const double next_norm = dot(residual, residual);
        result.iterations = iteration;
        result.residual = std::sqrt(next_norm) / std::max(1.0, norm(rhs));
        if (result.residual <= options.tolerance) {
            result.converged = true;
            return result;
        }
        const double beta = next_norm / residual_norm;
        direction = add_scaled(residual, beta, direction);
        residual_norm = next_norm;
    }
    return result;
}

// Defined below; used as a robust fallback when BiCGStab breaks down.
SolverResult gmres(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options);

SolverResult bicgstab(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options) {
    SolverResult result;
    result.method = "bicgstab";
    if (!check_dimensions(matrix, rhs, solution)) return result;
    Vector residual = subtract(rhs, matrix.multiply(solution));
    Vector shadow = residual;
    Vector direction(residual.size(), 0.0);
    Vector product(residual.size(), 0.0);
    double rho = 1.0;
    double alpha = 1.0;
    double omega = 1.0;
    result.residual = norm(residual) / std::max(1.0, norm(rhs));
    if (result.residual <= options.tolerance) {
        result.converged = true;
        return result;
    }
    for (int iteration = 1; iteration <= options.max_iterations; ++iteration) {
        const double rho_next = dot(shadow, residual);
        if (std::abs(rho_next) < 1e-30) return gmres(matrix, rhs, solution, options);
        const double beta = (rho_next / rho) * (alpha / omega);
        for (std::size_t i = 0; i < direction.size(); ++i) {
            direction[i] = residual[i] + beta * (direction[i] - omega * product[i]);
        }
        product = matrix.multiply(direction);
        const double denominator = dot(shadow, product);
        if (std::abs(denominator) < 1e-30) return gmres(matrix, rhs, solution, options);
        alpha = rho_next / denominator;
        const Vector intermediate = add_scaled(solution, alpha, direction);
        if (norm(subtract(rhs, matrix.multiply(intermediate))) / std::max(1.0, norm(rhs)) <= options.tolerance) {
            solution = intermediate;
            result.iterations = iteration;
            result.residual = norm(subtract(rhs, matrix.multiply(solution))) / std::max(1.0, norm(rhs));
            result.converged = true;
            return result;
        }
        const Vector s = add_scaled(residual, -alpha, product);
        const Vector t = matrix.multiply(s);
        const double t_norm = dot(t, t);
        if (t_norm < 1e-30) {
            solution = intermediate;
            result.iterations = iteration;
            result.residual = norm(s) / std::max(1.0, norm(rhs));
            result.converged = result.residual <= options.tolerance;
            return result.converged ? result : gmres(matrix, rhs, solution, options);
        }
        omega = dot(t, s) / t_norm;
        solution = add_scaled(intermediate, omega, s);
        residual = add_scaled(s, -omega, t);
        result.iterations = iteration;
        result.residual = norm(residual) / std::max(1.0, norm(rhs));
        if (result.residual <= options.tolerance) {
            result.converged = true;
            return result;
        }
        rho = rho_next;
    }
    return result.converged ? result : gmres(matrix, rhs, solution, options);
}

SolverResult gmres(const CsrMatrix& matrix, const Vector& rhs, Vector& solution, const SolverOptions& options) {
    SolverResult result;
    result.method = "gmres";
    if (!check_dimensions(matrix, rhs, solution)) return result;
    const int restart = std::max(1, options.restart);
    Vector residual = subtract(rhs, matrix.multiply(solution));
    double beta = norm(residual);
    result.residual = beta / std::max(1.0, norm(rhs));
    if (result.residual <= options.tolerance) {
        result.converged = true;
        return result;
    }

    int total_iterations = 0;
    while (total_iterations < options.max_iterations) {
        std::vector<Vector> basis(static_cast<std::size_t>(restart + 1), Vector(solution.size(), 0.0));
        std::vector<std::vector<double>> hessenberg(static_cast<std::size_t>(restart + 1), std::vector<double>(static_cast<std::size_t>(restart), 0.0));
        std::vector<double> cosine(static_cast<std::size_t>(restart), 0.0);
        std::vector<double> sine(static_cast<std::size_t>(restart), 0.0);
        std::vector<double> g(static_cast<std::size_t>(restart + 1), 0.0);
        basis[0] = residual;
        for (double& value : basis[0]) value /= beta;
        g[0] = beta;

        int used = 0;
        for (int j = 0; j < restart && total_iterations < options.max_iterations; ++j, ++total_iterations, ++used) {
            Vector w = matrix.multiply(basis[static_cast<std::size_t>(j)]);
            for (int i = 0; i <= j; ++i) {
                hessenberg[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = dot(w, basis[static_cast<std::size_t>(i)]);
                w = add_scaled(w, -hessenberg[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)], basis[static_cast<std::size_t>(i)]);
            }
            hessenberg[static_cast<std::size_t>(j + 1)][static_cast<std::size_t>(j)] = norm(w);
            if (hessenberg[static_cast<std::size_t>(j + 1)][static_cast<std::size_t>(j)] > 1e-30) {
                basis[static_cast<std::size_t>(j + 1)] = w;
                for (double& value : basis[static_cast<std::size_t>(j + 1)]) {
                    value /= hessenberg[static_cast<std::size_t>(j + 1)][static_cast<std::size_t>(j)];
                }
            }

            for (int i = 0; i < j; ++i) {
                const double h1 = hessenberg[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
                const double h2 = hessenberg[static_cast<std::size_t>(i + 1)][static_cast<std::size_t>(j)];
                hessenberg[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = cosine[static_cast<std::size_t>(i)] * h1 + sine[static_cast<std::size_t>(i)] * h2;
                hessenberg[static_cast<std::size_t>(i + 1)][static_cast<std::size_t>(j)] = -sine[static_cast<std::size_t>(i)] * h1 + cosine[static_cast<std::size_t>(i)] * h2;
            }
            const double h1 = hessenberg[static_cast<std::size_t>(j)][static_cast<std::size_t>(j)];
            const double h2 = hessenberg[static_cast<std::size_t>(j + 1)][static_cast<std::size_t>(j)];
            const double length = std::hypot(h1, h2);
            if (length < 1e-30) {
                cosine[static_cast<std::size_t>(j)] = 1.0;
                sine[static_cast<std::size_t>(j)] = 0.0;
            } else {
                cosine[static_cast<std::size_t>(j)] = h1 / length;
                sine[static_cast<std::size_t>(j)] = h2 / length;
            }
            hessenberg[static_cast<std::size_t>(j)][static_cast<std::size_t>(j)] = cosine[static_cast<std::size_t>(j)] * h1 + sine[static_cast<std::size_t>(j)] * h2;
            hessenberg[static_cast<std::size_t>(j + 1)][static_cast<std::size_t>(j)] = 0.0;
            g[static_cast<std::size_t>(j + 1)] = -sine[static_cast<std::size_t>(j)] * g[static_cast<std::size_t>(j)];
            g[static_cast<std::size_t>(j)] = cosine[static_cast<std::size_t>(j)] * g[static_cast<std::size_t>(j)];

            result.iterations = total_iterations + 1;
            result.residual = std::abs(g[static_cast<std::size_t>(j + 1)]) / std::max(1.0, norm(rhs));
            if (result.residual <= options.tolerance) {
                Vector y(static_cast<std::size_t>(used + 1), 0.0);
                for (int row = used; row >= 0; --row) {
                    double sum = g[static_cast<std::size_t>(row)];
                    for (int col = row + 1; col <= used; ++col) {
                        sum -= hessenberg[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)] * y[static_cast<std::size_t>(col)];
                    }
                    y[static_cast<std::size_t>(row)] = sum / hessenberg[static_cast<std::size_t>(row)][static_cast<std::size_t>(row)];
                }
                for (int k = 0; k <= used; ++k) {
                    solution = add_scaled(solution, y[static_cast<std::size_t>(k)], basis[static_cast<std::size_t>(k)]);
                }
                result.converged = true;
                return result;
            }
        }

        Vector y(static_cast<std::size_t>(used), 0.0);
        for (int row = used - 1; row >= 0; --row) {
            double sum = g[static_cast<std::size_t>(row)];
            for (int col = row + 1; col < used; ++col) {
                sum -= hessenberg[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)] * y[static_cast<std::size_t>(col)];
            }
            y[static_cast<std::size_t>(row)] = sum / hessenberg[static_cast<std::size_t>(row)][static_cast<std::size_t>(row)];
        }
        for (int k = 0; k < used; ++k) {
            solution = add_scaled(solution, y[static_cast<std::size_t>(k)], basis[static_cast<std::size_t>(k)]);
        }
        residual = subtract(rhs, matrix.multiply(solution));
        beta = norm(residual);
        result.residual = beta / std::max(1.0, norm(rhs));
        if (result.residual <= options.tolerance) {
            result.converged = true;
            return result;
        }
    }
    return result;
}

}  // namespace cfdforge::linalg
