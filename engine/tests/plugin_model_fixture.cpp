#include "cfdforge/plugin/model.h"

namespace {
double viscosity(double, double molecular, double, double, double) { return molecular + 1.0; }
double conductivity(double) { return 0.5; }
}  // namespace

extern "C" CFDFORGE_MODEL_EXPORT const cfdforge_model_v1 *cfdforge_model_entry() {
    static const cfdforge_model_v1 model{
        CFDFORGE_MODEL_ABI_VERSION,
        "test.model", "Test model", "0.1.0", "fixture", &viscosity, &conductivity,
    };
    return &model;
}
