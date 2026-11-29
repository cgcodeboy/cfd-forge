#pragma once

#include <vector>

namespace cfdforge::algorithms {

struct BlockPartition {
    std::vector<int> begin;
    std::vector<int> end;
};

BlockPartition block_partition(int cells, int ranks);

// Deterministic greedy load balancing; returns rank per weight.
std::vector<int> greedy_partition(const std::vector<double>& weights, int ranks);

double global_sum(const std::vector<double>& local_values);

struct Halo1D {
    double left = 0.0;
    double right = 0.0;
};

// Serial stand-in for a nearest-neighbour halo exchange.
Halo1D exchange_halo_1d(const std::vector<double>& local_values);

}  // namespace cfdforge::algorithms
