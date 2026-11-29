#pragma once

#include <cmath>
#include <stdexcept>

namespace cfdforge::algorithms {

struct StructuredMesh2D {
    int nx = 0;
    int ny = 0;
    double lx = 1.0;
    double ly = 1.0;

    StructuredMesh2D(int nx_, int ny_, double lx_ = 1.0, double ly_ = 1.0)
        : nx(nx_), ny(ny_), lx(lx_), ly(ly_) {
        if (nx < 2 || ny < 2) throw std::invalid_argument("mesh must be at least 2x2");
    }

    int cell_count() const { return nx * ny; }
    double dx() const { return lx / static_cast<double>(nx); }
    double dy() const { return ly / static_cast<double>(ny); }
    double volume() const { return dx() * dy(); }
    double area_x() const { return dy(); }
    double area_y() const { return dx(); }

    int index(int i, int j) const { return j * nx + i; }
    bool valid(int i, int j) const { return i >= 0 && i < nx && j >= 0 && j < ny; }
    bool interior(int i, int j) const { return i > 0 && i + 1 < nx && j > 0 && j + 1 < ny; }

    double x_center(int i) const { return (static_cast<double>(i) + 0.5) * dx(); }
    double y_center(int j) const { return (static_cast<double>(j) + 0.5) * dy(); }
};

}  // namespace cfdforge::algorithms
