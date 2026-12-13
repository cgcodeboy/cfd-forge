#include "algorithms/mesh/overset.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

std::vector<double> cut_circular_hole(const StructuredMesh2D& mesh,
                                      double center_x, double center_y, double radius) {
    std::vector<double> active(static_cast<std::size_t>(mesh.cell_count()), 1.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double dx = mesh.x_center(i) - center_x;
            const double dy = mesh.y_center(j) - center_y;
            if (dx * dx + dy * dy <= radius * radius) {
                active[static_cast<std::size_t>(mesh.index(i, j))] = 0.0;
            }
        }
    }
    return active;
}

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

namespace cfdforge::algorithms {

double overset_interpolate(const StructuredMesh2D& mesh,
                           const std::vector<double>& field,
                           const std::vector<double>& active,
                           double x, double y) {
    if (field.size() != static_cast<std::size_t>(mesh.cell_count())) return 0.0;
    const Donor donor = nearest_donor(mesh, active, x, y);
    return donor.index >= 0 ? field[static_cast<std::size_t>(donor.index)] : 0.0;
}

}  // namespace cfdforge::algorithms
