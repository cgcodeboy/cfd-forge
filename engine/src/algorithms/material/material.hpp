#pragma once

#include <string>
#include <unordered_map>

namespace cfdforge::algorithms {

struct MaterialProperties {
    double density = 1.0;
    double viscosity = 1e-5;
    double specific_heat = 1000.0;
    double thermal_conductivity = 0.6;
    double thermal_expansion = 0.0;
};

class MaterialLibrary {
public:
    void add(const std::string& name, MaterialProperties properties);
    const MaterialProperties& get(const std::string& name) const;
    bool contains(const std::string& name) const;
    std::size_t size() const { return materials_.size(); }

private:
    std::unordered_map<std::string, MaterialProperties> materials_;
};

// Volume-fraction mixture of two materials.
MaterialProperties mix_materials(const MaterialProperties& dispersed,
                                 const MaterialProperties& continuous,
                                 double dispersed_fraction);

}  // namespace cfdforge::algorithms
