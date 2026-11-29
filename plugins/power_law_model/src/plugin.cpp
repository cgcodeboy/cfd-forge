#include "cfdforge/plugin/model.h"

#include <algorithm>
#include <cmath>

namespace {

double viscosity(double /*density*/, double molecular_viscosity, double strain_rate,
                 double /*k*/, double /*omega*/) {
    constexpr double consistency = 0.1;
    constexpr double index = 0.8;
    return molecular_viscosity + consistency * std::pow(std::max(strain_rate, 1e-12), index - 1.0);
}

double conductivity(double temperature) {
    return 0.6 + 1e-4 * std::max(temperature, 0.0);
}

}  // namespace

extern "C" CFDFORGE_MODEL_EXPORT const cfdforge_model_v1 *cfdforge_model_entry() {
    static const cfdforge_model_v1 model{
        CFDFORGE_MODEL_ABI_VERSION,
        "cfd.power_law",
        "Power-law transport model",
        "0.1.0",
        "Reference non-Newtonian viscosity and linear thermal conductivity.",
        &viscosity,
        &conductivity,
    };
    return &model;
}
