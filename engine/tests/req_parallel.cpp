#include <cmath>
#include <vector>

#include "algorithms/parallel/partition.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto partition = block_partition(11, 3);
    int covered = 0;
    for (int rank = 0; rank < 3; ++rank) {
        if (partition.begin[static_cast<std::size_t>(rank)] != covered) return 1;
        if (partition.end[static_cast<std::size_t>(rank)] < covered) return 2;
        covered = partition.end[static_cast<std::size_t>(rank)];
    }
    if (covered != 11) return 3;

    const auto ranks = greedy_partition({5.0, 1.0, 1.0, 1.0, 1.0}, 2);
    if (ranks.size() != 5) return 4;
    double loads[2] = {0.0, 0.0};
    for (std::size_t i = 0; i < ranks.size(); ++i) {
        if (ranks[i] < 0 || ranks[i] > 1) return 5;
        loads[ranks[i]] += (i == 0 ? 5.0 : 1.0);
    }
    if (std::abs(loads[0] - loads[1]) > 1.0) return 6;

    const auto halo = exchange_halo_1d({2.0, 3.0, 4.0});
    if (halo.left != 2.0 || halo.right != 4.0) return 7;
    if (std::abs(global_sum({1.0, 2.0, 3.0}) - 6.0) > 1e-12) return 8;
    return 0;
}
