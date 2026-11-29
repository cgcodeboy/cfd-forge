#include "algorithms/combustion/species.hpp"

#include <stdexcept>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {

std::vector<double> solve_species(const StructuredMesh2D& mesh,
                                  const SpeciesTransportOptions& options,
                                  const std::vector<double>& initial_mass_fraction) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (options.u.size() != count || options.v.size() != count ||
        initial_mass_fraction.size() != count) {
        throw std::invalid_argument("species field sizes do not match mesh");
    }
    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma.assign(count, options.density * options.diffusivity);
    transport.u = options.u;
    transport.v = options.v;
    transport.density = options.density;
    transport.scheme = ConvectionScheme::Upwind;
    transport.boundaries = options.boundaries;
    if (!options.source.empty()) transport.source = options.source;
    const ScalarSystem system = assemble_scalar_transport(transport, initial_mass_fraction);
    linalg::SolverOptions solver_options;
    solver_options.max_iterations = 5000;
    solver_options.tolerance = 1e-11;
    std::vector<double> mass_fraction = initial_mass_fraction;
    const auto result = linalg::bicgstab(system.matrix, system.rhs, mass_fraction, solver_options);
    if (!result.converged) {
        throw std::runtime_error("species solve did not converge");
    }
    return mass_fraction;
}

}  // namespace cfdforge::algorithms
