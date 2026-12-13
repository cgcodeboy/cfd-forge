#include <cmath>
#include <cstring>
#include <fstream>
#include <vector>

#include "algorithms/mesh/boundary_layer.hpp"
#include "algorithms/mesh/cad_repair.hpp"

using namespace cfdforge::algorithms;

int main() {
    Triangle valid{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    Triangle degenerate{{0, 0, 0}, {0.5, 0.5, 0}, {1, 1, 0}};
    std::vector<Triangle> triangles{valid, valid, degenerate};
    const auto report = repair_triangle_soup(triangles);
    if (report.removed_degenerate != 1) return 1;
    if (report.removed_duplicate != 1) return 2;
    if (report.remaining != 1 || triangles.size() != 1) return 3;

    std::vector<Triangle> unwelded = {
        {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}},
        {{0.0000000001, 0, 0}, {1, 0, 0}, {1, 1, 0}},
    };
    const int welded = weld_triangle_vertices(unwelded, 1e-8);
    if (welded <= 0) return 8;
    if (std::abs(unwelded[1].a.x - unwelded[0].a.x) > 1e-12) return 9;

    const std::vector<BoundaryPoint2D> wall = {{0.0, 0.0}, {0.5, 0.0}, {1.0, 0.0}};
    const auto curve = generate_polyline_layer(wall, 0.1, 5, 0.002, 1.2);
    if (curve.wall_points != 3 || curve.layers != 5) return 10;
    if (curve.x.size() != 18) return 11;
    if (std::abs(curve.y[0]) > 1e-12) return 12;
    if (std::abs(curve.y[5] - 0.1) > 1e-12) return 13;

    const auto stl_path = std::filesystem::temp_directory_path() / "cfdforge-one-triangle.stl";
    {
        std::ofstream stl(stl_path, std::ios::binary);
        const char header[80] = {};
        stl.write(header, 80);
        const unsigned char count[4] = {1, 0, 0, 0};
        stl.write(reinterpret_cast<const char*>(count), 4);
        const float record[12] = {0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0};
        stl.write(reinterpret_cast<const char*>(record), sizeof(record));
        const unsigned char attribute[2] = {0, 0};
        stl.write(reinterpret_cast<const char*>(attribute), 2);
    }
    std::vector<Triangle> imported;
    if (!read_binary_stl(stl_path.string(), imported) || imported.size() != 1) return 14;
    if (std::abs(imported[0].b.x - 1.0) > 1e-12) return 15;
    std::filesystem::remove(stl_path);

    const auto ascii_path = std::filesystem::temp_directory_path() / "cfdforge-one-triangle-ascii.stl";
    {
        std::ofstream ascii(ascii_path);
        ascii << "solid test\n"
              << "facet normal 0 0 1\n outer loop\n"
              << "vertex 0 0 0\n vertex 1 0 0\n vertex 0 1 0\n"
              << "endloop\nendfacet\nendsolid test\n";
    }
    std::vector<Triangle> ascii_triangles;
    if (!read_ascii_stl(ascii_path.string(), ascii_triangles) || ascii_triangles.size() != 1) return 16;
    if (std::abs(ascii_triangles[0].c.y - 1.0) > 1e-12) return 17;
    std::filesystem::remove(ascii_path);

    const auto export_path = std::filesystem::temp_directory_path() / "cfdforge-export.stl";
    std::vector<Triangle> exported = {Triangle{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}};
    if (!write_binary_stl(export_path.string(), exported)) return 18;
    std::vector<Triangle> binary_roundtrip;
    if (!read_binary_stl(export_path.string(), binary_roundtrip) || binary_roundtrip.size() != 1) return 19;
    if (std::abs(binary_roundtrip[0].b.y - 0.0) > 1e-12) return 20;
    if (!write_ascii_stl(export_path.string(), exported)) return 21;
    std::vector<Triangle> ascii_roundtrip;
    if (!read_ascii_stl(export_path.string(), ascii_roundtrip) || ascii_roundtrip.size() != 1) return 22;
    if (std::abs(ascii_roundtrip[0].c.x - 0.0) > 1e-12) return 23;
    std::filesystem::remove(export_path);

    const auto layer = generate_flat_plate_layer(1.0, 0.2, 4, 8, 0.001, 1.2);
    if (layer.nx != 4 || layer.ny != 8) return 4;
    if (layer.y.size() != 9 || layer.x.size() != 5) return 5;
    if (std::abs(layer.y.front()) > 1e-12 || std::abs(layer.y.back() - 0.2) > 1e-12) return 6;
    for (std::size_t i = 1; i < layer.y.size(); ++i) {
        if (layer.y[i] <= layer.y[i - 1]) return 7;
    }
    return 0;
}
