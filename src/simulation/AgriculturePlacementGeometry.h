#pragma once

#include "simulation/MapPermissions.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace openemperor::simulation::agriculture_placement_geometry {

// Existing paid binding geometry only. These cells do not establish terrain,
// occupancy, source capacity, a route or construction permission.
enum class Area { Food, Plantation, Hemp };

constexpr bool contains(Area area,Cell source,Cell target) noexcept {
    const std::int64_t x=source.x,y=source.y,tx=target.x,ty=target.y;
    if(area==Area::Hemp) {
        const auto dx=tx<x?x-tx:tx>x+1?tx-x-1:0;
        const auto dy=ty<y?y-ty:ty>y+1?ty-y-1:0;
        return dx+dy==1;
    }
    const auto high=area==Area::Food?5:4;
    return tx>=x-3&&tx<=x+high&&ty>=y-3&&ty<=y+high;
}

struct Cells {
    std::array<Cell,81> cells{};
    std::size_t count=0;
};
constexpr Cells cells(Area area,Cell source) noexcept {
    Cells result;
    const int low=area==Area::Hemp?-1:-3,high=area==Area::Hemp?2:area==Area::Food?5:4;
    for(int dy=low;dy<=high;++dy)for(int dx=low;dx<=high;++dx) {
        const auto x=std::int64_t(source.x)+dx,y=std::int64_t(source.y)+dy;
        if(x<std::numeric_limits<int>::min()||x>std::numeric_limits<int>::max()||
           y<std::numeric_limits<int>::min()||y>std::numeric_limits<int>::max())continue;
        const Cell target{static_cast<int>(x),static_cast<int>(y)};
        if(contains(area,source,target))result.cells[result.count++]=target;
    }
    return result;
}

} // namespace openemperor::simulation::agriculture_placement_geometry
