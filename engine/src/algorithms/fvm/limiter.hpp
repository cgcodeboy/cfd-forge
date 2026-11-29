#pragma once

#include <algorithm>
#include <cmath>

namespace cfdforge::algorithms {

enum class LimiterKind {
    Minmod,
    VanLeer,
    Venkatakrishnan,
};

inline double minmod(double a, double b) {
    if (a * b <= 0.0) return 0.0;
    return std::abs(a) < std::abs(b) ? a : b;
}

inline double van_leer(double r) {
    if (r <= 0.0) return 0.0;
    return (r + std::abs(r)) / (1.0 + std::abs(r));
}

inline double venkatakrishnan(double r, double epsilon = 1e-3) {
    if (r <= 0.0) return 0.0;
    const double r2 = r * r;
    return (r2 + 2.0 * r) / (r2 + r + 2.0 + epsilon);
}

inline double apply_limiter(LimiterKind kind, double ratio) {
    switch (kind) {
        case LimiterKind::Minmod: return minmod(1.0, ratio);
        case LimiterKind::VanLeer: return van_leer(ratio);
        case LimiterKind::Venkatakrishnan: return venkatakrishnan(ratio);
    }
    return 0.0;
}

}  // namespace cfdforge::algorithms
