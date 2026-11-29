#include "algorithms/radiation/p1.hpp"

#include <cmath>
#include <stdexcept>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {

std::vector<double> solve_p1_radiation(const StructuredMesh2D& mesh, const P1Radiation& radiation) {
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    ScalarTransport transport;
    transport.mesh = &mesh;
    const double extinction = std::max(1e-12, radiation.absorption + radiation.scattering);
    transport.gamma.assign(count, 1.0 / (3.0 * extinction));
    transport.u.assign(count, 0.0);
    transport.v.assign(count, 0.0);
    transport.boundaries = radiation.boundaries;
    transport.source.assign(count, 0.0);
    for (std::size_t p = 0; p < count; ++p) {
        const double blackbody = radiation.blackbody.empty()
            ? radiation.blackbody_radiance
            : radiation.blackbody[p];
        transport.source[p] = 4.0 * 3.14159265358979323846 * radiation.absorption * blackbody;
    }
    // +kappa G on the left becomes diag -= Sp*V, hence Sp = -kappa.
    transport.source_derivative.assign(count, -radiation.absorption);

    std::vector<double> initial(count, 0.0);
    ScalarSystem system = assemble_scalar_transport(transport, initial);
    std::vector<double> incident(count, 0.0);
    const auto result = linalg::conjugate_gradient(system.matrix, system.rhs, incident,
                                                   {4000, 1e-11, 30});
    if (!result.converged) {
        throw std::runtime_error("P1 radiation solve did not converge");
    }
    return incident;
}

}  // namespace cfdforge::algorithms
