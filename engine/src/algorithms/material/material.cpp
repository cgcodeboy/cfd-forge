#include "algorithms/material/material.hpp"

#include <algorithm>
#include <stdexcept>

namespace cfdforge::algorithms {

void MaterialLibrary::add(const std::string& name, MaterialProperties properties) {
    if (name.empty()) throw std::invalid_argument("material name is empty");
    materials_[name] = properties;
}

const MaterialProperties& MaterialLibrary::get(const std::string& name) const {
    auto it = materials_.find(name);
    if (it == materials_.end()) throw std::out_of_range("material not found: " + name);
    return it->second;
}

bool MaterialLibrary::contains(const std::string& name) const {
    return materials_.find(name) != materials_.end();
}

MaterialProperties mix_materials(const MaterialProperties& dispersed,
                                 const MaterialProperties& continuous,
                                 double dispersed_fraction) {
    const double alpha = std::clamp(dispersed_fraction, 0.0, 1.0);
    MaterialProperties mixed;
    mixed.density = alpha * dispersed.density + (1.0 - alpha) * continuous.density;
    mixed.viscosity = alpha * dispersed.viscosity + (1.0 - alpha) * continuous.viscosity;
    mixed.specific_heat = alpha * dispersed.specific_heat + (1.0 - alpha) * continuous.specific_heat;
    mixed.thermal_conductivity = alpha * dispersed.thermal_conductivity +
                                 (1.0 - alpha) * continuous.thermal_conductivity;
    mixed.thermal_expansion = alpha * dispersed.thermal_expansion +
                              (1.0 - alpha) * continuous.thermal_expansion;
    return mixed;
}

}  // namespace cfdforge::algorithms
