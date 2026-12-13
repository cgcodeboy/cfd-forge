#include "algorithms/heat/energy.hpp"

#include "algorithms/io/checkpoint.hpp"

#include "cfdforge/plugin/plugin.h"

#include <stdexcept>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {

std::vector<double> solve_energy(const StructuredMesh2D& mesh,
                                 const EnergyOptions& options,
                                 const std::vector<double>& initial_temperature) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (options.conductivity.size() != count || options.u.size() != count || options.v.size() != count ||
        initial_temperature.size() != count) {
        throw std::invalid_argument("energy field sizes do not match mesh");
    }
    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma = options.conductivity;
    transport.u = options.u;
    transport.v = options.v;
    transport.density = options.density * options.cp;
    transport.scheme = ConvectionScheme::Upwind;
    transport.boundaries = options.boundaries;
    if (!options.source.empty()) {
        if (options.source.size() != count) throw std::invalid_argument("energy source size does not match mesh");
        transport.source = options.source;
    } else if (options.plugin != nullptr && options.plugin->volumetric_source != nullptr) {
        transport.source.resize(count);
        for (int j = 0; j < mesh.ny; ++j) {
            for (int i = 0; i < mesh.nx; ++i) {
                const int p = mesh.index(i, j);
                transport.source[static_cast<std::size_t>(p)] = options.plugin->volumetric_source(
                    mesh.x_center(i), mesh.y_center(j), 0.0,
                    initial_temperature[static_cast<std::size_t>(p)]);
            }
        }
    }
    std::vector<double> temperature = initial_temperature;
    if (!options.restart_path.empty()) {
        std::vector<FieldSnapshot> snapshots;
        if (!read_checkpoint(options.restart_path, snapshots) || snapshots.empty()) {
            throw std::runtime_error("cannot read energy checkpoint: " + options.restart_path);
        }
        if (snapshots[0].nx != mesh.nx || snapshots[0].ny != mesh.ny ||
            snapshots[0].values.size() != count) {
            throw std::runtime_error("energy checkpoint dimensions do not match mesh");
        }
        temperature = snapshots[0].values;
    }
    const ScalarSystem system = assemble_scalar_transport(transport, temperature);
    linalg::SolverOptions solver_options;
    solver_options.max_iterations = 5000;
    solver_options.tolerance = 1e-11;
    const auto result = linalg::bicgstab(system.matrix, system.rhs, temperature, solver_options);
    if (!result.converged) {
        throw std::runtime_error("energy solve did not converge");
    }
    if (!options.checkpoint_path.empty()) {
        FieldSnapshot snapshot{"temperature", mesh.nx, mesh.ny, temperature};
        if (!write_checkpoint(options.checkpoint_path, {snapshot})) {
            throw std::runtime_error("cannot write energy checkpoint: " + options.checkpoint_path);
        }
    }
    return temperature;
}

}  // namespace cfdforge::algorithms
