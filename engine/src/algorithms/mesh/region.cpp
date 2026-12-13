#include "algorithms/mesh/region.hpp"

#include <algorithm>
#include <stdexcept>

namespace cfdforge::algorithms {
namespace {

void index_region(const Region& region, std::unordered_map<int, int>& index, int id) {
    for (const int cell : region.cells) index[cell] = id;
}

}  // namespace

void ZoneMap::add_region(const std::string& name, std::vector<int> cells) {
    if (name.empty()) throw std::invalid_argument("region name is empty");
    if (regions_.find(name) != regions_.end()) {
        throw std::invalid_argument("region already exists: " + name);
    }
    const int id = static_cast<int>(regions_.size());
    Region region{name, std::move(cells)};
    index_region(region, region_index_, id);
    regions_.emplace(name, std::move(region));
}

void ZoneMap::add_zone(const std::string& name, std::vector<int> cells) {
    if (name.empty()) throw std::invalid_argument("zone name is empty");
    if (zones_.find(name) != zones_.end()) {
        throw std::invalid_argument("zone already exists: " + name);
    }
    const int id = static_cast<int>(zones_.size());
    Region zone{name, std::move(cells)};
    index_region(zone, zone_index_, id);
    zones_.emplace(name, std::move(zone));
}

const Region& ZoneMap::region(const std::string& name) const {
    auto it = regions_.find(name);
    if (it == regions_.end()) throw std::out_of_range("region not found: " + name);
    return it->second;
}

const Region& ZoneMap::zone(const std::string& name) const {
    auto it = zones_.find(name);
    if (it == zones_.end()) throw std::out_of_range("zone not found: " + name);
    return it->second;
}

int ZoneMap::region_of(int cell) const {
    auto it = region_index_.find(cell);
    return it == region_index_.end() ? -1 : it->second;
}

int ZoneMap::zone_of(int cell) const {
    auto it = zone_index_.find(cell);
    return it == zone_index_.end() ? -1 : it->second;
}

bool ZoneMap::contains_region(const std::string& name) const {
    return regions_.find(name) != regions_.end();
}

bool ZoneMap::contains_zone(const std::string& name) const {
    return zones_.find(name) != zones_.end();
}

std::vector<std::string> ZoneMap::region_names() const {
    std::vector<std::string> names;
    for (const auto& [name, _] : regions_) names.push_back(name);
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<std::string> ZoneMap::zone_names() const {
    std::vector<std::string> names;
    for (const auto& [name, _] : zones_) names.push_back(name);
    std::sort(names.begin(), names.end());
    return names;
}

}  // namespace cfdforge::algorithms
