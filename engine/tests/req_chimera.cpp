#include <cmath>
#include <iostream>
#include <vector>

#include "algorithms/mesh/chimera.hpp"
#include "algorithms/mesh/overset.hpp"

using namespace cfdforge::algorithms;

int main() {
    ChimeraBlock2D background{StructuredMesh2D(10, 10, 1.0, 1.0), {}, {}};
    background.active.assign(static_cast<std::size_t>(background.mesh.cell_count()), 1.0);
    background.field.assign(static_cast<std::size_t>(background.mesh.cell_count()), 1.0);

    ChimeraBlock2D component{StructuredMesh2D(6, 6, 0.6, 0.6), {}, {}};
    component.active = cut_circular_hole(component.mesh, 0.3, 0.3, 0.15);
    component.field.assign(static_cast<std::size_t>(component.mesh.cell_count()), 2.0);

    const auto result = assemble_chimera(background, component);
    if (result.field.size() != background.field.size()) return 1;
    if (result.interpolated_cells <= 0) { std::cerr << "interp " << result.interpolated_cells << "\n"; return 2; }

    // A point at the component centre hole must retain the background value.
    const int centre = background.mesh.index(2, 2);
    if (std::abs(result.field[static_cast<std::size_t>(centre)] - 1.0) > 1e-12) return 3;

    // A point well inside the active component must take value 2.
    const int active = background.mesh.index(4, 4);
    if (std::abs(result.field[static_cast<std::size_t>(active)] - 2.0) > 1e-12) return 4;

    // A point outside the component extent retains the background value.
    const int outside = background.mesh.index(8, 8);
    if (std::abs(result.field[static_cast<std::size_t>(outside)] - 1.0) > 1e-12) return 5;

    // Hole action must reduce the number of interpolated cells.
    ChimeraBlock2D no_hole = component;
    no_hole.active.assign(static_cast<std::size_t>(no_hole.mesh.cell_count()), 1.0);
    const auto full = assemble_chimera(background, no_hole);
    if (full.interpolated_cells <= result.interpolated_cells) return 6;

    // Moving the component must move the overlay footprint.
    ChimeraBlock2D moved = no_hole;
    moved.offset_x = 0.4;
    const auto shifted = assemble_chimera(background, moved);
    if (shifted.interpolated_cells <= 0) return 7;
    const int old_region = background.mesh.index(1, 1);
    const int new_region = background.mesh.index(7, 1);
    if (std::abs(shifted.field[static_cast<std::size_t>(old_region)] - 1.0) > 1e-12) return 8;
    if (std::abs(shifted.field[static_cast<std::size_t>(new_region)] - 2.0) > 1e-12) return 9;

    ChimeraBlock2D moving = no_hole;
    const auto first = advance_chimera(background, moving, 0.1, 0.0, 0.1);
    const auto second = advance_chimera(background, moving, 0.1, 0.0, 0.1);
    if (first.interpolated_cells != second.interpolated_cells) return 10;
    if (moving.offset_x <= 0.0 || moving.offset_y != 0.0) return 11;

    ChimeraBlock2D second_component{StructuredMesh2D(4, 4, 0.4, 0.4), {}, {}};
    second_component.active.assign(static_cast<std::size_t>(second_component.mesh.cell_count()), 1.0);
    second_component.field.assign(static_cast<std::size_t>(second_component.mesh.cell_count()), 3.0);
    ChimeraBlock2D regenerated{StructuredMesh2D(6, 6, 0.6, 0.6), {}, {}};
    regenerated.field.assign(static_cast<std::size_t>(regenerated.mesh.cell_count()), 2.0);
    update_circular_hole(regenerated, 0.3, 0.3, 0.15);
    const int local_center = regenerated.mesh.index(3, 3);
    if (regenerated.active[static_cast<std::size_t>(local_center)] != 0.0) return 14;
    regenerated.offset_x = 0.2;
    update_circular_hole(regenerated, 0.3, 0.3, 0.15);
    if (regenerated.active[static_cast<std::size_t>(local_center)] != 1.0) return 15;

    const auto multi = assemble_chimera_blocks(background, {component, second_component});
    if (multi.interpolated_cells <= result.interpolated_cells) return 12;
    const int second_region = background.mesh.index(1, 1);
    if (std::abs(multi.field[static_cast<std::size_t>(second_region)] - 3.0) > 1e-12) return 13;
    return 0;
}
