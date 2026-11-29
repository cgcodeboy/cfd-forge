#include "algorithms/parallel/partition.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace cfdforge::algorithms {

BlockPartition block_partition(int cells, int ranks) {
    if (cells < 0 || ranks <= 0) throw std::invalid_argument("invalid partition size");
    BlockPartition partition;
    partition.begin.resize(static_cast<std::size_t>(ranks));
    partition.end.resize(static_cast<std::size_t>(ranks));
    const int base = cells / ranks;
    const int remainder = cells % ranks;
    int offset = 0;
    for (int rank = 0; rank < ranks; ++rank) {
        const int length = base + (rank < remainder ? 1 : 0);
        partition.begin[static_cast<std::size_t>(rank)] = offset;
        offset += length;
        partition.end[static_cast<std::size_t>(rank)] = offset;
    }
    return partition;
}

std::vector<int> greedy_partition(const std::vector<double>& weights, int ranks) {
    if (ranks <= 0) throw std::invalid_argument("ranks must be positive");
    std::vector<double> load(static_cast<std::size_t>(ranks), 0.0);
    std::vector<int> assignment(weights.size(), 0);
    for (std::size_t i = 0; i < weights.size(); ++i) {
        const int rank = static_cast<int>(std::min_element(load.begin(), load.end()) - load.begin());
        assignment[i] = rank;
        load[static_cast<std::size_t>(rank)] += weights[i];
    }
    return assignment;
}

double global_sum(const std::vector<double>& local_values) {
    return std::accumulate(local_values.begin(), local_values.end(), 0.0);
}

Halo1D exchange_halo_1d(const std::vector<double>& local_values) {
    if (local_values.empty()) return {};
    return {local_values.front(), local_values.back()};
}

}  // namespace cfdforge::algorithms
