#include "algorithms/mesh/cad_repair.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <cmath>
#include <map>
#include <tuple>

namespace cfdforge::algorithms {
namespace {

double triangle_area(const Triangle& triangle) {
    const double ux = triangle.b.x - triangle.a.x;
    const double uy = triangle.b.y - triangle.a.y;
    const double uz = triangle.b.z - triangle.a.z;
    const double vx = triangle.c.x - triangle.a.x;
    const double vy = triangle.c.y - triangle.a.y;
    const double vz = triangle.c.z - triangle.a.z;
    const double cx = uy * vz - uz * vy;
    const double cy = uz * vx - ux * vz;
    const double cz = ux * vy - uy * vx;
    return 0.5 * std::sqrt(cx * cx + cy * cy + cz * cz);
}

using VertexKey = std::tuple<long long, long long, long long>;

VertexKey quantize(const Vec3& point, double tolerance) {
    const double scale = 1.0 / std::max(tolerance, 1e-12);
    return {static_cast<long long>(std::llround(point.x * scale)),
            static_cast<long long>(std::llround(point.y * scale)),
            static_cast<long long>(std::llround(point.z * scale))};
}

using TriangleKey = std::tuple<VertexKey, VertexKey, VertexKey>;

TriangleKey triangle_key(const Triangle& triangle, double tolerance) {
    std::array<VertexKey, 3> keys{quantize(triangle.a, tolerance),
                                  quantize(triangle.b, tolerance),
                                  quantize(triangle.c, tolerance)};
    std::sort(keys.begin(), keys.end());
    return {keys[0], keys[1], keys[2]};
}

}  // namespace

bool read_binary_stl(const std::string& path, std::vector<Triangle>& triangles) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    std::array<char, 80> header{};
    std::array<unsigned char, 4> count_bytes{};
    if (!input.read(header.data(), static_cast<std::streamsize>(header.size()))) return false;
    if (!input.read(reinterpret_cast<char*>(count_bytes.data()), 4)) return false;
    const std::uint32_t count = static_cast<std::uint32_t>(count_bytes[0]) |
                                (static_cast<std::uint32_t>(count_bytes[1]) << 8) |
                                (static_cast<std::uint32_t>(count_bytes[2]) << 16) |
                                (static_cast<std::uint32_t>(count_bytes[3]) << 24);
    if (count == 0 || count > 10000000) return false;
    triangles.clear();
    triangles.reserve(count);
    for (std::uint32_t index = 0; index < count; ++index) {
        std::array<float, 12> record{};  // normal + 3 vertices
        std::array<unsigned char, 2> attribute{};
        if (!input.read(reinterpret_cast<char*>(record.data()), static_cast<std::streamsize>(record.size() * sizeof(float)))) return false;
        if (!input.read(reinterpret_cast<char*>(attribute.data()), 2)) return false;
        Triangle triangle;
        triangle.a = {record[3], record[4], record[5]};
        triangle.b = {record[6], record[7], record[8]};
        triangle.c = {record[9], record[10], record[11]};
        triangles.push_back(triangle);
    }
    return true;
}

bool read_ascii_stl(const std::string& path, std::vector<Triangle>& triangles) {
    std::ifstream input(path);
    if (!input) return false;
    triangles.clear();
    std::string token;
    std::vector<Vec3> vertices;
    while (input >> token) {
        if (token == "vertex") {
            Vec3 point;
            if (!(input >> point.x >> point.y >> point.z)) return false;
            vertices.push_back(point);
            if (vertices.size() == 3) {
                triangles.push_back({vertices[0], vertices[1], vertices[2]});
                vertices.clear();
            }
        }
    }
    return !triangles.empty() && vertices.empty();
}

int weld_triangle_vertices(std::vector<Triangle>& triangles, double tolerance) {
    const double scale = 1.0 / std::max(tolerance, 1e-12);
    std::map<VertexKey, Vec3> canonical;
    int changed = 0;
    for (auto& triangle : triangles) {
        Vec3* points[3] = {&triangle.a, &triangle.b, &triangle.c};
        for (Vec3* point : points) {
            const VertexKey key = quantize(*point, tolerance);
            const auto inserted = canonical.emplace(key, *point);
            if (inserted.second) {
                *point = inserted.first->second;
            } else {
                if (std::abs(inserted.first->second.x - point->x) > 1e-30 ||
                    std::abs(inserted.first->second.y - point->y) > 1e-30 ||
                    std::abs(inserted.first->second.z - point->z) > 1e-30) {
                    ++changed;
                }
                *point = inserted.first->second;
            }
        }
    }
    (void)scale;
    return changed;
}

RepairReport repair_triangle_soup(std::vector<Triangle>& triangles, double area_tolerance) {
    RepairReport report;
    std::map<TriangleKey, int> seen;
    std::vector<Triangle> kept;
    kept.reserve(triangles.size());
    for (const auto& triangle : triangles) {
        if (triangle_area(triangle) <= area_tolerance) {
            ++report.removed_degenerate;
            continue;
        }
        const auto key = triangle_key(triangle, std::max(std::sqrt(area_tolerance), 1e-9));
        if (seen.find(key) != seen.end()) {
            ++report.removed_duplicate;
            continue;
        }
        seen.emplace(key, 1);
        kept.push_back(triangle);
    }
    triangles = std::move(kept);
    report.remaining = static_cast<int>(triangles.size());
    return report;
}

}  // namespace cfdforge::algorithms
