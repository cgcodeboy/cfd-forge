#include "cfdforge/plugin/plugin.h"

namespace {

double source(double x, double y, double /*time*/, double /*temperature*/) {
    const double dx = x - 0.5;
    const double dy = y - 0.5;
    return 8.0 * (1.0 - (dx * dx + dy * dy) * 4.0);
}

}  // namespace

extern "C" CFDFORGE_PLUGIN_EXPORT const cfdforge_plugin_v1 *cfdforge_plugin_entry() {
    static const cfdforge_plugin_v1 plugin{
        CFDFORGE_PLUGIN_ABI_VERSION,
        "cfd.heat.source",
        "Volumetric heat source",
        "0.1.0",
        "Sample volumetric heat source for the initial diffusion kernel.",
        &source,
    };
    return &plugin;
}
