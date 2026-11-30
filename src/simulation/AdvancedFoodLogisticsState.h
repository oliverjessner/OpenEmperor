#pragma once

#include "simulation/FoodProcessingState.h"

namespace openemperor::simulation {
inline constexpr std::uint32_t kAdvancedFoodLogisticsRuleVersion=41;
inline constexpr const char* advanced_food_logistics_contract="authored-advanced-food-logistics-v1";
inline constexpr std::uint32_t advanced_food_logistics_revision=1;

enum class WarehouseFoodRouteMode : std::uint8_t { Automatic, Markets, Houses, Relay };
enum class ShopMealRouteMode : std::uint8_t { DirectHouse, ParentMarket };

// Routing instructions and immutable first-arrival evidence only. All physical
// stock/cargo and per-resource balances remain in the sole ProcessedFoodState.
struct WarehouseFoodRouting {
    BuildingId warehouse_id{};
    WarehouseFoodRouteMode route=WarehouseFoodRouteMode::Automatic;
    BuildingId relay_target{};
    std::uint64_t configured_tick=0,command_sequence=0;
    bool operator==(const WarehouseFoodRouting&) const = default;
};
struct ShopMealRouting {
    BuildingId shop_id{};
    ShopMealRouteMode route=ShopMealRouteMode::DirectHouse;
    std::uint64_t configured_tick=0,command_sequence=0;
    bool operator==(const ShopMealRouting&) const = default;
};
struct MarketMealHistory {
    BuildingId market_id{};
    std::array<std::optional<FoodProcessingArrival>,5> first_meals{};
    bool operator==(const MarketMealHistory&) const = default;
};
// At most one latest dispatch witness per existing Warehouse/Shop Food channel
// (two of each). A later policy command never rewrites an already loaded trip.
struct FoodRoutingDispatchWitness {
    OriginalGoodsTransferKey transfer;
    BuildingId source{},target{};
    std::uint64_t dispatch_tick=0,configured_tick=0,command_sequence=0;
    std::uint64_t accepted_tick=0,returned_tick=0;
    std::uint8_t route=0;
    BuildingId relay_target{};
    bool operator==(const FoodRoutingDispatchWitness&) const = default;
};
struct AdvancedFoodLogisticsState {
    std::vector<WarehouseFoodRouting> warehouses;
    std::vector<ShopMealRouting> shops;
    std::vector<MarketMealHistory> markets;
    std::vector<FoodRoutingDispatchWitness> dispatches;
    bool operator==(const AdvancedFoodLogisticsState&) const = default;
};
struct AdvancedFoodLogisticsStatus {
    BuildingId building_id{};
    bool policy_owner=false;
    WarehouseFoodRouteMode warehouse_route=WarehouseFoodRouteMode::Automatic;
    ShopMealRouteMode shop_route=ShopMealRouteMode::DirectHouse;
    std::optional<BuildingId> relay_target;
    ProcessedFoodAmounts amounts{},incoming_amounts{},return_amounts{};
    ProcessedFoodCounters consumed{};
    int incoming=0,return_reserved=0,capacity=0,quality_required=0,quality_current=0;
    std::string route_name,blocker;
};
} // namespace openemperor::simulation
