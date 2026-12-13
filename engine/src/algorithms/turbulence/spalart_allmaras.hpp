#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct SpalartAllmarasOptions {
    double density = 1.0;
    double molecular_viscosity = 1.5e-5;
    double sigma = 2.0 / 3.0;
    double cb1 = 0.1355;
    double cw1 = 3.239;
    double kappa = 0.41;
    int max_iterations = 20;
    double relaxation = 0.5;
    double minimum = 1e-10;
};

struct SpalartAllmarasResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
};

// Segregated Spalart-Allmaras transport solve with frozen velocity. The
// working variable is nu_tilde; the eddy viscosity is returned by the
// diagnostic source function.
SpalartAllmarasResult solve_spalart_allmaras(
    const StructuredMesh2D& mesh,
    const std::vector<double>& u,
    const std::vector<double>& v,
    std::vector<double>& nu_tilde,
    const SpalartAllmarasOptions& options);

}  // namespace cfdforge::algorithms
