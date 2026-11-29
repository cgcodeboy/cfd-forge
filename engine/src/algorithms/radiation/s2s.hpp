#pragma once

namespace cfdforge::algorithms {

// View factor between two parallel, coaxial rectangles; a compact reference
// for the surface-to-surface radiation model.
double parallel_plate_view_factor(double width, double height, double distance);

// Net radiative exchange between two gray surfaces.
double gray_surface_exchange(double emissivity, double sigma, double area,
                             double temperature_a, double temperature_b);

}  // namespace cfdforge::algorithms
