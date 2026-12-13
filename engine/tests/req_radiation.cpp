#include <cmath>
#include <vector>

#include "algorithms/radiation/do.hpp"
#include "algorithms/radiation/s2s.hpp"

using namespace cfdforge::algorithms;

int main() {
    const double view = parallel_plate_view_factor(1.0, 1.0, 1.0);
    if (std::abs(view - 0.199825) > 1e-3) return 1;
    if (parallel_plate_view_factor(1.0, 1.0, 2.0) >= view) return 2;

    const double exchange_500 = gray_surface_exchange(0.8, 5.67e-8, 1.0, 500.0, 300.0);
    const double exchange_1000 = gray_surface_exchange(0.8, 5.67e-8, 1.0, 1000.0, 300.0);
    if (exchange_500 <= 0.0) return 3;
    if (exchange_1000 <= exchange_500) return 4;
    if (std::abs(gray_surface_exchange(0.8, 5.67e-8, 1.0, 400.0, 400.0)) > 1e-12) return 5;

    const StructuredMesh2D mesh(8, 8);
    const auto result = solve_discrete_ordinates(mesh, 1.0, 1.0, s2_quadrature());
    for (double value : result.incident) {
        if (!std::isfinite(value) || value < 0.0) return 6;
    }
    for (double value : result.source) {
        if (!std::isfinite(value)) return 7;
    }
    return 0;
}
