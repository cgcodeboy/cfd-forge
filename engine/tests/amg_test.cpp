#include <cmath>
#include <vector>

#include "algorithms/linalg/amg.hpp"

using namespace cfdforge::algorithms;
using namespace cfdforge::linalg;

int main() {
    const int n = 100;
    std::vector<Triplet> triplets;
    for (int i = 0; i < n; ++i) {
        triplets.emplace_back(i, i, 2.0);
        if (i > 0) triplets.emplace_back(i, i - 1, -1.0);
        if (i + 1 < n) triplets.emplace_back(i, i + 1, -1.0);
    }
    const CsrMatrix matrix = from_triplets(n, n, triplets);
    const Vector rhs(static_cast<std::size_t>(n), 1.0);
    Vector solution(static_cast<std::size_t>(n), 0.0);
    const auto result = aggregation_amg(matrix, rhs, solution, {1000, 1e-9, 30});
    if (!result.converged) return 1;
    if (matrix.residual(solution, rhs) > 1e-7) return 2;
    return 0;
}
