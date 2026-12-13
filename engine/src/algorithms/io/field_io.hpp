#pragma once

#include <string>

#include "algorithms/io/checkpoint.hpp"

namespace cfdforge::algorithms {

// Portable single-field CSV I/O for exchange with post-processing tools.
bool write_field_csv(const std::string& path, const FieldSnapshot& field);
bool read_field_csv(const std::string& path, FieldSnapshot& field);

}  // namespace cfdforge::algorithms
