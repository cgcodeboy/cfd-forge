#pragma once

#include <vector>

#include "algorithms/linalg/csr.hpp"
#include "algorithms/mesh/unstructured_mesh.hpp"

namespace cfdforge::algorithms {

struct UnstructuredFace {
    int cell_a = -1;
    int cell_b = -1;
    double length = 0.0;
    double center_x = 0.0;
    double center_y = 0.0;
    double normal_x = 0.0;
    double normal_y = 0.0;
};

class UnstructuredFVM {
public:
    explicit UnstructuredFVM(const UnstructuredMesh2D& mesh);

    const UnstructuredMesh2D& mesh() const { return *mesh_; }
    const std::vector<UnstructuredFace>& faces() const { return faces_; }
    int face_count() const { return static_cast<int>(faces_.size()); }
    int boundary_face_count() const;

private:
    const UnstructuredMesh2D* mesh_ = nullptr;
    std::vector<UnstructuredFace> faces_;
};

struct UnstructuredGradient {
    double dx = 0.0;
    double dy = 0.0;
};

// Least-squares cell gradient on an unstructured mesh.
std::vector<UnstructuredGradient> unstructured_gradient(
    const UnstructuredFVM& fvm, const std::vector<double>& field);

struct UnstructuredDiffusionSystem {
    linalg::CsrMatrix matrix;
    linalg::Vector rhs;
};

// Assembles div(rho u phi) on an unstructured polygon mesh with first-order
// upwind face values.
linalg::CsrMatrix assemble_unstructured_convection(
    const UnstructuredFVM& fvm,
    const std::vector<double>& density,
    const std::vector<double>& u,
    const std::vector<double>& v);

struct UnstructuredScalarSystem {
    linalg::CsrMatrix matrix;
    linalg::Vector rhs;
};

// Assembles -div(k grad phi) + div(rho u phi) = source.
UnstructuredScalarSystem assemble_unstructured_scalar(
    const UnstructuredFVM& fvm,
    const std::vector<double>& conductivity,
    const std::vector<double>& dirichlet,
    const std::vector<double>& density,
    const std::vector<double>& u,
    const std::vector<double>& v,
    const std::vector<double>& source = {});

// Assembles -div(k grad phi) = source on an unstructured polygon mesh.
// Boundary cells use Dirichlet values when provided; otherwise zero Neumann.
UnstructuredDiffusionSystem assemble_unstructured_diffusion(
    const UnstructuredFVM& fvm,
    const std::vector<double>& conductivity,
    const std::vector<double>& dirichlet,
    const std::vector<double>& source = {});

// Non-orthogonal deferred-correction variant; phi is the current iterate used
// to evaluate the face gradients.
UnstructuredScalarSystem assemble_unstructured_diffusion_nonorth(
    const UnstructuredFVM& fvm,
    const std::vector<double>& conductivity,
    const std::vector<double>& dirichlet,
    const std::vector<double>& phi,
    const std::vector<double>& source = {});

}  // namespace cfdforge::algorithms
