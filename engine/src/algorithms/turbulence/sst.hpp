#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

struct cfdforge_plugin_v1;

namespace cfdforge::algorithms {

struct SSTOptions {
    double density = 1.0;
    double molecular_viscosity = 1e-5;
    double a1 = 0.31;
    double beta_star = 0.09;
    int max_iterations = 20;
    double relaxation = 0.4;
    double minimum = 1e-10;
    const cfdforge_plugin_v1* plugin = nullptr;
};

struct SSTSolveResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
};

// Segregated SST k-omega transport reference. Momentum is frozen; k and omega
// are advanced with the scalar convection-diffusion assembler.
SSTSolveResult solve_sst(const StructuredMesh2D& mesh,
                    const std::vector<double>& u,
                    const std::vector<double>& v,
                    std::vector<double>& k,
                    std::vector<double>& omega,
                    const SSTOptions& options);

}  // namespace cfdforge::algorithms
