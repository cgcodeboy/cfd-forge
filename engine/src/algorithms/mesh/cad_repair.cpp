#include "algorithms/mesh/cad_repair.hpp"

#include <algorithm>
#include <array>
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
