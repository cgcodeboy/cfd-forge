#include "cfdforge/plugin/plugin.h"

namespace {
double source(double, double, double, double) { return 1.0; }
}  // namespace

extern "C" CFDFORGE_PLUGIN_EXPORT const cfdforge_plugin_v1 *cfdforge_plugin_entry() {
    static const cfdforge_plugin_v1 plugin{
        CFDFORGE_PLUGIN_ABI_VERSION,
        "test.source", "Test source", "0.1.0", "fixture", &source,
    };
    return &plugin;
}
