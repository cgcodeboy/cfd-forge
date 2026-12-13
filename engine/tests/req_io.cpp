#include <cmath>
#include <filesystem>
#include <fstream>

#include "algorithms/io/checkpoint.hpp"
#include "algorithms/io/field_io.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto path = (std::filesystem::temp_directory_path() / "cfdforge-field-io.csv").string();
    const FieldSnapshot original{"temperature", 3, 2, {1.0, 2.0, 3.0, 4.0, 5.0, 6.0}};
    if (!write_field_csv(path, original)) return 1;
    FieldSnapshot loaded;
    if (!read_field_csv(path, loaded)) return 2;
    if (loaded.name != original.name || loaded.nx != 3 || loaded.ny != 2) return 3;
    if (loaded.values.size() != original.values.size()) return 4;
    for (std::size_t i = 0; i < original.values.size(); ++i) {
        if (std::abs(loaded.values[i] - original.values[i]) > 1e-12) return 5;
    }

    // Mismatched dimensions must be rejected on write.
    FieldSnapshot invalid{"bad", 3, 3, {1.0, 2.0}};
    if (write_field_csv(path, invalid)) return 6;

    // Corrupt checkpoint must fail cleanly rather than returning partial data.
    const auto checkpoint = (std::filesystem::temp_directory_path() / "cfdforge-corrupt.bin").string();
    std::ofstream out(checkpoint, std::ios::binary);
    out << "not a checkpoint";
    out.close();
    std::vector<FieldSnapshot> fields;
    if (read_checkpoint(checkpoint, fields)) return 7;

    std::filesystem::remove(path);
    std::filesystem::remove(checkpoint);
    return 0;
}
