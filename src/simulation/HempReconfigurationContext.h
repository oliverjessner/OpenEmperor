#pragma once

#include "simulation/HempReconfigurationState.h"
#include "simulation/AgricultureReconfigurationState.h"
#include "simulation/SeasonalAgricultureState.h"
#include <array>
#include <stdexcept>

namespace openemperor::simulation {
inline std::array<std::uint64_t,8> hemp_counter_values(const HempEpochCounters& c) {
    return {c.productive_ticks,c.wasted_work,c.grown,c.picked,c.expired_ready,c.spawned,c.retired,c.returned};
}
inline HempEpochCounters hemp_epoch_totals(const SeasonalHempFarm& farm,std::uint64_t returned) {
    return {farm.productive_ticks,farm.wasted_work,farm.grown,farm.picked,farm.expired_ready,farm.spawned,farm.retired,returned};
}
inline HempEpochCounters hemp_counter_difference(const HempEpochCounters& after,const HempEpochCounters& before) {
    const auto a=hemp_counter_values(after),b=hemp_counter_values(before);
    for(std::size_t n=0;n<a.size();++n)if(a[n]<b[n])throw std::invalid_argument("Hemp epoch counter moved before its immutable binding observation");
    return {a[0]-b[0],a[1]-b[1],a[2]-b[2],a[3]-b[3],a[4]-b[4],a[5]-b[5],a[6]-b[6],a[7]-b[7]};
}
inline HempFieldEpochView resolve_hemp_field_epoch(const HempReconfigurationState& state,
        BuildingId farm,BuildingId field,const HempEpochCounters& actual_farm_totals,
        const AgricultureReconfigurationState* retirement,std::uint64_t now_tick,std::uint64_t now_sequence) {
    const auto* epoch=hemp_field_epoch(&state,field);
    if(!epoch||epoch->farm_id!=farm)throw std::invalid_argument("Hemp observation lost its exact paid Field epoch");
    const auto* closed=agriculture_reconfiguration_entry(retirement,field);
    if(epoch->end.has_value()!=bool(closed&&closed->removed_tick&&closed->removed_sequence))
        throw std::invalid_argument("Hemp epoch end disagrees with its actual Field removal horizon");
    const auto& end=epoch->end?*epoch->end:actual_farm_totals;
    (void)hemp_counter_difference(actual_farm_totals,end);
    HempFieldEpochView result;result.field_id=field;result.farm_id=farm;result.binding_sequence=epoch->binding_sequence;
    result.closed=epoch->end.has_value();result.counters=hemp_counter_difference(end,epoch->start);
    result.through_tick=result.closed?*closed->removed_tick:now_tick;
    result.through_sequence=result.closed?*closed->removed_sequence:now_sequence;
    return result;
}
} // namespace openemperor::simulation
