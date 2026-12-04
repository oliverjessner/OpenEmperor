#include "simulation/World.h"
#include "simulation/RoadConnectivity.h"
#include "maps/MapRulesCheck.h"
#include "persistence/SandboxSave.h"

#include <nlohmann/json.hpp>

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
namespace fs=std::filesystem;
namespace sim=openemperor::simulation;
namespace maps=openemperor::maps;
namespace save=openemperor::persistence;

void check(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template<class F> void rejects(F action,std::string_view expected) {
    try { action(); } catch (const std::exception& error) {
        if (std::string_view(error.what()).find(expected)==std::string_view::npos)
            throw std::runtime_error(std::string("Wrong Rule-7 refusal: ")+error.what());
        return;
    }
    throw std::runtime_error("Rule-7 boundary accepted invalid input");
}

constexpr std::array profiles{
    sim::RulesProfile::LogisticsV1,sim::RulesProfile::ProductionV2,
    sim::RulesProfile::HouseholdV3,sim::RulesProfile::SettlementV4,
    sim::RulesProfile::IndustryV5,sim::RulesProfile::CityV6,
    sim::RulesProfile::CityV7,sim::RulesProfile::CityV8,
    sim::RulesProfile::CityV9,sim::RulesProfile::CityV10,
    sim::RulesProfile::CityV11,sim::RulesProfile::CityV12,
    sim::RulesProfile::CityV13,sim::RulesProfile::CityV14,
    sim::RulesProfile::CityV15,sim::RulesProfile::CityV16};

constexpr int width=24,height=16;
std::shared_ptr<const sim::MapPermissions> policy(std::uint32_t version,
                                                bool infrastructure=false) {
    std::vector<sim::MapCellPermission> cells(width*height,
        {true,true,false,0,sim::BuildBlocker::None,sim::BuildBlocker::None});
    if (infrastructure) {
        for (int y=0;y<height;++y) for (int x=0;x<8;++x)
            cells[static_cast<std::size_t>(y*width+x)].height=1;
        for (int y=0;y<height;++y) {
            auto& water=cells[static_cast<std::size_t>(y*width+11)];
            water.road_allowed=water.building_allowed=false;
            water.bridge_water=version==3;
        }
    }
    return std::make_shared<const sim::MapPermissions>(width,height,version,
        std::move(cells),std::vector<sim::FixedGatePassage>{});
}

void version_matrix() {
    for (const auto profile:profiles) {
        const auto current=profile==sim::RulesProfile::ProductionV2 ? 2U:
            profile==sim::RulesProfile::CityV11 ? 3U:
            profile==sim::RulesProfile::CityV16 ? 4U:1U;
        check(sim::current_rule_version(profile)==current,"Legacy default rule changed");
        // Preserve the complete historical Rules0-36 matrix verbatim.
        for (std::uint32_t version=0;version<=36;++version) {
            const bool expected=profile==sim::RulesProfile::ProductionV2 ? version==2:
                profile==sim::RulesProfile::CityV11 ? version>=1 && version<=4:
                profile==sim::RulesProfile::CityV16 ? (version>=1 && version<=15) || version==16 || version==17 || version==18 || version==19 || version==20 || version==21 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))):version==1;
            check(sim::rule_version_supported(profile,version)==expected,
                "Explicit profile/rule support matrix changed");
            check(sim::original_economy_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==7 || version==8 || version==9 || version==10 || version==11 || version==12 || version==13 || version==14 || version==15 || version==16 || version==17 || version==18 || version==19 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Original-economy gate escaped its exact profile/version");
            check(sim::original_influence_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==8 || version==9 || version==10 || version==11 || version==12 || version==13 || version==14 || version==15 || version==16 || version==17 || version==18 || version==19 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Original-influence gate escaped its exact profile/version");
            check(sim::original_goods_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==9 || version==10 || version==11 || version==12 || version==13 || version==14 || version==15 || version==16 || version==17 || version==18 || version==19 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Original-goods gate escaped its exact profile/version");
            check(sim::original_production_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==10 || version==11 || version==12 || version==13 || version==14 || version==15 || version==16 || version==17 || version==18 || version==19 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Original-production gate escaped its exact profile/version");
            check(sim::original_fire_protection_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==11 || version==12 || version==13 || version==14 || version==15 || version==16 || version==17 || version==18 || version==19 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Original-fire-protection gate escaped its explicit Rule11/12/13/14/15 opt-ins");
            check(sim::original_sustainable_economy_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==12 || version==13 || version==14 || version==15 || version==16 || version==17 || version==18 || version==19 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Sustainable economy escaped its explicit Rule12/13/14/15 opt-ins");
            check(sim::original_safe_demolition_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==19),
                "Safe demolition escaped its exact Rule19 opt-in");
            check(sim::original_music_venues_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==22 || version==23)),
                "Music venues escaped their Rule22/23 capability");
            check(sim::original_venue_house_service_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==23),
                "Venue House service escaped its exact Rule23 opt-in");
            check(sim::original_agriculture_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==24),
                "Agriculture escaped its exact Rule24 opt-in");
            check(sim::original_plantations_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Plantations escaped their Rule25/26 lineage");
            check(sim::original_agriculture_family_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Shared Agriculture admitted a historical or unknown generation");
            check(sim::original_irrigation_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Irrigation escaped its exact Rule26 opt-in");
            check(sim::playable_agriculture_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36)))),
                "Playable Agriculture escaped its Rule27/28/29/30/31 family");
            check(sim::playable_fishing_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36)))),
                "Playable Fishing escaped its Rule28/29/30/31 family");
            check(sim::playable_hunting_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36)))),
                "Playable Hunting escaped its Rule29/30/31 family");
            check(sim::multi_field_agriculture_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36)))),
                "Multi-field Agriculture escaped its Rule30/31 family");
            check(sim::physical_food_growers_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36)))),
                "Physical Food Growers escaped their Rule31/32/33 family");
            check(sim::seasonal_agriculture_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==32 || version==33 || (version==34 || (version==35 || version==36)))),
                "Seasonal Agriculture escaped its Rule32/33 family");
            check(sim::irrigation_productivity_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==33 || (version==34 || (version==35 || version==36)))),
                "Irrigation productivity escaped its Rule33/34 family");
            check(sim::food_processing_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==34 || (version==35 || version==36))),
                "Food processing escaped its explicit Rule34/35/36 family");
            check(sim::food_warehouses_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==35 || version==36)),
                "Food Warehouses escaped their Rule35/36 family");
            check(sim::agriculture_reconfiguration_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==36),
                "Agriculture reconfiguration escaped its exact Rule36 selection");
            check(!sim::irrigated_harvest_enabled(profile,version) &&
                !sim::quality_aware_food_dispatch_enabled(profile,version) &&
                !sim::complete_agriculture_reconfiguration_enabled(profile,version) &&
                !sim::salt_spices_meals_enabled(profile,version) &&
                !sim::hemp_reconfiguration_enabled(profile,version),
                "Rule37/38/39/40/42 opt-ins leaked into a historical generation");
            check(sim::original_food_farm_limit(profile,version)==
                (sim::playable_agriculture_enabled(profile,version) ? 5U:
                 sim::original_sustainable_economy_enabled(profile,version) ? 3U:2U),
                "Playable Agriculture changed historical Farm limits");
            check(sim::original_deadline_food_dispatch_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==18),
                "Deadline-aware Food dispatch escaped its exact Rule18 opt-in");
            check(sim::original_deadline_service_dispatch_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==17),
                "Deadline-aware service dispatch escaped its exact Rule17 opt-in");
            check(sim::original_deadline_fire_dispatch_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==16),
                "Deadline-aware fire dispatch escaped its exact Rule16 opt-in");
            check(sim::original_inspector_coordination_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==15),
                "Inspector coordination escaped its exact Rule15 opt-in");
            check(sim::original_cardinal_water_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==14),
                "Historical exact Rule14 identity changed");
            check(sim::original_cardinal_terrain_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && (version==14 || version==15 || version==16 || version==17 || version==18 || version==19 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Cardinal terrain capability escaped its explicit Rule14/15 opt-ins");
            check(sim::bridges_rule_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && ((version>=5 && version<=15) || version==16 || version==17 || version==18 || version==19 || version==20 || version==21 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Bridge gate inherited an unknown profile/version");
            check(sim::ramps_rule_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && ((version>=6 && version<=15) || version==16 || version==17 || version==18 || version==19 || version==20 || version==21 || version==22 || version==23 || version==24 || version==25 || version==26 || (version==27 || version==28 || version==29 || version==30 || version==31 || version==32 || version==33 || (version==34 || (version==35 || version==36))))),
                "Ramp gate inherited an unknown profile/version");
            check(sim::source_cell_ramps_enabled(profile,version)==
                (profile==sim::RulesProfile::CityV16 && version==20),
                "Source-cell ramps escaped their exact classic Rule20 opt-in");
            if (!expected) {
                rejects([&] { (void)sim::profile_rules(profile,version); },"unsupported");
                continue;
            }
            const auto rules=sim::profile_rules(profile,version);
            if (profile==sim::RulesProfile::CityV16 && version>=2)
                check(rules==sim::ProfileRules{version,32,64,32,5,800},
                    "City-v16 timing/prices contract changed during version reservation");
        }
        // New generations have explicit City-v16 admission and inherited
        // capabilities; neither exact generation identity aliases the other.
        for (const std::uint32_t version:{37U,38U,39U,40U,41U,42U,43U}) {
            const bool expected=profile==sim::RulesProfile::CityV16 &&
                (version==37 || version==38 || version==39 || version==40 || version==41 || version==42);
            check(sim::rule_version_supported(profile,version)==expected,
                "Rule37–42 admission or future Rule43 boundary changed");
            for (const auto& [enabled,message]:std::array{
                std::pair{sim::original_economy_enabled(profile,version),"Successor economy gate changed"},
                std::pair{sim::original_influence_enabled(profile,version),"Successor influence gate changed"},
                std::pair{sim::original_goods_enabled(profile,version),"Successor Goods gate changed"},
                std::pair{sim::original_production_enabled(profile,version),"Successor production gate changed"},
                std::pair{sim::original_fire_protection_enabled(profile,version),"Successor fire gate changed"},
                std::pair{sim::original_sustainable_economy_enabled(profile,version),"Successor sustainable gate changed"},
                std::pair{sim::original_market_selection_enabled(profile,version),"Successor market-selection gate changed"},
                std::pair{sim::original_cardinal_terrain_enabled(profile,version),"Successor cardinal-terrain gate changed"},
                std::pair{sim::original_agriculture_family_enabled(profile,version),"Successor Agriculture family changed"},
                std::pair{sim::original_plantations_enabled(profile,version),"Successor plantation gate changed"},
                std::pair{sim::original_irrigation_enabled(profile,version),"Successor irrigation gate changed"},
                std::pair{sim::playable_agriculture_enabled(profile,version),"Successor playable Agriculture changed"},
                std::pair{sim::playable_fishing_enabled(profile,version),"Successor Fishing gate changed"},
                std::pair{sim::playable_hunting_enabled(profile,version),"Successor Hunting gate changed"},
                std::pair{sim::multi_field_agriculture_enabled(profile,version),"Successor multiple-field gate changed"},
                std::pair{sim::physical_food_growers_enabled(profile,version),"Successor physical Grower gate changed"},
                std::pair{sim::seasonal_agriculture_enabled(profile,version),"Successor seasonal gate changed"},
                std::pair{sim::irrigation_productivity_enabled(profile,version),"Successor productivity gate changed"},
                std::pair{sim::food_processing_enabled(profile,version),"Successor processing gate changed"},
                std::pair{sim::food_warehouses_enabled(profile,version),"Successor Food Warehouse gate changed"},
                std::pair{sim::agriculture_reconfiguration_enabled(profile,version),"Successor reconfiguration gate changed"},
                std::pair{sim::bridges_rule_enabled(profile,version),"Successor bridge gate changed"},
                std::pair{sim::ramps_rule_enabled(profile,version),"Successor ramp gate changed"}})
                check(enabled==expected,message);
            check(sim::irrigated_harvest_enabled(profile,version)==(expected && version==37),
                "Irrigated-harvest identity escaped exact Rule37");
            check(sim::quality_aware_food_dispatch_enabled(profile,version)==(expected && (version==38 || version==39 || version==40 || version==41 || version==42)),
                "Quality-aware Food dispatch escaped its explicit Rule38/39 lineage");
            check(sim::complete_agriculture_reconfiguration_enabled(profile,version)==(expected && (version==39 || version==40 || version==41 || version==42)),
                "Complete Agriculture reconfiguration escaped its Rule39/40 lineage");
            check(sim::salt_spices_meals_enabled(profile,version)==(expected && (version==40 || version==41 || version==42)),
                "Salt/Spices meals escaped the explicit Rule40/41 lineage");
            check(sim::advanced_food_logistics_enabled(profile,version)==(expected && (version==41 || version==42)),"Advanced Food logistics escaped Rule41/42 lineage");
            check(sim::hemp_reconfiguration_enabled(profile,version)==(expected && version==42),
                "Hemp reconfiguration escaped exact Rule42");
            check(!sim::original_safe_demolition_enabled(profile,version) &&
                !sim::original_music_venues_enabled(profile,version) &&
                !sim::original_venue_house_service_enabled(profile,version) &&
                !sim::original_agriculture_enabled(profile,version) &&
                !sim::source_cell_ramps_enabled(profile,version) &&
                !sim::original_market_logistics_enabled(profile,version) &&
                !sim::original_cardinal_water_enabled(profile,version) &&
                !sim::original_inspector_coordination_enabled(profile,version) &&
                !sim::original_deadline_fire_dispatch_enabled(profile,version) &&
                !sim::original_deadline_service_dispatch_enabled(profile,version) &&
                !sim::original_deadline_food_dispatch_enabled(profile,version),
                "Successor selection aliased a historical exact opt-in");
            check(sim::original_food_farm_limit(profile,version)==(expected ? 5U:2U) &&
                maps::map_rules_policy_version(profile,version)==(expected ? 3U:0U),
                "Successor changed Farm limits or exact immutable policy3 admission");
            if (expected)
                check(sim::profile_rules(profile,version)==sim::ProfileRules{version,32,64,32,5,800},
                    "Successor changed historical timing/prices");
            else
                rejects([&] { (void)sim::profile_rules(profile,version); },"unsupported");
        }
        for (const auto unknown:{43U,999U,UINT32_MAX}) {
            check(!sim::rule_version_supported(profile,unknown) &&
                !sim::original_economy_enabled(profile,unknown) &&
                !sim::salt_spices_meals_enabled(profile,unknown) &&
                !sim::original_influence_enabled(profile,unknown) &&
                !sim::original_goods_enabled(profile,unknown) &&
                !sim::original_production_enabled(profile,unknown) &&
                !sim::original_fire_protection_enabled(profile,unknown) &&
                !sim::original_deadline_fire_dispatch_enabled(profile,unknown) &&
                !sim::original_deadline_service_dispatch_enabled(profile,unknown) &&
                !sim::original_deadline_food_dispatch_enabled(profile,unknown) &&
                !sim::original_safe_demolition_enabled(profile,unknown) &&
                !sim::original_music_venues_enabled(profile,unknown) &&
                !sim::original_venue_house_service_enabled(profile,unknown) &&
                !sim::multi_field_agriculture_enabled(profile,unknown) &&
                !sim::physical_food_growers_enabled(profile,unknown) &&
                !sim::seasonal_agriculture_enabled(profile,unknown) &&
                !sim::irrigation_productivity_enabled(profile,unknown) &&
                !sim::food_processing_enabled(profile,unknown) &&
                !sim::food_warehouses_enabled(profile,unknown) &&
                !sim::agriculture_reconfiguration_enabled(profile,unknown) &&
                !sim::irrigated_harvest_enabled(profile,unknown) &&
                !sim::quality_aware_food_dispatch_enabled(profile,unknown) &&
                !sim::complete_agriculture_reconfiguration_enabled(profile,unknown) &&
                !sim::advanced_food_logistics_enabled(profile,unknown) &&
                !sim::hemp_reconfiguration_enabled(profile,unknown) &&
                !sim::bridges_rule_enabled(profile,unknown) &&
                !sim::ramps_rule_enabled(profile,unknown),
                "Unknown rule version activated a reserved gate");
            rejects([&] { (void)sim::profile_rules(profile,unknown); },"unsupported");
        }
    }
    const sim::World implicit(4,4,std::vector<std::uint8_t>(16,1));
    check(implicit.profile()==sim::RulesProfile::LogisticsV1 && implicit.rule_version()==1,
        "Default World constructor changed its legacy profile");
    sim::World city(policy(2));
    check(city.profile()==sim::RulesProfile::CityV16 && city.rule_version()==4 &&
        city.treasury()==1300,"City-v16 default became an unfinished economy");
    for (const std::uint32_t version:{4U,5U,6U}) {
        sim::World old(policy(version==4 ? 2:3),sim::RulesProfile::CityV16,version);
        check(old.rule_version()==version && old.active_rules().version==version &&
            old.treasury()==1300 && old.bridges_supported()==(version>=5) &&
            old.ramps_supported()==(version==6) && !old.original_economy_enabled(),
            "Historical rule4/5/6 identity changed");
        check(sim::World::restore(old.snapshot(),old.map_permissions()).snapshot()==old.snapshot(),
            "Historical rule4/5/6 snapshot restore changed");
        for (const std::uint32_t permissions_version:{1U,2U,3U}) {
            if (permissions_version==(version==4 ? 2U:3U)) continue;
            rejects([&] { sim::World denied(policy(permissions_version),
                sim::RulesProfile::CityV16,version); },"");
        }
        rejects([&] { sim::World denied(width,height,std::vector<std::uint8_t>(width*height,1),
            sim::RulesProfile::CityV16,version); },"");
    }
}

void place(sim::World& world,sim::Command command) {
    const auto result=world.execute(command);
    if (!result.accepted || !result.changed)
        throw std::runtime_error("Paid infrastructure fixture failed: "+result.reason);
}
void prepare_roads(sim::World& world) {
    for (int x=4;x<=15;++x) if (x!=11)
        place(world,{sim::CommandType::PlaceRoad,{x,5}});
    for (const sim::Cell cell:{sim::Cell{5,4},sim::Cell{14,4}})
        place(world,{sim::CommandType::PlaceRoad,cell});
}
void add_infrastructure(sim::World& world) {
    const auto before_bridge=world.snapshot();
    const auto bridge_refresh=world.route_refresh_count();
    place(world,sim::place_bridge({12,5},{10,5}));
    check(world.treasury()==before_bridge.treasury-60 &&
        world.construction_spent_total()==before_bridge.construction_spent_total+60 &&
        world.command_sequence()==before_bridge.command_sequence+1 &&
        world.road_revision()==before_bridge.road_revision+1 &&
        world.route_refresh_count()==bridge_refresh+1,
        "Inherited bridge price/revision/route refresh changed");
    check(world.transport_edge_blocker({7,5},{8,5})==sim::BuildBlocker::UnsupportedHeightTransition,
        "Bridge alone bypassed unsupported height transition");
    const auto before_ramp=world.snapshot();
    const auto ramp_refresh=world.route_refresh_count();
    place(world,sim::place_ramp({8,5},{7,5}));
    check(world.treasury()==before_ramp.treasury-40 &&
        world.construction_spent_total()==before_ramp.construction_spent_total+40 &&
        world.command_sequence()==before_ramp.command_sequence+1 &&
        world.road_revision()==before_ramp.road_revision+1 &&
        world.route_refresh_count()==ramp_refresh+1,
        "Inherited ramp price/revision/route refresh changed");
    check(world.bridges().size()==1 && world.bridges()[0].id.value==1 &&
        world.bridges()[0].bank_a==sim::Cell{10,5} && world.bridges()[0].paid_cost==60 &&
        world.ramps().size()==1 && world.ramps()[0].id.value==1 &&
        world.ramps()[0].endpoint_a==sim::Cell{7,5} && world.ramps()[0].height_a==1 &&
        world.ramps()[0].height_b==0 && world.ramps()[0].paid_cost==40,
        "Inherited independent bridge/ramp IDs or signed endpoints changed");
    check(world.transport_edge_allowed({10,5},{11,5}) &&
        world.transport_edge_allowed({11,5},{12,5}) &&
        !world.transport_edge_allowed({11,5},{11,4}) &&
        world.transport_edge_allowed({7,5},{8,5}) &&
        world.transport_edge_allowed({8,5},{7,5}) &&
        !world.transport_edge_allowed({7,4},{8,4}),
        "Inherited longitudinal bridge/exact owned ramp graph changed");
    const auto stable=world.snapshot();
    for (const auto command:{sim::place_bridge({10,5},{12,5}),
                             sim::place_ramp({7,5},{8,5}),
                             sim::Command{sim::CommandType::RemoveBridge,{11,5}},
                             sim::Command{sim::CommandType::RemoveRamp,{7,5}}})
        check(!world.execute(command).accepted && world.snapshot()==stable,
            "Duplicate or unsafe removal mutated inherited infrastructure");
}

void development_gate() {
    const auto p3=policy(3);
    for (const auto profile:profiles) for (const auto version:{7U,8U,9U,10U,11U,12U,13U,14U,15U,16U,17U,18U,19U,22U,23U,24U,25U}) {
        const auto reason=profile==sim::RulesProfile::CityV16 ?
            "runtime is not ready":"unsupported";
        rejects([&] { sim::World denied(p3,profile,version); },reason);
        rejects([&] { sim::World denied(width,height,p3->building_mask(),profile,version); },reason);
    }
    rejects([&] { sim::World denied(p3,sim::RulesProfile::CityV16,26); },"runtime is not ready");
    rejects([&] { sim::World denied(p3,sim::RulesProfile::CityV16,27); },"runtime is not ready");
    const auto source_cells=sim::World::create_authored_source_cell_ramps(p3);
    check(source_cells.rule_version()==20 && source_cells.source_cell_ramps_supported() &&
        !source_cells.original_economy_enabled(),"Rule20 inherited Original authority");
    rejects([&] { (void)sim::World::create_original_safe_demolition(p3,nullptr,nullptr); },
        "prepared model and immutable terrain facts");
    rejects([&] { (void)sim::World::create_original_economy_development(nullptr); },"complete policy-3");
    for (const std::uint32_t version:{1U,2U})
        rejects([&] { (void)sim::World::create_original_economy_development(policy(version)); },"complete policy-3");
    // Incomplete dimensions/cells cannot become prepared authority at all.
    rejects([&] {
        auto incomplete=std::make_shared<const sim::MapPermissions>(width,height,3,
            std::vector<sim::MapCellPermission>(width*height-1),std::vector<sim::FixedGatePassage>{});
        (void)sim::World::create_original_economy_development(incomplete);
    },"");
    auto development=sim::World::create_original_economy_development(p3);
    check(development.original_economy_enabled() && development.rule_version()==7 &&
        development.profile()==sim::RulesProfile::CityV16 &&
        development.map_permissions()==p3 && development.bridges_supported() &&
        development.ramps_supported(),"Explicit development factory did not bind rule7/policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,7)==3,
        "Rule7 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,8)==3,
        "Rule8 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,9)==3,
        "Rule9 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,10)==3,
        "Rule10 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,11)==3,
        "Rule11 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,12)==3,
        "Rule12 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,13)==3,
        "Rule13 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,14)==3,
        "Rule14 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,17)==3,
        "Rule17 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,18)==3,
        "Rule18 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,19)==3,
        "Rule19 lost the explicit immutable policy3 requirement");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,15)==3,
        "Rule15 map preflight bypasses complete policy3");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,16)==3,
        "Rule16 lost the explicit immutable policy3 requirement");
    check(maps::map_rules_policy_version(sim::RulesProfile::CityV16,20)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,21)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,22)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,23)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,24)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,25)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,26)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,27)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,28)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,29)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,30)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,31)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,32)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,33)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,34)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,35)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,36)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,37)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,38)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,39)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,40)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,41)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,42)==3 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,43)==0 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV16,999)==0 &&
        maps::map_rules_policy_version(sim::RulesProfile::CityV11,7)==0 &&
        !sim::original_economy_enabled(static_cast<sim::RulesProfile>(255),7),
        "Unknown profile/version inherited rule7 preflight or economy gate");
    const auto before=development.snapshot();
    for (const auto type:{sim::CommandType::PlaceWorkshop,sim::CommandType::PlaceWarehouse,
            sim::CommandType::PlaceClaySource,sim::CommandType::PlacePottery,
            sim::CommandType::PlaceFarm,
            sim::CommandType::PlaceServicePost,sim::CommandType::PlaceMarket,
            sim::CommandType::SetBuildingOperation,sim::CommandType::SetBuildingWorkforcePriority,
            sim::CommandType::DemolishBuilding,sim::CommandType::PlaceFireWatch,
            sim::CommandType::PlaceWell,sim::CommandType::PlaceHealthPost}) {
        const auto validation=development.validate({type,{1,1}});
        const auto result=development.execute({type,{1,1}});
        check(!validation.accepted && !result.accepted && !result.changed &&
            development.snapshot()==before,
            "Unfinished rule7 producer/house/service or operation gained authority");
    }
    development.tick();
    auto clock_only=before;++clock_only.ticks;
    check(development.snapshot()==clock_only,"Rule7 scheduler changed unfinished economy authority");
    rejects([&] { (void)sim::World::restore(before,p3); },"rule 7 runtime is not ready");
    rejects([&] { (void)sim::World::restore(before,p3->building_mask()); },"rule 7 runtime is not ready");
    rejects([&] { development.import_snapshot(before); },"rule 7 runtime is not ready");
    check(development.snapshot()==clock_only,"Rejected restore changed the development source");
}

void infrastructure_inheritance() {
    const auto p3=policy(3,true);
    const auto immutable=p3->canonical_state();
    sim::World old(p3,sim::RulesProfile::CityV16,6);
    auto development=sim::World::create_original_economy_development(p3);
    prepare_roads(old);prepare_roads(development);
    add_infrastructure(old);add_infrastructure(development);
    auto inherited=development.snapshot();inherited.rule_version=6;inherited.original_economy.reset();
    check(inherited==old.snapshot(),
        "Rule7 inherited infrastructure changed authoritative rule6 state beyond its version");
    check(development.buildings().empty() && development.couriers().empty() &&
        development.ticks()==0 && development.resource_inventory()==old.resource_inventory() &&
        development.city_economy_valid(),
        "Development infrastructure introduced free producers, cargo or clock authority");
    const auto diagnosis=sim::diagnose_road_connectivity(development,
        static_cast<sim::BuildingId>(1),static_cast<sim::BuildingId>(2));
    check(diagnosis.policy_version==3 && diagnosis.rule_version==7 &&
        diagnosis.authoritative_route_queries==0 &&
        diagnosis.unsupported_reason=="Requires two distinct placed building IDs",
        "Rule7 diagnosis bypassed its policy or fabricated missing building endpoints");
    for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        const sim::Cell from{x,y};
        check(old.transport_cell(from)==development.transport_cell(from) &&
            old.transport_source(from)==development.transport_source(from) &&
            old.transport_height(from)==development.transport_height(from),
            "Rule7 transport cell/source/height differs from unchanged rule6");
        for (const auto delta:{sim::Cell{1,0},sim::Cell{-1,0},sim::Cell{0,1},sim::Cell{0,-1}}) {
            const sim::Cell to{x+delta.x,y+delta.y};
            check(old.transport_edge_blocker(from,to)==development.transport_edge_blocker(from,to),
                "Rule7 transport graph differs from unchanged rule6");
        }
    }
    check(p3->canonical_state()==immutable &&
        p3->transport_edge_blocker({7,5},{8,5})==sim::BuildBlocker::UnsupportedHeightTransition,
        "Development bridge/ramp mutated immutable policy3 authority");
    place(old,{sim::CommandType::RemoveRoad,{7,5}});
    place(development,{sim::CommandType::RemoveRoad,{7,5}});
    check(!old.transport_edge_allowed({7,5},{8,5}) &&
        !development.transport_edge_allowed({7,5},{8,5}),
        "Development ramp traversed a disconnected endpoint");
    place(old,{sim::CommandType::PlaceRoad,{7,5}});
    place(development,{sim::CommandType::PlaceRoad,{7,5}});
    inherited=development.snapshot();inherited.rule_version=6;inherited.original_economy.reset();
    check(inherited==old.snapshot() && development.transport_edge_allowed({7,5},{8,5}),
        "Development paid ramp repair differed from rule6");
    check(sim::World::restore(old.snapshot(),p3).snapshot()==old.snapshot(),
        "Explicit rule7 work broke historical combined bridge/ramp restore");
}

struct TemporaryRoot {
    fs::path path=fs::canonical(fs::temp_directory_path())/
        ("openemperor-original-rule-gate-"+
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TemporaryRoot() { fs::create_directories(path/"data/Cities"); }
    ~TemporaryRoot() { std::error_code ignored;fs::remove_all(path,ignored); }
};
void write_text(const fs::path& path,const std::string& text) {
    std::ofstream output(path,std::ios::binary);
    output.write(text.data(),static_cast<std::streamsize>(text.size()));
    check(output.good(),"Authored save fixture could not be written");
}
std::string read_text(const fs::path& path) {
    const auto size=fs::file_size(path);
    check(size<=1024U*1024U,"Authored save fixture exceeded bound");
    std::ifstream input(path,std::ios::binary);
    std::string text(static_cast<std::size_t>(size),'\0');
    input.read(text.data(),static_cast<std::streamsize>(text.size()));
    check(input.gcount()==static_cast<std::streamsize>(text.size()) && !input.bad() &&
        input.peek()==std::char_traits<char>::eof(),"Authored save fixture changed during reading");
    return text;
}
void persistence_refusal() {
    TemporaryRoot root;
    const auto data=root.path/"data";
    const fs::path relative="Cities/AuthoredRuleGate.map";
    // No parser claim: this stable authored input only binds the existing
    // prepared-policy persistence API to independently supplied map bytes.
    write_text(data/relative,"OpenEmperor authored rule gate map identity\n");
    const auto p3=policy(3,true);
    sim::World old(p3,sim::RulesProfile::CityV16,6);
    prepare_roads(old);add_infrastructure(old);
    const auto document=save::make_document(data,relative,p3->building_mask(),old);
    const auto protected_save=root.path/"protected.json";
    save::write_save(protected_save,document,data,p3->building_mask());
    const auto saved_bytes=read_text(protected_save);
    auto json=nlohmann::json::parse(saved_bytes);
    check(json.at("schema_version")==22 && json.at("rules").at("version")==6,
        "Historical rule6 writer changed its schema identity");
    check(save::read_save(protected_save).world==old.snapshot(),
        "Historical rule6 writer/readback changed its full snapshot");

    auto development=sim::World::create_original_economy_development(p3);
    rejects([&] { (void)save::make_document(data,relative,p3->building_mask(),development); },
        "schema23 requires a prepared original rules model");
    auto future=document;future.world=development.snapshot();
    for (const std::uint32_t source_schema:{0U,18U,19U,20U,21U,22U,23U}) {
        future.source_schema_version=source_schema;
        rejects([&] { (void)save::restore_save(future,data,p3->building_mask()); },
            "rule 7 runtime is not ready");
        rejects([&] { save::write_save(protected_save,future,data,p3->building_mask()); },
            source_schema==0 || source_schema==23 ? "schema23 requires an original model source identity":
                "rule7 requires schema23");
        check(read_text(protected_save)==saved_bytes,
            "Refused rule7 writer overwrote an existing historical save");
    }
    for (unsigned schema=1;schema<=23;++schema) {
        json["rules"]["version"]=7;json["schema_version"]=schema;
        const auto hostile=root.path/"old-schema-rule7.json";
        write_text(hostile,json.dump());
        rejects([&] { (void)save::read_save(hostile); },"");
    }
    save::write_save(protected_save,document,data,p3->building_mask());
    check(read_text(protected_save)==saved_bytes,
        "Rule7 refusal changed historical canonical save bytes");
}

} // namespace

int main() {
    try {
        version_matrix();development_gate();infrastructure_inheritance();persistence_refusal();
        std::cout<<"Original-economy rule7 gate PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<"Original-economy rule7 gate: "<<error.what()<<'\n';
        return 1;
    }
}
