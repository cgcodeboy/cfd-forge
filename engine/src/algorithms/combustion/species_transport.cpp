#include "algorithms/combustion/species_transport.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {
namespace {

std::vector<double> solve_scalar(const StructuredMesh2D& mesh,
                                 const SpeciesMechanismOptions& options,
                                 const std::vector<double>& source,
                                 std::vector<double> field) {
    ScalarTransport transport;
    transport.mesh = &mesh;
    transport.gamma.assign(field.size(), std::max(options.diffusivity, 1e-12));
    transport.u = options.u;
    transport.v = options.v;
    transport.density = options.density;
    transport.boundaries = options.boundaries;
    transport.source = source;
    const ScalarSystem system = assemble_scalar_transport(transport, field);
    linalg::SolverOptions solver;
    solver.max_iterations = 4000;
    solver.tolerance = 1e-10;
    std::vector<double> solution = field;
    const auto result = linalg::bicgstab(system.matrix, system.rhs, solution, solver);
    if (!result.converged) return field;
    return solution;
}

}  // namespace

SpeciesMechanismResult solve_species_mechanism(
    const StructuredMesh2D& mesh,
    const SpeciesMechanismOptions& options,
    const std::vector<std::vector<double>>& initial_mass_fraction) {
    const std::size_t species_count = options.mechanism.species.size();
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    if (options.u.size() != count || options.v.size() != count ||
        initial_mass_fraction.size() != species_count) {
        throw std::invalid_argument("species mechanism field sizes do not match");
    }
    SpeciesMechanismResult result;
    result.mass_fraction = initial_mass_fraction;
    for (const auto& field : result.mass_fraction) {
        if (field.size() != count) throw std::invalid_argument("species field size does not match mesh");
    }
    for (int iteration = 1; iteration <= options.iterations; ++iteration) {
        BatchState state;
        state.density = options.density;
        state.temperature = options.temperature.empty() ? 1000.0 : options.temperature[0];
        std::vector<std::vector<double>> rates(species_count, std::vector<double>(count, 0.0));
        for (std::size_t p = 0; p < count; ++p) {
            state.mass_fraction.resize(species_count);
            state.temperature = options.temperature.empty() ? 1000.0 : options.temperature[p];
            for (std::size_t s = 0; s < species_count; ++s) {
                state.mass_fraction[s] = std::max(result.mass_fraction[s][p], 0.0);
            }
            const auto net = net_production_rates(options.mechanism, state);
            for (std::size_t s = 0; s < species_count; ++s) {
                rates[s][p] = net[s] * options.mechanism.molecular_weight[s] /
                              std::max(options.density, 1e-30);
            }
        }
        double residual = 0.0;
        for (std::size_t s = 0; s < species_count; ++s) {
            std::vector<double> updated = solve_scalar(mesh, options, rates[s], result.mass_fraction[s]);
            for (std::size_t p = 0; p < count; ++p) {
                const double blended = std::max(0.0,
                    result.mass_fraction[s][p] + options.relaxation * (updated[p] - result.mass_fraction[s][p]));
                residual = std::max(residual, std::abs(blended - result.mass_fraction[s][p]));
                result.mass_fraction[s][p] = blended;
            }
        }
        // Normalize mass fractions; the reference mechanism is closed.
        for (std::size_t p = 0; p < count; ++p) {
            double sum = 0.0;
            for (std::size_t s = 0; s < species_count; ++s) sum += result.mass_fraction[s][p];
            if (sum > 1e-12) {
                for (std::size_t s = 0; s < species_count; ++s) result.mass_fraction[s][p] /= sum;
            }
        }
        result.iterations = iteration;
        result.residual = residual;
        if (residual <= 1e-8) {
            result.converged = true;
            break;
        }
    }
    return result;
}

}  // namespace cfdforge::algorithms
