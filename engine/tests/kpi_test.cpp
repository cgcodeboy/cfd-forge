#include <cmath>
#include <vector>

#include "algorithms/industry/kpi.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto aero = aero_kpis(2.0, 4.0, 1.0, 1.0, 1.0, 0.5);
    if (std::abs(aero.cd - 2.0) > 1e-12 || std::abs(aero.cl - 4.0) > 1e-12) return 1;
    if (std::abs(aero.cm - 2.0) > 1e-12) return 2;
    const auto turbo = turbomachinery_kpis(100.0, 80.0, 1.0, 2.0, 3.0);
    if (std::abs(turbo.efficiency - 0.8) > 1e-12 || std::abs(turbo.pressure_ratio - 2.0) > 1e-12) return 3;
    if (std::abs(mixing_uniformity({1.0, 1.0, 1.0})) > 1e-12) return 4;
    if (mixing_uniformity({0.0, 1.0}) <= 0.0) return 5;
    const auto combustion = combustion_kpis({1000.0, 1200.0}, {0.1, 0.2});
    if (std::abs(combustion.outlet_temperature - 1200.0) > 1e-12) return 6;
    if (std::abs(combustion.emissions_index - 0.3) > 1e-12) return 7;
    return 0;
}
