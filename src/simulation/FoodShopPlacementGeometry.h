#pragma once

#include "simulation/MapPermissions.h"

#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace openemperor::simulation {

// Exact existing Shop2x2/Market1x1 cardinal geometry. This is neutral geometry,
// never a construction, occupancy or binding permission.
inline bool food_shop_cardinal_adjacent(Cell shop,Cell market) noexcept {
    const auto x=std::int64_t(market.x)-shop.x,y=std::int64_t(market.y)-shop.y;
    return ((x==-1||x==2)&&(y==0||y==1))||((y==-1||y==2)&&(x==0||x==1));
}
inline std::array<Cell,8> food_shop_adjacent_origins(Cell market) {
    constexpr std::array<Cell,8> offsets{{{-2,-1},{-2,0},{-1,-2},{0,-2},{1,-1},{1,0},{-1,1},{0,1}}};
    std::array<Cell,8> result{};
    for(std::size_t n=0;n<offsets.size();++n) {
        const auto x=std::int64_t(market.x)+offsets[n].x,y=std::int64_t(market.y)+offsets[n].y;
        if(x<std::numeric_limits<int>::min()||x>std::numeric_limits<int>::max()||
           y<std::numeric_limits<int>::min()||y>std::numeric_limits<int>::max())
            throw std::overflow_error("FoodShop cardinal geometry exceeds the Cell integer range");
        result[n]={static_cast<int>(x),static_cast<int>(y)};
    }
    return result;
}

} // namespace openemperor::simulation
