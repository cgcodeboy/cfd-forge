#include "algorithms/mesh/region.hpp"

using namespace cfdforge::algorithms;

int main() {
    ZoneMap map;
    map.add_region("fluid", {0, 1, 2});
    map.add_region("solid", {3, 4});
    map.add_zone("inlet", {0});
    map.add_zone("outlet", {2});
    if (map.region_names().size() != 2) return 1;
    if (!map.contains_region("fluid") || !map.contains_zone("inlet")) return 2;
    if (map.region_of(2) < 0 || map.region_of(4) < 0) return 3;
    if (map.zone_of(0) != 0 || map.zone_of(2) != 1) return 4;
    if (map.region("fluid").cells.size() != 3) return 5;
    return 0;
}
