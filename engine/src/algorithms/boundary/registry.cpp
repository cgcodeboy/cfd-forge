#include "algorithms/boundary/registry.hpp"

#include <stdexcept>

namespace cfdforge::algorithms {

void BoundaryLibrary::add(const std::string& name, const BoundarySet& boundaries) {
    if (name.empty()) throw std::invalid_argument("boundary profile name is empty");
    boundaries_[name] = boundaries;
}

const BoundarySet& BoundaryLibrary::get(const std::string& name) const {
    auto it = boundaries_.find(name);
    if (it == boundaries_.end()) throw std::out_of_range("boundary profile not found: " + name);
    return it->second;
}

bool BoundaryLibrary::contains(const std::string& name) const {
    return boundaries_.find(name) != boundaries_.end();
}

void SourceLibrary::add(const std::string& name, SourceFunction source) {
    if (name.empty()) throw std::invalid_argument("source name is empty");
    if (!source) throw std::invalid_argument("source function is empty");
    sources_[name] = std::move(source);
}

double SourceLibrary::evaluate(const std::string& name, double x, double y, double time) const {
    auto it = sources_.find(name);
    if (it == sources_.end()) throw std::out_of_range("source not found: " + name);
    return it->second(x, y, time);
}

bool SourceLibrary::contains(const std::string& name) const {
    return sources_.find(name) != sources_.end();
}

std::vector<double> sample_volume_source(const StructuredMesh2D& mesh,
                                         const SourceFunction& source,
                                         double time) {
    if (!source) throw std::invalid_argument("source function is empty");
    std::vector<double> values(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            const int p = mesh.index(i, j);
            values[static_cast<std::size_t>(p)] = source(mesh.x_center(i), mesh.y_center(j), time);
        }
    }
    return values;
}

}  // namespace cfdforge::algorithms
