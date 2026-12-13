#include <cmath>

#include "algorithms/boundary/registry.hpp"

using namespace cfdforge::algorithms;

int main() {
    BoundaryLibrary library;
    BoundarySet channel;
    channel.west = {BoundaryType::Inlet, 1.0};
    channel.east = {BoundaryType::Outlet, 0.0};
    channel.south = {BoundaryType::Wall, 0.0};
    channel.north = {BoundaryType::Wall, 0.0};
    library.add("channel", channel);
    if (!library.contains("channel") || library.size() != 1) return 1;
    if (library.get("channel").west.type != BoundaryType::Inlet) return 2;

    SourceLibrary sources;
    sources.add("linear", [](double x, double y, double t) { return x + y + t; });
    if (!sources.contains("linear") || sources.size() != 1) return 3;
    const StructuredMesh2D mesh(4, 3);
    const auto values = sample_volume_source(mesh, [](double x, double y, double t) {
        return x + y + t;
    }, 1.0);
    if (values.size() != static_cast<std::size_t>(mesh.cell_count())) return 4;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const double expected = mesh.x_center(i) + mesh.y_center(j) + 1.0;
            if (std::abs(values[static_cast<std::size_t>(mesh.index(i, j))] - expected) > 1e-12) return 5;
        }
    }
    return 0;
}
