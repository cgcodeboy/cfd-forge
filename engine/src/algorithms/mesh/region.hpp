#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace cfdforge::algorithms {

struct Region {
    std::string name;
    std::vector<int> cells;
};

// Cell-to-region and cell-to-zone mapping for one structured grid.
class ZoneMap {
public:
    void add_region(const std::string& name, std::vector<int> cells);
    void add_zone(const std::string& name, std::vector<int> cells);

    const Region& region(const std::string& name) const;
    const Region& zone(const std::string& name) const;
    int region_of(int cell) const;
    int zone_of(int cell) const;
    bool contains_region(const std::string& name) const;
    bool contains_zone(const std::string& name) const;
    std::vector<std::string> region_names() const;
    std::vector<std::string> zone_names() const;

private:
    std::unordered_map<std::string, Region> regions_;
    std::unordered_map<std::string, Region> zones_;
    std::unordered_map<int, int> region_index_;
    std::unordered_map<int, int> zone_index_;
};

}  // namespace cfdforge::algorithms
