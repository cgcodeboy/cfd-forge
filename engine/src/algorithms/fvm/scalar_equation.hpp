#pragma once

#include <vector>

#include "algorithms/fvm/convection.hpp"
#include "algorithms/linalg/csr.hpp"
#include "algorithms/mesh/boundary.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

struct ScalarTransport {
    const StructuredMesh2D* mesh = nullptr;
    std::vector<double> gamma;              // cell diffusivity
    std::vector<double> u;                  // cell x velocity
    std::vector<double> v;                  // cell y velocity
    double density = 1.0;
    ConvectionScheme scheme = ConvectionScheme::Upwind;
    LimiterKind limiter = LimiterKind::Minmod;
    BoundarySet boundaries;
    std::vector<double> source;             // Sc per unit volume
    std::vector<double> source_derivative;  // Sp per unit volume
    double non_orthogonality = 0.0;         // x-face skew slope for deferred correction
    double non_orthogonality_y = 0.0;       // y-face skew slope for deferred correction
};

struct ScalarSystem {
    linalg::CsrMatrix matrix;
    linalg::Vector rhs;
};

ScalarSystem assemble_scalar_transport(const ScalarTransport& transport, const std::vector<double>& phi);

}  // namespace cfdforge::algorithms
