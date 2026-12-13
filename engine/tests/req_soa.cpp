#include <cmath>

#include "algorithms/linalg/soa.hpp"

using cfdforge::linalg::SoaField3;
using cfdforge::linalg::soa_axpy;
using cfdforge::linalg::soa_dot;

int main() {
    SoaField3 a(4), b(4);
    for (int i = 0; i < 4; ++i) {
        a.x[i] = 1.0;
        a.y[i] = 2.0;
        a.z[i] = 3.0;
        b.x[i] = 0.5;
        b.y[i] = 0.5;
        b.z[i] = 0.5;
    }
    soa_axpy(2.0, a, b);
    for (int i = 0; i < 4; ++i) {
        if (std::abs(b.x[i] - 2.5) > 1e-12) return 1;
        if (std::abs(b.y[i] - 4.5) > 1e-12) return 2;
        if (std::abs(b.z[i] - 6.5) > 1e-12) return 3;
    }
    const double dot = soa_dot(a, b);
    if (std::abs(dot - 4.0 * (1.0 * 2.5 + 2.0 * 4.5 + 3.0 * 6.5)) > 1e-12) return 4;
    return 0;
}
