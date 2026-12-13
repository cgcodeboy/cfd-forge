#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace cfdforge::algorithms {

enum class FieldLocation {
    Cell,
    FaceX,
    FaceY,
    Node,
};

struct FieldDescriptor {
    std::string name;
    int components = 1;
    FieldLocation location = FieldLocation::Cell;
    std::string unit;
};

class Field {
public:
    Field() = default;
    Field(FieldDescriptor descriptor, int entries);

    const FieldDescriptor& descriptor() const { return descriptor_; }
    int entries() const { return entries_; }
    int components() const { return descriptor_.components; }
    std::vector<double>& data() { return data_; }
    const std::vector<double>& data() const { return data_; }
    double& at(int entry, int component = 0);
    double at(int entry, int component = 0) const;

private:
    FieldDescriptor descriptor_;
    int entries_ = 0;
    std::vector<double> data_;
};

class FieldRegistry {
public:
    Field& create(FieldDescriptor descriptor, int entries);
    Field& get(const std::string& name);
    const Field& get(const std::string& name) const;
    bool contains(const std::string& name) const;
    void remove(const std::string& name);
    std::size_t size() const { return fields_.size(); }

private:
    std::unordered_map<std::string, Field> fields_;
};

}  // namespace cfdforge::algorithms
