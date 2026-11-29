#include "algorithms/mesh/overset.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

Donor nearest_donor(const StructuredMesh2D& mesh, const std::vector<double>& active,
                    double x, double y) {
    if (active.size() != static_cast<std::size_t>(mesh.cell_count())) {
        throw std::invalid_argument("overset active mask does not match mesh");
    }
    Donor donor;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            if (active[static_cast<std::size_t>(p)] == 0.0) continue;
            const double dx = mesh.x_center(i) - x;
            const double dy = mesh.y_center(j) - y;
            const double distance = std::sqrt(dx * dx + dy * dy);
            if (distance < donor.distance) donor = {p, distance};
        }
    }
    return donor;
}

}  // namespace cfdforge::algorithms
