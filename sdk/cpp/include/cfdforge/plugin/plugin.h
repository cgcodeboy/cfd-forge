/*
 * cfd-forge plugin ABI v1.
 *
 * Plugins are C++17 shared libraries with a C entry point so the host can
 * load them without crossing compiler-specific C++ symbols. The struct is
 * append-only; bump CFDFORGE_PLUGIN_ABI_VERSION when its layout changes.
 */
#ifndef CFDFORGE_PLUGIN_PLUGIN_H
#define CFDFORGE_PLUGIN_PLUGIN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CFDFORGE_PLUGIN_ABI_VERSION 1u
#define CFDFORGE_PLUGIN_ENTRY_SYMBOL "cfdforge_plugin_entry"

#if defined(_WIN32)
#define CFDFORGE_PLUGIN_EXPORT __declspec(dllexport)
#else
#define CFDFORGE_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

typedef struct cfdforge_plugin_v1 {
    uint32_t abi_version;
    const char *id;
    const char *name;
    const char *version;
    const char *description;

    /*
     * Optional volumetric source term in W/m^3 for the initial diffusion
     * kernel. Returning 0 disables the contribution. A future ABI version
     * will replace this with named contribution slots.
     */
    double (*volumetric_source)(double x, double y, double time, double temperature);
} cfdforge_plugin_v1;

typedef const cfdforge_plugin_v1 *(*cfdforge_plugin_entry_fn)(void);

#ifdef __cplusplus
}
#endif

#endif
