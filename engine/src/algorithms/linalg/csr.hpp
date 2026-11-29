#pragma once

#include <tuple>
#include <vector>

#include "algorithms/linalg/vector.hpp"

namespace cfdforge::linalg {

struct CsrMatrix {
    int rows = 0;
    int cols = 0;
    std::vector<int> row_ptr{0};
    std::vector<int> col_ind;
    std::vector<double> values;

    double diagonal(int row) const;
    Vector multiply(const Vector& x) const;
    void multiply(const Vector& x, Vector& y) const;
    double residual(const Vector& x, const Vector& b) const;
};

using Triplet = std::tuple<int, int, double>;
CsrMatrix from_triplets(int rows, int cols, const std::vector<Triplet>& triplets);

// Sparse ILU(0): incomplete LU with the sparsity pattern of A.
class ILU0 {
public:
    bool factorize(const CsrMatrix& matrix);
    void solve(const Vector& rhs, Vector& solution) const;
    bool valid() const { return valid_; }

private:
    CsrMatrix lu_;
    std::vector<int> diag_;
    bool valid_ = false;
};

}  // namespace cfdforge::linalg
