#pragma once

#include <string>
#include <vector>

#include "algorithms/mesh/boundary.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

struct cfdforge_plugin_v1;

namespace cfdforge::algorithms {

struct EnergyOptions {
    double density = 1.0;
    double cp = 1.0;
    std::vector<double> conductivity;
    std::vector<double> u;
    std::vector<double> v;
    std::vector<double> source;  // optional volumetric source
    const cfdforge_plugin_v1* plugin = nullptr;  // optional source plugin
    std::string restart_path;   // optional checkpoint
    std::string checkpoint_path;  // optional checkpoint output
    BoundarySet boundaries;
};

// Solves -div(k grad T) + div(rho cp u T) = 0 (or a supplied source through
// the transport boundaries) for a frozen velocity field.
std::vector<double> solve_energy(const StructuredMesh2D& mesh,
                                 const EnergyOptions& options,
                                 const std::vector<double>& initial_temperature);

}  // namespace cfdforge::algorithms
