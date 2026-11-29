#include "algorithms/linalg/multigrid.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace cfdforge::algorithms {
namespace {

struct Level {
    int nx = 0;
    int ny = 0;
    double h = 1.0;
    std::vector<double> u;
    std::vector<double> f;
};

int index(const Level& level, int i, int j) { return j * level.nx + i; }

double laplacian(const Level& level, const std::vector<double>& u, int i, int j) {
    if (i == 0 || j == 0 || i == level.nx - 1 || j == level.ny - 1) return 0.0;
    return (u[static_cast<std::size_t>(index(level, i + 1, j))] +
            u[static_cast<std::size_t>(index(level, i - 1, j))] +
            u[static_cast<std::size_t>(index(level, i, j + 1))] +
            u[static_cast<std::size_t>(index(level, i, j - 1))] -
            4.0 * u[static_cast<std::size_t>(index(level, i, j))]) /
           (level.h * level.h);
}

void smooth(Level& level, int sweeps) {
    for (int sweep = 0; sweep < sweeps; ++sweep) {
        for (int j = 1; j + 1 < level.ny; ++j) {
            for (int i = 1; i + 1 < level.nx; ++i) {
                const double sum = level.u[static_cast<std::size_t>(index(level, i + 1, j))] +
                                   level.u[static_cast<std::size_t>(index(level, i - 1, j))] +
                                   level.u[static_cast<std::size_t>(index(level, i, j + 1))] +
                                   level.u[static_cast<std::size_t>(index(level, i, j - 1))];
                const double target = (level.f[static_cast<std::size_t>(index(level, i, j))] * level.h * level.h + sum) / 4.0;
                level.u[static_cast<std::size_t>(index(level, i, j))] += 1.0 * (target - level.u[static_cast<std::size_t>(index(level, i, j))]);
            }
        }
    }
}

std::vector<double> residual(const Level& level) {
    std::vector<double> result(static_cast<std::size_t>(level.nx * level.ny), 0.0);
    for (int j = 1; j + 1 < level.ny; ++j) {
        for (int i = 1; i + 1 < level.nx; ++i) {
            result[static_cast<std::size_t>(index(level, i, j))] =
                level.f[static_cast<std::size_t>(index(level, i, j))] + laplacian(level, level.u, i, j);
        }
    }
    return result;
}

Level make_coarse(const Level& fine) {
    Level coarse;
    coarse.nx = (fine.nx + 1) / 2;
    coarse.ny = (fine.ny + 1) / 2;
    coarse.h = fine.h * 2.0;
    coarse.u.assign(static_cast<std::size_t>(coarse.nx * coarse.ny), 0.0);
    coarse.f.assign(static_cast<std::size_t>(coarse.nx * coarse.ny), 0.0);
    return coarse;
}

void restrict_residual(const Level& fine, const std::vector<double>& residual_fine, Level& coarse) {
    for (int j = 1; j + 1 < coarse.ny; ++j) {
        for (int i = 1; i + 1 < coarse.nx; ++i) {
            const int fi = std::min(2 * i, fine.nx - 2);
            const int fj = std::min(2 * j, fine.ny - 2);
            // Full-weighting stencil in a compact form.
            double value = 0.0;
            value += 4.0 * residual_fine[static_cast<std::size_t>(index(fine, fi, fj))];
            value += 2.0 * (residual_fine[static_cast<std::size_t>(index(fine, fi + 1, fj))] +
                            residual_fine[static_cast<std::size_t>(index(fine, fi - 1, fj))] +
                            residual_fine[static_cast<std::size_t>(index(fine, fi, fj + 1))] +
                            residual_fine[static_cast<std::size_t>(index(fine, fi, fj - 1))]);
            value += residual_fine[static_cast<std::size_t>(index(fine, fi + 1, fj + 1))] +
                     residual_fine[static_cast<std::size_t>(index(fine, fi + 1, fj - 1))] +
                     residual_fine[static_cast<std::size_t>(index(fine, fi - 1, fj + 1))] +
                     residual_fine[static_cast<std::size_t>(index(fine, fi - 1, fj - 1))];
            coarse.f[static_cast<std::size_t>(index(coarse, i, j))] = value / 16.0;
        }
    }
}

void prolong_add(const Level& coarse, const std::vector<double>& correction, Level& fine) {
    for (int j = 1; j + 1 < fine.ny; ++j) {
        for (int i = 1; i + 1 < fine.nx; ++i) {
            const int ci = std::min(i / 2, coarse.nx - 2);
            const int cj = std::min(j / 2, coarse.ny - 2);
            double value = 0.0;
            if (i % 2 == 0 && j % 2 == 0) {
                value = correction[static_cast<std::size_t>(index(coarse, ci, cj))];
            } else if (j % 2 == 0) {
                value = 0.5 * (correction[static_cast<std::size_t>(index(coarse, ci, cj))] +
                               correction[static_cast<std::size_t>(index(coarse, ci + 1, cj))]);
            } else if (i % 2 == 0) {
                value = 0.5 * (correction[static_cast<std::size_t>(index(coarse, ci, cj))] +
                               correction[static_cast<std::size_t>(index(coarse, ci, cj + 1))]);
            } else {
                value = 0.25 * (correction[static_cast<std::size_t>(index(coarse, ci, cj))] +
                                correction[static_cast<std::size_t>(index(coarse, ci + 1, cj))] +
                                correction[static_cast<std::size_t>(index(coarse, ci, cj + 1))] +
                                correction[static_cast<std::size_t>(index(coarse, ci + 1, cj + 1))]);
            }
            fine.u[static_cast<std::size_t>(index(fine, i, j))] += value;
        }
    }
}

void vcycle(std::vector<Level>& levels, int level) {
    Level& current = levels[static_cast<std::size_t>(level)];
    if (level + 1 == static_cast<int>(levels.size())) {
        smooth(current, 60);
        return;
    }
    smooth(current, 2);
    const std::vector<double> fine_residual = residual(current);
    Level& coarse = levels[static_cast<std::size_t>(level + 1)];
    restrict_residual(current, fine_residual, coarse);
    std::fill(coarse.u.begin(), coarse.u.end(), 0.0);
    vcycle(levels, level + 1);
    prolong_add(coarse, coarse.u, current);
    smooth(current, 2);
}

}  // namespace

MultigridResult multigrid_poisson(int nx, int ny,
                                  const std::vector<double>& rhs,
                                  std::vector<double>& solution,
                                  int max_cycles,
                                  double tolerance) {
    if (nx < 5 || ny < 5 || nx % 2 == 0 || ny % 2 == 0) {
        throw std::invalid_argument("multigrid grid must be odd and at least 5x5");
    }
    const std::size_t count = static_cast<std::size_t>(nx * ny);
    if (rhs.size() != count || solution.size() != count) {
        throw std::invalid_argument("multigrid field sizes do not match grid");
    }
    std::vector<Level> levels;
    Level finest;
    finest.nx = nx;
    finest.ny = ny;
    finest.h = 1.0 / static_cast<double>(nx - 1);
    finest.u = solution;
    finest.f = rhs;
    for (int j = 0; j < finest.ny; ++j) {
        finest.u[static_cast<std::size_t>(j * nx)] = 0.0;
        finest.u[static_cast<std::size_t>(j * nx + nx - 1)] = 0.0;
    }
    for (int i = 0; i < finest.nx; ++i) {
        finest.u[static_cast<std::size_t>(i)] = 0.0;
        finest.u[static_cast<std::size_t>((finest.ny - 1) * nx + i)] = 0.0;
    }
    levels.push_back(std::move(finest));
    while (levels.back().nx > 5 && levels.back().ny > 5) {
        levels.push_back(make_coarse(levels.back()));
    }

    MultigridResult result;
    for (int cycle = 1; cycle <= max_cycles; ++cycle) {
        vcycle(levels, 0);
        const auto current_residual = residual(levels[0]);
        double norm = 0.0;
        for (double value : current_residual) norm += value * value;
        result.iterations = cycle;
        result.residual = std::sqrt(norm / static_cast<double>(count));
        if (result.residual <= tolerance) {
            result.converged = true;
            break;
        }
    }
    solution = levels[0].u;
    return result;
}

}  // namespace cfdforge::algorithms
