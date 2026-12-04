#pragma once

#include "simulation/OriginalIndustryState.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace openemperor::simulation {
inline constexpr std::uint32_t kHempReconfigurationRuleVersion=42;
inline constexpr const char* hemp_reconfiguration_contract="authored-hemp-reconfiguration-v1";
inline constexpr std::uint32_t hemp_reconfiguration_revision=1;
inline constexpr std::size_t hemp_reconfiguration_epoch_limit=2;

// Immutable binding/closure observations of existing Farm totals only. There
// is no inventory, readiness, irrigation clock or additional productive work.
struct HempEpochCounters {
    std::uint64_t productive_ticks=0,wasted_work=0,grown=0,picked=0,
        expired_ready=0,spawned=0,retired=0,returned=0;
    bool operator==(const HempEpochCounters&) const=default;
};
struct HempFieldEpoch {
    BuildingId field_id{},farm_id{};
    std::uint64_t binding_sequence=0;
    HempEpochCounters start{};
    std::optional<HempEpochCounters> end;
    bool operator==(const HempFieldEpoch&) const=default;
};
struct HempReconfigurationState {
    std::vector<HempFieldEpoch> epochs;
    bool operator==(const HempReconfigurationState&) const=default;
};
inline const HempFieldEpoch* hemp_field_epoch(const HempReconfigurationState* state,BuildingId field) {
    if(state)for(const auto& epoch:state->epochs)if(epoch.field_id==field)return &epoch;
    return nullptr;
}
// Derived const inspection, never saved authority. Closed horizons come from
// the existing reconfiguration journal; active horizons are the current epoch.
struct HempFieldEpochView {
    BuildingId field_id{},farm_id{};
    std::uint64_t binding_sequence=0,through_tick=0,through_sequence=0;
    HempEpochCounters counters{};
    bool closed=false;
    std::uint32_t progress=0;
    std::optional<std::uint64_t> ready_tick;
};
} // namespace openemperor::simulation
