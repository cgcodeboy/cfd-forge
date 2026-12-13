#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct AeroKPIs {
    double cd = 0.0;
    double cl = 0.0;
    double cm = 0.0;
};

AeroKPIs aero_kpis(double drag, double lift, double moment,
                   double dynamic_pressure, double reference_area, double chord);

struct TurbomachineryKPIs {
    double efficiency = 0.0;
    double pressure_ratio = 0.0;
    double mass_flow = 0.0;
};

TurbomachineryKPIs turbomachinery_kpis(double shaft_power, double hydraulic_power,
                                       double inlet_pressure, double outlet_pressure,
                                       double mass_flow);

// Coefficient of variation of a scalar field; lower is more uniform.
double mixing_uniformity(const std::vector<double>& field);

struct CombustionKPIs {
    double outlet_temperature = 0.0;
    double emissions_index = 0.0;
};

CombustionKPIs combustion_kpis(const std::vector<double>& temperature,
                               const std::vector<double>& emissions);

}  // namespace cfdforge::algorithms
