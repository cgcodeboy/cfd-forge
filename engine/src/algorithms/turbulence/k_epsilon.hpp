#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

struct cfdforge_plugin_v1;

namespace cfdforge::algorithms {

struct KEpsilonOptions {
    double density = 1.0;
    double molecular_viscosity = 1e-5;
    double sigma_k = 1.0;
    double sigma_epsilon = 1.3;
    double c_mu = 0.09;
    double c1 = 1.44;
    double c2 = 1.92;
    int max_iterations = 20;
    double relaxation = 0.5;
    double minimum = 1e-10;
    const cfdforge_plugin_v1* plugin = nullptr;
};

struct KEpsilonResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
};

// Solves the standard k-epsilon transport equations with the scalar
// convection-diffusion assembler. Momentum is frozen during the turbulence
// update; this is a reference segregated turbulence solve.
KEpsilonResult solve_k_epsilon(const StructuredMesh2D& mesh,
                               const std::vector<double>& u,
                               const std::vector<double>& v,
                               std::vector<double>& k,
                               std::vector<double>& epsilon,
                               const KEpsilonOptions& options);

}  // namespace cfdforge::algorithms
