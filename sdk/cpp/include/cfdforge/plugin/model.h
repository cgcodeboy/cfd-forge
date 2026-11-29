/*
 * cfd-forge physical model ABI v1.
 *
 * This is a separate, optional C ABI from the source-term plugin ABI. A model
 * plugin can provide effective transport properties and source closures
 * without changing the host's solver layout.
 */
#ifndef CFDFORGE_PLUGIN_MODEL_H
#define CFDFORGE_PLUGIN_MODEL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CFDFORGE_MODEL_ABI_VERSION 1u
#define CFDFORGE_MODEL_ENTRY_SYMBOL "cfdforge_model_entry"

#if defined(_WIN32)
#define CFDFORGE_MODEL_EXPORT __declspec(dllexport)
#else
#define CFDFORGE_MODEL_EXPORT __attribute__((visibility("default")))
#endif

typedef struct cfdforge_model_v1 {
    uint32_t abi_version;
    const char *id;
    const char *name;
    const char *version;
    const char *description;
    double (*effective_viscosity)(double density, double molecular_viscosity,
                                  double strain_rate, double k, double omega);
    double (*thermal_conductivity)(double temperature);
} cfdforge_model_v1;

typedef const cfdforge_model_v1 *(*cfdforge_model_entry_fn)(void);

#ifdef __cplusplus
}
#endif

#endif
