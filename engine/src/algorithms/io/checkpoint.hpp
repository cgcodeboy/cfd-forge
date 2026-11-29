#pragma once

#include <string>
#include <vector>

namespace cfdforge::algorithms {

struct FieldSnapshot {
    std::string name;
    int nx = 0;
    int ny = 0;
    std::vector<double> values;
};

bool write_checkpoint(const std::string& path, const std::vector<FieldSnapshot>& fields);
bool read_checkpoint(const std::string& path, std::vector<FieldSnapshot>& fields);

}  // namespace cfdforge::algorithms
