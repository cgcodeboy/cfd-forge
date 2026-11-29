#include "algorithms/linalg/csr.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cfdforge::linalg {

double CsrMatrix::diagonal(int row) const {
    for (int p = row_ptr[row]; p < row_ptr[row + 1]; ++p) {
        if (col_ind[p] == row) return values[p];
    }
    return 0.0;
}

void CsrMatrix::multiply(const Vector& x, Vector& y) const {
    y.assign(static_cast<std::size_t>(rows), 0.0);
    for (int i = 0; i < rows; ++i) {
        double sum = 0.0;
        for (int p = row_ptr[i]; p < row_ptr[i + 1]; ++p) {
            sum += values[p] * x[static_cast<std::size_t>(col_ind[p])];
        }
        y[static_cast<std::size_t>(i)] = sum;
    }
}

Vector CsrMatrix::multiply(const Vector& x) const {
    Vector y;
    multiply(x, y);
    return y;
}

double CsrMatrix::residual(const Vector& x, const Vector& b) const {
    return norm(subtract(b, multiply(x)));
}

CsrMatrix from_triplets(int rows, int cols, const std::vector<Triplet>& triplets) {
    std::vector<std::vector<std::pair<int, double>>> temp(static_cast<std::size_t>(rows));
    for (const auto& [row, col, value] : triplets) {
        if (row < 0 || row >= rows || col < 0 || col >= cols) {
            throw std::out_of_range("triplet index outside matrix");
        }
        temp[static_cast<std::size_t>(row)].emplace_back(col, value);
    }
    CsrMatrix matrix;
    matrix.rows = rows;
    matrix.cols = cols;
    matrix.row_ptr.assign(1, 0);
    for (auto& row : temp) {
        std::sort(row.begin(), row.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<std::pair<int, double>> merged;
        for (const auto& [col, value] : row) {
            if (!merged.empty() && merged.back().first == col) {
                merged.back().second += value;
            } else {
                merged.emplace_back(col, value);
            }
        }
        for (const auto& [col, value] : merged) {
            matrix.col_ind.push_back(col);
            matrix.values.push_back(value);
        }
        matrix.row_ptr.push_back(static_cast<int>(matrix.col_ind.size()));
    }
    return matrix;
}

bool ILU0::factorize(const CsrMatrix& matrix) {
    if (matrix.rows != matrix.cols) return false;
    lu_ = matrix;
    diag_.assign(static_cast<std::size_t>(lu_.rows), -1);
    for (int i = 0; i < lu_.rows; ++i) {
        for (int p = lu_.row_ptr[i]; p < lu_.row_ptr[i + 1]; ++p) {
            if (lu_.col_ind[p] == i) {
                diag_[static_cast<std::size_t>(i)] = p;
                break;
            }
        }
        if (diag_[static_cast<std::size_t>(i)] < 0) return false;
    }

    for (int i = 0; i < lu_.rows; ++i) {
        const int row_begin = lu_.row_ptr[i];
        const int row_end = lu_.row_ptr[i + 1];
        for (int p = row_begin; p < row_end && lu_.col_ind[p] < i; ++p) {
            const int k = lu_.col_ind[p];
            const int k_diag = diag_[static_cast<std::size_t>(k)];
            if (std::abs(lu_.values[static_cast<std::size_t>(k_diag)]) < 1e-30) return false;
            lu_.values[static_cast<std::size_t>(p)] /= lu_.values[static_cast<std::size_t>(k_diag)];
            const double multiplier = lu_.values[static_cast<std::size_t>(p)];
            for (int q = p + 1; q < row_end; ++q) {
                const int col = lu_.col_ind[q];
                // Find col in row k; columns are sorted.
                auto begin = lu_.col_ind.begin() + lu_.row_ptr[k];
                auto end = lu_.col_ind.begin() + lu_.row_ptr[k + 1];
                const auto it = std::lower_bound(begin, end, col);
                if (it != end && *it == col) {
                    const int index = static_cast<int>(it - lu_.col_ind.begin());
                    lu_.values[static_cast<std::size_t>(q)] -= multiplier * lu_.values[static_cast<std::size_t>(index)];
                }
            }
        }
        const int diag = diag_[static_cast<std::size_t>(i)];
        if (std::abs(lu_.values[static_cast<std::size_t>(diag)]) < 1e-30) return false;
    }
    valid_ = true;
    return true;
}

void ILU0::solve(const Vector& rhs, Vector& solution) const {
    if (!valid_) throw std::logic_error("ILU0 is not factorized");
    solution.assign(static_cast<std::size_t>(lu_.rows), 0.0);
    // Forward solve L y = b (unit diagonal).
    for (int i = 0; i < lu_.rows; ++i) {
        double sum = rhs[static_cast<std::size_t>(i)];
        for (int p = lu_.row_ptr[i]; p < lu_.row_ptr[i + 1] && lu_.col_ind[p] < i; ++p) {
            sum -= lu_.values[static_cast<std::size_t>(p)] * solution[static_cast<std::size_t>(lu_.col_ind[p])];
        }
        solution[static_cast<std::size_t>(i)] = sum;
    }
    // Backward solve U x = y.
    for (int i = lu_.rows - 1; i >= 0; --i) {
        double sum = solution[static_cast<std::size_t>(i)];
        for (int p = diag_[static_cast<std::size_t>(i)] + 1; p < lu_.row_ptr[i + 1]; ++p) {
            sum -= lu_.values[static_cast<std::size_t>(p)] * solution[static_cast<std::size_t>(lu_.col_ind[p])];
        }
        solution[static_cast<std::size_t>(i)] = sum / lu_.values[static_cast<std::size_t>(diag_[static_cast<std::size_t>(i)])];
    }
}

}  // namespace cfdforge::linalg
