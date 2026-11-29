#pragma once

#include <vector>

#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct TransitionTransportOptions {
    double density = 1.0;
    double molecular_viscosity = 1e-5;
    double sigma_gamma = 1.0;
    double sigma_retheta = 2.0;
    double length_scale = 1.0;
    double critical_reynolds = 200.0;
    int max_iterations = 10;
    double relaxation = 0.4;
    std::vector<double> u;
    std::vector<double> v;
    std::vector<double> strain;
};

struct TransitionTransportResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
};

// Reference two-equation intermittency/Re_theta transport. The source terms
// are algebraic correlations rather than the full Langtry-Menter closure.
TransitionTransportResult solve_transition_transport(
    const StructuredMesh2D& mesh,
    const TransitionTransportOptions& options,
    std::vector<double>& intermittency,
    std::vector<double>& re_theta);

}  // namespace cfdforge::algorithms
