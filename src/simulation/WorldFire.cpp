#include "simulation/World.h"

#include <algorithm>

namespace openemperor::simulation {

bool fire_eligible(Object kind) {
    if (kind==Object::OriginalIrrigationPump || kind==Object::OriginalFishingQuay || kind==Object::OriginalHuntersTent) return true;
    if (original_elite_house_kind(kind)) return true;
    return original_industry_source(kind) || kind==Object::OriginalMusicSchool211 || kind==Object::OriginalAcrobatSchool212 ||
        kind==Object::OriginalDramaSchool213 || kind==Object::OriginalDaoistShrine215 ||
        kind==Object::OriginalBuddhistShrine217 || kind==Object::OriginalConfucianAcademy219 ||
        kind==Object::OriginalFoodFarm || kind==Object::OriginalHempFarm || kind==Object::ClaySource || kind==Object::Pottery || kind==Object::Warehouse ||
        kind==Object::Household || kind==Object::Farm || kind==Object::ServicePost ||
        kind==Object::Market || kind==Object::HealthPost || kind==Object::OriginalAncestorShrine214 || kind==Object::OriginalWaterWell72;
}

bool fire_eligible(Object kind,RulesProfile profile,std::uint32_t rule_version) {
    return (kind==Object::OriginalSaltMine37&&salt_spices_meals_enabled(profile,rule_version)) || ((kind==Object::OriginalMill53 || kind==Object::OriginalFoodShop66) && food_processing_enabled(profile,rule_version)) ||
        (kind==Object::OriginalTheatre75 && original_music_venues_enabled(profile,rule_version)) ||
        fire_eligible(kind) || (kind==Object::FireWatch &&
        original_fire_protection_enabled(profile,rule_version));
}

bool World::building_on_fire(BuildingId id) const {
    if(!fire_profile(profile_)) return false;
    const auto& body=building(id);
    return (!agriculture_reconfiguration_enabled() || body.placed) && body.fire_until_tick>ticks_;
}

bool World::building_fire_protected(BuildingId id) const {
    if(!fire_profile(profile_)) return false;
    const auto& body=building(id);
    return (!agriculture_reconfiguration_enabled() || body.placed) && body.fire_protection_until_tick>ticks_;
}

std::uint64_t World::fire_protection_remaining(BuildingId id) const {
    return building_fire_protected(id) ? building(id).fire_protection_until_tick-ticks_:0;
}

std::uint64_t World::fire_remaining(BuildingId id) const {
    return building_on_fire(id) ? building(id).fire_until_tick-ticks_:0;
}

std::size_t World::fire_eligible_buildings() const {
    if (!fire_profile(profile_)) return 0;
    return static_cast<std::size_t>(std::count_if(buildings_.begin(),buildings_.end(),
        [&](const auto& b) { return b.placed && fire_eligible(b.kind,profile_,rule_version_); }));
}

std::size_t World::protected_buildings() const {
    return static_cast<std::size_t>(std::count_if(buildings_.begin(),buildings_.end(),
        [&](const auto& b) { return b.placed && fire_eligible(b.kind,profile_,rule_version_) && building_fire_protected(b.id); }));
}

std::size_t World::burning_buildings() const {
    return static_cast<std::size_t>(std::count_if(buildings_.begin(),buildings_.end(),
        [&](const auto& b) { return b.placed && fire_eligible(b.kind,profile_,rule_version_) && building_on_fire(b.id); }));
}

void World::update_fire() {
    if (!fire_profile(profile_)) return;
    // A visit in the preceding movement phase resets risk and protects immediately.
    // The placement-relative risk clock is never paused or persisted separately.
    for (auto& b:buildings_) {
        if (!b.placed || !fire_eligible(b.kind,profile_,rule_version_) || building_on_fire(b.id) ||
            building_fire_protected(b.id)) continue;
        if (ticks_>b.placed_tick && (ticks_-b.placed_tick)%Rules::fire_risk_step_ticks==0) {
            if (++b.fire_risk==Rules::fire_risk_threshold) {
                b.fire_risk=0;
                b.fire_protection_until_tick=0;
                b.fire_until_tick=ticks_+Rules::fire_incident_ticks;
            }
        }
    }
}

bool World::fire_state_valid() const {
    for (const auto& b:buildings_) {
        if (!fire_profile(profile_) || !fire_eligible(b.kind,profile_,rule_version_)) {
            if (b.fire_risk || b.fire_protection_until_tick || b.fire_until_tick) return false;
            continue;
        }
        const auto through=agriculture_reconfiguration_enabled() ? agriculture_retirement_tick(agriculture_reconfiguration_ ? &*agriculture_reconfiguration_:nullptr,b.id,ticks_):ticks_;
        if (b.fire_risk<0 || b.fire_risk>=Rules::fire_risk_threshold || b.placed_tick>through || through>ticks_)
            return false;
        if(agriculture_reconfiguration_enabled() && !b.placed){
            const auto* entry=agriculture_reconfiguration_entry(agriculture_reconfiguration_ ? &*agriculture_reconfiguration_:nullptr,b.id);
            if(!entry || !entry->removed_tick || (b.kind!=Object::OriginalIrrigationPump&&!simulation::complete_agriculture_reconfiguration_enabled(profile_,rule_version_)) || b.fire_until_tick>through) return false;
        }
        // Expired deadlines remain historical values. Subtraction is performed
        // only for future deadlines, avoiding overflow near the integer limit.
        if ((b.fire_protection_until_tick>through &&
             b.fire_protection_until_tick-through>Rules::fire_protection_ticks) ||
            (b.fire_until_tick>through && b.fire_until_tick-through>Rules::fire_incident_ticks))
            return false;
        if (b.fire_until_tick>through && (b.fire_risk || b.fire_protection_until_tick)) return false;
        if (b.fire_protection_until_tick>through && b.fire_risk) return false;
    }
    for (const auto& c:couriers_) if (c.role==CourierRole::FireInspector) {
        if (!fire_profile(profile_) || c.good!=Good::Goods || c.cargo || c.reserved ||
            building(c.owner).kind!=Object::FireWatch ||
            c.dynamic_target_routes.size()>(original_fire_protection_enabled() ?
                Rules::original_production_building_limit:health_profile(profile_) ?
                Rules::city_v12_building_limit:Rules::city_v11_building_limit)) return false;
        if (c.phase!=CourierPhase::IdleAtWorkshop &&
            (!courier_can_target(c.role,building(c.target),profile_,rule_version_) ||
             (agriculture_reconfiguration_enabled() && !building(c.target).placed))) return false;
        if (c.last_dispatched_target && !courier_can_target(c.role,building(*c.last_dispatched_target),profile_,rule_version_))
            return false;
        for (const auto& route:c.dynamic_target_routes)
            if (!courier_can_target(c.role,building(route.first),profile_,rule_version_) ||
                (agriculture_reconfiguration_enabled() && !building(route.first).placed)) return false;
    }
    return true;
}

} // namespace openemperor::simulation
