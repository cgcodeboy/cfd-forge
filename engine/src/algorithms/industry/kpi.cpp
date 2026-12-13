#include "algorithms/industry/kpi.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

AeroKPIs aero_kpis(double drag, double lift, double moment,
                   double dynamic_pressure, double reference_area, double chord) {
    const double denominator = dynamic_pressure * reference_area;
    if (denominator <= 1e-30) throw std::invalid_argument("dynamic pressure times area must be positive");
    AeroKPIs result;
    result.cd = drag / denominator;
    result.cl = lift / denominator;
    result.cm = moment / (denominator * std::max(chord, 1e-30));
    return result;
}

TurbomachineryKPIs turbomachinery_kpis(double shaft_power, double hydraulic_power,
                                       double inlet_pressure, double outlet_pressure,
                                       double mass_flow) {
    TurbomachineryKPIs result;
    result.efficiency = hydraulic_power / std::max(shaft_power, 1e-30);
    result.pressure_ratio = outlet_pressure / std::max(inlet_pressure, 1e-30);
    result.mass_flow = mass_flow;
    return result;
}

double mixing_uniformity(const std::vector<double>& field) {
    if (field.empty()) return 0.0;
    double mean = 0.0;
    for (const double value : field) mean += value;
    mean /= static_cast<double>(field.size());
    if (std::abs(mean) < 1e-30) return 0.0;
    double variance = 0.0;
    for (const double value : field) {
        const double difference = value - mean;
        variance += difference * difference;
    }
    variance /= static_cast<double>(field.size());
    return std::sqrt(variance) / std::abs(mean);
}

CombustionKPIs combustion_kpis(const std::vector<double>& temperature,
                               const std::vector<double>& emissions) {
    if (temperature.empty()) return {};
    double maximum_temperature = temperature.front();
    for (const double value : temperature) maximum_temperature = std::max(maximum_temperature, value);
    double emissions_sum = 0.0;
    for (const double value : emissions) emissions_sum += std::max(value, 0.0);
    return {maximum_temperature, emissions_sum};
}

}  // namespace cfdforge::algorithms
