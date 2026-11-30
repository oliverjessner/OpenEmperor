#pragma once

#include "simulation/AuthoredLandTrade.h"
#include "simulation/OriginalFoodState.h"
#include "simulation/SaltSpicesMealsContract.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
#include <string>

namespace openemperor::simulation {
enum class SupplementResource : std::uint8_t { Salt=0, Spices=1 };
enum class SupplementOrderId : std::uint32_t {};
enum class SupplementCaravanId : std::uint32_t {};
inline constexpr std::size_t supplement_count=2,salt_mine_limit=2,supplement_order_limit=8,supplement_trip_limit=64;
inline constexpr std::size_t supplement_recipe_commit_limit=16;
inline constexpr int supplement_mill_kind_capacity=2,salt_mine_capacity=8,salt_mine_deposit=16;
inline constexpr std::uint64_t salt_mine_work_per_portion=80;
inline constexpr int supplement_import_portion=2,supplement_external_spices=16;
inline constexpr std::int64_t supplement_license_cost=40,supplement_spices_unit_price=6;
using SupplementAmounts=std::array<std::int32_t,supplement_count>;
using SupplementCounters=std::array<std::uint64_t,supplement_count>;

struct SupplementArrival {
    OriginalGoodsTransferKey transfer;
    BuildingId source{};
    std::uint64_t tick=0;
    std::int32_t amount=0;
    bool operator==(const SupplementArrival&) const = default;
};
// Sole supplement stock authority. These counters audit physical events and
// atomic recipe debits; they never mirror any ordinary Food inventory.
struct SupplementStock {
    BuildingId building_id{};
    SupplementAmounts amounts{};
    SupplementCounters received{},departed{},returned{},recipe_consumed{};
    std::array<std::optional<SupplementArrival>,supplement_count> first_received{};
    bool operator==(const SupplementStock&) const = default;
};
struct SaltMineProduction {
    BuildingId mine_id{};
    // Extracted = productive_ticks/80, progress = productive_ticks%80.
    // At most16 portions can ever be extracted from this paid lifetime.
    std::uint64_t productive_ticks=0;
    std::optional<std::uint64_t> first_extracted_tick;
    std::vector<std::uint64_t> extracted_ticks; // At most16 actual source-work completions.
    bool operator==(const SaltMineProduction&) const = default;
};
// A finite lifetime journal of physical Salt trips; every actual return is retained.
struct SupplementTrip {
    OriginalGoodsTransferKey transfer;
    BuildingId source{},target{};
    OriginalGoodsTransferPhase phase=OriginalGoodsTransferPhase::Loaded;
    SupplementResource resource=SupplementResource::Salt;
    std::int32_t loaded=0,delivered=0,returned=0;
    std::uint64_t dispatched_tick=0;
    std::optional<std::uint64_t> arrived_tick;
    std::optional<std::uint64_t> settled_tick; // Actual source return, never dispatch/target arrival.
    bool operator==(const SupplementTrip&) const = default;
};
struct SupplementImportBinding {
    BuildingId mill_id{},gateway_id{};
    CourierId courier_id{};
    std::uint64_t configured_tick=0,configured_sequence=0;
    bool operator==(const SupplementImportBinding&) const = default;
};
// Paid finite orders retain real outbound/boundary/return events. A caravan
// identity belongs to this trip, independently of its Mill-owned channel.
struct SupplementImportOrder {
    SupplementOrderId id{};
    SupplementCaravanId caravan_id{};
    BuildingId mill_id{},gateway_id{};
    CourierId courier_id{};
    SupplementResource resource=SupplementResource::Spices;
    std::uint64_t ordered_tick=0,ordered_sequence=0;
    std::optional<std::uint64_t> boundary_tick,completed_tick;
    bool operator==(const SupplementImportOrder&) const = default;
};
// Finite immutable Grade5 debit witnesses, never another stock account.
struct SupplementRecipeCommit {
    BuildingId mill_id{};
    std::uint64_t sequence=0,tick=0;
    SupplementAmounts amounts{};
    std::optional<std::uint64_t> completed_tick; // Actual100-work completion only.
    bool operator==(const SupplementRecipeCommit&) const = default;
};
struct SaltSpicesMealsState {
    OriginalModelSource model_source;
    std::string source_map_sha256;
    std::vector<SaltMineProduction> mines;
    std::vector<SupplementStock> stocks;
    std::vector<SupplementTrip> trips;
    std::vector<SupplementImportBinding> bindings;
    std::vector<SupplementImportOrder> orders;
    std::vector<SupplementRecipeCommit> recipe_commits; // At most16 actual Grade5 debits.
    std::uint32_t next_order_id=1,next_caravan_id=1;
    bool operator==(const SaltSpicesMealsState&) const = default;
};
struct SupplementStatus {
    BuildingId building_id{};
    SupplementAmounts held{},incoming{};
    SupplementCounters recipe_consumed{};
    std::uint64_t mined=0,mining_progress=0;
    std::optional<BuildingId> gateway;
    std::optional<SupplementCaravanId> caravan;
    int external_spices_remaining=supplement_external_spices,physical_cargo=0;
    std::uint64_t import_funds_spent=0;
    std::string blocker;
};
} // namespace openemperor::simulation
