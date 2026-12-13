#pragma once

#include <vector>

namespace cfdforge::linalg {

// Structure-of-arrays field for cache-friendly CPU kernels and for a future
// GPU backend. The three components share one length.
struct SoaField3 {
    std::vector<double> x;
    std::vector<double> y;
    std::vector<double> z;

    explicit SoaField3(int size = 0) { resize(size); }
    void resize(int size) {
        x.assign(static_cast<std::size_t>(size), 0.0);
        y.assign(static_cast<std::size_t>(size), 0.0);
        z.assign(static_cast<std::size_t>(size), 0.0);
    }
    int size() const { return static_cast<int>(x.size()); }
};

inline void soa_axpy(double alpha, const SoaField3& a, SoaField3& b) {
    for (std::size_t i = 0; i < b.x.size(); ++i) {
        b.x[i] += alpha * a.x[i];
        b.y[i] += alpha * a.y[i];
        b.z[i] += alpha * a.z[i];
    }
}

inline double soa_dot(const SoaField3& a, const SoaField3& b) {
    double sum = 0.0;
    for (std::size_t i = 0; i < a.x.size(); ++i) {
        sum += a.x[i] * b.x[i] + a.y[i] * b.y[i] + a.z[i] * b.z[i];
    }
    return sum;
}

}  // namespace cfdforge::linalg
