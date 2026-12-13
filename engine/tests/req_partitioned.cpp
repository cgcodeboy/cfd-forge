#include <cmath>

#include "algorithms/coupling/partitioned.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto cht = solve_cht_interface(1.0, 0.1, 2.0, 0.2, 100.0, 0.0, 1e-10, 500, 0.5);
    if (!cht.converged) return 1;
    const double exact_temperature = (100.0 * 0.1 + 0.0 * 0.1) / 0.2;
    if (std::abs(cht.interface_temperature - exact_temperature) > 1e-8) return 2;
    const double exact_flux = 100.0 / (0.1 / 1.0 + 0.2 / 2.0);
    if (std::abs(cht.heat_flux - exact_flux) > 1e-8) return 3;

    const auto fsi = solve_fsi_spring(1.0, 1.0, 0.0, 1.0, 0.001, 5000, 1e-9);
    if (fsi.steps <= 0) return 4;
    if (!std::isfinite(fsi.displacement) || fsi.displacement <= 0.0) return 5;
    return 0;
}
