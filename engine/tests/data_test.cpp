#include <cmath>

#include "algorithms/field/field.hpp"
#include "algorithms/material/material.hpp"

using namespace cfdforge::algorithms;

int main() {
    FieldRegistry registry;
    Field& velocity = registry.create({"velocity", 2, FieldLocation::Cell, "m/s"}, 10);
    velocity.at(3, 0) = 1.5;
    velocity.at(3, 1) = -0.5;
    if (std::abs(velocity.at(3, 0) - 1.5) > 1e-12) return 1;
    if (registry.size() != 1 || !registry.contains("velocity")) return 2;
    registry.remove("velocity");
    if (registry.contains("velocity")) return 3;

    MaterialLibrary library;
    MaterialProperties air;
    air.density = 1.2;
    air.viscosity = 1.8e-5;
    library.add("air", air);
    MaterialProperties water;
    water.density = 1000.0;
    water.viscosity = 1e-3;
    library.add("water", water);
    if (!library.contains("air") || library.size() != 2) return 4;
    const auto mixed = mix_materials(water, air, 0.25);
    if (std::abs(mixed.density - 250.9) > 1e-9) return 5;
    return 0;
}
