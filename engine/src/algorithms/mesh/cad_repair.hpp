#pragma once

#include <string>
#include <vector>

namespace cfdforge::algorithms {

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Triangle {
    Vec3 a;
    Vec3 b;
    Vec3 c;
};

struct RepairReport {
    int removed_degenerate = 0;
    int removed_duplicate = 0;
    int remaining = 0;
};

// Reference triangle-soup repair: drop zero-area triangles and exact/near
// duplicate triangles. It is intentionally not a full B-Rep healing kernel.
RepairReport repair_triangle_soup(std::vector<Triangle>& triangles,
                                  double area_tolerance = 1e-12);

// Reads a binary STL triangle soup, preserving triangle order.
bool read_binary_stl(const std::string& path, std::vector<Triangle>& triangles);
bool read_ascii_stl(const std::string& path, std::vector<Triangle>& triangles);
bool write_binary_stl(const std::string& path, const std::vector<Triangle>& triangles);
bool write_ascii_stl(const std::string& path, const std::vector<Triangle>& triangles);

// Welds near-duplicate vertices within a triangle soup.
int weld_triangle_vertices(std::vector<Triangle>& triangles, double tolerance = 1e-9);

}  // namespace cfdforge::algorithms
