#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace cfdforge::linalg {

using Vector = std::vector<double>;

inline double dot(const Vector& a, const Vector& b) {
    double sum = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        sum += a[i] * b[i];
    }
    return sum;
}

inline double norm(const Vector& values) {
    return std::sqrt(dot(values, values));
}

inline double max_abs(const Vector& values) {
    double maximum = 0.0;
    for (const double value : values) {
        maximum = std::max(maximum, std::abs(value));
    }
    return maximum;
}

inline Vector add_scaled(const Vector& a, double alpha, const Vector& b) {
    Vector result(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        result[i] = a[i] + alpha * b[i];
    }
    return result;
}

inline Vector subtract(const Vector& a, const Vector& b) {
    Vector result(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        result[i] = a[i] - b[i];
    }
    return result;
}

}  // namespace cfdforge::linalg
