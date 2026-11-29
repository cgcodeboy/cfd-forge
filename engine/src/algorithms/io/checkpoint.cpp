#include "algorithms/io/checkpoint.hpp"

#include <cstdint>
#include <fstream>
#include <limits>
#include <utility>

namespace cfdforge::algorithms {
namespace {

constexpr char kMagic[8] = {'C', 'F', 'D', 'C', 'H', 'K', '0', '1'};

void write_u32(std::ofstream& out, std::uint32_t value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

bool read_u32(std::ifstream& in, std::uint32_t& value) {
    in.read(reinterpret_cast<char*>(&value), sizeof(value));
    return static_cast<bool>(in);
}

}  // namespace

bool write_checkpoint(const std::string& path, const std::vector<FieldSnapshot>& fields) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out.write(kMagic, sizeof(kMagic));
    write_u32(out, static_cast<std::uint32_t>(fields.size()));
    for (const auto& field : fields) {
        write_u32(out, static_cast<std::uint32_t>(field.name.size()));
        out.write(field.name.data(), static_cast<std::streamsize>(field.name.size()));
        write_u32(out, static_cast<std::uint32_t>(field.nx));
        write_u32(out, static_cast<std::uint32_t>(field.ny));
        write_u32(out, static_cast<std::uint32_t>(field.values.size()));
        out.write(reinterpret_cast<const char*>(field.values.data()),
                  static_cast<std::streamsize>(field.values.size() * sizeof(double)));
    }
    return static_cast<bool>(out);
}

bool read_checkpoint(const std::string& path, std::vector<FieldSnapshot>& fields) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    char magic[sizeof(kMagic)]{};
    in.read(magic, sizeof(magic));
    if (!in || std::string(magic, sizeof(magic)) != std::string(kMagic, sizeof(kMagic))) return false;
    std::uint32_t count = 0;
    if (!read_u32(in, count) || count > 100000) return false;
    std::vector<FieldSnapshot> loaded;
    loaded.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        std::uint32_t name_size = 0;
        if (!read_u32(in, name_size) || name_size > 1024) return false;
        FieldSnapshot field;
        field.name.resize(name_size);
        in.read(field.name.data(), static_cast<std::streamsize>(name_size));
        std::uint32_t nx = 0, ny = 0, values = 0;
        if (!read_u32(in, nx) || !read_u32(in, ny) || !read_u32(in, values)) return false;
        field.nx = static_cast<int>(nx);
        field.ny = static_cast<int>(ny);
        field.values.resize(values);
        in.read(reinterpret_cast<char*>(field.values.data()),
                static_cast<std::streamsize>(field.values.size() * sizeof(double)));
        if (!in) return false;
        loaded.push_back(std::move(field));
    }
    fields = std::move(loaded);
    return true;
}

}  // namespace cfdforge::algorithms
