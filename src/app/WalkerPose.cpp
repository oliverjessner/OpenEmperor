#include "app/WalkerPose.h"

namespace openemperor {
namespace {
bool market_transport(simulation::CourierRole role) {
    switch (role) {
    case simulation::CourierRole::MarketPotteryInbound:
    case simulation::CourierRole::MarketFoodInbound:
    case simulation::CourierRole::MarketPotteryDistribution:
    case simulation::CourierRole::MarketFoodDistribution: return true;
    case simulation::CourierRole::OriginalHempToWarehouse:
    case simulation::CourierRole::OriginalFoodToMarket:
    case simulation::CourierRole::OriginalFoodToHouse:
    case simulation::CourierRole::OriginalMealsToShop:
    case simulation::CourierRole::OriginalWarehouseFood:
    case simulation::CourierRole::OriginalMealsToHouse: return true;
    case simulation::CourierRole::OriginalLuxuryToWarehouse:
    case simulation::CourierRole::OriginalAuxToWarehouse:
    case simulation::CourierRole::OriginalAuxSupplier:
    case simulation::CourierRole::SaltMineCourier:
    case simulation::CourierRole::SupplementCaravan: return true;
    default: return false;
    }
}
}
bool walker_live_visible(const simulation::CourierState& courier) {
    if (courier.role==simulation::CourierRole::OriginalVenueMusic ||
        courier.role==simulation::CourierRole::OriginalPlantationGrower || courier.role==simulation::CourierRole::OriginalFoodGrower ||
        courier.role==simulation::CourierRole::OriginalSeasonalHempGrower)
        return courier.phase!=simulation::CourierPhase::IdleAtWorkshop;
    if (courier.role==simulation::CourierRole::OriginalMusicPerformer)
        return courier.enabled && courier.phase!=simulation::CourierPhase::IdleAtWorkshop;
    if (market_transport(courier.role) || courier.role==simulation::CourierRole::Service ||
        courier.role==simulation::CourierRole::HealthWorker || (courier.role==simulation::CourierRole::OriginalAncestor || courier.role==simulation::CourierRole::OriginalWater ||
         courier.role==simulation::CourierRole::OriginalDaoist || courier.role==simulation::CourierRole::OriginalBuddhist ||
         courier.role==simulation::CourierRole::OriginalConfucian || courier.role==simulation::CourierRole::OriginalMusic ||
         courier.role==simulation::CourierRole::OriginalAcrobat || courier.role==simulation::CourierRole::OriginalDrama))
        return courier.phase!=simulation::CourierPhase::IdleAtWorkshop;
    return courier.role!=simulation::CourierRole::FireInspector ||
        (courier.enabled && courier.phase!=simulation::CourierPhase::IdleAtWorkshop);
}
std::optional<assets::WalkerVisualRole> walker_visual_role(simulation::CourierRole role) {
    switch (role) {
    case simulation::CourierRole::Clay: return assets::WalkerVisualRole::Clay;
    case simulation::CourierRole::Pottery: return assets::WalkerVisualRole::Pottery;
    // Authored caravan presentation reuses the curated Pottery cart; this is
    // neither an original Trader identity nor a new sprite/profile admission.
    case simulation::CourierRole::AuthoredLandTrader: return assets::WalkerVisualRole::Pottery;
    case simulation::CourierRole::Household: return assets::WalkerVisualRole::Household;
    case simulation::CourierRole::FireInspector: return assets::WalkerVisualRole::FireInspector;
    case simulation::CourierRole::Food:
    case simulation::CourierRole::MarketPotteryInbound:
    case simulation::CourierRole::MarketFoodInbound: return assets::WalkerVisualRole::Supplier;
    case simulation::CourierRole::OriginalHempToWarehouse:
    case simulation::CourierRole::OriginalFoodToMarket: return assets::WalkerVisualRole::Supplier;
    case simulation::CourierRole::OriginalFoodToHouse: return assets::WalkerVisualRole::Distributor;
    case simulation::CourierRole::MarketPotteryDistribution:
    case simulation::CourierRole::MarketFoodDistribution: return assets::WalkerVisualRole::Distributor;
    case simulation::CourierRole::Service: return assets::WalkerVisualRole::Service;
    case simulation::CourierRole::HealthWorker: return assets::WalkerVisualRole::HealthWorker;
    case simulation::CourierRole::OriginalMusicPerformer:
    case simulation::CourierRole::OriginalMusic: return assets::WalkerVisualRole::Music;
    case simulation::CourierRole::OriginalAcrobat: return assets::WalkerVisualRole::Acrobat;
    case simulation::CourierRole::OriginalDrama: return assets::WalkerVisualRole::Drama;
    case simulation::CourierRole::OriginalVenueMusic: return assets::WalkerVisualRole::VenueMusic;
    case simulation::CourierRole::OriginalDaoist:
    case simulation::CourierRole::OriginalBuddhist:
    case simulation::CourierRole::OriginalConfucian:
    case simulation::CourierRole::OriginalAncestor:
    case simulation::CourierRole::OriginalWater: return std::nullopt;
    case simulation::CourierRole::OriginalLuxuryToWarehouse:
    case simulation::CourierRole::OriginalAuxToWarehouse:
    case simulation::CourierRole::OriginalAuxSupplier:
    case simulation::CourierRole::OriginalPlantationGrower:
    case simulation::CourierRole::OriginalSeasonalHempGrower:
    case simulation::CourierRole::OriginalMealsToShop:
    case simulation::CourierRole::OriginalMealsToHouse:
    case simulation::CourierRole::OriginalWarehouseFood:
    case simulation::CourierRole::SaltMineCourier:
    case simulation::CourierRole::SupplementCaravan:
    case simulation::CourierRole::OriginalFoodGrower: return std::nullopt;
    case simulation::CourierRole::None: return std::nullopt;
    }
    return std::nullopt;
}
WalkerPose walker_pose(const simulation::CourierState& courier,std::uint64_t world_tick,
                       const assets::WalkerRoleVisual& role_visual) {
    WalkerPose pose;
    pose.loaded=courier.cargo>0;
    const bool waiting=courier.route_pending && courier.edge_progress==0;
    const bool faces_wait_edge=courier.role==simulation::CourierRole::FireInspector ||
        courier.role==simulation::CourierRole::Food || market_transport(courier.role) ||
        courier.role==simulation::CourierRole::Service ||
        courier.role==simulation::CourierRole::HealthWorker || (courier.role==simulation::CourierRole::OriginalAncestor || courier.role==simulation::CourierRole::OriginalWater ||
         courier.role==simulation::CourierRole::OriginalDaoist || courier.role==simulation::CourierRole::OriginalBuddhist ||
         courier.role==simulation::CourierRole::OriginalConfucian || courier.role==simulation::CourierRole::OriginalMusic ||
         courier.role==simulation::CourierRole::OriginalAcrobat || courier.role==simulation::CourierRole::OriginalDrama ||
         courier.role==simulation::CourierRole::OriginalMusicPerformer ||
         courier.role==simulation::CourierRole::OriginalVenueMusic);
    if (!courier.enabled || courier.phase==simulation::CourierPhase::IdleAtWorkshop ||
        courier.path.size()<2 || courier.path_vertex>=courier.path.size()-1 ||
        (waiting && !faces_wait_edge)) {
        pose.frame=role_visual.idle_frame;
        pose.clip_flip_x=role_visual.idle_flip_x;
        return pose;
    }
    const auto& from=courier.path[courier.path_vertex];
    const auto& to=courier.path[courier.path_vertex+1];
    const auto dx=static_cast<std::int64_t>(to.x)-from.x;
    const auto dy=static_cast<std::int64_t>(to.y)-from.y;
    if (dx==1 && dy==0) pose.direction=assets::StorageDirection::PosX;
    else if (dx==-1 && dy==0) pose.direction=assets::StorageDirection::NegX;
    else if (dx==0 && dy==1) pose.direction=assets::StorageDirection::PosY;
    else if (dx==0 && dy==-1) pose.direction=assets::StorageDirection::NegY;
    else { pose.fallback=WalkerFallback::InvalidEdge; return pose; }
    pose.moving=!waiting;
    const auto& clip=role_visual.clips[assets::direction_index(*pose.direction)];
    if (clip.empty()) { pose.fallback=WalkerFallback::UnmappedDirection; return pose; }
    pose.clip_flip_x=role_visual.clip_flip_x[assets::direction_index(*pose.direction)];
    // A waiting Inspector, Food/Market, Service or Health courier faces its actual next
    // edge without walking in place. No-edge waiting uses the static idle.
    // The original three visual roles retain their legacy waiting pose.
    pose.frame=waiting ? clip.front():clip[(world_tick/role_visual.ticks_per_frame)%clip.size()];
    return pose;
}
WalkerPose walker_pose(const simulation::CourierState& courier,std::uint64_t world_tick,
                       const assets::WalkerVisualProfile& profile) {
    const auto visual_role=walker_visual_role(courier.role);
    if (!visual_role) return {};
    const auto* visual=profile.find(*visual_role);
    if (!visual) return {};
    auto pose=walker_pose(courier,world_tick,*visual);
    pose.role=*visual_role;
    return pose;
}
}
