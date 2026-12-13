#include "algorithms/mesh/chimera.hpp"

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

ChimeraResult assemble_chimera(const ChimeraBlock2D& background,
                               const ChimeraBlock2D& component) {
    const std::size_t background_count =
        static_cast<std::size_t>(background.mesh.cell_count());
    const std::size_t component_count =
        static_cast<std::size_t>(component.mesh.cell_count());
    if (background.active.size() != background_count ||
        background.field.size() != background_count ||
        component.active.size() != component_count ||
        component.field.size() != component_count) {
        throw std::invalid_argument("chimera block sizes do not match meshes");
    }
    ChimeraResult result;
    result.field = background.field;
    result.background_cells = static_cast<int>(background_count);
    for (int j = 0; j < background.mesh.ny; ++j) {
        for (int i = 0; i < background.mesh.nx; ++i) {
            const double x = background.mesh.x_center(i);
            const double y = background.mesh.y_center(j);
            const double local_x = x - component.offset_x;
            const double local_y = y - component.offset_y;
            if (local_x < 0.0 || local_y < 0.0 ||
                local_x >= component.mesh.lx || local_y >= component.mesh.ly) {
                continue;
            }
            const int ci = static_cast<int>(std::floor(local_x / component.mesh.dx()));
            const int cj = static_cast<int>(std::floor(local_y / component.mesh.dy()));
            if (!component.mesh.valid(ci, cj)) continue;
            const int component_index = component.mesh.index(ci, cj);
            if (component.active[static_cast<std::size_t>(component_index)] == 0.0) continue;
            const int background_index = background.mesh.index(i, j);
            result.field[static_cast<std::size_t>(background_index)] =
                component.field[static_cast<std::size_t>(component_index)];
            ++result.interpolated_cells;
        }
    }
    return result;
}

void update_circular_hole(ChimeraBlock2D& component,
                          double body_x, double body_y, double radius) {
    const double local_x = body_x - component.offset_x;
    const double local_y = body_y - component.offset_y;
    const std::size_t count = static_cast<std::size_t>(component.mesh.cell_count());
    if (component.active.size() != count) component.active.assign(count, 1.0);
    for (int j = 0; j < component.mesh.ny; ++j) {
        for (int i = 0; i < component.mesh.nx; ++i) {
            const double dx = component.mesh.x_center(i) - local_x;
            const double dy = component.mesh.y_center(j) - local_y;
            component.active[static_cast<std::size_t>(component.mesh.index(i, j))] =
                (dx * dx + dy * dy <= radius * radius) ? 0.0 : 1.0;
        }
    }
}

ChimeraResult assemble_chimera_blocks(const ChimeraBlock2D& background,
                                      const std::vector<ChimeraBlock2D>& components) {
    ChimeraResult result;
    result.field = background.field;
    result.background_cells = background.mesh.cell_count();
    for (const auto& component : components) {
        const auto overlay = assemble_chimera(background, component);
        result.interpolated_cells += overlay.interpolated_cells;
        // Later active components replace earlier values on overlap.
        for (std::size_t i = 0; i < result.field.size(); ++i) {
            if (overlay.field[i] != background.field[i]) result.field[i] = overlay.field[i];
        }
    }
    return result;
}

ChimeraResult advance_chimera(const ChimeraBlock2D& background,
                              ChimeraBlock2D& component,
                              double vx, double vy, double dt) {
    component.offset_x += vx * dt;
    component.offset_y += vy * dt;
    return assemble_chimera(background, component);
}

}  // namespace cfdforge::algorithms
