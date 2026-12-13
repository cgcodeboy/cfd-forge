#include "algorithms/field/field.hpp"

#include <stdexcept>

namespace cfdforge::algorithms {

Field::Field(FieldDescriptor descriptor, int entries)
    : descriptor_(std::move(descriptor)), entries_(entries) {
    if (entries_ < 0) throw std::invalid_argument("field entries must be non-negative");
    if (descriptor_.components < 1) throw std::invalid_argument("field needs at least one component");
    data_.assign(static_cast<std::size_t>(entries_ * descriptor_.components), 0.0);
}

double& Field::at(int entry, int component) {
    if (entry < 0 || entry >= entries_ || component < 0 || component >= descriptor_.components) {
        throw std::out_of_range("field index outside bounds");
    }
    return data_[static_cast<std::size_t>(entry * descriptor_.components + component)];
}

double Field::at(int entry, int component) const {
    if (entry < 0 || entry >= entries_ || component < 0 || component >= descriptor_.components) {
        throw std::out_of_range("field index outside bounds");
    }
    return data_[static_cast<std::size_t>(entry * descriptor_.components + component)];
}

Field& FieldRegistry::create(FieldDescriptor descriptor, int entries) {
    if (descriptor.name.empty()) throw std::invalid_argument("field name is empty");
    if (fields_.find(descriptor.name) != fields_.end()) {
        throw std::invalid_argument("field already exists: " + descriptor.name);
    }
    const std::string name = descriptor.name;
    auto [it, inserted] = fields_.emplace(name, Field(std::move(descriptor), entries));
    (void)inserted;
    return it->second;
}

Field& FieldRegistry::get(const std::string& name) {
    auto it = fields_.find(name);
    if (it == fields_.end()) throw std::out_of_range("field not found: " + name);
    return it->second;
}

const Field& FieldRegistry::get(const std::string& name) const {
    auto it = fields_.find(name);
    if (it == fields_.end()) throw std::out_of_range("field not found: " + name);
    return it->second;
}

bool FieldRegistry::contains(const std::string& name) const {
    return fields_.find(name) != fields_.end();
}

void FieldRegistry::remove(const std::string& name) {
    fields_.erase(name);
}

}  // namespace cfdforge::algorithms
