#include "algorithms/mesh/amr.hpp"

#include <cmath>

namespace cfdforge::algorithms {

std::vector<int> mark_refinement(const std::vector<double>& indicator, double threshold) {
    std::vector<int> marked;
    for (std::size_t i = 0; i < indicator.size(); ++i) {
        if (std::abs(indicator[i]) >= threshold) marked.push_back(static_cast<int>(i));
    }
    return marked;
}

}  // namespace cfdforge::algorithms

namespace cfdforge::algorithms {

std::vector<int> balance_refinement(std::vector<int> levels, int nx, int ny) {
    if (nx < 2 || ny < 2 || levels.size() != static_cast<std::size_t>(nx * ny)) return {};
    bool changed = true;
    int guard = 0;
    while (changed && guard++ < 100) {
        changed = false;
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                const int index = j * nx + i;
                const int level = levels[static_cast<std::size_t>(index)];
                const int di[4] = {1, -1, 0, 0};
                const int dj[4] = {0, 0, 1, -1};
                for (int neighbor = 0; neighbor < 4; ++neighbor) {
                    const int ni = i + di[neighbor];
                    const int nj = j + dj[neighbor];
                    if (ni < 0 || ni >= nx || nj < 0 || nj >= ny) continue;
                    const int neighbor_index = nj * nx + ni;
                    if (level > levels[static_cast<std::size_t>(neighbor_index)] + 1) {
                        levels[static_cast<std::size_t>(neighbor_index)] = level - 1;
                        changed = true;
                    }
                }
            }
        }
    }
    return levels;
}

std::vector<double> gradient_refinement_indicator(const StructuredMesh2D& mesh,
                                                  const std::vector<double>& field) {
    if (field.size() != static_cast<std::size_t>(mesh.cell_count())) return {};
    std::vector<double> indicator(field.size(), 0.0);
    const double dx = mesh.dx();
    const double dy = mesh.dy();
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            const int east = mesh.index(std::min(i + 1, mesh.nx - 1), j);
            const int west = mesh.index(std::max(i - 1, 0), j);
            const int north = mesh.index(i, std::min(j + 1, mesh.ny - 1));
            const int south = mesh.index(i, std::max(j - 1, 0));
            const double dphidx = (field[static_cast<std::size_t>(east)] -
                                   field[static_cast<std::size_t>(west)]) / (2.0 * dx);
            const double dphidy = (field[static_cast<std::size_t>(north)] -
                                   field[static_cast<std::size_t>(south)]) / (2.0 * dy);
            indicator[static_cast<std::size_t>(p)] = std::sqrt(dphidx * dphidx + dphidy * dphidy);
        }
    }
    return indicator;
}

std::vector<double> bilinear_prolongate(const std::vector<double>& coarse,
                                        int coarse_nx, int coarse_ny,
                                        int fine_nx, int fine_ny) {
    if (coarse_nx < 2 || coarse_ny < 2 || fine_nx < 2 || fine_ny < 2) return {};
    if (coarse.size() != static_cast<std::size_t>(coarse_nx * coarse_ny)) return {};
    std::vector<double> fine(static_cast<std::size_t>(fine_nx * fine_ny), 0.0);
    for (int j = 0; j < fine_ny; ++j) {
        const double gy = static_cast<double>(j) * static_cast<double>(coarse_ny - 1) /
                          static_cast<double>(fine_ny - 1);
        const int j0 = std::min(static_cast<int>(gy), coarse_ny - 2);
        const double ty = gy - j0;
        for (int i = 0; i < fine_nx; ++i) {
            const double gx = static_cast<double>(i) * static_cast<double>(coarse_nx - 1) /
                              static_cast<double>(fine_nx - 1);
            const int i0 = std::min(static_cast<int>(gx), coarse_nx - 2);
            const double tx = gx - i0;
            const double v00 = coarse[static_cast<std::size_t>(j0 * coarse_nx + i0)];
            const double v10 = coarse[static_cast<std::size_t>(j0 * coarse_nx + i0 + 1)];
            const double v01 = coarse[static_cast<std::size_t>((j0 + 1) * coarse_nx + i0)];
            const double v11 = coarse[static_cast<std::size_t>((j0 + 1) * coarse_nx + i0 + 1)];
            fine[static_cast<std::size_t>(j * fine_nx + i)] =
                (1.0 - tx) * (1.0 - ty) * v00 + tx * (1.0 - ty) * v10 +
                (1.0 - tx) * ty * v01 + tx * ty * v11;
        }
    }
    return fine;
}

}  // namespace cfdforge::algorithms

namespace cfdforge::algorithms {

std::vector<double> restrict_average(const std::vector<double>& fine,
                                     int fine_nx, int fine_ny,
                                     int coarse_nx, int coarse_ny) {
    if (fine.size() != static_cast<std::size_t>(fine_nx * fine_ny)) return {};
    std::vector<double> coarse(static_cast<std::size_t>(coarse_nx * coarse_ny), 0.0);
    for (int j = 0; j < coarse_ny; ++j) {
        for (int i = 0; i < coarse_nx; ++i) {
            double sum = 0.0;
            int count = 0;
            for (int dj = 0; dj < 2; ++dj) {
                for (int di = 0; di < 2; ++di) {
                    const int fi = 2 * i + di;
                    const int fj = 2 * j + dj;
                    if (fi >= fine_nx || fj >= fine_ny) continue;
                    sum += fine[static_cast<std::size_t>(fj * fine_nx + fi)];
                    ++count;
                }
            }
            coarse[static_cast<std::size_t>(j * coarse_nx + i)] =
                count == 0 ? 0.0 : sum / static_cast<double>(count);
        }
    }
    return coarse;
}

}  // namespace cfdforge::algorithms
