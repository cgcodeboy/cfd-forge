#include "algorithms/io/field_io.hpp"

#include <fstream>
#include <sstream>

namespace cfdforge::algorithms {

bool write_field_csv(const std::string& path, const FieldSnapshot& field) {
    if (field.nx <= 0 || field.ny <= 0 ||
        field.values.size() != static_cast<std::size_t>(field.nx * field.ny)) {
        return false;
    }
    std::ofstream output(path);
    if (!output) return false;
    output << "name,nx,ny\n";
    output << field.name << ',' << field.nx << ',' << field.ny << '\n';
    for (double value : field.values) output << value << '\n';
    return static_cast<bool>(output);
}

bool read_field_csv(const std::string& path, FieldSnapshot& field) {
    std::ifstream input(path);
    if (!input) return false;
    std::string header;
    if (!std::getline(input, header) || header != "name,nx,ny") return false;
    std::string metadata;
    if (!std::getline(input, metadata)) return false;
    std::stringstream parser(metadata);
    std::string name;
    std::string nx_text;
    std::string ny_text;
    if (!std::getline(parser, name, ',') ||
        !std::getline(parser, nx_text, ',') ||
        !std::getline(parser, ny_text, ',')) {
        return false;
    }
    try {
        const int nx = std::stoi(nx_text);
        const int ny = std::stoi(ny_text);
        if (nx <= 0 || ny <= 0) return false;
        std::vector<double> values;
        values.reserve(static_cast<std::size_t>(nx * ny));
        double value = 0.0;
        while (input >> value) values.push_back(value);
        if (values.size() != static_cast<std::size_t>(nx * ny)) return false;
        field = {name, nx, ny, std::move(values)};
    } catch (...) {
        return false;
    }
    return true;
}

}  // namespace cfdforge::algorithms
