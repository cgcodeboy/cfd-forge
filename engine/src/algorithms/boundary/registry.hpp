#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "algorithms/mesh/boundary.hpp"
#include "algorithms/mesh/structured_mesh.hpp"

namespace cfdforge::algorithms {

class BoundaryLibrary {
public:
    void add(const std::string& name, const BoundarySet& boundaries);
    const BoundarySet& get(const std::string& name) const;
    bool contains(const std::string& name) const;
    std::size_t size() const { return boundaries_.size(); }

private:
    std::unordered_map<std::string, BoundarySet> boundaries_;
};

using SourceFunction = std::function<double(double x, double y, double time)>;

class SourceLibrary {
public:
    void add(const std::string& name, SourceFunction source);
    double evaluate(const std::string& name, double x, double y, double time) const;
    bool contains(const std::string& name) const;
    std::size_t size() const { return sources_.size(); }

private:
    std::unordered_map<std::string, SourceFunction> sources_;
};

// Samples a volume source at cell centres.
std::vector<double> sample_volume_source(const StructuredMesh2D& mesh,
                                         const SourceFunction& source,
                                         double time);

}  // namespace cfdforge::algorithms
