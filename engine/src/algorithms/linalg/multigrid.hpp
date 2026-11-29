#pragma once

#include <vector>

#include "algorithms/linalg/vector.hpp"

namespace cfdforge::algorithms {

struct MultigridResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
};

// Geometric multigrid V-cycle for the 2D Poisson equation with homogeneous
// Dirichlet boundaries on a vertex-centred grid. nx and ny must be odd.
MultigridResult multigrid_poisson(int nx, int ny,
                                  const std::vector<double>& rhs,
                                  std::vector<double>& solution,
                                  int max_cycles = 50,
                                  double tolerance = 1e-10);

}  // namespace cfdforge::algorithms
