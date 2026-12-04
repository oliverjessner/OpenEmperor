#include "simulation/World.h"
#include "simulation/HempReconfigurationContext.h"
#include "simulation/AgriculturePlacementGeometry.h"
#include "simulation/FoodShopPlacementGeometry.h"
#include "simulation/original/FishingRules.h"
#include "simulation/OriginalIndustryGoodsContext.h"
#include "simulation/original/OriginalScheduler.h"
#include "simulation/original/OriginalRulesModel.h"
#ifdef OPENEMPEROR_SERVICE_SCHEDULER_EXPERIMENT
#include "ServiceSchedulerExperiment.h"
#endif

#include <algorithm>
#include <type_traits>
#include <array>
#include <cmath>
#include <deque>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace openemperor::simulation {
namespace {
constexpr std::array<Cell,4> neighbors{{{0,-1},{-1,0},{1,0},{0,1}}};
struct BfsDiagnostics {
    BfsDiagnostics() { performance::increment(performance::Counter::BfsCalls); }
    ~BfsDiagnostics() { performance::increment(performance::Counter::BfsVisitedCells,visited); }
    std::uint64_t visited=0;
};
Cell add(Cell a,Cell b) { return {a.x+b.x,a.y+b.y}; }
bool scalable(RulesProfile profile) {
    return scalable_profile(profile);
}
void validate_original_model_source(const OriginalModelSource& source) {
    if (source.format_version!=1 || source.sha256.size()!=64 ||
        !std::all_of(source.sha256.begin(),source.sha256.end(),[](char c) {
            return (c>='0' && c<='9') || (c>='a' && c<='f');
        }) || source.byte_count==0 || source.byte_count>original::max_model_bytes ||
        static_cast<std::size_t>(source.difficulty)>=original::difficulty_count)
        throw std::invalid_argument("invalid original model source identity");
}
OriginalModelSource original_model_source(const original::OriginalRulesModel& model) {
    const auto& source=model.provenance();
    return {source.format_version,source.sha256,static_cast<std::uint64_t>(source.byte_count),
        model.difficulty()};
}
bool food_role(CourierRole role) {
    return role==CourierRole::Food || role==CourierRole::MarketFoodInbound ||
        role==CourierRole::MarketFoodDistribution;
}
bool service_role(CourierRole role) {
    return role==CourierRole::Service || role==CourierRole::FireInspector ||
        role==CourierRole::HealthWorker || role==CourierRole::OriginalAncestor || role==CourierRole::OriginalWater ||
        role==CourierRole::OriginalDaoist || role==CourierRole::OriginalBuddhist || role==CourierRole::OriginalConfucian ||
        role==CourierRole::OriginalMusic || role==CourierRole::OriginalAcrobat || role==CourierRole::OriginalDrama ||
        role==CourierRole::OriginalMusicPerformer || role==CourierRole::OriginalVenueMusic || role==CourierRole::OriginalPlantationGrower || role==CourierRole::OriginalFoodGrower || role==CourierRole::OriginalSeasonalHempGrower;
}
Object courier_target_kind(CourierRole role) {
    switch (role) {
    case CourierRole::OriginalMusicPerformer: return Object::OriginalTheatre75;
    case CourierRole::OriginalMealsToShop: return Object::OriginalFoodShop66;
    case CourierRole::OriginalMealsToHouse: return Object::Household;
    case CourierRole::OriginalFoodToMarket: return Object::Market;
    case CourierRole::OriginalFoodToHouse: return Object::Household;
    case CourierRole::OriginalDaoist:
    case CourierRole::OriginalBuddhist:
    case CourierRole::OriginalVenueMusic:
    case CourierRole::OriginalMusic:
    case CourierRole::OriginalAcrobat:
    case CourierRole::OriginalDrama:
    case CourierRole::OriginalConfucian:
    case CourierRole::OriginalAncestor:
    case CourierRole::OriginalWater: return Object::Household;
    case CourierRole::OriginalLuxuryToWarehouse:
    case CourierRole::OriginalAuxToWarehouse:
    case CourierRole::OriginalHempToWarehouse: return Object::Warehouse;
    case CourierRole::Clay: return Object::Pottery;
    case CourierRole::Pottery: return Object::Warehouse;
    case CourierRole::MarketPotteryInbound:
    case CourierRole::MarketFoodInbound: return Object::Market;
    case CourierRole::Household:
    case CourierRole::Food:
    case CourierRole::MarketPotteryDistribution:
    case CourierRole::MarketFoodDistribution:
    case CourierRole::Service:
    case CourierRole::HealthWorker: return Object::Household;
    default: return Object::Empty;
    }
}
bool storage_less(Cell a,Cell b) { return a.y!=b.y ? a.y<b.y:a.x<b.x; }
std::size_t building_limit(RulesProfile profile,Object kind) {
    if (!scalable(profile)) {
        if (kind==Object::Household) return household_limit;
        if (kind==Object::ClaySource || kind==Object::Pottery)
            return industry_profile(profile) ? 2U:1U;
        return 1U;
    }
    switch (kind) {
    case Object::OriginalLoggingShed38:
    case Object::OriginalBronzeSmelter39:
    case Object::OriginalBronzewareMaker42:
    case Object::OriginalLacquerwareMaker44:
    case Object::OriginalPaperMaker45:
    case Object::OriginalWeaver47:
    case Object::OriginalTeaCuringShed237:
    case Object::OriginalLacquerRefinery238:
    case Object::OriginalSilkwormShed239:
    case Object::OriginalTeaBush26:
    case Object::OriginalLacquerTree27:
    case Object::OriginalMulberryTree28:
        return 2;
    case Object::OriginalMill53:
    case Object::OriginalFoodShop66:
    case Object::OriginalHuntersTent:
    case Object::OriginalFishingQuay:
    case Object::OriginalFoodFarm:
    case Object::OriginalWheatField:
    case Object::OriginalMilletField: return 2;
    case Object::OriginalDaoistShrine215:
    case Object::OriginalBuddhistShrine217:
    case Object::OriginalMusicSchool211:
    case Object::OriginalAcrobatSchool212:
    case Object::OriginalDramaSchool213:
    case Object::OriginalConfucianAcademy219:
    case Object::OriginalAncestorShrine214:
    case Object::OriginalWaterWell72:
    case Object::OriginalTheatre75: return 2;
    case Object::OriginalHempFarm:
    case Object::OriginalHempField: return 2;
    case Object::OriginalElitePlot:
    case Object::OriginalEliteHouse:
    case Object::Household: return Rules::city_v10_household_limit;
    case Object::ClaySource: return Rules::city_v10_clay_source_limit;
    case Object::Pottery: return Rules::city_v10_pottery_limit;
    case Object::Warehouse: return Rules::city_v10_warehouse_limit;
    case Object::Farm: return Rules::city_v10_farm_limit;
    case Object::ServicePost: return Rules::city_v10_service_post_limit;
    case Object::Market: return market_profile(profile) ? Rules::city_v11_market_limit:0;
    case Object::FireWatch: return fire_profile(profile) ? Rules::fire_watch_limit:0;
    case Object::Well: return water_profile(profile) ? Rules::well_limit:0;
    case Object::HealthPost: return health_profile(profile) ? Rules::health_post_limit:0;
    default: return 0;
    }
}

const std::optional<std::vector<Cell>>* dynamic_route(const CourierState& courier,
                                                       BuildingId target) {
    const auto found=std::lower_bound(courier.dynamic_target_routes.begin(),
        courier.dynamic_target_routes.end(),target,
        [](const auto& value,BuildingId key) { return value.first<key; });
    return found!=courier.dynamic_target_routes.end() && found->first==target ? &found->second:nullptr;
}
std::uint64_t saturated_add(std::uint64_t value,std::uint64_t amount) {
    return amount>UINT64_MAX-value ? UINT64_MAX:value+amount;
}
// A prediction of the unchanged placement-relative kernel, never protection.
// The dispatch phase precedes this tick's movement and fire update. An arrival
// on the predicted ignition tick therefore still prevents that ignition.
std::uint64_t next_unvisited_fire(const BuildingState& target,std::uint64_t tick,
                                  bool after_incident=false) {
    const auto step=Rules::fire_risk_step_ticks;
    auto first=std::max(tick,after_incident ? target.fire_until_tick:
        target.fire_protection_until_tick);
    if (first<=target.placed_tick) first=saturated_add(target.placed_tick,1);
    const auto remainder=(first-target.placed_tick)%step;
    if (remainder) first=saturated_add(first,step-remainder);
    const auto risk=after_incident ? 0:target.fire_risk;
    return saturated_add(first,static_cast<std::uint64_t>(Rules::fire_risk_threshold-risk-1)*step);
}
struct FireDeadlineChoice {
    BuildingId target{};
    std::uint64_t deadline=0,arrival=0,roundtrip=0;
    bool incident_response=false;
};
bool earlier_fire_choice(const FireDeadlineChoice& a,const FireDeadlineChoice& b) {
    const bool a_late=a.arrival>a.deadline,b_late=b.arrival>b.deadline;
    // Do useful physically feasible prevention/response before a trip that
    // cannot meet its own deadline. A late prediction never grants coverage.
    if (a_late!=b_late) return !a_late;
    const auto a_slack=a_late ? a.arrival-a.deadline:a.deadline-a.arrival;
    const auto b_slack=b_late ? b.arrival-b.deadline:b.deadline-b.arrival;
    if (a_slack!=b_slack) return a_late ? a_slack>b_slack:a_slack<b_slack;
    if (a.deadline!=b.deadline) return a.deadline<b.deadline;
    if (a.roundtrip!=b.roundtrip) return a.roundtrip<b.roundtrip;
    return false; // Complete ties retain the existing canonical cursor order.
}
int courier_source_stock(const BuildingState& source,CourierRole role) {
    switch (role) {
    case CourierRole::Household:
    case CourierRole::MarketPotteryInbound:
    case CourierRole::MarketPotteryDistribution: return source.pottery_stock;
    case CourierRole::MarketFoodDistribution: return source.food_stock;
    default: return source.output;
    }
}
int courier_target_stock(const BuildingState& target,CourierRole role) {
    if (role==CourierRole::Clay) return target.input_clay;
    return food_role(role) ? target.food_stock:target.pottery_stock;
}
int courier_target_capacity(CourierRole role) {
    switch (role) {
    case CourierRole::Clay: return Rules::pottery_input_capacity;
    case CourierRole::Pottery: return Rules::warehouse_capacity;
    case CourierRole::MarketPotteryInbound: return Rules::market_pottery_capacity;
    case CourierRole::MarketFoodInbound: return Rules::market_food_capacity;
    case CourierRole::Food:
    case CourierRole::MarketFoodDistribution: return Rules::household_food_capacity;
    default: return Rules::household_capacity;
    }
}
}

std::optional<original::ModelBuilding> original_industry_model(Object kind) {
    switch (kind) {
    case Object::OriginalLoggingShed38:return original::ModelBuilding::LoggingShed;
    case Object::OriginalBronzeSmelter39:return original::ModelBuilding::BronzeSmelter;
    case Object::OriginalBronzewareMaker42:return original::ModelBuilding::BronzewareMaker;
    case Object::OriginalLacquerwareMaker44:return original::ModelBuilding::LacquerwareMaker;
    case Object::OriginalPaperMaker45:return original::ModelBuilding::PaperMaker;
    case Object::OriginalWeaver47:return original::ModelBuilding::Weaver;
    case Object::OriginalTeaCuringShed237:return original::ModelBuilding::TeaCuringShed;
    case Object::OriginalLacquerRefinery238:return original::ModelBuilding::LacquerRefinery;
    case Object::OriginalSilkwormShed239:return original::ModelBuilding::SilkwormShed;
    case Object::OriginalTeaBush26:return original::ModelBuilding::TeaBush;
    case Object::OriginalLacquerTree27:return original::ModelBuilding::LacquerTree;
    case Object::OriginalMulberryTree28:return original::ModelBuilding::MulberryTree;
    default:return std::nullopt;
    }
}
bool original_industry_source(Object kind) {
    switch (kind) {
    case Object::OriginalLoggingShed38:
    case Object::OriginalBronzeSmelter39:
    case Object::OriginalBronzewareMaker42:
    case Object::OriginalLacquerwareMaker44:
    case Object::OriginalPaperMaker45:
    case Object::OriginalWeaver47:
    case Object::OriginalTeaCuringShed237:
    case Object::OriginalLacquerRefinery238:
    case Object::OriginalSilkwormShed239:
        return true;
    default:return false;
    }
}
bool original_industry_plant(Object kind) {
    return kind==Object::OriginalTeaBush26 || kind==Object::OriginalLacquerTree27 || kind==Object::OriginalMulberryTree28;
}

std::optional<Object> placed_object(CommandType type) {
    switch (type) {
    case CommandType::PlaceWarehouse: return Object::Warehouse;
    case CommandType::PlaceClaySource: return Object::ClaySource;
    case CommandType::PlacePottery: return Object::Pottery;
    case CommandType::PlaceHousehold: return Object::Household;
    case CommandType::PlaceOriginalElitePlot: return Object::OriginalElitePlot;
    case CommandType::PlaceFarm: return Object::Farm;
    case CommandType::PlaceServicePost: return Object::ServicePost;
    case CommandType::PlaceMarket: return Object::Market;
    case CommandType::PlaceFireWatch: return Object::FireWatch;
    case CommandType::PlaceWell: return Object::Well;
    case CommandType::PlaceHealthPost: return Object::HealthPost;
    case CommandType::PlaceOriginalInfluenceSource: return Object::OriginalInfluenceSource;
    case CommandType::PlaceOriginalHempFarm: return Object::OriginalHempFarm;
    case CommandType::PlaceOriginalHempField: return Object::OriginalHempField;
    case CommandType::PlaceOriginalFoodFarm: return Object::OriginalFoodFarm;
    case CommandType::PlaceOriginalWheatField: return Object::OriginalWheatField;
    case CommandType::PlaceOriginalMilletField: return Object::OriginalMilletField;
    case CommandType::PlaceOriginalRiceField: return Object::OriginalRiceField;
    case CommandType::PlaceOriginalCabbageField: return Object::OriginalCabbageField;
    case CommandType::PlaceOriginalSoybeanField: return Object::OriginalSoybeanField;
    case CommandType::PlaceIrrigationPump: return Object::OriginalIrrigationPump;
    case CommandType::PlaceOriginalFishingQuay: return Object::OriginalFishingQuay;
    case CommandType::PlaceOriginalSaltMine: return Object::OriginalSaltMine37;
    case CommandType::PlaceOriginalMill: return Object::OriginalMill53;
    case CommandType::PlaceOriginalFoodShop: return Object::OriginalFoodShop66;
    case CommandType::PlaceOriginalHuntersTent: return Object::OriginalHuntersTent;
    case CommandType::PlaceOriginalAncestorShrine: return Object::OriginalAncestorShrine214;
    case CommandType::PlaceOriginalWaterWell: return Object::OriginalWaterWell72;
    case CommandType::PlaceOriginalDaoistShrine: return Object::OriginalDaoistShrine215;
    case CommandType::PlaceOriginalBuddhistShrine: return Object::OriginalBuddhistShrine217;
    case CommandType::PlaceOriginalConfucianAcademy: return Object::OriginalConfucianAcademy219;
    case CommandType::PlaceOriginalTheatre: return Object::OriginalTheatre75;
    case CommandType::PlaceOriginalMusicSchool: return Object::OriginalMusicSchool211;
    case CommandType::PlaceOriginalAcrobatSchool: return Object::OriginalAcrobatSchool212;
    case CommandType::PlaceOriginalDramaSchool: return Object::OriginalDramaSchool213;
    case CommandType::PlaceOriginalLoggingShed:return Object::OriginalLoggingShed38;
    case CommandType::PlaceOriginalBronzeSmelter:return Object::OriginalBronzeSmelter39;
    case CommandType::PlaceOriginalBronzewareMaker:return Object::OriginalBronzewareMaker42;
    case CommandType::PlaceOriginalLacquerwareMaker:return Object::OriginalLacquerwareMaker44;
    case CommandType::PlaceOriginalPaperMaker:return Object::OriginalPaperMaker45;
    case CommandType::PlaceOriginalWeaver:return Object::OriginalWeaver47;
    case CommandType::PlaceOriginalTeaCuringShed:return Object::OriginalTeaCuringShed237;
    case CommandType::PlaceOriginalLacquerRefinery:return Object::OriginalLacquerRefinery238;
    case CommandType::PlaceOriginalSilkwormShed:return Object::OriginalSilkwormShed239;
    case CommandType::PlaceOriginalTeaBush:return Object::OriginalTeaBush26;
    case CommandType::PlaceOriginalLacquerTree:return Object::OriginalLacquerTree27;
    case CommandType::PlaceOriginalMulberryTree:return Object::OriginalMulberryTree28;


    default: return std::nullopt;
    }
}
bool courier_can_target(CourierRole role,const BuildingState& target) {
    if (!target.placed) return false;
    if (role==CourierRole::Clay) return target.kind==Object::Pottery || target.kind==Object::OriginalBronzewareMaker42;
    if (role==CourierRole::MarketPotteryInbound) return target.kind==Object::Market || target.kind==Object::OriginalPaperMaker45;
    if (role==CourierRole::OriginalAuxSupplier)
        return target.kind==Object::OriginalBronzeSmelter39 || target.kind==Object::OriginalBronzewareMaker42 ||
            target.kind==Object::OriginalLacquerwareMaker44 || target.kind==Object::OriginalWeaver47 || target.kind==Object::OriginalConfucianAcademy219;
    const auto kind=courier_target_kind(role);
    return role==CourierRole::FireInspector ? fire_eligible(target.kind):
        kind==Object::Household ? original_house_kind(target.kind):target.kind==kind;
}

bool courier_can_target(CourierRole role,const BuildingState& target,
                        RulesProfile profile,std::uint32_t rule_version) {
    if(!target.placed && complete_agriculture_reconfiguration_enabled(profile,rule_version)) {
        // Only retained cursor/type checks use this path. Dispatch and cached
        // routes still require a live paid recipient; closure validates no trip.
        auto historical=target;historical.placed=true;
        return courier_can_target(role,historical,profile,rule_version);
    }
    if(!target.placed && agriculture_reconfiguration_enabled(profile,rule_version)) {
        if(role==CourierRole::OriginalFoodGrower) return target.kind==Object::OriginalWheatField || target.kind==Object::OriginalMilletField || target.kind==Object::OriginalRiceField || target.kind==Object::OriginalCabbageField || target.kind==Object::OriginalSoybeanField;
        if(role==CourierRole::OriginalPlantationGrower) return original_industry_plant(target.kind);
        if(role==CourierRole::FireInspector) return target.kind==Object::OriginalIrrigationPump;
    }
    if(role==CourierRole::SaltMineCourier)return salt_spices_meals_enabled(profile,rule_version)&&target.placed&&target.kind==Object::OriginalMill53;
    if(role==CourierRole::SupplementCaravan)return salt_spices_meals_enabled(profile,rule_version)&&target.placed&&target.kind==Object::Warehouse;
    if(advanced_food_logistics_enabled(profile,rule_version)&&target.placed) {
        if(role==CourierRole::OriginalWarehouseFood&&(target.kind==Object::Warehouse||original_house_kind(target.kind)))return true;
        if(role==CourierRole::OriginalMealsToHouse&&target.kind==Object::Market)return true;
    }
    if(role==CourierRole::OriginalWarehouseFood) return food_warehouses_enabled(profile,rule_version) && target.placed &&
        (target.kind==Object::OriginalMill53 || target.kind==Object::Market || target.kind==Object::OriginalFoodShop66);
    if(role==CourierRole::OriginalFoodToMarket && food_warehouses_enabled(profile,rule_version) && target.placed && target.kind==Object::Warehouse) return true;
    if(role==CourierRole::OriginalMealsToShop) return food_processing_enabled(profile,rule_version) && target.placed &&
        (target.kind==Object::OriginalFoodShop66 || (food_warehouses_enabled(profile,rule_version) && target.kind==Object::Warehouse));
    if(role==CourierRole::OriginalMealsToHouse) return food_processing_enabled(profile,rule_version) && target.placed && original_house_kind(target.kind);
    if(role==CourierRole::OriginalFoodToMarket && food_processing_enabled(profile,rule_version) && target.placed && target.kind==Object::OriginalMill53) return true;
    if(role==CourierRole::OriginalFoodGrower) return physical_food_growers_enabled(profile,rule_version) && target.placed &&
        (target.kind==Object::OriginalWheatField || target.kind==Object::OriginalMilletField || target.kind==Object::OriginalRiceField ||
         target.kind==Object::OriginalCabbageField || target.kind==Object::OriginalSoybeanField);
    if(role==CourierRole::OriginalSeasonalHempGrower) return seasonal_agriculture_enabled(profile,rule_version) && target.placed && target.kind==Object::OriginalHempField;
    if(role==CourierRole::OriginalPlantationGrower) return original_plantations_enabled(profile,rule_version) && target.placed && original_industry_plant(target.kind);
    if(role==CourierRole::AuthoredLandTrader)return profile==RulesProfile::CityV16&&rule_version==kAuthoredLandTradeRuleVersion&&target.placed&&target.kind==Object::Warehouse;
    if (role==CourierRole::OriginalVenueMusic && !original_venue_house_service_enabled(profile,rule_version)) return false;
    if (role==CourierRole::OriginalMusicPerformer)
        return original_music_venues_enabled(profile,rule_version) && target.placed && target.kind==Object::OriginalTheatre75;
    if (role==CourierRole::FireInspector)
        return target.placed && fire_eligible(target.kind,profile,rule_version);
    return courier_can_target(role,target);
}

BuildingFootprint building_footprint(RulesProfile profile,std::uint32_t rule_version,Object kind) {
    if(kind==Object::OriginalSaltMine37) {
        if(!salt_spices_meals_enabled(profile,rule_version))throw std::invalid_argument("Salt Mine requires Rule40");
        return {2,2};
    }
    if(kind==Object::OriginalMill53 || kind==Object::OriginalFoodShop66) {
        if(!food_processing_enabled(profile,rule_version))throw std::invalid_argument("Mill/FoodShop require explicit Rule34");
        return kind==Object::OriginalMill53 ? BuildingFootprint{5,5}:BuildingFootprint{2,2};
    }
    if (kind==Object::OriginalHuntersTent) {
        if (!playable_hunting_enabled(profile,rule_version)) throw std::invalid_argument("Hunters Tent requires explicit Rule29");
        return {2,2};
    }
    if (kind==Object::OriginalFishingQuay) {
        if (!playable_fishing_enabled(profile,rule_version)) throw std::invalid_argument("Fishing Quay requires explicit Rule28");
        return {2,2};
    }
    if (kind==Object::OriginalIrrigationPump) {
        if (!original_irrigation_enabled(profile,rule_version))
            throw std::invalid_argument("Irrigation Pump requires explicit Rule26");
        return {2,2};
    }
    if (kind==Object::OriginalTheatre75) {
        if (!original_music_venues_enabled(profile,rule_version)) throw std::invalid_argument("Theatre75 requires Rule22 or explicit Rule23");
        return {4,4};
    }
    if (original_production_enabled(profile,rule_version)) {
        if (kind==Object::OriginalElitePlot) return {2,2};
        if (kind==Object::OriginalEliteHouse) return {4,4};
        if (kind==Object::OriginalBronzeSmelter39) return {3,3};
        if (original_industry_source(kind)) return {2,2};
        if (original_industry_plant(kind)) return {1,1};
        if (kind==Object::OriginalAcrobatSchool212 || kind==Object::OriginalDramaSchool213) return {3,3};
        if (kind==Object::OriginalMusicSchool211) return {2,2};
        if (kind==Object::OriginalConfucianAcademy219) return {3,3};
        if (kind==Object::OriginalDaoistShrine215 || kind==Object::OriginalBuddhistShrine217) return {2,2};
    }
    if(kind==Object::OriginalRiceField || kind==Object::OriginalCabbageField || kind==Object::OriginalSoybeanField) {
        if(!original_agriculture_family_enabled(profile,rule_version)) throw std::invalid_argument("new crops require Agriculture Rule24");
        return {1,1};
    }
    if (kind==Object::OriginalWaterWell72 && original_production_enabled(profile,rule_version)) return {2,2};
    if (kind==Object::OriginalAncestorShrine214 && original_production_enabled(profile,rule_version)) return {2,2};
    if (kind==Object::ServicePost && original_production_enabled(profile,rule_version)) return {2,2};
    if (kind==Object::OriginalHempFarm && original_production_enabled(profile,rule_version)) return {2,2};
    if (kind==Object::OriginalFoodFarm && original_production_enabled(profile,rule_version)) return {3,3};
    if (kind==Object::OriginalInfluenceSource) {
        if (!original_influence_enabled(profile,rule_version))
            throw std::invalid_argument("original influence geometry requires City-v16 rule 8");
        return {2,2};
    }
    if (profile==RulesProfile::CityV16 && rule_version>=2 &&
        (kind==Object::Well || kind==Object::HealthPost)) return {2,2};
    if (scalable(profile) &&
        (kind==Object::ClaySource || kind==Object::Pottery || kind==Object::Warehouse ||
         kind==Object::Household)) return {2,2};
    return {1,1};
}

std::vector<Cell> building_footprint_cells(RulesProfile profile,std::uint32_t rule_version,Object kind,Cell origin) {
    const auto footprint=building_footprint(profile,rule_version,kind);
    std::vector<Cell> cells;
    cells.reserve(static_cast<std::size_t>(footprint.width*footprint.height));
    for (int y=0;y<footprint.height;++y)
        for (int x=0;x<footprint.width;++x)
            cells.push_back({origin.x+x,origin.y+y});
    return cells;
}

Cell building_front_cell(RulesProfile profile,std::uint32_t rule_version,Object kind,Cell origin) {
    const auto footprint=building_footprint(profile,rule_version,kind);
    return {origin.x+footprint.width-1,origin.y+footprint.height-1};
}

bool building_footprint_contains(RulesProfile profile,std::uint32_t rule_version,Object kind,Cell origin,Cell cell) {
    const auto footprint=building_footprint(profile,rule_version,kind);
    return cell.x>=origin.x && cell.y>=origin.y &&
        cell.x<origin.x+footprint.width && cell.y<origin.y+footprint.height;
}

const char* courier_phase_name(CourierPhase phase) {
    switch (phase) {
    case CourierPhase::IdleAtWorkshop: return "At workshop";
    case CourierPhase::ToWarehouse: return "To warehouse";
    case CourierPhase::Returning: return "Returning";
    }
    return "Unknown";
}
const char* delivery_phase_name(CourierPhase phase) {
    switch (phase) {
    case CourierPhase::IdleAtWorkshop: return "Idle at source";
    case CourierPhase::ToWarehouse: return "Delivering";
    case CourierPhase::Returning: return "Returning";
    }
    return "Unknown";
}
const char* courier_dispatch_status_name(CourierDispatchStatus status) {
    switch (status) {
    case CourierDispatchStatus::Ready: return "Ready";
    case CourierDispatchStatus::NoStock: return "No stock";
    case CourierDispatchStatus::NoRoad: return "No road connection";
    case CourierDispatchStatus::TargetFull: return "Target buffer full";
    case CourierDispatchStatus::NoTarget: return "No target building";
    case CourierDispatchStatus::NoQualifiedFood: return "No raw Food meeting House quality needs";
    case CourierDispatchStatus::AlreadyMoving: return "Already moving";
    case CourierDispatchStatus::WaitingForRoadRevision: return "Waiting for road revision";
    case CourierDispatchStatus::Unstaffed: return "Building unstaffed";
    case CourierDispatchStatus::OperationPaused: return "Operation paused";
    case CourierDispatchStatus::Disabled: return "Disabled";
    case CourierDispatchStatus::OnFire: return "On fire - operation suspended";
    }
    return "Unknown";
}

const char* workforce_priority_name(WorkforcePriority priority) {
    switch (priority) {
    case WorkforcePriority::High: return "High";
    case WorkforcePriority::Normal: return "Normal";
    case WorkforcePriority::Low: return "Low";
    }
    return "Invalid";
}

Command demolish_building(BuildingId id) {
    Command command{CommandType::DemolishBuilding};
    command.building_id=id;
    return command;
}

Command set_building_operation(BuildingId id,bool enabled) {
    Command command{CommandType::SetBuildingOperation};
    command.building_id=id;
    command.operating_enabled=enabled;
    return command;
}

Command set_building_workforce_priority(BuildingId id,WorkforcePriority priority) {
    Command command{CommandType::SetBuildingWorkforcePriority};
    command.building_id=id;
    command.workforce_priority=priority;
    return command;
}
const char* rules_profile_name(RulesProfile profile) {
    switch (profile) {
    case RulesProfile::LogisticsV1: return profile_name;
    case RulesProfile::ProductionV2: return production_profile_name;
    case RulesProfile::HouseholdV3: return household_profile_name;
    case RulesProfile::SettlementV4: return settlement_profile_name;
    case RulesProfile::IndustryV5: return industry_profile_name;
    case RulesProfile::CityV6: return city_profile_name;
    case RulesProfile::CityV7: return city_v7_profile_name;
    case RulesProfile::CityV8: return city_v8_profile_name;
    case RulesProfile::CityV9: return city_v9_profile_name;
    case RulesProfile::CityV10: return city_v10_profile_name;
    case RulesProfile::CityV11: return city_v11_profile_name;
    case RulesProfile::CityV12: return city_v12_profile_name;
    case RulesProfile::CityV13: return city_v13_profile_name;
    case RulesProfile::CityV14: return city_v14_profile_name;
    case RulesProfile::CityV15: return city_v15_profile_name;
    case RulesProfile::CityV16: return city_v16_profile_name;
    }
    return "unknown";
}

std::uint32_t current_rule_version(RulesProfile profile) {
    // Keep new games on v3 until the native v4 replanning acceptance is complete.
    // Explicit v4 restores and confirmed copy upgrades remain supported.
    if (profile==RulesProfile::CityV11) return 3;
    if (profile==RulesProfile::CityV16) return 4;
    return profile==RulesProfile::ProductionV2 ? 2U:1U;
}

bool rule_version_supported(RulesProfile profile,std::uint32_t version) {
    if(source_cell_ramps_enabled(profile,version)||(profile==RulesProfile::CityV16&&version==kAuthoredLandTradeRuleVersion))return true;
    if (profile==RulesProfile::ProductionV2) return version==2;
    if (profile==RulesProfile::CityV11) return version>=1 && version<=4;
    if (profile==RulesProfile::CityV16) return (version>=1 && version<=16) ||
        version==kOriginalDeadlineServiceDispatchRuleVersion || version==kOriginalDeadlineFoodDispatchRuleVersion ||
        version==kOriginalSafeDemolitionRuleVersion || original_music_venues_enabled(profile,version) || original_agriculture_family_enabled(profile,version);
    if (fire_profile(profile)) return version==1;
    return version==1;
}

const ProfileRules& profile_rules(RulesProfile profile,std::uint32_t version) {
    static constexpr ProfileRules legacy{};
    static constexpr ProfileRules production_v2{2,Rules::clay_ticks,
        Rules::pottery_recipe_ticks,Rules::farm_ticks,Rules::edge_ticks,0};
    static constexpr ProfileRules city_v11_v2{2,32,64,32,5,800};
    static constexpr ProfileRules city_v11_v3{3,32,64,32,5,800};
    static constexpr ProfileRules city_v11_v4{4,32,64,32,5,800};
    if (!rule_version_supported(profile,version))
        throw std::invalid_argument("unsupported sandbox rule version");
    if (profile==RulesProfile::ProductionV2) return production_v2;
    if (profile==RulesProfile::CityV11 && version==2) return city_v11_v2;
    if (profile==RulesProfile::CityV11 && version==3) return city_v11_v3;
    if (profile==RulesProfile::CityV11 && version==4) return city_v11_v4;
    static constexpr ProfileRules city_v16_v2{2,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==2) return city_v16_v2;
    static constexpr ProfileRules city_v16_v3{3,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==3) return city_v16_v3;
    static constexpr ProfileRules city_v16_v4{4,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==4) return city_v16_v4;
    static constexpr ProfileRules city_v16_v6{6,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==6) return city_v16_v6;
    static constexpr ProfileRules city_v16_v20{20,32,64,32,5,800};
    if(source_cell_ramps_enabled(profile,version))return city_v16_v20;
    static constexpr ProfileRules city_v16_v21{21,32,64,32,5,800};
    if(profile==RulesProfile::CityV16&&version==kAuthoredLandTradeRuleVersion)return city_v16_v21;
    static constexpr ProfileRules city_v16_v7{7,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==7) return city_v16_v7;
    static constexpr ProfileRules city_v16_v8{8,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==8) return city_v16_v8;
    static constexpr ProfileRules city_v16_v9{9,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==9) return city_v16_v9;
    static constexpr ProfileRules city_v16_v10{10,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==kOriginalProductionRuleVersion) return city_v16_v10;
    static constexpr ProfileRules city_v16_v11{11,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==kOriginalFireProtectionRuleVersion) return city_v16_v11;
    static constexpr ProfileRules city_v16_v12{12,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v13{13,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v14{14,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v15{15,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v16{16,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v17{17,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v18{18,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v19{19,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v22{22,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v23{23,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v24{24,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v25{25,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v26{26,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v27{27,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v28{28,32,64,32,5,800};
    static constexpr ProfileRules city_v16_v42{42,32,64,32,5,800};
    if(hemp_reconfiguration_enabled(profile,version))return city_v16_v42;
    static constexpr ProfileRules city_v16_v41{41,32,64,32,5,800};
    if(advanced_food_logistics_enabled(profile,version))return city_v16_v41;
    static constexpr ProfileRules city_v16_v40{40,32,64,32,5,800};
    if(salt_spices_meals_enabled(profile,version))return city_v16_v40;
    static constexpr ProfileRules city_v16_v39{39,32,64,32,5,800};
    if (complete_agriculture_reconfiguration_enabled(profile,version)) return city_v16_v39;
    static constexpr ProfileRules city_v16_v38{38,32,64,32,5,800};
    if (quality_aware_food_dispatch_enabled(profile,version)) return city_v16_v38;
    static constexpr ProfileRules city_v16_v37{37,32,64,32,5,800};
    if (irrigated_harvest_enabled(profile,version)) return city_v16_v37;
    static constexpr ProfileRules city_v16_v36{36,32,64,32,5,800};
    if (agriculture_reconfiguration_enabled(profile,version)) return city_v16_v36;
    static constexpr ProfileRules city_v16_v35{35,32,64,32,5,800};
    if (food_warehouses_enabled(profile,version)) return city_v16_v35;
    static constexpr ProfileRules city_v16_v34{34,32,64,32,5,800};
    if (food_processing_enabled(profile,version)) return city_v16_v34;
    static constexpr ProfileRules city_v16_v33{33,32,64,32,5,800};
    if (irrigation_productivity_enabled(profile,version)) return city_v16_v33;
    static constexpr ProfileRules city_v16_v32{32,32,64,32,5,800};
    if (seasonal_agriculture_enabled(profile,version)) return city_v16_v32;
    static constexpr ProfileRules city_v16_v31{31,32,64,32,5,800};
    if (physical_food_growers_enabled(profile,version)) return city_v16_v31;
    static constexpr ProfileRules city_v16_v30{30,32,64,32,5,800};
    if (multi_field_agriculture_enabled(profile,version)) return city_v16_v30;
    static constexpr ProfileRules city_v16_v29{29,32,64,32,5,800};
    if (playable_hunting_enabled(profile,version)) return city_v16_v29;
    if (playable_fishing_enabled(profile,version)) return city_v16_v28;
    if (playable_agriculture_enabled(profile,version)) return city_v16_v27;
    if (original_irrigation_enabled(profile,version)) return city_v16_v26;
    if (original_plantations_enabled(profile,version)) return city_v16_v25;
    if (original_agriculture_enabled(profile,version)) return city_v16_v24;
    if (original_venue_house_service_enabled(profile,version)) return city_v16_v23;
    if (original_music_venues_enabled(profile,version)) return city_v16_v22;
    if (original_safe_demolition_enabled(profile,version)) return city_v16_v19;
    if (original_deadline_food_dispatch_enabled(profile,version)) return city_v16_v18;
    if (original_deadline_service_dispatch_enabled(profile,version)) return city_v16_v17;
    if (original_deadline_fire_dispatch_enabled(profile,version)) return city_v16_v16;
    if (original_inspector_coordination_enabled(profile,version)) return city_v16_v15;
    if (original_cardinal_water_enabled(profile,version)) return city_v16_v14;
    if (original_market_logistics_enabled(profile,version)) return city_v16_v13;
    if (original_sustainable_economy_enabled(profile,version)) return city_v16_v12;
    static constexpr ProfileRules city_v16_v5{5,32,64,32,5,800};
    if (profile==RulesProfile::CityV16 && version==5) return city_v16_v5;
    static constexpr ProfileRules city_v12{1,32,64,32,5,800};
    if (fire_profile(profile)) return city_v12;
    return legacy;
}

World::World(int width,int height,std::vector<std::uint8_t> buildable,RulesProfile profile,
             std::uint32_t rule_version)
    : World(width,height,std::move(buildable),profile,rule_version,{}) {}
World::World(int width,int height,std::vector<std::uint8_t> buildable,RulesProfile profile,
             std::uint32_t rule_version,std::shared_ptr<const MapPermissions> permissions,
             bool original_development,std::shared_ptr<const original::OriginalRulesModel> model,
             std::shared_ptr<const OriginalTerrainFacts> terrain,std::shared_ptr<const LandTradeBoundaryFacts> trade_boundary)
    : width_(width),height_(height),profile_(profile),
      rule_version_(rule_version==0 ? current_rule_version(profile):rule_version),
      buildable_(std::move(buildable)),permissions_(std::move(permissions)),
      original_rules_model_(std::move(model)),original_terrain_facts_(std::move(terrain)) {
    land_trade_boundary_=std::move(trade_boundary);
    if (width<=0 || height<=0 || width>512 || height>512 ||
        buildable_.size()!=static_cast<std::size_t>(width)*static_cast<std::size_t>(height))
        throw std::invalid_argument("invalid bounded sandbox grid");
    if (profile!=RulesProfile::LogisticsV1 && profile!=RulesProfile::ProductionV2 &&
        profile!=RulesProfile::HouseholdV3 && profile!=RulesProfile::SettlementV4 &&
        profile!=RulesProfile::IndustryV5 && profile!=RulesProfile::CityV6 &&
        profile!=RulesProfile::CityV7 && profile!=RulesProfile::CityV8 &&
        profile!=RulesProfile::CityV9 && profile!=RulesProfile::CityV10 &&
        profile!=RulesProfile::CityV11 && profile!=RulesProfile::CityV12 &&
        profile!=RulesProfile::CityV13 && profile!=RulesProfile::CityV14 &&
        profile!=RulesProfile::CityV15 && profile!=RulesProfile::CityV16)
        throw std::invalid_argument("unknown sandbox rules profile");
    (void)profile_rules(profile_,rule_version_);
    if (original_economy_enabled() && !original_development)
        throw std::invalid_argument("City-v16 rule 7 runtime is not ready; use the explicit infrastructure-only development factory");
    if((authored_land_trade_enabled()||salt_spices_meals_enabled()) ? (!land_trade_boundary_||!original_rules_model_||land_trade_boundary_->width()!=width||land_trade_boundary_->height()!=height):bool(land_trade_boundary_))
        throw std::invalid_argument("land trade requires its explicit model/source-bound factory");
    if (!original_economy_enabled() && !authored_land_trade_enabled() && original_rules_model_)
        throw std::invalid_argument("original rules model requires City-v16 rule 7");
    if (original_cardinal_water_enabled() ? (!original_terrain_facts_ || width!=OriginalTerrainFacts::width ||
            height!=OriginalTerrainFacts::height):bool(original_terrain_facts_))
        throw std::invalid_argument("original terrain facts require exact Rule14 and a complete 228x228 source grid");
    if (original_influence_enabled() && (!original_rules_model_ || width>228 || height>228))
        throw std::invalid_argument("original influence development requires a bound model and grid within 228");
    if (permissions_) {
        const bool valid_pair=profile_==RulesProfile::CityV16 &&
            ((rule_version_==3 && permissions_->policy_version()==kMapPermissionsPolicyVersion) ||
             (rule_version_==4 && permissions_->policy_version()==kOriginalRoadsMapPermissionsPolicyVersion) ||
             (bridges_supported() && permissions_->policy_version()==kBridgesMapPermissionsPolicyVersion));
        if (!valid_pair)
            throw std::invalid_argument("map permissions require City-v16 rule 3/policy 1, rule 4/policy 2 or rule 5/policy 3");
    } else if (profile_==RulesProfile::CityV16 && rule_version_>=4) {
        throw std::invalid_argument(rule_version_==5?"City-v16 rule 5 requires complete policy-3 map permissions":
            "City-v16 rule 4 requires complete policy-2 map permissions");
    } else if (profile_==RulesProfile::CityV16 && rule_version_==3)
        permissions_=authored_simple_permissions(width_,height_,buildable_);
    if(ramps_supported())ramp_index_.assign(buildable_.size(),0);
    if(source_cell_ramps_supported())source_cell_ramp_index_.assign(buildable_.size(),0);
    if (original_economy_enabled()) {
        original_economy_.emplace();
        if (original_rules_model_)
            original_economy_->model_source=original_model_source(*original_rules_model_);
    }
    if (original_influence_enabled()) original_influence_.emplace();
    if (original_goods_enabled()) original_goods_.emplace();
    if (original_production_enabled()) original_production_.emplace();
    if (original_agriculture_enabled()) {
        if(!original_terrain_facts_->fertility_complete()) throw std::invalid_argument("Agriculture requires complete source-bound fertility");
        if (food_processing_enabled()) {processed_food_.emplace();food_processing_.emplace();hunting_.emplace();fishing_.emplace();}
        else if (playable_hunting_enabled()) {hunting_food_.emplace();hunting_.emplace();fishing_.emplace();}
        else if (playable_fishing_enabled()) {fishing_food_.emplace();fishing_.emplace();}
        else agriculture_.emplace();
    }
    if(food_warehouses_enabled()) food_warehouses_.emplace();
    if(advanced_food_logistics_enabled())advanced_food_logistics_.emplace();
    if(hemp_reconfiguration_enabled())hemp_reconfiguration_.emplace();
    if(agriculture_reconfiguration_enabled()) agriculture_reconfiguration_.emplace();
    if(multi_field_agriculture_enabled()) multi_field_agriculture_.emplace();
    if(physical_food_growers_enabled()) physical_food_growers_.emplace();
    if(seasonal_agriculture_enabled()) seasonal_agriculture_.emplace();
    if(irrigation_productivity_enabled()) irrigation_productivity_.emplace();
    if(original_plantations_enabled()) plantations_.emplace();
    if(irrigation_enabled()) {
        if (!original_terrain_facts_->irrigation_complete())
            throw std::invalid_argument("Irrigation requires complete source-bound terrain and boundary facts");
        validate_irrigation_model();irrigation_.emplace();
    }
    if(salt_spices_meals_enabled()) {
        if(!original_rules_model_->supports_building(original::ModelBuilding::SaltMine)||
           original_rules_model_->building_value(original::ModelBuilding::SaltMine,original::BuildingField::Cost)<=0||
           original_rules_model_->building_value(original::ModelBuilding::SaltMine,original::BuildingField::Employees)<=0||
           original_rules_model_->building_value(original::ModelBuilding::SaltMine,original::BuildingField::Employees)>INT16_MAX||
           land_trade_boundary_->source_map_sha256()!=original_terrain_facts_->source_map_sha256())
            throw std::invalid_argument("Rule40 requires independently prepared Salt Mine and exact map-bound gateway geometry");
        salt_spices_meals_.emplace();salt_spices_meals_->model_source=original_model_source(*original_rules_model_);
        salt_spices_meals_->source_map_sha256=original_terrain_facts_->source_map_sha256();
    }
    if(authored_land_trade_enabled()) {land_trade_.emplace();land_trade_->model_source=original_model_source(*original_rules_model_);land_trade_->source_map_sha256=land_trade_boundary_->source_map_sha256();}
    treasury_=city_profile(profile) ? starting_treasury_for(profile,rule_version_):0;
    objects_.assign(buildable_.size(),Object::Empty);
    owners_.assign(buildable_.size(),0);
    if(bridges_supported()) {bridge_index_.assign(buildable_.size(),0);bridge_bank_index_.assign(buildable_.size(),0);}
    if (scalable(profile_)) {
        next_courier_id_=1;
        return;
    }
    buildings_.resize(max_buildings);
    couriers_.resize(max_couriers);
    buildings_[0].id=BuildingId::ClaySource;
    buildings_[1].id=BuildingId::Pottery;
    buildings_[2].id=BuildingId::Warehouse;
    buildings_[3].id=BuildingId::Household;
    for (std::size_t i=4;i<buildings_.size();++i)
        buildings_[i].id=static_cast<BuildingId>(i+1);
    couriers_[0].id=CourierId::Clay;
    couriers_[0].role=CourierRole::Clay;
    couriers_[0].owner=BuildingId::ClaySource;
    couriers_[0].target=BuildingId::Pottery;
    couriers_[0].good=Good::Clay;
    couriers_[1].id=CourierId::Pottery;
    couriers_[1].role=CourierRole::Pottery;
    couriers_[1].owner=BuildingId::Pottery;
    couriers_[1].target=BuildingId::Warehouse;
    couriers_[1].good=Good::Pottery;
    couriers_[2].id=CourierId::Household;
    couriers_[2].role=CourierRole::Household;
    couriers_[2].owner=BuildingId::Warehouse;
    couriers_[2].target=BuildingId::Household;
    couriers_[2].good=Good::Pottery;
    for (std::size_t i=3;i<couriers_.size();++i) {
        couriers_[i].id=static_cast<CourierId>(i+1);
        couriers_[i].owner=static_cast<BuildingId>(i+5);
    }
    couriers_[5].role=CourierRole::Food;
    couriers_[5].owner=BuildingId::Farm;
    couriers_[5].target=BuildingId::Household;
    couriers_[5].good=Good::Food;
    couriers_[6].role=CourierRole::Service;
    couriers_[6].owner=BuildingId::ServicePost;
    couriers_[6].target=BuildingId::Household;
    couriers_[6].good=Good::Goods;
}
World::World(std::shared_ptr<const MapPermissions> permissions,RulesProfile profile,
             std::uint32_t version)
    : World(permissions ? permissions->width():0,permissions ? permissions->height():0,
            permissions ? permissions->building_mask():std::vector<std::uint8_t>{},profile,version,
            permissions) {}

World World::create_original_economy_development(std::shared_ptr<const MapPermissions> permissions,
    std::shared_ptr<const original::OriginalRulesModel> model) {
    if (!permissions || permissions->policy_version()!=kBridgesMapPermissionsPolicyVersion)
        throw std::invalid_argument("City-v16 rule 7 development requires complete policy-3 map permissions");
    return World(permissions->width(),permissions->height(),permissions->building_mask(),
        RulesProfile::CityV16,kOriginalEconomyRuleVersion,permissions,true,std::move(model));
}

void World::validate_original_economy_snapshot(const WorldSnapshot& s) {
    if (simulation::original_production_enabled(s.profile,s.rule_version)) {
        validate_original_production_snapshot(s);
        return;
    }
    if (s.original_production)
        throw std::invalid_argument("original production authority requires City-v16 rule10");
    validate_original_goods_snapshot(s);
    const bool influence=simulation::original_influence_enabled(s.profile,s.rule_version);
    if (!influence && s.original_influence)
        throw std::invalid_argument("original influence authority requires City-v16 rule 8");
    if (!simulation::original_economy_enabled(s.profile,s.rule_version)) {
        if (s.original_economy)
            throw std::invalid_argument("original economy authority requires City-v16 rule 7 or 8");
        for (const auto& b:s.buildings) if (b.kind==Object::OriginalInfluenceSource)
            throw std::invalid_argument("original influence object requires City-v16 rule 8");
        return;
    }
    if (!s.original_economy)
        throw std::invalid_argument("original development requires original economy authority");
    const auto& original_state=*s.original_economy;
    if (original_state.model_source) validate_original_model_source(*original_state.model_source);
    if (influence && (!original_state.model_source || !s.original_influence))
        throw std::invalid_argument("original influence requires bound model and explicit source authority");
    if (s.ticks>original::scheduler_max_tick || s.workshop || s.warehouse || s.total_produced ||
        s.clay_extracted_total || s.pottery_completed_total || s.workshop_stock ||
        s.production_progress || s.courier_cargo || s.warehouse_stock ||
        s.phase!=CourierPhase::IdleAtWorkshop || !s.path.empty() || s.path_vertex ||
        s.edge_progress || !s.couriers.empty() || s.next_household_id!=first_household_id ||
        s.next_production_id!=8 || s.next_courier_id!=1 ||
        s.last_dispatched_household || s.last_dispatched_food_household ||
        s.last_dispatched_service_household || s.food_produced_total ||
        s.taxes_collected_total || s.maintenance_spent_total || s.treasury<0 ||
        s.construction_spent_total>static_cast<std::uint64_t>(starting_treasury_for(s.profile,s.rule_version)) ||
        s.demolition_history!=DemolitionHistory{})
        throw std::invalid_argument("original development cannot restore active economy or invalid clock authority");
    if (original_state.houses.size()>Rules::city_v10_household_limit)
        throw std::invalid_argument("original house limit exceeded");
    std::size_t house_index=0;
    for (std::size_t i=0;i<s.buildings.size();++i) {
        const auto& building=s.buildings[i];
        if (static_cast<std::uint32_t>(building.id)==0 ||
            (i && !(s.buildings[i-1].id<building.id)))
            throw std::invalid_argument("invalid original building identity");
        if (influence && building.kind==Object::OriginalInfluenceSource) continue;
        if (building.kind!=Object::Household || house_index>=original_state.houses.size())
            throw std::invalid_argument("original house references must match every vacant container");
        const auto& record=original_state.houses[house_index++];
        BuildingSnapshot vacant{building.id,Object::Household,building.cell,true};
        vacant.placed_tick=building.placed_tick;
        if (building.placed_tick>s.ticks || building!=vacant || record!=OriginalHouseState{building.id})
            throw std::invalid_argument("original development restores only vacant zero-state house containers");
    }
    if (house_index!=original_state.houses.size())
        throw std::invalid_argument("orphan original house reference");
}

World World::restore_original_economy_development(const WorldSnapshot& snapshot,
    std::shared_ptr<const MapPermissions> permissions,
    std::shared_ptr<const original::OriginalRulesModel> model) {
    if (snapshot.profile!=RulesProfile::CityV16 || snapshot.rule_version!=7 ||
        !permissions || permissions->policy_version()!=kBridgesMapPermissionsPolicyVersion)
        throw std::invalid_argument("original development restore requires rule 7 and complete policy-3 permissions");
    return restore_impl(snapshot,{},std::move(permissions),true,std::move(model));
}

bool World::in_bounds(Cell cell) const {
    return cell.x>=0 && cell.y>=0 && cell.x<width_ && cell.y<height_;
}
std::size_t World::index(Cell cell) const {
    return static_cast<std::size_t>(cell.y)*static_cast<std::size_t>(width_)+
           static_cast<std::size_t>(cell.x);
}
bool World::buildable(Cell cell) const { return in_bounds(cell) && buildable_[index(cell)]!=0; }
bool World::road_buildable(Cell cell) const {
    return permissions_ ? permissions_->road_allowed(cell):buildable(cell);
}
bool World::fixed_passage(Cell cell) const {
    return permissions_ && permissions_->fixed_passage(cell);
}
bool World::original_road(Cell cell) const {
    return permissions_ && permissions_->original_road(cell);
}
bool World::road_cell(Cell cell) const {
    return object_at(cell)==Object::Road || original_road(cell);
}
bool World::transport_cell(Cell cell) const {
    return road_cell(cell) || fixed_passage(cell) || bridge_at(cell);
}
TransportCellSource World::transport_source(Cell cell) const {
    if (object_at(cell)==Object::Road) return TransportCellSource::SandboxRoad;
    if (original_road(cell)) return TransportCellSource::OriginalMapRoad;
    if (fixed_passage(cell)) return TransportCellSource::FixedGatePassage;
    if (bridge_at(cell)) return TransportCellSource::SandboxBridge;
    return TransportCellSource::None;
}
const char* transport_cell_source_name(TransportCellSource source) {
    switch (source) {
    case TransportCellSource::None:return "None";
    case TransportCellSource::SandboxRoad:return "Sandbox road";
    case TransportCellSource::OriginalMapRoad:return "Original map road";
    case TransportCellSource::FixedGatePassage:return "Fixed gate passage";
    case TransportCellSource::SandboxBridge:return "Sandbox bridge";
    }
    return "Unknown";
}
bool World::permission_edge_allowed(Cell from,Cell to) const {
    if (!permissions_) return true;
    // An opening may hold a building, but it is never a direct entrance from
    // inside the fixed passage. Building entrances remain normal roads.
    if ((fixed_passage(from) && !transport_cell(to)) ||
        (fixed_passage(to) && !transport_cell(from))) return false;
    return transport_edge_blocker(from,to)==BuildBlocker::None;
}
bool World::transport_edge_allowed(Cell from,Cell to) const {
    return in_bounds(from) && in_bounds(to) &&
        std::abs(from.x-to.x)+std::abs(from.y-to.y)==1 &&
        transport_cell(from) && transport_cell(to) && permission_edge_allowed(from,to);
}

Object World::object_at(Cell cell) const {
    return in_bounds(cell) ? objects_[index(cell)] : Object::Empty;
}
std::optional<BuildingId> World::building_owner_at(Cell cell) const {
    if (!in_bounds(cell)) return std::nullopt;
    const auto owner=owners_[index(cell)];
    if (owner==0) return std::nullopt;
    return static_cast<BuildingId>(owner);
}
const BuildingState& World::building(BuildingId id) const {
    const auto found=std::lower_bound(buildings_.begin(),buildings_.end(),id,
        [](const BuildingState& value,BuildingId key) { return value.id<key; });
    if (found==buildings_.end() || found->id!=id) throw std::out_of_range("invalid building ID");
    return *found;
}
BuildingState& World::mutable_building(BuildingId id) {
    const auto found=std::lower_bound(buildings_.begin(),buildings_.end(),id,
        [](const BuildingState& value,BuildingId key) { return value.id<key; });
    if (found==buildings_.end() || found->id!=id) throw std::out_of_range("invalid building ID");
    return *found;
}
const CourierState& World::courier(CourierId id) const {
    const auto found=std::lower_bound(couriers_.begin(),couriers_.end(),id,
        [](const CourierState& value,CourierId key) { return value.id<key; });
    if (found==couriers_.end() || found->id!=id) throw std::out_of_range("invalid courier ID");
    return *found;
}
CourierState& World::mutable_courier(CourierId id) {
    const auto found=std::lower_bound(couriers_.begin(),couriers_.end(),id,
        [](const CourierState& value,CourierId key) { return value.id<key; });
    if (found==couriers_.end() || found->id!=id) throw std::out_of_range("invalid courier ID");
    return *found;
}

std::int64_t World::construction_cost(CommandType type) const {
    if (!city_profile(profile_)) return 0;
    switch (type) {
    case CommandType::PlaceOriginalSaltMine:
        return salt_spices_meals_enabled() ? original_rules_model_->building_value(original::ModelBuilding::SaltMine,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalMill:
    case CommandType::PlaceOriginalFoodShop:
        return food_processing_enabled() ? original_rules_model_->building_value(type==CommandType::PlaceOriginalMill ? original::ModelBuilding::Mill:original::ModelBuilding::FoodShop,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalHuntersTent:
        return playable_hunting_enabled() ? original_rules_model_->building_value(original::ModelBuilding::HuntersTent,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalFishingQuay:
        return playable_fishing_enabled() ? original_rules_model_->building_value(original::ModelBuilding::FishingQuay,original::BuildingField::Cost):0;
    case CommandType::PlaceIrrigationDitch:
    case CommandType::PlaceIrrigationPump:
        return irrigation_enabled() ? original_rules_model_->building_value(
            type==CommandType::PlaceIrrigationDitch ? original::ModelBuilding::IrrigationDitch:
                original::ModelBuilding::IrrigationPump,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalLoggingShed:
    case CommandType::PlaceOriginalBronzeSmelter:
    case CommandType::PlaceOriginalBronzewareMaker:
    case CommandType::PlaceOriginalLacquerwareMaker:
    case CommandType::PlaceOriginalPaperMaker:
    case CommandType::PlaceOriginalWeaver:
    case CommandType::PlaceOriginalTeaCuringShed:
    case CommandType::PlaceOriginalLacquerRefinery:
    case CommandType::PlaceOriginalSilkwormShed:
    case CommandType::PlaceOriginalTeaBush:
    case CommandType::PlaceOriginalLacquerTree:
    case CommandType::PlaceOriginalMulberryTree:
        return original_production_enabled() ? original_rules_model_->building_value(
            *original_industry_model(*placed_object(type)),original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalTheatre:
        return original_music_venues_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::TheatrePavilion,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalMusicSchool:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::MusicSchool,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalAcrobatSchool:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::AcrobatSchool,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalDramaSchool:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::DramaSchool,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalDaoistShrine:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::DaoistShrine,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalBuddhistShrine:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::BuddhistShrine,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalConfucianAcademy:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::ConfucianAcademy,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalWaterWell:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::Well,original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalAncestorShrine:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::AncestralShrine,original::BuildingField::Cost):0;
    case CommandType::PlaceRamp:return ramps_supported()?ramp_cost:0;
    case CommandType::PlaceSourceCellRamp:return source_cell_ramps_supported()?source_cell_ramp_cost:0;
    case CommandType::RemoveRamp:
    case CommandType::PlaceBridge: // Variable span price lives only in validate_bridge().span.paid_cost.
    case CommandType::ConfigureSupplementImport:
    case CommandType::ImportSpices:
    case CommandType::RemoveBridge:
        return 0;
    case CommandType::PlaceOriginalHempFarm:
    case CommandType::PlaceOriginalHempField:
        return original_production_enabled() ? original_rules_model_->building_value(
            type==CommandType::PlaceOriginalHempFarm ? original::ModelBuilding::HempFarm:original::ModelBuilding::HempField,
            original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalRiceField:
    case CommandType::PlaceOriginalCabbageField:
    case CommandType::PlaceOriginalSoybeanField:
        return original_agriculture_enabled() ? original_rules_model_->building_value(
            type==CommandType::PlaceOriginalRiceField ? original::ModelBuilding::RiceField:
            type==CommandType::PlaceOriginalCabbageField ? original::ModelBuilding::CabbageField:original::ModelBuilding::SoybeanField,
            original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalFoodFarm:
    case CommandType::PlaceOriginalWheatField:
    case CommandType::PlaceOriginalMilletField:
        return original_production_enabled() ? original_rules_model_->building_value(
            type==CommandType::PlaceOriginalFoodFarm ? original::ModelBuilding::Farmhouse:
            type==CommandType::PlaceOriginalWheatField ? original::ModelBuilding::WheatField:original::ModelBuilding::MilletField,
            original::BuildingField::Cost):0;
    case CommandType::PlaceOriginalInfluenceSource:
        return original_influence_enabled() ? original_influence_source_cost:0;
    case CommandType::PlaceRoad: return Rules::road_cost;
    case CommandType::PlaceClaySource: return Rules::clay_source_cost;
    case CommandType::PlacePottery: return Rules::pottery_cost;
    case CommandType::PlaceWarehouse: return Rules::warehouse_cost;
    case CommandType::PlaceOriginalElitePlot: return original_production_enabled() ? Rules::household_cost:0;
    case CommandType::PlaceHousehold: return Rules::household_cost;
    case CommandType::PlaceFarm: return food_profile(profile_) ? Rules::farm_cost:0;
    case CommandType::PlaceServicePost:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::AcupuncturistsClinic,original::BuildingField::Cost):
            service_profile(profile_) ? Rules::service_post_cost:0;
    case CommandType::PlaceMarket:
        return market_profile(profile_) ? Rules::market_cost:0;
    case CommandType::PlaceFireWatch:
        return fire_profile(profile_) ? Rules::fire_watch_cost:0;
    case CommandType::PlaceWell:
        return water_profile(profile_) ? Rules::well_cost:0;
    case CommandType::PlaceHealthPost:
        return original_production_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::HerbalistsStall,original::BuildingField::Cost):
            health_profile(profile_) ? Rules::health_post_cost:0;
    case CommandType::PlaceWorkshop:
    case CommandType::RemoveIrrigationDitch:
    case CommandType::RemoveRoad:
    case CommandType::SetBuildingOperation:
    case CommandType::SetBuildingWorkforcePriority:
    case CommandType::BeginAgricultureDrain:
    case CommandType::SetWarehouseFoodRoute:
    case CommandType::SetShopMealRoute:
    case CommandType::SetMillRecipe: return 0;
    case CommandType::ConfigureLandTrade: return authored_land_trade_enabled()?land_trade_license_cost:0;
    case CommandType::ImportPottery:
    case CommandType::ExportPottery:
    case CommandType::DemolishBuilding: return 0;
    }
    return 0;
}

int World::workforce_required(BuildingId id) const {
    const auto& value=building(id);
    if(agriculture_reconfiguration_enabled() && !value.placed) return 0;
    if(value.kind==Object::OriginalSaltMine37)
        return salt_spices_meals_enabled() ? original_rules_model_->building_value(original::ModelBuilding::SaltMine,original::BuildingField::Employees):0;
    if(value.kind==Object::OriginalMill53 || value.kind==Object::OriginalFoodShop66)
        return food_processing_enabled() ? original_rules_model_->building_value(value.kind==Object::OriginalMill53 ? original::ModelBuilding::Mill:original::ModelBuilding::FoodShop,original::BuildingField::Employees):0;
    if (value.kind==Object::OriginalHuntersTent)
        return playable_hunting_enabled() ? original_rules_model_->building_value(original::ModelBuilding::HuntersTent,original::BuildingField::Employees):0;
    if (value.kind==Object::OriginalFishingQuay)
        return playable_fishing_enabled() ? original_rules_model_->building_value(original::ModelBuilding::FishingQuay,original::BuildingField::Employees):0;
    if (value.kind==Object::OriginalIrrigationPump)
        return irrigation_enabled() ? original_rules_model_->building_value(
            original::ModelBuilding::IrrigationPump,original::BuildingField::Employees):0;
    if (!value.placed) return 0;
    switch (value.kind) {
    case Object::OriginalLoggingShed38:
    case Object::OriginalBronzeSmelter39:
    case Object::OriginalBronzewareMaker42:
    case Object::OriginalLacquerwareMaker44:
    case Object::OriginalPaperMaker45:
    case Object::OriginalWeaver47:
    case Object::OriginalTeaCuringShed237:
    case Object::OriginalLacquerRefinery238:
    case Object::OriginalSilkwormShed239:
        return original_production_enabled() ? original_rules_model_->building_value(
            *original_industry_model(value.kind),original::BuildingField::Employees):0;
    case Object::OriginalTheatre75: return original_music_venues_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::TheatrePavilion,original::BuildingField::Employees):0;
    case Object::OriginalMusicSchool211: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::MusicSchool,original::BuildingField::Employees):0;
    case Object::OriginalAcrobatSchool212: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::AcrobatSchool,original::BuildingField::Employees):0;
    case Object::OriginalDramaSchool213: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::DramaSchool,original::BuildingField::Employees):0;
    case Object::OriginalDaoistShrine215: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::DaoistShrine,original::BuildingField::Employees):0;
    case Object::OriginalBuddhistShrine217: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::BuddhistShrine,original::BuildingField::Employees):0;
    case Object::OriginalConfucianAcademy219: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::ConfucianAcademy,original::BuildingField::Employees):0;
    case Object::OriginalWaterWell72: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::Well,original::BuildingField::Employees):0;
    case Object::OriginalAncestorShrine214: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::AncestralShrine,original::BuildingField::Employees):0;
    case Object::OriginalFoodFarm: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::Farmhouse,original::BuildingField::Employees):0;
    case Object::OriginalHempFarm: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::HempFarm,original::BuildingField::Employees):0;
    case Object::ClaySource: return Rules::clay_source_workers;
    case Object::Pottery: return Rules::pottery_workers;
    case Object::Warehouse: return Rules::warehouse_workers;
    case Object::Farm: return Rules::farm_workers;
    case Object::ServicePost: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::AcupuncturistsClinic,original::BuildingField::Employees):Rules::service_post_workers;
    case Object::Market: return Rules::market_workers;
    case Object::FireWatch: return fire_profile(profile_) ? Rules::fire_watch_workers:0;
    case Object::HealthPost: return original_production_enabled() ? original_rules_model_->building_value(
        original::ModelBuilding::HerbalistsStall,original::BuildingField::Employees):
        health_profile(profile_) ? Rules::health_post_workers:0;
    default: return 0;
    }
}

bool World::operation_controllable(Object kind) {
    return kind==Object::OriginalSaltMine37 || kind==Object::OriginalMill53 || kind==Object::OriginalFoodShop66 || kind==Object::OriginalHuntersTent || kind==Object::OriginalFishingQuay || kind==Object::OriginalIrrigationPump || kind==Object::OriginalTheatre75 || original_industry_source(kind) || kind==Object::OriginalMusicSchool211 || kind==Object::OriginalAcrobatSchool212 ||
        kind==Object::OriginalDramaSchool213 || kind==Object::OriginalDaoistShrine215 || kind==Object::OriginalBuddhistShrine217 ||
        kind==Object::OriginalConfucianAcademy219 || kind==Object::OriginalWaterWell72 || kind==Object::OriginalAncestorShrine214 || kind==Object::OriginalFoodFarm || kind==Object::OriginalHempFarm || kind==Object::ClaySource || kind==Object::Pottery || kind==Object::Warehouse ||
        kind==Object::Farm || kind==Object::ServicePost || kind==Object::Market || kind==Object::FireWatch || kind==Object::HealthPost;
}

bool World::operation_controllable_for_rules(Object kind) const {
    return operation_controllable(kind) || (multi_field_agriculture_enabled() &&
        (kind==Object::OriginalWheatField || kind==Object::OriginalMilletField || kind==Object::OriginalRiceField ||
         kind==Object::OriginalCabbageField || kind==Object::OriginalSoybeanField));
}

int World::workforce_supply() const {
    if (!city_profile(profile_)) return 0;
    if (population_profile(profile_)) return total_population();
    int households=0;
    for (const auto& b:buildings_)
        if (b.placed && original_house_kind(b.kind)) ++households;
    return households*Rules::household_workers;
}

int World::workforce_required() const {
    if (!city_profile(profile_)) return 0;
    int total=0;
    for (const auto& b:buildings_) total+=workforce_required(b.id);
    return total;
}

int World::active_workforce_required() const {
    if (!city_profile(profile_)) return 0;
    int total=0;
    for (const auto& b:buildings_) {
        const int need=workforce_required(b.id);
        if (!operation_controls_supported() || !operation_controllable_for_rules(b.kind) ||
            (b.operating_enabled && !building_on_fire(b.id))) total+=need;
    }
    return total;
}

std::vector<bool> World::workforce_allocation() const {
    std::vector<bool> staffed(buildings_.size(),false);
    std::vector<std::size_t> candidates;
    candidates.reserve(buildings_.size());
    for (std::size_t i=0;i<buildings_.size();++i) {
        const auto& b=buildings_[i];
        const int need=workforce_required(b.id);
        if (need==0) { staffed[i]=true; continue; }
        if (operation_controls_supported() && operation_controllable_for_rules(b.kind) &&
            (!b.operating_enabled || building_on_fire(b.id))) continue;
        candidates.push_back(i);
    }
    if (operation_controls_supported())
        std::stable_sort(candidates.begin(),candidates.end(),[&](std::size_t a,std::size_t b) {
            const auto& lhs=buildings_[a]; const auto& rhs=buildings_[b];
            if (lhs.workforce_priority!=rhs.workforce_priority)
                return lhs.workforce_priority<rhs.workforce_priority;
            return lhs.id<rhs.id;
        });
    int available=workforce_supply();
    for (const auto i:candidates) {
        const int need=workforce_required(buildings_[i].id);
        if (available<need) continue;
        staffed[i]=true;
        available-=need;
    }
    return staffed;
}

bool World::building_staffed(BuildingId id) const {
    if (!city_profile(profile_)) return true;
    const auto found=std::lower_bound(buildings_.begin(),buildings_.end(),id,
        [](const BuildingState& value,BuildingId key) { return value.id<key; });
    if (found==buildings_.end() || found->id!=id) throw std::out_of_range("invalid building ID");
    const auto allocation=workforce_allocation();
    return allocation[static_cast<std::size_t>(found-buildings_.begin())];
}

void World::capture_tick_staffing() {
    tick_staffed_=workforce_allocation();
    tick_staffing_active_=true;
}

bool World::building_staffed_for_tick(BuildingId id) const {
    if (!tick_staffing_active_) return building_staffed(id);
    const auto found=std::lower_bound(buildings_.begin(),buildings_.end(),id,
        [](const BuildingState& value,BuildingId key) { return value.id<key; });
    if (found==buildings_.end() || found->id!=id) throw std::out_of_range("invalid building ID");
    return tick_staffed_[static_cast<std::size_t>(found-buildings_.begin())];
}

int World::workforce_used() const {
    if (!city_profile(profile_)) return 0;
    int used=0;
    for (const auto& b:buildings_) {
        if (building_staffed(b.id)) used+=workforce_required(b.id);
    }
    return used;
}

ResourceInventory World::resource_inventory() const {
    ResourceInventory result;
    for (const auto& b:buildings_) {
        if (!b.placed) continue;
        switch (b.kind) {
        case Object::ClaySource: result.clay_source_output+=b.output; break;
        case Object::Pottery:
            result.pottery_clay_input+=b.input_clay;
            result.recipe_clay+=b.active_recipe_clay;
            result.pottery_producer_output+=b.output;
            break;
        case Object::Warehouse: result.pottery_warehouse_stock+=b.pottery_stock; break;
        case Object::Market:
            result.pottery_market_stock+=b.pottery_stock;
            result.food_market_stock+=b.food_stock;
            break;
        case Object::Household:
            result.pottery_household_stock+=b.pottery_stock;
            result.food_household_stock+=b.food_stock;
            break;
        case Object::Farm: result.food_farm_output+=b.output; break;
        default: break;
        }
        result.pottery_reservations+=b.reserved_incoming;
        result.food_reservations+=b.reserved_food_incoming;
    }
    for (const auto& c:couriers_) {
        if (c.good==Good::Clay) result.clay_courier_cargo+=c.cargo;
        else if (c.good==Good::Pottery) result.pottery_courier_cargo+=c.cargo;
        else if (c.good==Good::Food) result.food_courier_cargo+=c.cargo;
    }
    return result;
}

int World::workers_assigned(BuildingId id) const {
    return building_staffed(id) ? workforce_required(id):0;
}

int World::settlement_goal_households_ready() const {
    if (original_production_enabled()) return original_goal_status().common_houses;
    if (original_economy_enabled()) return 0;
    if (!city_profile(profile_)) return 0;
    int ready=0;
    for (const auto& home:buildings_) {
        if (!original_house_kind(home.kind)) continue;
        const auto threshold=food_profile(profile_) ?
            Rules::city_v7_level2_demands:Rules::settlement_goal_fulfilled_demands;
        if (home.placed && (desirability_profile(profile_) ? household_level(home.id)==2:
            home.fulfilled_demand>=static_cast<std::uint64_t>(threshold))) ++ready;
    }
    return ready;
}

bool World::settlement_goal_reached() const {
    if (original_production_enabled()) return original_goal_status().reached;
    if (scalable(profile_)) {
        const auto houses=static_cast<int>(std::count_if(buildings_.begin(),buildings_.end(),
            [](const BuildingState& b) { return b.placed && original_house_kind(b.kind); }));
        return houses>=Rules::city_v10_goal_households &&
            settlement_goal_households_ready()>=Rules::city_v10_goal_level2_households &&
            total_population()>=Rules::city_v10_population_goal;
    }
    return city_profile(profile_) && next_household_id_==household_id_end &&
        settlement_goal_households_ready()==household_limit &&
        (!population_profile(profile_) || total_population()>=Rules::city_v9_population_goal);
}

int World::historical_household_level(BuildingId id) const {
    if (original_economy_enabled())
        throw std::logic_error("original houses have no legacy Household level");
    const auto& home=building(id);
    if (!food_profile(profile_) || !home.placed || !original_house_kind(home.kind)) return 0;
    if (home.fulfilled_demand>=Rules::city_v7_level2_demands) return 2;
    if (home.fulfilled_demand>=Rules::city_v7_level1_demands) return 1;
    return 0;
}

int World::household_level(BuildingId id) const {
    if (original_economy_enabled())
        throw std::logic_error("original houses have no legacy Household level");
    const auto& home=building(id);
    if (!home.placed || !original_house_kind(home.kind)) return 0;
    const auto historical=historical_household_level(id);
    if (water_profile(profile_) && !household_has_water(id)) return 0;
    return desirability_profile(profile_) ?
        std::min(historical,desirability_level_cap(household_desirability(id))):historical;
}

int World::household_population(BuildingId id) const {
    const auto& home=building(id);
    if (original_production_enabled() && home.placed && original_house_kind(home.kind)) {
        const auto& homes=original_economy_->houses;
        const auto found=std::lower_bound(homes.begin(),homes.end(),id,
            [](const OriginalHouseState& value,BuildingId key) {return value.building_id<key;});
        if (found==homes.end() || found->building_id!=id) throw std::logic_error("missing original household");
        return found->house.occupants;
    }
    return population_profile(profile_) && home.placed && original_house_kind(home.kind) ?
        home.population:0;
}

int World::household_population_capacity(BuildingId id) const {
    const auto& home=building(id);
    if (original_production_enabled() && home.placed && original_house_kind(home.kind)) {
        const auto h=std::lower_bound(original_economy_->houses.begin(),original_economy_->houses.end(),id,
            [](const auto& row,BuildingId key){return row.building_id<key;});
        return original_rules_model_->house_rules().row_capacity(original::census_capacity_row(h->house.type));
    }
    if (original_economy_enabled()) return 0;
    if (!population_profile(profile_) || !home.placed || !original_house_kind(home.kind)) return 0;
    const int level=household_level(id);
    return level>=2 ? Rules::household_level2_capacity:
        level==1 ? Rules::household_level1_capacity:Rules::household_level0_capacity;
}

int World::total_population() const {
    if (!population_profile(profile_)) return 0;
    int total=0;
    for (const auto& b:buildings_) if (original_house_kind(b.kind))
        total+=household_population(b.id);
    return total;
}

int World::total_population_capacity() const {
    if (!population_profile(profile_)) return 0;
    int total=0;
    for (const auto& b:buildings_) if (original_house_kind(b.kind))
        total+=household_population_capacity(b.id);
    return total;
}

int World::unemployed_workers() const {
    return std::max(0,workforce_supply()-workforce_used());
}

bool World::population_valid() const {
    if (original_production_enabled()) {
        std::uint64_t admitted=0;
        for (const auto& b:buildings_) if (b.population) return false;
        for (std::size_t i=0;i<original_economy_->houses.size();++i) {
            const auto& home=original_economy_->houses[i];
            if (i>=original_production_->housing.houses.size()) return false;
            const auto& proof=original_production_->housing.houses[i];
            const auto& body=building(home.building_id);
            if (!original_house_kind(body.kind) || home.house.occupants<0) return false;
            if ((body.kind==Object::OriginalElitePlot && proof.first_admission_tick) ||
                (body.kind==Object::OriginalEliteHouse && !proof.first_admission_tick)) return false;
            if (!proof.first_admission_tick) {
                if (home.house.occupants) return false;
                continue;
            }
            const auto initial_type=original_elite_house_kind(body.kind) ? original::HouseType::ModestSiheyuan:original::HouseType::Shelter;
            const auto& initial=proof.first_transitions[original::model_row(original::house_row(initial_type)).value];
            if (!initial || initial->kind!=OriginalHousingTransitionKind::Admission || initial->admitted<=0) return false;
            auto capacity=std::max<int>(initial->admitted,original_rules_model_->house_rules().row_capacity(original::admission_capacity_row(initial_type)));
            auto minimum_odd_cap=initial->admitted%2 ? static_cast<int>(initial->admitted):INT16_MAX+1;
            for (std::size_t r=0;r<proof.first_transitions.size();++r) if (const auto& entry=proof.first_transitions[r]) {
                const auto type=static_cast<original::HouseType>(r+3);
                if (original::is_elite(type)!=original_elite_house_kind(body.kind)) return false;
                if (entry->evaluation.tick>=ticks_) continue;
                const auto cap=original_rules_model_->house_rules().row_capacity(original::admission_capacity_row(type));
                capacity=std::max(capacity,cap);
                if (cap%2 && cap>entry->evaluation.input.occupants) minimum_odd_cap=std::min(minimum_odd_cap,cap);
            }
            if (home.house.occupants>capacity || (home.house.occupants%2 && home.house.occupants<minimum_odd_cap)) return false;
            admitted+=static_cast<std::uint64_t>(home.house.occupants);
        }
        return original_production_ && admitted==original_production_->residents_admitted;
    }
    if (original_economy_enabled())
        return std::all_of(buildings_.begin(),buildings_.end(),[](const BuildingState& value) {
            return value.population==0;
        });
    for (const auto& value:buildings_) {
        const auto key=value.id;
        if (!population_profile(profile_)) {
            if (value.population!=0) return false;
            continue;
        }
        if (!value.placed || !original_house_kind(value.kind)) {
            if (value.population!=0) return false;
            continue;
        }
        if (value.population<Rules::household_min_population ||
            (desirability_profile(profile_) ? value.population>Rules::household_level2_capacity:
             value.population>household_population_capacity(key))) return false;
    }
    return !population_profile(profile_) || desirability_profile(profile_) ||
        total_population()<=total_population_capacity();
}

bool World::household_service_active(BuildingId id) const {
    const auto& home=building(id);
    return service_profile(profile_) && home.placed && original_house_kind(home.kind) &&
        ticks_<home.service_until_tick;
}

std::uint64_t World::household_service_remaining(BuildingId id) const {
    return household_service_active(id) ? building(id).service_until_tick-ticks_:0;
}

std::uint64_t World::household_move_in_grace_remaining(BuildingId id) const {
    const auto& home=building(id);
    if (!home.placed || !original_house_kind(home.kind)) return 0;
    const auto grace=active_rules().household_move_in_grace_ticks;
    if (grace==0 || ticks_<home.placed_tick || ticks_-home.placed_tick>=grace) return 0;
    return grace-(ticks_-home.placed_tick);
}

int World::covered_households() const {
    if (!service_profile(profile_)) return 0;
    int covered=0;
    for (const auto& b:buildings_) if (original_house_kind(b.kind) && household_service_active(b.id))
        ++covered;
    return covered;
}

std::uint64_t World::household_tax_contributed(BuildingId id) const {
    if (original_production_enabled()) return building(id).taxes_paid_total;
    if (desirability_profile(profile_)) return building(id).taxes_paid_total;
    const auto count=building(id).fulfilled_demand;
    if (profile_==RulesProfile::CityV6) {
        if (count>UINT64_MAX/static_cast<std::uint64_t>(Rules::tax_income_per_fulfilled_demand))
            throw std::overflow_error("household tax total exhausted");
        return count*static_cast<std::uint64_t>(Rules::tax_income_per_fulfilled_demand);
    }
    if (!food_profile(profile_)) return 0;
    const auto first=std::min<std::uint64_t>(count,1);
    const auto middle=count>1 ? std::min<std::uint64_t>(count-1,3):0;
    const auto high=count>4 ? count-4:0;
    const auto low_rate=static_cast<std::uint64_t>(Rules::city_v7_level0_tax);
    const auto middle_rate=static_cast<std::uint64_t>(Rules::city_v7_level1_tax);
    const auto high_rate=static_cast<std::uint64_t>(Rules::city_v7_level2_tax);
    if (high>(UINT64_MAX-first*low_rate-middle*middle_rate)/high_rate)
        throw std::overflow_error("household tax total exhausted");
    return first*low_rate+middle*middle_rate+high*high_rate;
}

bool World::city_economy_valid() const {
    if (original_influence_enabled()) return original_influence_finance_valid();
    if (!maintenance_profile(profile_) && maintenance_spent_total_!=0) return false;
    if (!city_profile(profile_))
        return treasury_==0 && taxes_collected_total_==0 && construction_spent_total_==0;
    if (!maintenance_profile(profile_) && (treasury_<0 || taxes_collected_total_>
        static_cast<std::uint64_t>(INT64_MAX-starting_treasury_for(profile_)))) return false;
    const auto& history=demolition_history_;
    if ((!demolition_supported() && history!=DemolitionHistory{}) ||
        history.buildings>=UINT32_MAX || history.food_consumed!=history.pottery_consumed ||
        (history.buildings==0 && history!=DemolitionHistory{}) ||
        history.construction_spent<history.buildings*static_cast<std::uint64_t>(water_profile(profile_) ? Rules::well_cost:Rules::household_cost) ||
        history.construction_spent>history.buildings*static_cast<std::uint64_t>(Rules::pottery_cost) ||
        history.taxes>taxes_collected_total_) return false;
    for (const auto& b:buildings_) {
        if (!desirability_profile(profile_) || !original_house_kind(b.kind)) {
            if (b.taxes_paid_total!=0) return false;
        } else {
            // Historical rates are no longer reconstructible from current geometry.
            // Check necessary payment bounds with overflow-safe division.
            if (b.taxes_paid_total%5!=0 ||
                b.fulfilled_demand>b.taxes_paid_total/25 ||
                b.taxes_paid_total/60>b.fulfilled_demand ||
                (b.taxes_paid_total/60==b.fulfilled_demand && b.taxes_paid_total%60!=0))
                return false;
        }
    }
    std::uint64_t expected_taxes=history.taxes;
    for (const auto& b:buildings_) if (original_house_kind(b.kind)) {
        const auto tax=household_tax_contributed(b.id);
        if (expected_taxes>UINT64_MAX-tax) return false;
        expected_taxes+=tax;
    }
    if (taxes_collected_total_!=expected_taxes) return false;
    std::uint64_t expected_spending=demolition_history_.construction_spent;
    const auto add_cost=[&](std::uint64_t count,std::uint64_t cost) {
        if (count>UINT64_MAX/cost || expected_spending>UINT64_MAX-count*cost) return false;
        expected_spending+=count*cost;
        return true;
    };
    if (!add_cost(roads_placed_total_,static_cast<std::uint64_t>(Rules::road_cost))) return false;
    for(const auto& ramp:ramps_)
        if(ramp.paid_cost!=ramp_cost || !add_cost(1,std::uint64_t(ramp.paid_cost)))return false;
    for(const auto& ramp:source_cell_ramps_)
        if(!source_cell_ramps_supported()||ramp.paid_cost!=source_cell_ramp_cost ||
           !add_cost(1,std::uint64_t(ramp.paid_cost)))return false;
    for(const auto& bridge:bridges_)
        if(bridge.paid_cost<=0 || !add_cost(1,std::uint64_t(bridge.paid_cost)))return false;
    for (const auto& value:buildings_) if (value.placed) {
        const auto cost=value.kind==Object::ClaySource ? Rules::clay_source_cost:
            value.kind==Object::Pottery ? Rules::pottery_cost:
            value.kind==Object::Warehouse ? Rules::warehouse_cost:
            original_house_kind(value.kind) ? Rules::household_cost:
            value.kind==Object::Farm && food_profile(profile_) ? Rules::farm_cost:
            value.kind==Object::ServicePost && service_profile(profile_) ? Rules::service_post_cost:
            value.kind==Object::Market && market_profile(profile_) ? Rules::market_cost:
            value.kind==Object::FireWatch && fire_profile(profile_) ? Rules::fire_watch_cost:
            value.kind==Object::Well && water_profile(profile_) ? Rules::well_cost:
            value.kind==Object::HealthPost && health_profile(profile_) ? Rules::health_post_cost:0;
        if (cost<=0 || !add_cost(1,static_cast<std::uint64_t>(cost))) return false;
    }
    if(land_trade_&&land_trade_->binding&&!add_cost(1,std::uint64_t(land_trade_license_cost)))return false;
    if (construction_spent_total_!=expected_spending) return false;
    if(!land_trade_state_valid())return false;
    if (maintenance_profile(profile_)) {
        if (!maintenance_economy_valid()) return false;
    } else {
        const auto available=static_cast<std::uint64_t>(starting_treasury_for(profile_))+
            taxes_collected_total_;
        if (construction_spent_total_>available ||
            treasury_!=static_cast<std::int64_t>(available-construction_spent_total_)) return false;
    }
    if (workforce_used()>workforce_supply() || workforce_used()>workforce_required()) return false;
    return true;
}
DemolitionStatus World::demolition_status(BuildingId id) const {
    if(land_trade_protected_building(id))return {false,DemolitionBlocker::HistoricalReference,"Bound trade Warehouses are permanent in this contract; no refund",{},0,0,false,false,{}};
    if (agriculture_reconfiguration_enabled()) return agriculture_demolition_status(id);
    if (original_safe_demolition_enabled()) return original_safe_demolition_status(id);
    DemolitionStatus status;
    if (original_influence_enabled()) {
        const auto checked=validate_original_influence_command(demolish_building(id));
        status.allowed=checked.accepted; status.reason=checked.reason;
        status.blocker=checked.accepted ? DemolitionBlocker::None:DemolitionBlocker::UnsupportedKind;
        return status;
    }
    if (!demolition_supported()) {
        status.blocker=DemolitionBlocker::UnsupportedProfile;
        status.reason="Building demolition requires City-v11 rule version 4";
        return status;
    }
    const auto found=std::lower_bound(buildings_.begin(),buildings_.end(),id,
        [](const BuildingState& b,BuildingId key) { return b.id<key; });
    if (found==buildings_.end() || found->id!=id || !found->placed) {
        status.blocker=DemolitionBlocker::MissingBuilding;
        status.reason="Building does not exist"; return status;
    }
    const auto& b=*found;
    if (b.kind!=Object::ClaySource && b.kind!=Object::Pottery && b.kind!=Object::Warehouse &&
        !original_house_kind(b.kind) && b.kind!=Object::Farm && b.kind!=Object::ServicePost &&
        b.kind!=Object::Market && !(fire_profile(profile_) && b.kind==Object::FireWatch) &&
        !(water_profile(profile_) && b.kind==Object::Well) &&
        !(health_profile(profile_) && b.kind==Object::HealthPost)) {
        status.blocker=DemolitionBlocker::UnsupportedKind;
        status.reason="Building kind does not support demolition"; return status;
    }
    if (building_on_fire(id)) {
        status.blocker=DemolitionBlocker::OnFire;
        status.reason="Cannot demolish: building is on fire."; return status;
    }
    // Collect diagnostics without routes, caches, mutation or a hypothetical World.
    bool owned_payload=false;
    for (const auto& c:couriers_) {
        if (c.owner==id) {
            if (c.phase!=CourierPhase::IdleAtWorkshop) ++status.active_couriers;
            owned_payload=owned_payload || c.cargo!=0 || c.reserved!=0;
        } else if (c.target==id && c.phase!=CourierPhase::IdleAtWorkshop)
            ++status.incoming_deliveries; // Includes return trips retaining this target.
    }
    const auto stock=[&](int amount,const char* good) {
        if (!amount) return;
        if (!status.stored_goods_summary.empty()) status.stored_goods_summary+=", ";
        status.stored_goods_summary+=std::to_string(amount)+" "+good;
    };
    stock(b.input_clay,"input Clay"); stock(b.active_recipe_clay,"recipe Clay");
    stock(b.output,b.kind==Object::ClaySource ? "Clay":b.kind==Object::Farm ? "Food":"Pottery");
    stock(b.pottery_stock,"Pottery"); stock(b.food_stock,"Food");
    const auto blocked=[&](DemolitionBlocker blocker,std::string reason) {
        status.blocker=blocker; status.reason=std::move(reason);
    };
    if (status.active_couriers) blocked(DemolitionBlocker::OwnedActiveCourier,
        "Cannot demolish: owned courier is delivering or returning.");
    else if (status.incoming_deliveries) blocked(DemolitionBlocker::IncomingDelivery,
        "Cannot demolish: another courier has this active target.");
    else if (b.reserved_incoming || b.reserved_food_incoming)
        blocked(DemolitionBlocker::IncomingReservation,"Cannot demolish: incoming delivery reserved.");
    else if (owned_payload) blocked(DemolitionBlocker::OwnedPayload,
        "Cannot demolish: owned courier still carries cargo or a reservation.");
    else if (b.active_recipe_clay) blocked(DemolitionBlocker::ActiveRecipe,
        "Cannot demolish: active recipe in progress.");
    else if (!status.stored_goods_summary.empty()) blocked(DemolitionBlocker::StoredGoods,
        "Cannot demolish: still contains "+status.stored_goods_summary+".");
    else if (road_revision_==UINT64_MAX || command_sequence_==UINT64_MAX)
        blocked(DemolitionBlocker::ExhaustedCounter,"Cannot demolish: topology or command counter exhausted.");
    else { status.allowed=true; status.reason="Ready to demolish. No refund."; }
    return status;
}

CommandResult World::validate(Command command) const {
    return validate_impl(command,true);
}

std::pair<std::size_t,std::size_t> World::original_production_purchase_counts() const {
    std::size_t retired_buildings=0,retired_couriers=0;
    if(original_safe_demolition_enabled()&&original_production_&&original_production_->safe_demolition) {
        const auto& retired=original_production_->safe_demolition->retired;
        retired_buildings=retired.size();
        retired_couriers=static_cast<std::size_t>(std::count_if(retired.begin(),retired.end(),
            [](const auto& row){return row.courier_id.has_value();}));
    }
    return {buildings_.size()+retired_buildings,
        couriers_.size()+retired_couriers+grower_navigation_tracks_.size()+
            (fishing_?fishing_->quays.size():0)+(hunting_?hunting_->tents.size()+3*hunting_->habitats.size():0)};
}

ShorePlacementInspection World::inspect_shore_placement(Command command) const {
    ShorePlacementInspection result;result.orientation=command.orientation;
    const bool pump=command.type==CommandType::PlaceIrrigationPump;
    const bool quay=command.type==CommandType::PlaceOriginalFishingQuay;
    if(!pump&&!quay) {result.validation=validate(command);result.explanation=result.validation.reason;return result;}
    result.supported=pump?(irrigation_enabled()&&irrigation_.has_value()):
        (playable_fishing_enabled()&&fishing_.has_value()&&(fishing_food_||hunting_food_||processed_food_));
    result.funds=treasury_;
    if(result.supported) {
        result.cost=construction_cost(command.type);
        const auto counts=original_production_purchase_counts();result.lifetime_bodies=counts.first;result.lifetime_channels=counts.second;
        result.body_limit=Rules::original_production_building_limit;result.channel_limit=Rules::original_production_courier_limit;
    }
    result.validation=pump?validate_irrigation_command(command,&result):validate_fishing_command(command,&result);
    if(result.explanation.empty())result.explanation=result.validation.reason;
    return result;
}

ProcessingPlacementInspection World::inspect_processing_placement(Command command,std::optional<BuildingId> focused_market) const {
    ProcessingPlacementInspection result;
    const bool salt=command.type==CommandType::PlaceOriginalSaltMine;
    const bool mill=command.type==CommandType::PlaceOriginalMill;
    const bool shop=command.type==CommandType::PlaceOriginalFoodShop;
    result.supported=(salt&&salt_spices_meals_enabled()&&salt_spices_meals_)||
        ((mill||shop)&&food_processing_enabled()&&food_processing_);
    if(!result.supported) {result.validation=validate(command);result.explanation=result.validation.reason;return result;}
    result.cost=construction_cost(command.type);result.funds=treasury_;
    const auto counts=original_production_purchase_counts();result.lifetime_bodies=counts.first;result.lifetime_channels=counts.second;
    result.body_limit=Rules::original_production_building_limit;result.channel_limit=Rules::original_production_courier_limit;
    const auto kind=salt?Object::OriginalSaltMine37:mill?Object::OriginalMill53:Object::OriginalFoodShop66;
    result.lifetime_purchases=static_cast<std::size_t>(std::count_if(buildings_.begin(),buildings_.end(),[&](const auto& b){return b.kind==kind;}));
    result.purchase_limit=salt?salt_mine_limit:mill?food_processing_mill_limit:food_processing_shop_limit;
    if(salt)result.salt_deposit=salt_mine_deposit;
    if(shop) {
        result.chosen_parent=food_shop_parent(command.cell);
        for(const auto& b:buildings_)if(b.placed&&b.kind==Object::Market) {
            if(result.market_count==result.markets.size())throw std::logic_error("Processing inspection exceeds the existing four-Market limit");
            result.markets[result.market_count++]={b.id,b.cell,food_shop_cardinal_adjacent(command.cell,b.cell),food_shop_market_bound(b.id)};
            if(focused_market==b.id)result.focused_market=b.id;
        }
        if(!result.focused_market)result.focused_market=result.chosen_parent;
        if(!result.focused_market)for(std::size_t n=0;n<result.market_count;++n)if(result.markets[n].adjacent) {
            result.focused_market=result.markets[n].id;break;
        }
        if(result.focused_market)for(const auto cell:food_shop_adjacent_origins(building(*result.focused_market).cell))
            if(cell.x>=0&&cell.y>=0&&cell.x<=width_-2&&cell.y<=height_-2)
                result.adjacent_positions[result.adjacent_count++]=cell;
    }
    result.validation=validate_impl(command,true,&result);
    if(result.explanation.empty())result.explanation=result.validation.reason;
    if(shop&&result.validation.reason=="FoodShop requires one unbound cardinal-adjacent paid Market") {
        std::size_t adjacent=0,available=0;
        for(std::size_t n=0;n<result.market_count;++n)if(result.markets[n].adjacent) {++adjacent;available+=!result.markets[n].bound;}
        if(!adjacent)result.explanation="FoodShop has no cardinal-adjacent paid Market; choose a marked neutral position beside a paid Market";
        else if(!available)result.explanation="Every cardinal-adjacent paid Market is already bound to a FoodShop";
        else result.explanation="FoodShop has multiple unbound cardinal-adjacent paid Markets; choose an unambiguous position";
    }
    std::ostringstream explanation;explanation<<result.explanation<<"; lifetime purchases "<<result.lifetime_purchases<<'/'<<result.purchase_limit
        <<"; paid bodies "<<result.lifetime_bodies<<'/'<<result.body_limit
        <<"; movement channels "<<result.lifetime_channels<<'/'<<result.channel_limit
        <<"; cost "<<result.cost<<", Funds "<<result.funds;
    if(salt)explanation<<"; finite Salt deposit "<<result.salt_deposit<<" portions per paid Mine (separate from the two-Mine purchase quota)";
    result.explanation=explanation.str();return result;
}

AgriculturePlacementInspection World::inspect_agriculture_placement(Command command) const {
    AgriculturePlacementInspection result;
    result.validation=validate(command);
    result.explanation=result.validation.reason;
    const bool food=original_agriculture_enabled()&&
        (command.type==CommandType::PlaceOriginalWheatField||command.type==CommandType::PlaceOriginalMilletField||
         command.type==CommandType::PlaceOriginalRiceField||command.type==CommandType::PlaceOriginalCabbageField||
         command.type==CommandType::PlaceOriginalSoybeanField);
    const bool hemp=original_agriculture_enabled()&&command.type==CommandType::PlaceOriginalHempField;
    const auto kind=placed_object(command.type);
    const bool plant=original_plantations_enabled()&&kind&&original_industry_plant(*kind);
    if(!food&&!hemp&&!plant)return result;
    result.supported=true;
    if(static_cast<std::uint32_t>(command.building_id))result.requested_parent=command.building_id;
    result.cost=construction_cost(command.type);result.funds=treasury_;
    const auto counts=original_production_purchase_counts();
    result.lifetime_bodies=counts.first;result.lifetime_channels=counts.second;
    result.body_limit=Rules::original_production_building_limit;result.channel_limit=Rules::original_production_courier_limit;
    const auto area=food?agriculture_placement_geometry::Area::Food:hemp?
        agriculture_placement_geometry::Area::Hemp:agriculture_placement_geometry::Area::Plantation;
    const auto add=[&](BuildingId id,std::size_t active_children,std::size_t lifetime_children,std::size_t limit,bool capacity) {
        if(result.parent_count==result.parents.size())throw std::logic_error("Agriculture inspection exceeds existing paid source bound");
        const auto& body=building(id);
        result.parents[result.parent_count++]={id,agriculture_placement_geometry::contains(area,body.cell,command.cell),
            body.placed&&!agriculture_draining(id),capacity,active_children,lifetime_children,limit};
    };
    if(food) {
        const auto& fields=agriculture_fields();result.lifetime_children=fields.size();result.global_children_limit=agriculture_field_limit;
        result.chosen_parent=agriculture_farm_for_field(command.cell,command.building_id);
        const bool productive_limit=!multi_field_agriculture_enabled()&&original_plantations_enabled()&&
            (playable_agriculture_enabled()||command.type==CommandType::PlaceOriginalWheatField||command.type==CommandType::PlaceOriginalMilletField);
        const auto limit=multi_field_agriculture_enabled()?multi_field_per_farm_limit:productive_limit?1U:agriculture_field_limit;
        for(const auto& farm:agriculture_farms()) {
            std::size_t active=0,lifetime=0,productive=0;
            for(const auto& field:fields)if(field.farm_id==farm.farm_id) {
                ++lifetime;if(building(field.field_id).placed)++active;
                if(authored_agriculture_crop_enabled(profile_,rule_version_,field.crop))++productive;
            }
            const auto used=productive_limit?productive:agriculture_reconfiguration_enabled()?active:lifetime;
            add(farm.farm_id,active,lifetime,limit,fields.size()<agriculture_field_limit&&used<limit);
        }
        if(original_terrain_facts_&&original_terrain_facts_->fertility_complete()&&in_bounds(command.cell))
            result.source_fertility=original_terrain_facts_->fertility(command.cell);
    } else if(hemp) {
        result.global_children_limit=2;
        for(const auto& farm:original_production_->hemp_farms) {
            const auto lifetime=hemp_reconfiguration_enabled()?static_cast<std::size_t>(std::count_if(hemp_reconfiguration_->epochs.begin(),hemp_reconfiguration_->epochs.end(),[&](const auto& e){return e.farm_id==farm.farm_id;})):
                static_cast<std::size_t>(farm.field_id.has_value());
            const auto active=static_cast<std::size_t>(farm.field_id&&building(*farm.field_id).placed);
            result.lifetime_children+=lifetime;
            const auto all_fields=static_cast<std::size_t>(std::count_if(buildings_.begin(),buildings_.end(),[](const auto& b){return b.kind==Object::OriginalHempField;}));
            add(farm.farm_id,active,lifetime,1,hemp_reconfiguration_enabled()?active==0&&all_fields<2:!farm.field_id);
            if(result.requested_parent==farm.farm_id)result.chosen_parent=farm.farm_id;
        }
    } else {
        result.lifetime_children=plantations_->plants.size();result.global_children_limit=plantation_plant_limit;
        result.chosen_parent=plantation_source_for_plant(*kind,command.cell,result.requested_parent);
        const auto wanted=*kind==Object::OriginalTeaBush26?Object::OriginalTeaCuringShed237:
            *kind==Object::OriginalLacquerTree27?Object::OriginalLacquerRefinery238:Object::OriginalSilkwormShed239;
        for(const auto& source:plantations_->sources)if(building(source.building_id).kind==wanted) {
            std::size_t active=0,lifetime=0;
            for(const auto& child:plantations_->plants)if(child.source_id==source.building_id) {
                ++lifetime;if(building(child.plant_id).placed)++active;
            }
            add(source.building_id,active,lifetime,plantation_plant_limit,plantations_->plants.size()<plantation_plant_limit);
        }
    }
    const AgriculturePlacementParent* focused=nullptr;
    for(std::size_t n=0;n<result.parent_count;++n)if(result.requested_parent==result.parents[n].id)focused=&result.parents[n];
    if(!focused)for(std::size_t n=0;n<result.parent_count;++n)if(result.chosen_parent==result.parents[n].id)focused=&result.parents[n];
    if(focused) {
        const auto cells=agriculture_placement_geometry::cells(area,building(focused->id).cell);
        for(std::size_t n=0;n<cells.count;++n)if(in_bounds(cells.cells[n]))
            result.work_area[result.work_area_count++]=cells.cells[n];
    }
    std::ostringstream explanation;explanation<<result.validation.reason;
    if(result.requested_parent)explanation<<"; requested parent #"<<static_cast<unsigned>(*result.requested_parent);
    else explanation<<(hemp?"; select a paid Hemp Farm explicitly":"; no explicit parent selected");
    if(focused)explanation<<"; parent #"<<static_cast<unsigned>(focused->id)<<": "<<focused->active_children<<'/'<<focused->active_limit
        <<" active children, "<<focused->lifetime_children<<" lifetime"<<(focused->active?"":"; parent is closed or draining")
        <<(focused->in_range?"; within work area":"; outside work area");
    if(result.requested_parent&&!focused)explanation<<"; requested identity is not a paid matching "<<(hemp?"Hemp Farm":food?"Food Farm":"plantation source");
    if(!result.chosen_parent) {
        explanation<<"; no parent resolved by the existing binding rules";
        bool in_range=false,all_full=true;std::size_t available=0;
        for(std::size_t n=0;n<result.parent_count;++n)if(result.parents[n].active&&result.parents[n].in_range) {
            in_range=true;all_full=all_full&&!result.parents[n].has_capacity;
            if(result.parents[n].has_capacity)++available;
        }
        if(!result.requested_parent&&in_range&&all_full) {
            explanation<<"; all in-range paid sources have exhausted field/plant capacity";
            for(std::size_t n=0;n<result.parent_count;++n)if(result.parents[n].active&&result.parents[n].in_range)
                explanation<<"; #"<<static_cast<unsigned>(result.parents[n].id)<<' '<<result.parents[n].active_children<<'/'<<result.parents[n].active_limit<<" active";
        }
        if(plant&&!result.requested_parent&&available>1)
            explanation<<"; multiple matching paid plantation sources are in range; select one explicitly";
    }
    explanation<<"; lifetime children "<<result.lifetime_children<<'/'<<result.global_children_limit
        <<"; paid bodies "<<result.lifetime_bodies<<'/'<<result.body_limit
        <<"; movement channels "<<result.lifetime_channels<<'/'<<result.channel_limit
        <<"; cost "<<result.cost<<", Funds "<<result.funds;
    if(command.type==CommandType::PlaceOriginalRiceField&&result.source_fertility)explanation<<"; source fertility "<<*result.source_fertility<<"/100 required";
    result.explanation=explanation.str();return result;
}

CommandResult World::validate_impl(Command command,bool check_irrigation_crossings,ProcessingPlacementInspection* inspection) const {
    if(command.type==CommandType::SetWarehouseFoodRoute||command.type==CommandType::SetShopMealRoute)return validate_food_routing_command(command);
    if(command.type==CommandType::PlaceOriginalSaltMine||command.type==CommandType::ConfigureSupplementImport||command.type==CommandType::ImportSpices)return validate_supplement_command(command,inspection);
    if(command.type==CommandType::SetMillRecipe) {
        const auto row=food_processing_ ? std::find_if(food_processing_->mills.begin(),food_processing_->mills.end(),[&](const auto& m){return m.mill_id==command.building_id;}):std::vector<MillProcessing>::const_iterator{};
        if(!food_processing_enabled() || !food_processing_ || row==food_processing_->mills.end() || command.recipe_grade<1 || command.recipe_grade>(salt_spices_meals_enabled()?5:4))
            return {false,false,"Recipe requires a paid Rule34 Mill and grade1–4",command_sequence_,ticks_};
        if(complete_agriculture_reconfiguration_enabled()&&!building(command.building_id).placed)
            return {false,false,"Retired Mill settings are closed; construct a new paid Mill",command_sequence_,ticks_};
        if(command_sequence_==UINT64_MAX)return {false,false,"Command counter exhausted",command_sequence_,ticks_};
        return {true,row->requested_grade!=command.recipe_grade,"Mill recipe selection",command_sequence_,ticks_};
    }
    if(command.type==CommandType::PlaceOriginalMill || command.type==CommandType::PlaceOriginalFoodShop) {
        if(!food_processing_enabled())return {false,false,"Mill/FoodShop construction requires explicit Rule34",command_sequence_,ticks_};
        const auto kind=*placed_object(command.type);
        if(std::count_if(buildings_.begin(),buildings_.end(),[&](const auto& b){return b.kind==kind;})>=2) {
            if(inspection)inspection->explanation=kind==Object::OriginalMill53?"Mill lifetime purchase quota reached (2/2)":"FoodShop lifetime purchase quota reached (2/2)";
            return {false,false,"Paid Mill/FoodShop limit reached",command_sequence_,ticks_};
        }
        if(kind==Object::OriginalFoodShop66 && !food_shop_parent(command.cell))
            return {false,false,"FoodShop requires one unbound cardinal-adjacent paid Market",command_sequence_,ticks_};
    }
    if (command.type==CommandType::PlaceOriginalHuntersTent) return validate_hunting_command(command);
    if (command.type==CommandType::PlaceOriginalFishingQuay) return validate_fishing_command(command);
    if (command.type==CommandType::PlaceIrrigationDitch || command.type==CommandType::RemoveIrrigationDitch ||
        command.type==CommandType::PlaceIrrigationPump) return validate_irrigation_command(command);
    if(command.type==CommandType::ConfigureLandTrade||command.type==CommandType::ImportPottery||command.type==CommandType::ExportPottery)return validate_land_trade_command(command);
    if(command.type==CommandType::PlaceSourceCellRamp) {
        const auto checked=validate_source_cell_ramp(command.cell,command.ramp_end);
        return {checked.accepted,checked.accepted,checked.reason,command_sequence_,ticks_,checked.diagnostic};
    }
    if(command.type==CommandType::DemolishBuilding&&land_trade_protected_building(command.building_id))
        return {false,false,"Bound trade Warehouses cannot be demolished",command_sequence_,ticks_};
    const auto construction=placed_object(command.type);
    if (check_irrigation_crossings && irrigation_enabled() && command.type==CommandType::PlaceRoad &&
        !irrigation_crossings_valid({},{},std::span<const Cell>(&command.cell,1)))
        return {false,false,"Road would invalidate an irrigation crossing",command_sequence_,ticks_};
    if (check_irrigation_crossings && irrigation_enabled() && command.type==CommandType::RemoveRoad &&
        !irrigation_crossings_valid({},{},{},command.cell))
        return {false,false,"Road removal would invalidate an irrigation crossing",command_sequence_,ticks_};
    if (command.type==CommandType::PlaceOriginalTheatre && !original_music_venues_enabled())
        return {false,false,"Theatre75 requires explicit Rule22 music venues",command_sequence_,ticks_};
    const bool industry_construction=construction && original_industry_model(*construction);
    if (command.type==CommandType::PlaceOriginalElitePlot && !original_production_enabled())
        return {false,false,"Elite plots require explicit original production rules",command_sequence_,ticks_};
    if (industry_construction) {
        const auto checked=validate_original_industry_command(command);if (!checked.accepted) return checked;
    }
    if ((command.type==CommandType::PlaceOriginalMusicSchool || command.type==CommandType::PlaceOriginalAcrobatSchool ||
         command.type==CommandType::PlaceOriginalDramaSchool) && !original_production_enabled())
        return {false,false,"Culture providers require explicit original production rules",command_sequence_,ticks_};
    if ((command.type==CommandType::PlaceOriginalDaoistShrine || command.type==CommandType::PlaceOriginalBuddhistShrine ||
         command.type==CommandType::PlaceOriginalConfucianAcademy) && !original_production_enabled())
        return {false,false,"Religious providers require explicit original production rules",command_sequence_,ticks_};
    if (command.type==CommandType::PlaceOriginalWaterWell && !original_production_enabled())
        return {false,false,"Water Well requires explicit original production rules",command_sequence_,ticks_};
    if (command.type==CommandType::PlaceOriginalAncestorShrine && !original_production_enabled())
        return {false,false,"Ancestor shrine requires explicit original production rules",command_sequence_,ticks_};
    if (command.type==CommandType::PlaceOriginalFoodFarm || command.type==CommandType::PlaceOriginalWheatField ||
        command.type==CommandType::PlaceOriginalMilletField || command.type==CommandType::PlaceOriginalRiceField ||
        command.type==CommandType::PlaceOriginalCabbageField || command.type==CommandType::PlaceOriginalSoybeanField) {
        const auto checked=validate_original_food_command(command);if (!checked.accepted) return checked;
    }
    if (command.type==CommandType::PlaceOriginalHempFarm || command.type==CommandType::PlaceOriginalHempField) {
        const auto checked=validate_original_hemp_command(command);if (!checked.accepted) return checked;
    }
    if (command.type==CommandType::BeginAgricultureDrain ||
        (agriculture_reconfiguration_enabled() && command.type==CommandType::DemolishBuilding))
        return validate_agriculture_reconfiguration_command(command);
    if (original_safe_demolition_enabled() && command.type==CommandType::DemolishBuilding) {
        const auto status=original_safe_demolition_status(command.building_id);
        return {status.allowed,status.allowed,status.reason,
            status.allowed ? command_sequence_+1:command_sequence_,ticks_};
    }
    if (original_influence_enabled() && command_sequence_>=UINT64_MAX-1)
        return {false,false,"Original influence command counter exhausted",command_sequence_,ticks_};
    if (command.type==CommandType::PlaceOriginalInfluenceSource ||
        (original_influence_enabled() && command.type==CommandType::DemolishBuilding))
        return validate_original_influence_command(command);
    if (original_production_enabled() && !industry_construction &&
        !(original_fire_protection_enabled() && command.type==CommandType::PlaceFireWatch) &&
        command.type!=CommandType::PlaceRoad &&
        command.type!=CommandType::RemoveRoad && command.type!=CommandType::PlaceBridge &&
        command.type!=CommandType::PlaceRamp && command.type!=CommandType::PlaceHousehold && command.type!=CommandType::PlaceOriginalElitePlot &&
        command.type!=CommandType::PlaceClaySource && command.type!=CommandType::PlacePottery &&
        command.type!=CommandType::PlaceWarehouse && command.type!=CommandType::PlaceMarket &&
        command.type!=CommandType::PlaceOriginalHempFarm && command.type!=CommandType::PlaceOriginalHempField &&
        command.type!=CommandType::PlaceOriginalFoodFarm && command.type!=CommandType::PlaceOriginalWheatField &&
        command.type!=CommandType::PlaceOriginalMilletField && command.type!=CommandType::PlaceOriginalRiceField &&
        command.type!=CommandType::PlaceOriginalCabbageField && command.type!=CommandType::PlaceOriginalSoybeanField &&
        command.type!=CommandType::PlaceHealthPost && command.type!=CommandType::PlaceServicePost &&
        command.type!=CommandType::PlaceOriginalDaoistShrine && command.type!=CommandType::PlaceOriginalBuddhistShrine &&
        command.type!=CommandType::PlaceOriginalConfucianAcademy &&
        command.type!=CommandType::PlaceOriginalMusicSchool && command.type!=CommandType::PlaceOriginalAcrobatSchool &&
        command.type!=CommandType::PlaceOriginalDramaSchool && command.type!=CommandType::PlaceOriginalTheatre &&
        command.type!=CommandType::PlaceOriginalMill && command.type!=CommandType::PlaceOriginalFoodShop &&
        command.type!=CommandType::PlaceOriginalAncestorShrine && command.type!=CommandType::PlaceOriginalWaterWell &&
        command.type!=CommandType::SetBuildingOperation &&
        command.type!=CommandType::SetBuildingWorkforcePriority)
        return {false,false,"Original production permits only its explicitly implemented paid chains",command_sequence_,ticks_};
    if (original_economy_enabled() && !original_production_enabled() && command.type!=CommandType::PlaceRoad &&
        command.type!=CommandType::RemoveRoad && command.type!=CommandType::PlaceBridge &&
        command.type!=CommandType::PlaceRamp && command.type!=CommandType::PlaceHousehold)
        return {false,false,"City-v16 rule 7 economy is not ready; development permits infrastructure and vacant containers only",command_sequence_,ticks_};
    if(command.type==CommandType::PlaceRamp) {
        const auto v=validate_ramp(command.cell,command.ramp_end);
        return {v.accepted,v.accepted,v.reason,command_sequence_,ticks_,v.diagnostic};
    }
    if(command.type==CommandType::RemoveRamp)
        return {false,false,"Ramp demolition unsupported in V1",command_sequence_,ticks_,
            {BuildBlocker::SandboxOccupied,command.cell,{}}};
    if(command.type==CommandType::PlaceBridge) {
        const auto b=validate_bridge(command.cell,command.bridge_end);
        return {b.accepted,b.accepted,b.reason,command_sequence_,ticks_,b.diagnostic};
    }
    if(command.type==CommandType::RemoveBridge)
        return {false,false,"Whole-span bridge removal is unavailable in V1",command_sequence_,ticks_,
            {BuildBlocker::ProtectedBridge,command.cell,{}}};
    if (command_sequence_==UINT64_MAX) throw std::overflow_error("sandbox command counter exhausted");
    CommandResult result{false,false,"",command_sequence_+1,ticks_};
    const auto blocked=[&](BuildBlocker blocker,Cell cell,const char* reason=nullptr) {
        result.reason=reason ? reason:build_blocker_reason(blocker);
        result.diagnostic={blocker,cell,{}};
        return result;
    };
    if (command.type==CommandType::DemolishBuilding) {
        const auto status=demolition_status(command.building_id);
        return {status.allowed,status.allowed,status.reason,result.sequence,ticks_};
    }
    if (command.type==CommandType::SetBuildingOperation ||
        command.type==CommandType::SetBuildingWorkforcePriority) {
        if (!operation_controls_supported()) {
            result.reason="Operation controls require City-v11 rule version 3"; return result;
        }
        const auto found=std::lower_bound(buildings_.begin(),buildings_.end(),command.building_id,
            [](const BuildingState& value,BuildingId key) { return value.id<key; });
        if (found==buildings_.end() || found->id!=command.building_id) {
            result.reason="Building does not exist"; return result;
        }
        if (!found->placed || !operation_controllable_for_rules(found->kind)) {
            result.reason="Building does not support operation controls"; return result;
        }
        if (command.type==CommandType::SetBuildingWorkforcePriority &&
            command.workforce_priority!=WorkforcePriority::High &&
            command.workforce_priority!=WorkforcePriority::Normal &&
            command.workforce_priority!=WorkforcePriority::Low) {
            result.reason="Invalid workforce priority"; return result;
        }
        const bool changed=command.type==CommandType::SetBuildingOperation ?
            found->operating_enabled!=command.operating_enabled:
            found->workforce_priority!=command.workforce_priority;
        return {true,changed,changed ? "Operation setting changed":"Operation setting unchanged",
                result.sequence,ticks_};
    }
    if (command.type!=CommandType::PlaceRoad && command.type!=CommandType::PlaceWorkshop &&
        command.type!=CommandType::PlaceWarehouse && command.type!=CommandType::PlaceClaySource &&
        command.type!=CommandType::PlacePottery && command.type!=CommandType::RemoveRoad &&
        command.type!=CommandType::PlaceHousehold && command.type!=CommandType::PlaceOriginalElitePlot && command.type!=CommandType::PlaceFarm &&
        command.type!=CommandType::PlaceServicePost && command.type!=CommandType::PlaceMarket &&
        command.type!=CommandType::PlaceFireWatch && command.type!=CommandType::PlaceWell &&
        command.type!=CommandType::PlaceHealthPost && command.type!=CommandType::PlaceOriginalHempFarm &&
        command.type!=CommandType::PlaceOriginalHempField && command.type!=CommandType::PlaceOriginalFoodFarm &&
        command.type!=CommandType::PlaceOriginalWheatField && command.type!=CommandType::PlaceOriginalMilletField && command.type!=CommandType::PlaceOriginalRiceField &&
        command.type!=CommandType::PlaceOriginalCabbageField && command.type!=CommandType::PlaceOriginalSoybeanField &&
        command.type!=CommandType::PlaceOriginalDaoistShrine && command.type!=CommandType::PlaceOriginalBuddhistShrine &&
        command.type!=CommandType::PlaceOriginalConfucianAcademy &&
        command.type!=CommandType::PlaceOriginalMusicSchool && command.type!=CommandType::PlaceOriginalAcrobatSchool &&
        command.type!=CommandType::PlaceOriginalDramaSchool && command.type!=CommandType::PlaceOriginalTheatre &&
        command.type!=CommandType::PlaceOriginalMill && command.type!=CommandType::PlaceOriginalFoodShop &&
        command.type!=CommandType::PlaceOriginalAncestorShrine && command.type!=CommandType::PlaceOriginalWaterWell && !industry_construction) {
        result.reason="Unknown placement command"; return result;
    }
    if ((profile_==RulesProfile::LogisticsV1 &&
        (command.type==CommandType::PlaceClaySource || command.type==CommandType::PlacePottery ||
         command.type==CommandType::RemoveRoad || command.type==CommandType::PlaceHousehold)) ||
        (production_profile(profile_) && command.type==CommandType::PlaceWorkshop) ||
        (profile_==RulesProfile::ProductionV2 && command.type==CommandType::PlaceHousehold) ||
        (!food_profile(profile_) && command.type==CommandType::PlaceFarm) ||
        (!service_profile(profile_) && command.type==CommandType::PlaceServicePost) ||
        (!market_profile(profile_) && command.type==CommandType::PlaceMarket) ||
        (!fire_profile(profile_) && command.type==CommandType::PlaceFireWatch) ||
        (!water_profile(profile_) && command.type==CommandType::PlaceWell) ||
        (!health_profile(profile_) && command.type==CommandType::PlaceHealthPost)) {
        result.reason="Command unavailable in selected rules profile"; return result;
    }
    if (!in_bounds(command.cell)) return blocked(BuildBlocker::OutsideMap,command.cell);
    if(bridge_at(command.cell))return blocked(BuildBlocker::ProtectedBridge,command.cell);
    if (command.type==CommandType::RemoveRoad) {
        if(grower_navigation_cell_claimed(command.cell) || fishing_boat_cell_claimed(command.cell) || hunting_actor_cell_claimed(command.cell)) {
            result.reason="Road occupied by navigation experiment or its begun edge";return result;
        }
        if (original_road(command.cell))
            return blocked(BuildBlocker::ProtectedOriginalRoad,command.cell);
        if (fixed_passage(command.cell))
            return blocked(BuildBlocker::ProtectedGatePassage,command.cell);
        if (object_at(command.cell)!=Object::Road) {
            result.reason="No sandbox road at cell"; return result;
        }
        for (const auto& courier:couriers_) {
            if (courier.phase==CourierPhase::IdleAtWorkshop) continue;
            const auto current=courier.path.at(courier.path_vertex);
            if (current==command.cell || (courier.edge_progress>0 &&
                courier.path.at(courier.path_vertex+1)==command.cell)) {
                result.reason="Road occupied by courier"; return result;
            }
        }
        if (road_revision_==UINT64_MAX || roads_removed_total_==UINT64_MAX) {
            result.reason="Road counter exhausted";result.diagnostic={BuildBlocker::CounterExhausted,command.cell,{}};return result;
        }
        return {true,true,"Road removed",result.sequence,ticks_};
    }
    if (command.type==CommandType::PlaceRoad && original_road(command.cell))
        return {true,false,"Original road already available.",result.sequence,ticks_};
    if (command.type==CommandType::PlaceRoad && fixed_passage(command.cell))
        return {true,false,"Original gate passage already provides a fixed connection",result.sequence,ticks_};
    if(command.type==CommandType::PlaceRoad && playable_hunting_enabled() &&
        object_at(command.cell)!=Object::Road && hunting_actor_cell_claimed(command.cell))
        return blocked(BuildBlocker::SandboxOccupied,command.cell,"Road placement overlaps actual wildlife, a Hunter or its begun edge");
    if (scalable(profile_)) {
        const auto kind=placed_object(command.type);
        if (original_cardinal_water_enabled() && kind && original_house_kind(*kind) &&
            !original_terrain_facts_->supports_cardinal_footprint(command.cell,
                building_footprint(profile_,rule_version_,*kind).width))
            return blocked(BuildBlocker::OutsideMap,command.cell,"House cardinal perimeter outside original source grid");
        if (kind) for (const auto cell:building_footprint_cells(profile_,rule_version_,*kind,command.cell)) {
            if (!in_bounds(cell)) return blocked(BuildBlocker::OutsideMap,cell,"Building footprint outside sandbox grid");
            if(playable_hunting_enabled() && hunting_actor_cell_claimed(cell))
                return blocked(BuildBlocker::SandboxOccupied,cell,"Construction overlaps actual wildlife, a Hunter or its begun edge");
            if(ramp_endpoint(cell))return blocked(BuildBlocker::SandboxOccupied,cell,"Ramp endpoint reserved for a normal road");
            if(source_cell_ramp_claim(cell))return blocked(BuildBlocker::SandboxOccupied,cell,
                "Source-cell ramp axial claim reserved for normal roads");
            if(bridge_bank_at(cell))return blocked(BuildBlocker::ProtectedBridge,cell,"Bridge bank is reserved for land-road attachment");
            if (!buildable(cell)) return blocked(permissions_ ? permissions_->building_blocker(cell):
                BuildBlocker::LegacyBuildabilityRestriction,cell,original_road(cell) ?
                    "Original map road cannot be built over.":
                    permissions_ ? nullptr:"Building footprint is not sandbox-buildable");
            if (object_at(cell)!=Object::Empty)
                return blocked(BuildBlocker::SandboxOccupied,cell,"Building footprint overlaps an occupied cell");
            if (irrigation_enabled() && *kind!=Object::Road &&
                std::any_of(irrigation_->ditches.begin(),irrigation_->ditches.end(),[&](const auto& ditch){return ditch.cell==cell;}))
                return blocked(BuildBlocker::SandboxOccupied,cell,"Building footprint overlaps an installed irrigation ditch");
        }
    }
    if (command.type==CommandType::PlaceRoad ? !road_buildable(command.cell):!buildable(command.cell))
        return blocked(permissions_ ? (command.type==CommandType::PlaceRoad ?
            permissions_->road_blocker(command.cell):permissions_->building_blocker(command.cell)):
            BuildBlocker::LegacyBuildabilityRestriction,command.cell);
    const auto occupied=object_at(command.cell);
    if (occupied!=Object::Empty) {
        if (occupied==Object::Road && command.type==CommandType::PlaceRoad)
            return {true,false,"Road already present",result.sequence,ticks_};
        return blocked(BuildBlocker::SandboxOccupied,command.cell);
    }
    if (command.type==CommandType::PlaceWorkshop && workshop_) {
        result.reason="Workshop already exists"; return result;
    }
    if (command.type==CommandType::PlaceWarehouse && warehouse_) {
        result.reason="Warehouse already exists"; return result;
    }
    if (command.type==CommandType::PlaceWarehouse && production_profile(profile_) &&
        !scalable(profile_) &&
        building(BuildingId::Warehouse).placed) {
        result.reason="Warehouse already exists"; return result;
    }
    if (command.type==CommandType::PlaceWarehouse && scalable(profile_) &&
        std::count_if(buildings_.begin(),buildings_.end(),[&](const BuildingState& b) {
            return (b.placed||simulation::complete_agriculture_reconfiguration_enabled(profile_,rule_version_)) && b.kind==Object::Warehouse;
        })>=static_cast<std::ptrdiff_t>(Rules::city_v10_warehouse_limit)) {
        result.reason="Warehouse limit reached"; return result;
    }
    if (command.type==CommandType::PlaceClaySource || command.type==CommandType::PlacePottery) {
        const Object kind=command.type==CommandType::PlaceClaySource ?
            Object::ClaySource:Object::Pottery;
        unsigned count=0;
        for (const auto& b:buildings_) if (b.placed && b.kind==kind) ++count;
        if (count>=building_limit(profile_,kind)) {
            result.reason=kind==Object::ClaySource ? "Clay source limit reached":
                "Pottery limit reached"; return result;
        }
        if (!scalable(profile_) && count>0 && (next_production_id_>=10 || next_courier_id_>=6)) {
            result.reason="Production ID limit reached"; return result;
        }
    }
    if ((command.type==CommandType::PlaceHousehold || command.type==CommandType::PlaceOriginalElitePlot) &&
        (scalable(profile_) ? std::count_if(buildings_.begin(),buildings_.end(),
            [](const BuildingState& b) { return b.placed && original_house_kind(b.kind); })>=
                static_cast<std::ptrdiff_t>(Rules::city_v10_household_limit) :
         profile_==RulesProfile::HouseholdV3 ? building(BuildingId::Household).placed :
         next_household_id_>=household_id_end)) {
        result.reason=profile_==RulesProfile::SettlementV4 ?
            "Four-household limit reached":"Household already exists"; return result;
    }
    if (command.type==CommandType::PlaceFarm && Rules::farm_cost>treasury_) {
        result.reason="Not enough money"; return result;
    }
    if (command.type==CommandType::PlaceFarm &&
        (scalable(profile_) ? std::count_if(buildings_.begin(),buildings_.end(),
            [](const BuildingState& b) { return b.placed && b.kind==Object::Farm; })>=
                static_cast<std::ptrdiff_t>(Rules::city_v10_farm_limit) :
         building(BuildingId::Farm).placed)) {
        result.reason="Farm limit reached"; return result;
    }
    if (command.type==CommandType::PlaceServicePost &&
        (scalable(profile_) ? std::count_if(buildings_.begin(),buildings_.end(),
            [](const BuildingState& b) { return b.placed && b.kind==Object::ServicePost; })>=
                static_cast<std::ptrdiff_t>(Rules::city_v10_service_post_limit) :
         building(BuildingId::ServicePost).placed)) {
        result.reason="Service post limit reached"; return result;
    }
    if (command.type==CommandType::PlaceMarket &&
        std::count_if(buildings_.begin(),buildings_.end(),[](const BuildingState& b) {
            return b.placed && b.kind==Object::Market;
        })>=static_cast<std::ptrdiff_t>(Rules::city_v11_market_limit)) {
        result.reason="Market limit reached"; return result;
    }
    if (command.type==CommandType::PlaceFireWatch &&
        std::count_if(buildings_.begin(),buildings_.end(),[](const BuildingState& b) {
            return b.kind==Object::FireWatch;
        })>=static_cast<std::ptrdiff_t>(Rules::fire_watch_limit)) {
        result.reason="Fire Watch limit reached"; return result;
    }
    if (command.type==CommandType::PlaceWell &&
        std::count_if(buildings_.begin(),buildings_.end(),[](const BuildingState& b) {
            return b.kind==Object::Well;
        })>=static_cast<std::ptrdiff_t>(Rules::well_limit)) {
        result.reason="Well limit reached"; return result;
    }
    if (command.type==CommandType::PlaceHealthPost &&
        std::count_if(buildings_.begin(),buildings_.end(),[](const BuildingState& b) {
            return b.kind==Object::HealthPost;
        })>=static_cast<std::ptrdiff_t>(Rules::health_post_limit)) {
        result.reason="Health Post limit reached"; return result;
    }
    if (command.type==CommandType::PlaceOriginalTheatre || command.type==CommandType::PlaceOriginalMusicSchool || command.type==CommandType::PlaceOriginalAcrobatSchool ||
        command.type==CommandType::PlaceOriginalDramaSchool || command.type==CommandType::PlaceOriginalDaoistShrine ||
        command.type==CommandType::PlaceOriginalBuddhistShrine || command.type==CommandType::PlaceOriginalConfucianAcademy) {
        const auto kind=*placed_object(command.type);
        if (std::count_if(buildings_.begin(),buildings_.end(),[&](const BuildingState& b){return b.kind==kind;})>=2) {
            result.reason="Service provider type limit reached";return result;
        }
    }
    if (command.type==CommandType::PlaceOriginalWaterWell &&
        std::count_if(buildings_.begin(),buildings_.end(),[](const BuildingState& b) {return b.kind==Object::OriginalWaterWell72;})>=2) {
        result.reason="Water Well limit reached";return result;
    }
    if (command.type==CommandType::PlaceOriginalAncestorShrine &&
        std::count_if(buildings_.begin(),buildings_.end(),[](const BuildingState& b) {
            return b.kind==Object::OriginalAncestorShrine214;
        })>=2) {
        result.reason="Ancestor shrine limit reached";return result;
    }
    if (road_revision_==UINT64_MAX ||
        (command.type==CommandType::PlaceRoad && roads_placed_total_==UINT64_MAX)) {
        result.reason="Road counter exhausted";result.diagnostic={BuildBlocker::CounterExhausted,command.cell,{}};return result;
    }
    const auto cost=construction_cost(command.type);
    if (cost>treasury_) return blocked(BuildBlocker::InsufficientFunds,command.cell);
    if(construction && *construction!=Object::Road && has_grower_navigation_session()) {
        for(const auto cell:building_footprint_cells(profile_,rule_version_,*construction,command.cell))
            if(grower_navigation_cell_claimed(cell) || fishing_boat_cell_claimed(cell) || hunting_actor_cell_claimed(cell)) {
                result.reason="Construction overlaps navigation experiment or its begun edge";return result;
            }
    }
    if(original_plantations_enabled() && construction && *construction!=Object::Road) {
        for(const auto cell:building_footprint_cells(profile_,rule_version_,*construction,command.cell))
            for(const auto& c:couriers_) if(c.role==CourierRole::OriginalPlantationGrower && c.phase!=CourierPhase::IdleAtWorkshop &&
                (!original_industry_plant(*construction) || command.building_id!=c.owner) &&
                (c.path.at(c.path_vertex)==cell || (c.edge_progress && c.path.at(c.path_vertex+1)==cell))) {
                result.reason="Construction overlaps an actual plantation worker or its begun edge";return result;
            }
    }
    if(seasonal_agriculture_enabled() && construction && *construction!=Object::Road) {
        for(const auto cell:building_footprint_cells(profile_,rule_version_,*construction,command.cell))
            for(const auto& c:couriers_) if(c.role==CourierRole::OriginalSeasonalHempGrower && c.phase!=CourierPhase::IdleAtWorkshop &&
                (c.path.at(c.path_vertex)==cell || (c.edge_progress && c.path.at(c.path_vertex+1)==cell))) {
                result.reason="Construction overlaps an actual Hemp Grower or its begun edge";return result;
            }
    }
    if(physical_food_growers_enabled() && construction && *construction!=Object::Road) {
        for(const auto cell:building_footprint_cells(profile_,rule_version_,*construction,command.cell))
            for(const auto& c:couriers_) if(c.role==CourierRole::OriginalFoodGrower && c.phase!=CourierPhase::IdleAtWorkshop &&
                (c.path.at(c.path_vertex)==cell || (c.edge_progress && c.path.at(c.path_vertex+1)==cell))) {
                result.reason="Construction overlaps an actual Food Grower or its begun edge";return result;
            }
    }
    if (cost>0 && construction_spent_total_>UINT64_MAX-static_cast<std::uint64_t>(cost)) {
        result.reason="Construction spending counter exhausted"; return result;
    }
    if (scalable(profile_) && command.type!=CommandType::PlaceRoad &&
        (next_building_id_==0 || next_building_id_==UINT32_MAX)) {
        result.reason="Building ID counter exhausted"; return result;
    }
    const bool creates_courier=command.type==CommandType::PlaceOriginalMill || command.type==CommandType::PlaceOriginalFoodShop || (original_venue_house_service_enabled() && command.type==CommandType::PlaceOriginalTheatre) || command.type==CommandType::PlaceClaySource ||
        command.type==CommandType::PlacePottery || command.type==CommandType::PlaceWarehouse ||
        command.type==CommandType::PlaceFarm || command.type==CommandType::PlaceServicePost ||
        command.type==CommandType::PlaceMarket || command.type==CommandType::PlaceFireWatch ||
        command.type==CommandType::PlaceHealthPost || command.type==CommandType::PlaceOriginalHempFarm ||
        command.type==CommandType::PlaceOriginalFoodFarm || command.type==CommandType::PlaceOriginalAncestorShrine || command.type==CommandType::PlaceOriginalWaterWell ||
        command.type==CommandType::PlaceOriginalDaoistShrine || command.type==CommandType::PlaceOriginalBuddhistShrine ||
        command.type==CommandType::PlaceOriginalConfucianAcademy || command.type==CommandType::PlaceOriginalMusicSchool ||
        command.type==CommandType::PlaceOriginalAcrobatSchool || command.type==CommandType::PlaceOriginalDramaSchool ||
        (construction && original_industry_source(*construction));
    if (original_production_enabled()) {
        if (original_safe_demolition_enabled()) {
            if (!original_production_ || !original_production_->safe_demolition) {
                result.reason="Missing safe demolition authority";return result;
            }
        }
        const auto counts=original_production_purchase_counts();
        if (command.type!=CommandType::PlaceRoad && counts.first>=Rules::original_production_building_limit) {
            result.reason="Original production building capacity reached";return result;
        }
        const bool plantation=original_plantations_enabled() && (command.type==CommandType::PlaceOriginalTeaCuringShed || command.type==CommandType::PlaceOriginalLacquerRefinery || command.type==CommandType::PlaceOriginalSilkwormShed);
        const std::size_t needed=(food_warehouses_enabled() && command.type==CommandType::PlaceWarehouse) ? 3U:
            (plantation || (physical_food_growers_enabled() && command.type==CommandType::PlaceOriginalFoodFarm) || (seasonal_agriculture_enabled() && command.type==CommandType::PlaceOriginalHempFarm) || command.type==CommandType::PlaceMarket || command.type==CommandType::PlaceWarehouse) ? 2U:creates_courier ? 1U:0U;
        const auto capacity=Rules::original_production_courier_limit;
        if (needed>capacity || counts.second>capacity-needed ||
            (original_safe_demolition_enabled() && (!next_courier_id_ || next_courier_id_-1>capacity-needed))) {
            result.reason="Original production courier capacity reached";return result;
        }
    }
    if (scalable(profile_) && creates_courier &&
        (next_courier_id_==0 || next_courier_id_==UINT32_MAX ||
         (food_warehouses_enabled() && command.type==CommandType::PlaceWarehouse && next_courier_id_>=UINT32_MAX-2) ||
         ((command.type==CommandType::PlaceMarket || (physical_food_growers_enabled() && command.type==CommandType::PlaceOriginalFoodFarm) || (seasonal_agriculture_enabled() && command.type==CommandType::PlaceOriginalHempFarm) || (original_production_enabled() && command.type==CommandType::PlaceWarehouse) || (original_plantations_enabled() && construction && (*construction==Object::OriginalTeaCuringShed237 || *construction==Object::OriginalLacquerRefinery238 || *construction==Object::OriginalSilkwormShed239))) && next_courier_id_==UINT32_MAX-1))) {
        result.reason="Courier ID counter exhausted"; return result;
    }
    return {true,true,"Placed",result.sequence,ticks_};
}
RoadBatchValidation World::validate_road_batch(std::span<const Cell> cells) const {
    RoadBatchValidation batch;
    if (cells.empty()) { batch.reason="Invalid road drag"; return batch; }
    if (cells.size()>256) { batch.reason="Road drag exceeds 256 cells"; return batch; }
    if (irrigation_enabled() && !irrigation_crossings_valid({},{},cells)) {
        batch.reason="Road batch would invalidate an irrigation crossing";return batch;
    }
    std::vector<Cell> new_cells;
    new_cells.reserve(cells.size());
    const auto record_blocker=[&](BuildDiagnostic diagnostic,const std::string& reason) {
        if (batch.diagnostic.blocker==BuildBlocker::None) {
            batch.diagnostic=diagnostic;batch.reason=reason;
        } else if (batch.additional_blockers.size()<16) batch.additional_blockers.push_back(diagnostic);
    };
    for (std::size_t ci=0;ci<cells.size();++ci) {
        const auto cell=cells[ci];
        const bool existing=object_at(cell)==Object::Road,passage=fixed_passage(cell),original=original_road(cell);
        const bool duplicate=std::find(new_cells.begin(),new_cells.end(),cell)!=new_cells.end();
        if (!permissions_ && (existing || duplicate)) continue;
        auto result=validate_impl({CommandType::PlaceRoad,cell},false);
        // Aggregate funds are checked after every cell/edge, so a terrain
        // blocker remains distinct from a batch which only lacks money.
        const bool allowed=result.accepted || (permissions_ &&
            result.diagnostic.blocker==BuildBlocker::InsufficientFunds);
        if (!allowed && result.diagnostic.blocker==BuildBlocker::None)
            result.diagnostic={BuildBlocker::CounterExhausted,cell,{}};
        if (permissions_) {
            batch.cell_diagnostics.push_back({cell,allowed,existing,passage,
                allowed ? BuildBlocker::None:result.diagnostic.blocker,original});
            if (!allowed) record_blocker(result.diagnostic,result.reason);
            if (ci && allowed && batch.cell_diagnostics[ci-1].allowed && cells[ci-1]!=cell) {
                const auto blocker=permissions_->transport_edge_blocker(cells[ci-1],cell);
                if (blocker!=BuildBlocker::None)
                    record_blocker({blocker,cell,TransportEdge{cells[ci-1],cell}},build_blocker_reason(blocker));
            }
        } else if (!allowed) {
            batch.reason=result.reason;batch.diagnostic=result.diagnostic;return batch;
        }
        if (allowed && !existing && !passage && !original && !duplicate)new_cells.push_back(cell);
    }
    if (batch.diagnostic.blocker!=BuildBlocker::None)return batch;
    const auto count=static_cast<std::uint64_t>(new_cells.size());
    const auto command_limit=original_influence_enabled() ? UINT64_MAX-1:UINT64_MAX;
    if (command_sequence_>command_limit || count>command_limit-command_sequence_) {
        batch.reason="Sandbox command counter exhausted"; return batch;
    }
    if (count>UINT64_MAX-road_revision_ || count>UINT64_MAX-roads_placed_total_) {
        batch.reason="Road counter exhausted"; return batch;
    }
    const auto cost=construction_cost(CommandType::PlaceRoad);
    if (cost<0 || (cost>0 && count>static_cast<std::uint64_t>(INT64_MAX/cost))) {
        batch.reason="Road cost overflow"; return batch;
    }
    const auto total=static_cast<std::int64_t>(count)*cost;
    if (permissions_) {
        // Cells and edges are valid even when the aggregate purchase cannot
        // be funded. Publish its exact cost without promising a partial build.
        batch.new_road_count=new_cells.size();
        batch.total_cost=total;
    }
    if (total>0 && total>treasury_) {
        batch.reason="Not enough money";batch.diagnostic={BuildBlocker::InsufficientFunds,{},{}};
        return batch;
    }
    if (total>0 && static_cast<std::uint64_t>(total)>UINT64_MAX-construction_spent_total_) {
        batch.reason="Construction spending counter exhausted"; return batch;
    }
    batch.accepted=true;
    batch.reason=new_cells.empty() ? (permissions_ && std::any_of(cells.begin(),cells.end(),
        [&](Cell p){return fixed_passage(p);}) ? "Fixed gate passage/roads already provide the connection":
        std::any_of(cells.begin(),cells.end(),[&](Cell p){return original_road(p);}) ?
            "Original road already available.":"Road already present"):"Road ready";
    batch.new_road_count=new_cells.size();
    batch.total_cost=total;
    return batch;
}

CommandResult World::execute_road_batch(std::span<const Cell> cells) {
    const auto batch=validate_road_batch(cells);
    if (!batch.accepted)
        return {false,false,batch.reason,command_sequence_==UINT64_MAX ? command_sequence_:
            command_sequence_+1,ticks_,batch.diagnostic};
    if (batch.new_road_count==0)
        return {true,false,batch.reason,command_sequence_+1,ticks_};
    auto candidate=*this;
    CommandResult last;
    for (const auto cell:cells) {
        if (candidate.road_cell(cell) || candidate.fixed_passage(cell)) continue;
        last=candidate.execute_impl({CommandType::PlaceRoad,cell},false,false,true);
        if (!last.accepted || !last.changed)
            return {false,false,last.reason,command_sequence_+1,ticks_};
    }
    if (production_profile(candidate.profile_)) candidate.refresh_routes();
    if (candidate.irrigation_enabled()) candidate.refresh_irrigation();
    *this=std::move(candidate);
    last.reason="Road placed";
    return last;
}

CommandResult World::execute(Command command) {
    auto result=execute_impl(command,true);
    if (irrigation_enabled() && result.accepted && result.changed) refresh_irrigation();
    return result;
}

CommandResult World::execute_impl(Command command,bool refresh_after,bool influence_prepared,bool irrigation_prepared) {
    if(command.type==CommandType::SetWarehouseFoodRoute||command.type==CommandType::SetShopMealRoute)return execute_food_routing_command(command);
    if(command.type==CommandType::PlaceOriginalSaltMine||command.type==CommandType::ConfigureSupplementImport||command.type==CommandType::ImportSpices)return execute_supplement_command(command);
    if(command.type==CommandType::SetMillRecipe) {
        auto result=validate(command);if(!result.accepted || !result.changed)return result;
        auto& rows=food_processing_->mills;
        std::find_if(rows.begin(),rows.end(),[&](const auto& m){return m.mill_id==command.building_id;})->requested_grade=command.recipe_grade;
        result.sequence=++command_sequence_;return result;
    }
    if (command.type==CommandType::PlaceOriginalHuntersTent) return execute_hunting_command(command);
    if (command.type==CommandType::PlaceOriginalFishingQuay) return execute_fishing_command(command);
    if (command.type==CommandType::PlaceIrrigationDitch || command.type==CommandType::RemoveIrrigationDitch ||
        command.type==CommandType::PlaceIrrigationPump) return execute_irrigation_command(command);
    if(command.type==CommandType::ConfigureLandTrade||command.type==CommandType::ImportPottery||command.type==CommandType::ExportPottery)return execute_land_trade_command(command);
    if(command.type==CommandType::PlaceSourceCellRamp) {
        const auto checked=validate_source_cell_ramp(command.cell,command.ramp_end);
        if(!checked.accepted)return {false,false,checked.reason,command_sequence_,ticks_,checked.diagnostic};
        // Surface construction can close lateral road edges. Publish only the
        // complete paid candidate with its derived index and refreshed routes.
        World candidate=*this;
        candidate.source_cell_ramps_.push_back(checked.ramp);
        candidate.index_source_cell_ramp(candidate.source_cell_ramps_.back());
        ++candidate.next_source_cell_ramp_id_;++candidate.command_sequence_;++candidate.road_revision_;
        candidate.treasury_-=source_cell_ramp_cost;
        candidate.construction_spent_total_+=std::uint64_t(source_cell_ramp_cost);
        candidate.cached_route_.reset();if(refresh_after)candidate.refresh_routes();
        performance::increment(performance::Counter::WorldExecutes);
        *this=std::move(candidate);
        return {true,true,"Authored source-cell ramp built; no upkeep or removal",command_sequence_,ticks_};
    }
    if (command.type==CommandType::PlaceOriginalElitePlot && !original_production_enabled())
        return validate(command);
    if (original_influence_enabled() && !influence_prepared) {
        const auto checked=validate_impl(command,!irrigation_prepared);
        if (!checked.accepted || !checked.changed) return checked;
        World candidate=*this;
        auto result=candidate.execute_impl(command,refresh_after,true,irrigation_prepared);
        if (result.accepted && result.changed) *this=std::move(candidate);
        return result;
    }
    if (command.type==CommandType::BeginAgricultureDrain ||
        (agriculture_reconfiguration_enabled() && command.type==CommandType::DemolishBuilding))
        return execute_agriculture_reconfiguration_command(command,refresh_after);
    if (original_safe_demolition_enabled() && command.type==CommandType::DemolishBuilding)
        return execute_original_safe_demolition(command,refresh_after);
    if (command.type==CommandType::PlaceOriginalInfluenceSource ||
        (original_influence_enabled() && command.type==CommandType::DemolishBuilding))
        return execute_original_influence_command(command,refresh_after);
    if (original_production_enabled()) {
        const auto checked=validate_impl(command,!irrigation_prepared);
        if (!checked.accepted) return checked;
    }
    if (original_economy_enabled() && !original_production_enabled() && command.type!=CommandType::PlaceRoad &&
        command.type!=CommandType::RemoveRoad && command.type!=CommandType::PlaceBridge &&
        command.type!=CommandType::PlaceRamp && command.type!=CommandType::PlaceHousehold)
        return validate(command);
    performance::increment(performance::Counter::WorldExecutes);
    if(command.type==CommandType::RemoveRamp)return validate(command);
    if(command.type==CommandType::PlaceRamp) {
        auto v=validate_ramp(command.cell,command.ramp_end);
        if(!v.accepted)return {false,false,v.reason,command_sequence_,ticks_,v.diagnostic};
        ramps_.push_back(v.link);index_ramp(ramps_.back());
        ++next_ramp_id_;++command_sequence_;++road_revision_;
        treasury_-=ramp_cost;construction_spent_total_+=std::uint64_t(ramp_cost);
        cached_route_.reset();if(refresh_after)refresh_routes();
        return {true,true,"Ramp built. Single level; no upkeep; removal unavailable in V1",command_sequence_,ticks_};
    }
    if(command.type==CommandType::RemoveBridge)return validate(command);
    if(command.type==CommandType::PlaceBridge) {
        auto validation=validate_bridge(command.cell,command.bridge_end);
        if(!validation.accepted)return {false,false,validation.reason,command_sequence_,ticks_,validation.diagnostic};
        bridges_.push_back(std::move(validation.span));
        index_bridge(bridges_.back());
        ++next_bridge_id_;++command_sequence_;++road_revision_;
        treasury_-=bridges_.back().paid_cost;construction_spent_total_+=std::uint64_t(bridges_.back().paid_cost);
        cached_route_.reset();if(refresh_after)refresh_routes();
        return {true,true,"Bridge built. No upkeep; whole-span removal unavailable in V1",command_sequence_,ticks_};
    }
    auto result=validate_impl(command,!irrigation_prepared);
    if ((city_profile(profile_) || command.type==CommandType::DemolishBuilding) && !result.accepted)
        return result;
    ++command_sequence_;
    result.sequence=command_sequence_;
    if (!result.accepted || !result.changed) return result;
    if (command.type==CommandType::SetBuildingOperation) {
        mutable_building(command.building_id).operating_enabled=command.operating_enabled;
        if (original_production_enabled() && !command.operating_enabled) {
            cancel_original_market(command.building_id);cancel_original_food(command.building_id);cancel_original_auxiliary(command.building_id);
        }
        return result;
    }
    if (command.type==CommandType::SetBuildingWorkforcePriority) {
        mutable_building(command.building_id).workforce_priority=command.workforce_priority;
        return result;
    }
    if (command.type==CommandType::DemolishBuilding) {
        const auto id=command.building_id;
        const auto& b=building(id);
        // Preserve historical accounting before erasing the entity. All physical
        // stocks/reservations/recipes are zero by the shared validation above.
        ++demolition_history_.buildings;
        if (b.kind==Object::ClaySource) demolition_history_.clay_extracted+=b.clay_extracted;
        if (b.kind==Object::Pottery) demolition_history_.pottery_completed+=b.recipes_completed;
        if (b.kind==Object::Farm) demolition_history_.food_produced+=b.food_produced;
        if (original_house_kind(b.kind)) {
            demolition_history_.pottery_consumed+=b.consumed_total;
            demolition_history_.food_consumed+=b.food_consumed_total;
            demolition_history_.taxes+=household_tax_contributed(id);
        }
        const auto type=b.kind==Object::ClaySource ? CommandType::PlaceClaySource:
            b.kind==Object::Pottery ? CommandType::PlacePottery:
            b.kind==Object::Warehouse ? CommandType::PlaceWarehouse:
            original_house_kind(b.kind) ? CommandType::PlaceHousehold:
            b.kind==Object::Farm ? CommandType::PlaceFarm:
            b.kind==Object::ServicePost ? CommandType::PlaceServicePost:
            b.kind==Object::FireWatch ? CommandType::PlaceFireWatch:
            b.kind==Object::Well ? CommandType::PlaceWell:
            b.kind==Object::HealthPost ? CommandType::PlaceHealthPost:CommandType::PlaceMarket;
        demolition_history_.construction_spent+=static_cast<std::uint64_t>(construction_cost(type));
        for (const auto cell:building_footprint_cells(profile_,rule_version_,b.kind,b.cell)) {
            objects_[index(cell)]=Object::Empty; owners_[index(cell)]=0;
        }
        std::erase_if(couriers_,[&](const CourierState& c) { return c.owner==id; });
        for (auto& c:couriers_) {
            if (c.last_dispatched_target==id) c.last_dispatched_target.reset();
            if (c.last_dispatched_pottery==id) c.last_dispatched_pottery.reset();
            if (c.target==id) c.target=c.owner; // Only idle references can reach here.
        }
        if (last_dispatched_household_==id) last_dispatched_household_.reset();
        if (last_dispatched_food_household_==id) last_dispatched_food_household_.reset();
        if (last_dispatched_service_household_==id) last_dispatched_service_household_.reset();
        std::erase_if(buildings_,[&](const BuildingState& value) { return value.id==id; });
        tick_staffed_.clear(); tick_staffing_active_=false;
        ++road_revision_;
        cached_route_.reset();
        if (refresh_after) refresh_routes();
        result.reason="Building demolished. No refund.";
        return result;
    }
    const auto add_v10_building=[&](Object kind)->BuildingState& {
        const auto id=static_cast<BuildingId>(next_building_id_++);
        buildings_.push_back(BuildingState{id,kind,command.cell,true});
        for (const auto cell:building_footprint_cells(profile_,rule_version_,kind,command.cell)) {
            objects_[index(cell)]=kind;
            owners_[index(cell)]=static_cast<std::uint32_t>(id);
        }
        return buildings_.back();
    };
    const auto add_v10_courier=[&](BuildingId owner,CourierRole role,Good good) {
        CourierState courier;
        courier.id=static_cast<CourierId>(next_courier_id_++);
        courier.role=role; courier.owner=owner; courier.target=owner;
        courier.good=good; courier.enabled=true;
        couriers_.push_back(std::move(courier));
    };
    switch (command.type) {
    case CommandType::PlaceOriginalMill:
    case CommandType::PlaceOriginalFoodShop: {
        const auto kind=*placed_object(command.type);
        const auto parent=kind==Object::OriginalFoodShop66 ? food_shop_parent(command.cell):std::optional<BuildingId>{};
        auto& b=add_v10_building(kind);b.placed_tick=ticks_;
        processed_food_->stocks.push_back(ProcessedFoodStock{b.id});
        if(kind==Object::OriginalMill53)food_processing_->mills.push_back(MillProcessing{b.id});
        else {food_processing_->shops.push_back({b.id,*parent});if(advanced_food_logistics_)advanced_food_logistics_->shops.push_back({b.id});}
        if(salt_spices_meals_&&kind==Object::OriginalMill53)salt_spices_meals_->stocks.push_back({b.id});
        add_v10_courier(b.id,kind==Object::OriginalMill53 ? CourierRole::OriginalMealsToShop:CourierRole::OriginalMealsToHouse,Good::Food);
        break;
    }
    case CommandType::SetWarehouseFoodRoute:
    case CommandType::SetShopMealRoute:
    case CommandType::SetMillRecipe: throw std::logic_error("recipe/routing command bypassed its handler");
    case CommandType::PlaceOriginalFishingQuay:
    case CommandType::PlaceOriginalHuntersTent:
    case CommandType::PlaceIrrigationDitch:
    case CommandType::RemoveIrrigationDitch:
    case CommandType::PlaceIrrigationPump:
        throw std::logic_error("Irrigation command bypassed its dedicated transaction");
    case CommandType::PlaceOriginalLoggingShed:
    case CommandType::PlaceOriginalBronzeSmelter:
    case CommandType::PlaceOriginalBronzewareMaker:
    case CommandType::PlaceOriginalLacquerwareMaker:
    case CommandType::PlaceOriginalPaperMaker:
    case CommandType::PlaceOriginalWeaver:
    case CommandType::PlaceOriginalTeaCuringShed:
    case CommandType::PlaceOriginalLacquerRefinery:
    case CommandType::PlaceOriginalSilkwormShed:
    case CommandType::PlaceOriginalTeaBush:
    case CommandType::PlaceOriginalLacquerTree:
    case CommandType::PlaceOriginalMulberryTree:
    {
        const auto kind=*placed_object(command.type);auto& body=add_v10_building(kind);body.placed_tick=ticks_;
        if (original_industry_source(kind)) {
            OriginalIndustrySource source;source.building_id=body.id;
            original_production_->industry.sources.push_back(source);
            const bool luxury=original_industry_goods::output(kind).has_value();
            if (luxury || kind==Object::OriginalPaperMaker45) original_goods_->stocks.push_back({body.id,{}});
            if (kind!=Object::OriginalTeaCuringShed237) original_production_->industry.auxiliary.push_back({body.id});
            if (kind==Object::OriginalBronzeSmelter39) original_production_->industry.managed_ore.push_back({body.id});
            add_v10_courier(body.id,luxury ? CourierRole::OriginalLuxuryToWarehouse:CourierRole::OriginalAuxToWarehouse,luxury ? Good::Pottery:Good::Goods);
            if(original_plantations_enabled() && (kind==Object::OriginalTeaCuringShed237 || kind==Object::OriginalLacquerRefinery238 || kind==Object::OriginalSilkwormShed239)) {
                add_v10_courier(body.id,CourierRole::OriginalPlantationGrower,Good::Goods);
                plantations_->sources.push_back({body.id,couriers_.back().id,0,{}});
            }
        } else if(original_plantations_enabled()) {
            plantations_->plants.push_back({body.id,command.building_id,0,0,0,0,0,{}});
            if(seasonal_agriculture_enabled()) {
                SeasonalPlant plant;plant.plant_id=body.id;plant.source_id=command.building_id;
                seasonal_agriculture_->plants.push_back(std::move(plant));
                if(irrigation_productivity_enabled())irrigation_productivity_->work.push_back({body.id});
            }
        } else {
            const auto source=std::lower_bound(original_production_->industry.sources.begin(),original_production_->industry.sources.end(),command.building_id,
                [](const auto& row,BuildingId id){return row.building_id<id;});
            source->plant_id=body.id;
        }
        break;
    }
    case CommandType::PlaceOriginalMusicSchool: {
        auto& source=add_v10_building(Object::OriginalMusicSchool211);source.placed_tick=ticks_;
        if (original_music_venues_enabled()) {
            add_v10_courier(source.id,CourierRole::OriginalMusicPerformer,Good::Goods);
            original_production_->culture->schools.push_back({source.id,couriers_.back().id});
        } else {
            original_production_->services.providers.push_back({source.id,OriginalServiceProviderType::Music211});
            add_v10_courier(source.id,CourierRole::OriginalMusic,Good::Goods);
        }
        break;
    }
    case CommandType::PlaceOriginalTheatre: {
        auto& venue=add_v10_building(Object::OriginalTheatre75);venue.placed_tick=ticks_;
        original_production_->culture->venues.push_back({venue.id});
        if (original_venue_house_service_enabled()) {
            add_v10_courier(venue.id,CourierRole::OriginalVenueMusic,Good::Goods);
            original_production_->services.providers.push_back({venue.id,OriginalServiceProviderType::Theatre75});
            original_production_->culture->venue_house_service->sources.push_back({venue.id,couriers_.back().id});
        }
        break;
    }
    case CommandType::PlaceOriginalAcrobatSchool: {
        auto& source=add_v10_building(Object::OriginalAcrobatSchool212);source.placed_tick=ticks_;
        original_production_->services.providers.push_back({source.id,OriginalServiceProviderType::Acrobat212});
        add_v10_courier(source.id,CourierRole::OriginalAcrobat,Good::Goods);break;
    }
    case CommandType::PlaceOriginalDramaSchool: {
        auto& source=add_v10_building(Object::OriginalDramaSchool213);source.placed_tick=ticks_;
        original_production_->services.providers.push_back({source.id,OriginalServiceProviderType::Drama213});
        add_v10_courier(source.id,CourierRole::OriginalDrama,Good::Goods);break;
    }
    case CommandType::PlaceOriginalDaoistShrine: {
        auto& source=add_v10_building(Object::OriginalDaoistShrine215);source.placed_tick=ticks_;
        original_production_->services.providers.push_back({source.id,OriginalServiceProviderType::Daoist215});
        add_v10_courier(source.id,CourierRole::OriginalDaoist,Good::Goods);break;
    }
    case CommandType::PlaceOriginalBuddhistShrine: {
        auto& source=add_v10_building(Object::OriginalBuddhistShrine217);source.placed_tick=ticks_;
        original_production_->services.providers.push_back({source.id,OriginalServiceProviderType::Buddhist217});
        add_v10_courier(source.id,CourierRole::OriginalBuddhist,Good::Goods);break;
    }
    case CommandType::PlaceOriginalConfucianAcademy: {
        auto& source=add_v10_building(Object::OriginalConfucianAcademy219);source.placed_tick=ticks_;
        original_production_->services.providers.push_back({source.id,OriginalServiceProviderType::Confucian219});
        original_production_->industry.auxiliary.push_back({source.id});
        add_v10_courier(source.id,CourierRole::OriginalConfucian,Good::Goods);break;
    }
    case CommandType::PlaceOriginalWaterWell: {
        auto& well=add_v10_building(Object::OriginalWaterWell72);well.placed_tick=ticks_;
        original_production_->water.providers.push_back({well.id});
        add_v10_courier(well.id,CourierRole::OriginalWater,Good::Goods);
        break;
    }
    case CommandType::PlaceOriginalAncestorShrine: {
        auto& shrine=add_v10_building(Object::OriginalAncestorShrine214);shrine.placed_tick=ticks_;
        original_production_->services.providers.push_back({shrine.id,OriginalServiceProviderType::Ancestor214});
        add_v10_courier(shrine.id,CourierRole::OriginalAncestor,Good::Goods);break;
    }
    case CommandType::PlaceOriginalFoodFarm: {
        auto& farm=add_v10_building(Object::OriginalFoodFarm);farm.placed_tick=ticks_;
        if(original_agriculture_enabled()) with_agriculture_food([&](auto& food){food.farms.push_back({farm.id});using Stock=typename std::remove_cvref_t<decltype(food.stocks)>::value_type;food.stocks.push_back(Stock{farm.id});});
        else {original_production_->food.farms.push_back({farm.id,std::nullopt,OriginalFoodCrop::Wheat,0});
            original_production_->food.stocks.push_back(OriginalFoodStock{farm.id});}
        if(multi_field_agriculture_enabled())multi_field_agriculture_->farms.push_back({farm.id,{}});
        add_v10_courier(farm.id,CourierRole::OriginalFoodToMarket,Good::Food);
        if(physical_food_growers_enabled()) {
            add_v10_courier(farm.id,CourierRole::OriginalFoodGrower,Good::Food);
            physical_food_growers_->farms.push_back({farm.id,couriers_.back().id,0,0,{}});
        }
        break;
    }
    case CommandType::PlaceOriginalWheatField:
    case CommandType::PlaceOriginalMilletField:
    case CommandType::PlaceOriginalRiceField:
    case CommandType::PlaceOriginalCabbageField:
    case CommandType::PlaceOriginalSoybeanField: {
        const auto kind=*placed_object(command.type);
        const auto parent=original_agriculture_enabled() ? agriculture_farm_for_field(command.cell,command.building_id):std::nullopt;
        auto& field=add_v10_building(kind);field.placed_tick=ticks_;
        if(original_agriculture_enabled()) {
            const auto crop=command.type==CommandType::PlaceOriginalWheatField ? AgricultureCrop::Wheat:
                command.type==CommandType::PlaceOriginalMilletField ? AgricultureCrop::Millet:
                command.type==CommandType::PlaceOriginalRiceField ? AgricultureCrop::Rice:
                command.type==CommandType::PlaceOriginalCabbageField ? AgricultureCrop::Cabbage:AgricultureCrop::Soybean;
            with_agriculture_food([&](auto& food){food.fields.push_back({field.id,*parent,crop});});
            if(multi_field_agriculture_enabled())multi_field_agriculture_->fields.push_back({field.id,*parent,0});
            if(physical_food_growers_enabled())physical_food_growers_->fields.push_back({field.id,*parent,0,{}});
            if(seasonal_agriculture_enabled()) {
                SeasonalFoodField work;work.field_id=field.id;work.farm_id=*parent;
                seasonal_agriculture_->fields.push_back(std::move(work));
                if(irrigation_productivity_enabled())irrigation_productivity_->work.push_back({field.id});
            }
            break;
        }
        const auto farm=std::find_if(original_production_->food.farms.begin(),original_production_->food.farms.end(),
            [&](const auto& row){return row.farm_id==command.building_id;});
        farm->field_id=field.id;farm->crop=kind==Object::OriginalWheatField ? OriginalFoodCrop::Wheat:OriginalFoodCrop::Millet;
        break;
    }
    case CommandType::PlaceOriginalHempFarm: {
        auto& farm=add_v10_building(Object::OriginalHempFarm);farm.placed_tick=ticks_;
        original_production_->hemp_farms.push_back({farm.id,std::nullopt,0});
        original_goods_->stocks.push_back({farm.id,{}});
        add_v10_courier(farm.id,CourierRole::OriginalHempToWarehouse,Good::Goods);
        if(seasonal_agriculture_enabled()) {
            add_v10_courier(farm.id,CourierRole::OriginalSeasonalHempGrower,Good::Goods);
            SeasonalHempFarm source;source.farm_id=farm.id;source.courier_id=couriers_.back().id;
            seasonal_agriculture_->hemp_farms.push_back(std::move(source));
        }
        break;
    }
    case CommandType::PlaceOriginalHempField: {
        auto& field=add_v10_building(Object::OriginalHempField);field.placed_tick=ticks_;
        const auto farm=std::find_if(original_production_->hemp_farms.begin(),original_production_->hemp_farms.end(),
            [&](const auto& row){return row.farm_id==command.building_id;});
        farm->field_id=field.id;
        append_hemp_epoch(farm->farm_id,field.id);
        if(irrigation_productivity_enabled())irrigation_productivity_->work.push_back({field.id});
        break;
    }
    case CommandType::PlaceRoad:
        objects_[index(command.cell)]=Object::Road;
        ++roads_placed_total_;
        break;
    case CommandType::RemoveRoad:
        objects_[index(command.cell)]=Object::Empty;
        ++roads_removed_total_;
        for (auto& courier:couriers_) {
            if (courier.phase==CourierPhase::IdleAtWorkshop || courier.route_pending) continue;
            // Historical points are harmless. Only a removed future point
            // invalidates a route that has not yet been traversed.
            for (std::size_t i=courier.path_vertex+1;i<courier.path.size();++i)
                if (courier.path[i]==command.cell) { mark_route_pending(courier); break; }
        }
        break;
    case CommandType::PlaceWorkshop:
        objects_[index(command.cell)]=Object::Workshop;
        workshop_=command.cell;
        break;
    case CommandType::PlaceWarehouse:
        objects_[index(command.cell)]=Object::Warehouse;
        if (scalable(profile_)) {
            auto& b=add_v10_building(Object::Warehouse);
            b.placed_tick=ticks_;
            add_v10_courier(b.id,market_profile(profile_) ?
                CourierRole::MarketPotteryInbound:CourierRole::Household,Good::Pottery);
            if (original_production_enabled()) {
                original_goods_->stocks.push_back({b.id,{}});original_production_->industry.auxiliary.push_back({b.id});
                add_v10_courier(b.id,CourierRole::OriginalAuxSupplier,Good::Goods);
                if(food_warehouses_enabled()) {
                    processed_food_->stocks.push_back(ProcessedFoodStock{b.id});
                    food_warehouses_->warehouses.push_back(FoodWarehouseHistory{b.id});
                    if(advanced_food_logistics_)advanced_food_logistics_->warehouses.push_back({b.id});
                    add_v10_courier(b.id,CourierRole::OriginalWarehouseFood,Good::Food);
                }
            }
        } else if (production_profile(profile_)) {
            auto& b=mutable_building(BuildingId::Warehouse);
            b.placed=true; b.kind=Object::Warehouse; b.cell=command.cell;
            owners_[index(command.cell)]=static_cast<std::uint32_t>(b.id);
        } else warehouse_=command.cell;
        break;
    case CommandType::PlaceClaySource: {
        objects_[index(command.cell)]=Object::ClaySource;
        if (scalable(profile_)) {
            auto& b=add_v10_building(Object::ClaySource);
            b.placed_tick=ticks_;
            add_v10_courier(b.id,CourierRole::Clay,Good::Clay);
            break;
        }
        const auto id=building(BuildingId::ClaySource).placed ?
            static_cast<BuildingId>(next_production_id_++):BuildingId::ClaySource;
        auto& b=mutable_building(id);
        b.placed=true; b.kind=Object::ClaySource; b.cell=command.cell;
        if (industry_profile(profile_)) b.placed_tick=ticks_;
        owners_[index(command.cell)]=static_cast<std::uint32_t>(b.id);
        auto& courier=mutable_courier(id==BuildingId::ClaySource ? CourierId::Clay:
            static_cast<CourierId>(next_courier_id_++));
        courier.role=CourierRole::Clay; courier.owner=id; courier.target=BuildingId::Pottery;
        courier.good=Good::Clay; courier.enabled=true;
        break;
    }
    case CommandType::PlacePottery: {
        objects_[index(command.cell)]=Object::Pottery;
        if (scalable(profile_)) {
            auto& b=add_v10_building(Object::Pottery);
            b.placed_tick=ticks_;
            add_v10_courier(b.id,CourierRole::Pottery,Good::Pottery);
            break;
        }
        const auto id=building(BuildingId::Pottery).placed ?
            static_cast<BuildingId>(next_production_id_++):BuildingId::Pottery;
        auto& b=mutable_building(id);
        b.placed=true; b.kind=Object::Pottery; b.cell=command.cell;
        if (industry_profile(profile_)) b.placed_tick=ticks_;
        owners_[index(command.cell)]=static_cast<std::uint32_t>(b.id);
        auto& courier=mutable_courier(id==BuildingId::Pottery ? CourierId::Pottery:
            static_cast<CourierId>(next_courier_id_++));
        courier.role=CourierRole::Pottery; courier.owner=id; courier.target=BuildingId::Warehouse;
        courier.good=Good::Pottery; courier.enabled=true;
        break;
    }
    case CommandType::PlaceOriginalElitePlot:
    case CommandType::PlaceHousehold: {
        const auto kind=command.type==CommandType::PlaceOriginalElitePlot ? Object::OriginalElitePlot:Object::Household;
        objects_[index(command.cell)]=kind;
        if (scalable(profile_)) {
            auto& b=add_v10_building(kind);
            b.placed_tick=ticks_;
            if (original_economy_enabled()) {
                original_economy_->houses.push_back(OriginalHouseState{b.id});
                if (original_elite_house_kind(kind)) original_economy_->houses.back().house.type=original::HouseType::EliteUnoccupied;
            } else b.population=Rules::household_initial_population;
            if (original_production_enabled()) {
                original_production_->house_consumption.push_back(OriginalHouseConsumptionState{b.id});
                OriginalHousingHouse housing;housing.building_id=b.id;original_production_->housing.houses.push_back(housing);
                OriginalFinanceHouse finance;finance.building_id=b.id;original_production_->finance.houses.push_back(finance);
                OriginalWaterHouseState water;water.building_id=b.id;original_production_->water.houses.push_back(water);
                if(original_agriculture_enabled()) with_agriculture_food([&](auto& food){using Stock=typename std::remove_cvref_t<decltype(food.stocks)>::value_type;food.stocks.push_back(Stock{b.id});});
                else original_production_->food.stocks.push_back(OriginalFoodStock{b.id});
            }
            break;
        }
        const auto id=static_cast<BuildingId>(next_household_id_);
        auto& b=mutable_building(id);
        b.placed=true; b.kind=Object::Household; b.cell=command.cell; b.placed_tick=ticks_;
        if (population_profile(profile_)) b.population=Rules::household_initial_population;
        owners_[index(command.cell)]=static_cast<std::uint32_t>(b.id);
        mutable_courier(CourierId::Household).enabled=true;
        ++next_household_id_;
        break;
    }
    case CommandType::PlaceFarm: {
        objects_[index(command.cell)]=Object::Farm;
        if (scalable(profile_)) {
            auto& farm=add_v10_building(Object::Farm);
            farm.placed_tick=ticks_;
            add_v10_courier(farm.id,market_profile(profile_) ?
                CourierRole::MarketFoodInbound:CourierRole::Food,Good::Food);
            break;
        }
        auto& farm=mutable_building(BuildingId::Farm);
        farm.placed=true; farm.kind=Object::Farm; farm.cell=command.cell; farm.placed_tick=ticks_;
        owners_[index(command.cell)]=static_cast<std::uint32_t>(farm.id);
        mutable_courier(CourierId::Food).enabled=true;
        break;
    }
    case CommandType::PlaceHealthPost: {
        auto& post=add_v10_building(Object::HealthPost);
        post.placed_tick=ticks_;
        add_v10_courier(post.id,CourierRole::HealthWorker,Good::Goods);
        if (original_production_enabled()) original_production_->services.providers.push_back(
            {post.id,OriginalServiceProviderType::Herbalist207});
        break;
    }
    case CommandType::PlaceWell: {
        auto& well=add_v10_building(Object::Well);
        well.placed_tick=ticks_;
        break;
    }
    case CommandType::PlaceFireWatch: {
        auto& watch=add_v10_building(Object::FireWatch);
        watch.placed_tick=ticks_;
        add_v10_courier(watch.id,CourierRole::FireInspector,Good::Goods);
        break;
    }
    case CommandType::PlaceServicePost: {
        objects_[index(command.cell)]=Object::ServicePost;
        if (scalable(profile_)) {
            auto& post=add_v10_building(Object::ServicePost);
            post.placed_tick=ticks_;
            add_v10_courier(post.id,CourierRole::Service,Good::Goods);
            if (original_production_enabled()) original_production_->services.providers.push_back(
                {post.id,OriginalServiceProviderType::Acupuncture208});
            break;
        }
        auto& post=mutable_building(BuildingId::ServicePost);
        post.placed=true; post.kind=Object::ServicePost; post.cell=command.cell;
        post.placed_tick=ticks_;
        owners_[index(command.cell)]=static_cast<std::uint32_t>(post.id);
        mutable_courier(CourierId::Service).enabled=true;
        break;
    }
    case CommandType::PlaceMarket: {
        objects_[index(command.cell)]=Object::Market;
        auto& market=add_v10_building(Object::Market);
        market.placed_tick=ticks_;
        const auto id=market.id;
        add_v10_courier(id,CourierRole::MarketPotteryDistribution,Good::Pottery);
        if (original_production_enabled()) {
            original_goods_->stocks.push_back({id,{}});
            if(original_agriculture_enabled()) with_agriculture_food([&](auto& food){using Stock=typename std::remove_cvref_t<decltype(food.stocks)>::value_type;food.stocks.push_back(Stock{id});});
            else original_production_->food.stocks.push_back(OriginalFoodStock{id});
            add_v10_courier(id,CourierRole::OriginalFoodToHouse,Good::Food);
            if(food_warehouses_enabled())food_warehouses_->markets.push_back(FoodWarehouseMarket{id});
            if(advanced_food_logistics_)advanced_food_logistics_->markets.push_back({id});
        }
        else add_v10_courier(id,CourierRole::MarketFoodDistribution,Good::Food);
        break;
    }
    case CommandType::PlaceOriginalInfluenceSource:
    case CommandType::SetBuildingOperation:
    case CommandType::SetBuildingWorkforcePriority:
    case CommandType::DemolishBuilding:
    case CommandType::PlaceRamp:
    case CommandType::ConfigureLandTrade:
    case CommandType::ImportPottery:
    case CommandType::ExportPottery:
    case CommandType::PlaceSourceCellRamp:
    case CommandType::RemoveRamp:
    case CommandType::PlaceBridge:
    case CommandType::RemoveBridge:
        throw std::logic_error("operation command reached placement path");
    }
    if (city_profile(profile_)) {
        const auto cost=construction_cost(command.type);
        treasury_-=cost;
        construction_spent_total_+=static_cast<std::uint64_t>(cost);
    }
    if (original_production_enabled() && placed_object(command.type) &&
        original_influence_model(*placed_object(command.type))) rebuild_original_influence_cache();
    ++road_revision_;
    cached_route_.reset();
    if(original_plantations_enabled()) for(auto& c:couriers_) {
        if(c.role!=CourierRole::OriginalPlantationGrower || c.phase==CourierPhase::IdleAtWorkshop || c.route_pending) continue;
        for(std::size_t i=c.path_vertex+1;i<c.path.size();++i)
            if(!plantation_edge_allowed(c.path[i-1],c.path[i],c.owner,c.target)) {mark_route_pending(c);break;}
    }
    if(seasonal_agriculture_enabled()) for(auto& c:couriers_) {
        if(c.role!=CourierRole::OriginalSeasonalHempGrower || c.phase==CourierPhase::IdleAtWorkshop || c.route_pending) continue;
        for(std::size_t i=c.path_vertex+1;i<c.path.size();++i)
            if(!seasonal_hemp_edge_allowed(c.path[i-1],c.path[i],c.owner,c.target)) {mark_route_pending(c);break;}
    }
    if(physical_food_growers_enabled()) for(auto& c:couriers_) {
        if(c.role!=CourierRole::OriginalFoodGrower || c.phase==CourierPhase::IdleAtWorkshop || c.route_pending || physical_food_grower_stationary(c)) continue;
        for(std::size_t i=c.path_vertex+1;i<c.path.size();++i)
            if(!physical_food_grower_edge_allowed(c.path[i-1],c.path[i],c.owner,c.target)) {mark_route_pending(c);break;}
    }
    if (refresh_after && production_profile(profile_)) refresh_routes();
    return result;
}

std::optional<std::vector<Cell>> World::find_route() const {
    if (!workshop_ || !warehouse_) return std::nullopt;
    return find_route(*workshop_,*warehouse_);
}

std::optional<std::vector<Cell>> World::find_route(Cell start,Cell goal) const {
    if (!in_bounds(start) || !in_bounds(goal) || start==goal) return std::nullopt;
    const auto start_kind=object_at(start),goal_kind=object_at(goal);
    if ((start_kind==Object::Empty && !transport_cell(start)) || goal_kind==Object::Empty ||
        goal_kind==Object::Road) return std::nullopt;
    const auto start_index=index(start);
    std::vector<std::size_t> previous(objects_.size(),objects_.size());
    std::deque<Cell> queue;
    BfsDiagnostics diagnostics;
    previous[start_index]=start_index;
    queue.push_back(start);
    while (!queue.empty()) {
        ++diagnostics.visited;
        const auto current=queue.front(); queue.pop_front();
        for (const auto delta:neighbors) {
            const auto next=add(current,delta);
            if (!in_bounds(next) || previous[index(next)]!=objects_.size()) continue;
            if (next==goal) {
                if ((current==start && !road_cell(start)) ||
                    (permissions_ && (!road_cell(current) ||
                     !permission_edge_allowed(current,next)))) continue;
                // New dispatches require an intervening road; a courier
                // already on a road may finish with one adjacent edge.
                previous[index(next)]=index(current);
                std::vector<Cell> route;
                auto at=index(next);
                while (at!=start_index) {
                    route.push_back({static_cast<int>(at%static_cast<std::size_t>(width_)),
                                     static_cast<int>(at/static_cast<std::size_t>(width_))});
                    at=previous[at];
                }
                route.push_back(start);
                std::reverse(route.begin(),route.end());
                return route;
            }
            if (!transport_cell(next)) continue;
            if (!permission_edge_allowed(current,next)) continue;
            previous[index(next)]=index(current);
            queue.push_back(next);
        }
    }
    return std::nullopt;
}

bool building_footprint_contains(const WorldSnapshot& state,BuildingId id,Cell cell) {
    const auto body=std::lower_bound(state.buildings.begin(),state.buildings.end(),id,
        [](const auto& b,BuildingId key){return b.id<key;});
    if(body==state.buildings.end() || body->id!=id) return false;
    if(body->kind==Object::OriginalFishingQuay) {
        if(!simulation::playable_fishing_enabled(state.profile,state.rule_version) || !state.fishing) return false;
        const auto quay=std::find_if(state.fishing->quays.begin(),state.fishing->quays.end(),[&](const auto& q){return q.quay_id==id;});
        if(quay==state.fishing->quays.end()) return false;
        const auto shape=original::fishing_quay_geometry(body->cell,quay->orientation);
        return std::find(shape.occupied.begin(),shape.occupied.end(),cell)!=shape.occupied.end();
    }
    return building_footprint_contains(state.profile,state.rule_version,body->kind,body->cell,cell);
}
bool World::building_contains(BuildingId id,Cell cell) const {
    const auto& body=building(id);
    if(agriculture_reconfiguration_enabled() && !body.placed) return false;
    if(body.kind==Object::OriginalFishingQuay) {
        if(!fishing_) return false;
        const auto quay=std::find_if(fishing_->quays.begin(),fishing_->quays.end(),[&](const auto& q){return q.quay_id==id;});
        if(quay==fishing_->quays.end()) return false;
        const auto shape=original::fishing_quay_geometry(body.cell,quay->orientation);
        return std::find(shape.occupied.begin(),shape.occupied.end(),cell)!=shape.occupied.end();
    }
    return building_footprint_contains(profile_,rule_version_,body.kind,body.cell,cell);
}
CommandResult World::validate_hunting_command(Command command) const {
    CommandResult result{false,false,"Hunters Tent requires explicit Playable Hunting",command_sequence_,ticks_};
    if(!playable_hunting_enabled() || !hunting_ || (!hunting_food_ && !processed_food_) || command.type!=CommandType::PlaceOriginalHuntersTent) return result;
    if(command.orientation!=0) {result.reason="Hunters Tent has no oriented construction";return result;}
    if(!original_rules_model_ || !original_rules_model_->supports_building(original::ModelBuilding::HuntersTent)) return result;
    const auto cost=construction_cost(command.type);
    const auto workers=original_rules_model_->building_value(original::ModelBuilding::HuntersTent,original::BuildingField::Employees);
    if(cost<=0 || workers<=0 || workers>INT16_MAX) {result.reason="Hunters Tent needs positive prepared source cost and workforce";return result;}
    if(command.cell.x<0 || command.cell.y<0 || command.cell.x>width_-2 || command.cell.y>height_-2) {
        result.reason="Hunters Tent complete2x2 footprint outside map";return result;
    }
    for(const auto cell:building_footprint_cells(profile_,rule_version_,Object::OriginalHuntersTent,command.cell)) {
        if(!buildable(cell) || object_at(cell)!=Object::Empty || bridge_at(cell) || bridge_bank_at(cell) ||
            ramp_endpoint(cell) || source_cell_ramp_claim(cell) || fixed_passage(cell) ||
            permissions_->cell_height(cell)!=permissions_->cell_height(command.cell) || grower_navigation_cell_claimed(cell) || fishing_boat_cell_claimed(cell) || hunting_actor_cell_claimed(cell) ||
            (irrigation_ && std::any_of(irrigation_->ditches.begin(),irrigation_->ditches.end(),[&](const auto& row){return row.cell==cell;}))) {
            result.reason="Hunters Tent requires its complete unoccupied permitted flat land footprint";return result;
        }
        for(const auto& c:couriers_) if(c.phase!=CourierPhase::IdleAtWorkshop && !c.path.empty() &&
            (c.path.at(c.path_vertex)==cell || (c.edge_progress && c.path.at(c.path_vertex+1)==cell))) {
            result.reason="Hunters Tent overlaps an actual worker or begun edge";return result;
        }
    }
    const auto channels=couriers_.size()+(fishing_ ? fishing_->quays.size():0)+hunting_->tents.size()+3*hunting_->habitats.size()+grower_navigation_tracks_.size();
    if(hunting_->tents.size()>=hunting_tent_limit || buildings_.size()>=Rules::original_production_building_limit ||
        channels>Rules::original_production_courier_limit-2 || !next_building_id_ || next_building_id_==UINT32_MAX ||
        !next_courier_id_ || next_courier_id_==UINT32_MAX || command_sequence_>=UINT64_MAX-1 || road_revision_==UINT64_MAX ||
        static_cast<std::uint64_t>(cost)>UINT64_MAX-construction_spent_total_) {
        result.reason="Hunters Tent paid building, movement channel or identity budget exhausted";return result;
    }
    if(cost>treasury_) {result.reason="Insufficient Funds for Hunters Tent";result.diagnostic={BuildBlocker::InsufficientFunds,command.cell,{}};return result;}
    return {true,true,"Paid complete Hunters Tent ready",command_sequence_,ticks_};
}
CommandResult World::execute_hunting_command(Command command) {
    auto result=validate_hunting_command(command);if(!result.accepted) return result;
    auto candidate=*this;const auto id=static_cast<BuildingId>(candidate.next_building_id_++);
    candidate.buildings_.push_back(BuildingState{id,Object::OriginalHuntersTent,command.cell,true});
    candidate.buildings_.back().placed_tick=ticks_;
    for(const auto cell:building_footprint_cells(profile_,rule_version_,Object::OriginalHuntersTent,command.cell)) {
        candidate.objects_[candidate.index(cell)]=Object::OriginalHuntersTent;
        candidate.owners_[candidate.index(cell)]=static_cast<std::uint32_t>(id);
    }
    candidate.hunting_->tents.push_back(HuntingTent{id});candidate.with_agriculture_food([&](auto& f){using Stock=typename std::remove_cvref_t<decltype(f.stocks)>::value_type;f.stocks.push_back(Stock{id});});
    CourierState courier;courier.id=static_cast<CourierId>(candidate.next_courier_id_++);
    courier.role=CourierRole::OriginalFoodToMarket;courier.owner=id;courier.target=id;courier.good=Good::Food;courier.enabled=true;
    candidate.couriers_.push_back(std::move(courier));
    const auto cost=construction_cost(command.type);candidate.treasury_-=cost;candidate.construction_spent_total_+=static_cast<std::uint64_t>(cost);
    ++candidate.command_sequence_;++candidate.road_revision_;candidate.tick_staffed_.clear();candidate.tick_staffing_active_=false;
    candidate.cached_route_.reset();candidate.refresh_routes();candidate.refresh_irrigation();*this=std::move(candidate);
    result.sequence=command_sequence_;result.reason="Paid Hunters Tent installed";return result;
}
std::vector<Cell> World::building_cells(BuildingId id) const {
    const auto& b=building(id);
    if(agriculture_reconfiguration_enabled() && !b.placed) return {};
    return b.kind==Object::OriginalFishingQuay ? fishing_quay_cells(id):building_footprint_cells(profile_,rule_version_,b.kind,b.cell);
}
std::vector<BuildingEntrance> World::building_entrances(BuildingId id) const {
    const auto& value=building(id);
    std::vector<BuildingEntrance> result;
    if (!value.placed) return result;
    for (const auto building_cell:building_cells(id))
        for (const auto delta:neighbors) {
            const auto road_cell=add(building_cell,delta);
            if (this->road_cell(road_cell) && permission_edge_allowed(building_cell,road_cell))
                result.push_back({road_cell,building_cell});
        }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b) {
        if (a.road_cell!=b.road_cell) return storage_less(a.road_cell,b.road_cell);
        return storage_less(a.building_cell,b.building_cell);
    });
    result.erase(std::unique(result.begin(),result.end()),result.end());
    return result;
}

std::optional<std::vector<Cell>> World::find_road_route(Cell start,Cell goal,
    std::optional<BuildingId> plantation_source,std::optional<BuildingId> plantation_plant,
    bool original_grower_mode17,GrowerNavigationResult* grower_result,
    std::int32_t* prepared_distance,bool original_entry_preparation,std::optional<BuildingId> boat_source,std::optional<BuildingId> hunter_source) const {
    if(grower_result) *grower_result=GrowerNavigationResult::Failed;
    if(prepared_distance) *prepared_distance=0;
    constexpr std::array<Cell,8> mode17_directions{{
        {0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1}}};
    const bool original_preparation=original_grower_mode17 || original_entry_preparation;
    const auto preparation_mask=original_entry_preparation ? 0x0b7cU:0x013dU;
    const auto target_preparation_mask=original_entry_preparation ? 0x0b7cU:0x0b3cU;
    const bool boat=boat_source.has_value(),hunter=hunter_source.has_value();
    if (hunter && (!playable_hunting_enabled() || boat || original_preparation || plantation_source || plantation_plant)) return std::nullopt;
    if (boat && (!playable_fishing_enabled() || original_preparation || plantation_source || plantation_plant)) return std::nullopt;
    const bool land=!boat && !hunter && !original_preparation && original_plantations_enabled() &&
        plantation_source && plantation_plant;
    const bool physical_land=land && physical_food_growers_enabled() && building(*plantation_source).kind==Object::OriginalFoodFarm;
    const bool seasonal_hemp_land=land && seasonal_agriculture_enabled() && building(*plantation_source).kind==Object::OriginalHempFarm;
    if (!in_bounds(start) || !in_bounds(goal) ||
        (hunter ? !hunting_hunter_cell_allowed(start,*hunter_source) || !hunting_hunter_cell_allowed(goal,*hunter_source):
         boat ? !fishing_boat_cell_allowed(start,*boat_source) || !fishing_boat_cell_allowed(goal,*boat_source):
         (!original_preparation && !land && (!transport_cell(start) || !transport_cell(goal))))) return std::nullopt;
    if (original_preparation) {
        const auto source_mask=original_grower_navigation_mask(start);
        const auto target_mask=original_grower_navigation_mask(goal);
        if(!source_mask || !target_mask) {
            if(grower_result) *grower_result=GrowerNavigationResult::Unsupported;
            return std::nullopt;
        }
        // The admitted World subset starts outside the blocked Farm body.
        // Original preparation seeds distance1 independently of the source
        // mask; that does not authorize a World Farm-footprint exemption.
        if (!(*source_mask&preparation_mask) || !(*target_mask&target_preparation_mask))
            return std::nullopt;
    }
    if (start==goal) {
        if(prepared_distance) *prepared_distance=1;
        return std::vector<Cell>{start};
    }
    const auto start_index=index(start);
    // Reuse the shared traversal storage and queue: historical paths retain
    // predecessors; mode17 retains the Original cardinal distance plane.
    const auto unvisited=original_preparation ? std::size_t{0}:objects_.size();
    std::vector<std::size_t> previous(objects_.size(),unvisited);
    std::deque<Cell> queue;
    BfsDiagnostics diagnostics;
    previous[start_index]=original_preparation ? 1:start_index;
    queue.push_back(start);
    while (!queue.empty()) {
        ++diagnostics.visited;
        const auto current=queue.front(); queue.pop_front();
        // Mode17 stops on the target's queue removal, before expanding it.
        // Historical navigation continues to finish at first discovery.
        if (original_preparation && current==goal) break;
        for (std::size_t direction=0;direction<neighbors.size();++direction) {
            const auto delta=original_preparation ?
                mode17_directions[direction*2]:neighbors[direction];
            const auto next=add(current,delta);
            if (original_preparation) {
                if (!in_bounds(next)) continue;
                const auto mask=original_grower_navigation_mask(next);
                if (!mask) {
                    if(grower_result) *grower_result=GrowerNavigationResult::Unsupported;
                    return std::nullopt;
                }
                if (!(*mask&preparation_mask)) continue;
            } else if (!(hunter ? hunting_hunter_edge_allowed(current,next,*hunter_source):
                          boat ? fishing_boat_edge_allowed(current,next,*boat_source):
                          land ? (seasonal_hemp_land ? seasonal_hemp_edge_allowed(current,next,*plantation_source,*plantation_plant):
                              physical_land ? physical_food_grower_edge_allowed(current,next,*plantation_source,*plantation_plant):
                              plantation_edge_allowed(current,next,*plantation_source,*plantation_plant)):
                               transport_edge_allowed(current,next))) continue;
            if (previous[index(next)]!=unvisited) continue;
            previous[index(next)]=original_preparation ? previous[index(current)]+1:index(current);
            if (!original_preparation && next==goal) {
                std::vector<Cell> route;
                auto at=index(goal);
                while (at!=start_index) {
                    route.push_back({static_cast<int>(at%static_cast<std::size_t>(width_)),
                                     static_cast<int>(at/static_cast<std::size_t>(width_))});
                    at=previous[at];
                }
                route.push_back(start);
                std::reverse(route.begin(),route.end());
                if(prepared_distance) *prepared_distance=static_cast<std::int32_t>(route.size());
                return route;
            }
            queue.push_back(next);
        }
    }
    if (!original_preparation || previous[index(goal)]==0) return std::nullopt;
    if(prepared_distance) *prepared_distance=static_cast<std::int32_t>(previous[index(goal)]);

    // Extract the exact eight-direction gradient backward. Runtime movement
    // legality must not filter these candidates: that would select a different
    // route instead of refusing an unsupported Original winner. An entry
    // preparation returns only a cardinal reachability witness from its own
    // mask/plane, not an Actor route or a global manager rebuild.
    const auto direction_step=original_entry_preparation ? std::size_t{2}:std::size_t{1};
    const auto route_cell_limit=original_entry_preparation ? objects_.size():std::size_t{500};
    std::vector<Cell> route{goal};
    route.reserve(std::min(previous[index(goal)],route_cell_limit));
    auto at=goal;
    int excluded=-1;
    while (previous[index(at)]>1) {
        const Cell direct{(start.x>at.x)-(start.x<at.x),(start.y>at.y)-(start.y<at.y)};
        int preferred=-1;
        for (std::size_t direction=0;direction<mode17_directions.size();++direction)
            if (mode17_directions[direction]==direct) preferred=static_cast<int>(direction);
        auto minimum=previous[index(at)];
        int chosen=-1;
        for (std::size_t direction=0;direction<mode17_directions.size();direction+=direction_step) {
            if (static_cast<int>(direction)==excluded) continue;
            const auto candidate=add(at,mode17_directions[direction]);
            if (!in_bounds(candidate)) continue;
            const auto distance=previous[index(candidate)];
            if (!distance || distance>minimum) continue;
            if (distance<minimum || static_cast<int>(direction)==preferred || chosen<0) {
                minimum=distance;
                chosen=static_cast<int>(direction);
            }
        }
        if (chosen<0 || minimum>=previous[index(at)] || route.size()>=route_cell_limit) return std::nullopt;
        at=add(at,mode17_directions[static_cast<std::size_t>(chosen)]);
        route.push_back(at);
        excluded=(chosen+4)%8;
    }
    if (at!=start) return std::nullopt;
    std::reverse(route.begin(),route.end());
    if(!original_entry_preparation)
        for (std::size_t i=1;i<route.size();++i)
            if (!original_grower_navigation_edge_allowed(route[i-1],route[i])) {
                if(grower_result) *grower_result=GrowerNavigationResult::Unsupported;
                return std::nullopt;
            }
    return route;
}

std::optional<std::vector<Cell>> World::find_building_route(BuildingId source_id,
                                                             BuildingId target_id) const {
    if (source_id==target_id) return std::nullopt;
    const auto source=building_entrances(source_id);
    const auto target=building_entrances(target_id);
    std::optional<std::vector<Cell>> best;
    for (const auto& from:source) for (const auto& to:target) {
        const auto roads=find_road_route(from.road_cell,to.road_cell);
        if (!roads) continue;
        std::vector<Cell> route;
        route.reserve(roads->size()+2);
        route.push_back(from.building_cell);
        route.insert(route.end(),roads->begin(),roads->end());
        route.push_back(to.building_cell);
        if (!best || route.size()<best->size()) best=std::move(route);
    }
    return best;
}

std::optional<std::vector<Cell>> World::find_route_to_building(Cell start,
                                                                BuildingId target_id) const {
    const auto target=building_entrances(target_id);
    std::vector<BuildingEntrance> source;
    if (transport_cell(start)) source.push_back({start,start});
    else {
        const auto owner=building_owner_at(start);
        if (!owner) return std::nullopt;
        source=building_entrances(*owner);
        source.erase(std::remove_if(source.begin(),source.end(),[&](const auto& entrance) {
            return entrance.building_cell!=start;
        }),source.end());
    }
    std::optional<std::vector<Cell>> best;
    for (const auto& from:source) for (const auto& to:target) {
        const auto roads=find_road_route(from.road_cell,to.road_cell);
        if (!roads) continue;
        std::vector<Cell> route;
        route.reserve(roads->size()+2);
        route.push_back(start);
        if (start!=from.road_cell) route.push_back(from.road_cell);
        if (route.back()==roads->front())
            route.insert(route.end(),std::next(roads->begin()),roads->end());
        else route.insert(route.end(),roads->begin(),roads->end());
        route.push_back(to.building_cell);
        if (!best || route.size()<best->size()) best=std::move(route);
    }
    return best;
}

const std::vector<Cell>* World::route_for_revision() {
    if (cached_revision_!=road_revision_) {
        cached_route_=find_route();
        cached_revision_=road_revision_;
    }
    return cached_route_ ? &*cached_route_ : nullptr;
}

void World::refresh_routes() {
    performance::ScopedTimer timer(performance::Timing::RouteRefresh);
    performance::increment(performance::Counter::RouteRefreshes);
    if (route_refresh_count_!=UINT64_MAX) ++route_refresh_count_;
    if (scalable(profile_)) {
        for (auto& courier:couriers_) {
            courier.dynamic_target_routes.clear();
            if(courier.role==CourierRole::OriginalFoodGrower) {
                for(const auto& field:agriculture_fields()) if(field.farm_id==courier.owner && building(field.field_id).placed)
                    courier.dynamic_target_routes.emplace_back(field.field_id,
                        physical_food_grower_route({-1,-1},courier.owner,field.field_id,false));
                courier.cached_route.reset();courier.cached_revision=road_revision_;continue;
            }
            if(courier.role==CourierRole::OriginalSeasonalHempGrower) {
                for(const auto& source:original_production_->hemp_farms) if(source.farm_id==courier.owner && source.field_id &&
                    (!hemp_reconfiguration_enabled()||(building(source.farm_id).placed&&building(*source.field_id).placed)))
                    courier.dynamic_target_routes.emplace_back(*source.field_id,
                        seasonal_hemp_route({-1,-1},courier.owner,*source.field_id,false));
                courier.cached_route.reset();courier.cached_revision=road_revision_;continue;
            }
            if(courier.role==CourierRole::OriginalPlantationGrower) {
                for(const auto& plant:plantations_->plants) if(plant.source_id==courier.owner && building(plant.plant_id).placed)
                    courier.dynamic_target_routes.emplace_back(plant.plant_id,
                        plantation_route({-1,-1},courier.owner,plant.plant_id,false));
                courier.cached_route.reset();courier.cached_revision=road_revision_;continue;
            }
            const auto& source=building(courier.owner);
            if (source.placed) for (const auto& target:buildings_)
                if (target.placed && courier_can_target(courier.role,target,profile_,rule_version_) && target.id!=source.id)
                    courier.dynamic_target_routes.emplace_back(target.id,
                        find_building_route(source.id,target.id));
            courier.cached_route.reset();
            courier.cached_revision=road_revision_;
        }
        household_routes_revision_=food_routes_revision_=service_routes_revision_=road_revision_;
        return;
    }
    for (auto& courier:couriers_) {
        const auto& source=building(courier.owner);
        const auto& target=building(courier.target);
        courier.cached_route=(source.placed && target.placed &&
                              !(profile_==RulesProfile::SettlementV4 &&
                                courier.id==CourierId::Household)) ?
            find_route(source.cell,target.cell) : std::nullopt;
        courier.cached_revision=road_revision_;
        for (auto& candidate:courier.target_routes) candidate.reset();
        if (industry_profile(profile_) && courier.enabled &&
            courier.role==CourierRole::Clay && source.placed)
            for (const auto& pottery:buildings_)
                if (pottery.placed && pottery.kind==Object::Pottery)
                    courier.target_routes[static_cast<unsigned>(pottery.id)-1]=
                        find_route(source.cell,pottery.cell);
    }
    if (profile_==RulesProfile::SettlementV4 || industry_profile(profile_)) {
        const auto& warehouse=building(BuildingId::Warehouse);
        for (std::size_t i=0;i<household_routes_.size();++i) {
            const auto& home=building(static_cast<BuildingId>(first_household_id+i));
            household_routes_[i]=warehouse.placed && home.placed ?
                find_route(warehouse.cell,home.cell):std::nullopt;
        }
        household_routes_revision_=road_revision_;
    }
    if (food_profile(profile_)) {
        const auto& farm=building(BuildingId::Farm);
        for (std::size_t i=0;i<food_household_routes_.size();++i) {
            const auto& home=building(static_cast<BuildingId>(first_household_id+i));
            food_household_routes_[i]=farm.placed && home.placed ?
                find_route(farm.cell,home.cell):std::nullopt;
        }
        food_routes_revision_=road_revision_;
    }
    if (service_profile(profile_)) {
        const auto& post=building(BuildingId::ServicePost);
        for (std::size_t i=0;i<service_household_routes_.size();++i) {
            const auto& home=building(static_cast<BuildingId>(first_household_id+i));
            service_household_routes_[i]=post.placed && home.placed ?
                find_route(post.cell,home.cell):std::nullopt;
        }
        service_routes_revision_=road_revision_;
    }
}

std::size_t World::route_cache_entries() const {
    if (scalable(profile_)) {
        std::size_t total=0;
        for (const auto& c:couriers_) total+=c.dynamic_target_routes.size();
        return total;
    }
    std::size_t total=0;
    for (const auto& c:couriers_) {
        total+=c.cached_route.has_value();
        total+=static_cast<std::size_t>(std::count_if(c.target_routes.begin(),c.target_routes.end(),
            [](const auto& route) { return route.has_value(); }));
    }
    total+=static_cast<std::size_t>(std::count_if(household_routes_.begin(),household_routes_.end(),
        [](const auto& route) { return route.has_value(); }));
    total+=static_cast<std::size_t>(std::count_if(food_household_routes_.begin(),food_household_routes_.end(),
        [](const auto& route) { return route.has_value(); }));
    total+=static_cast<std::size_t>(std::count_if(service_household_routes_.begin(),service_household_routes_.end(),
        [](const auto& route) { return route.has_value(); }));
    return total;
}

std::optional<BuildingId> World::next_household_candidate() const {
    if (profile_!=RulesProfile::SettlementV4 && !industry_profile(profile_))
        return std::nullopt;
    const auto decision=courier_dispatch_status(CourierId::Household);
    return decision.status==CourierDispatchStatus::Ready ? decision.selected_target:std::nullopt;
}

std::optional<BuildingId> World::next_pottery_candidate(CourierId id) const {
    if (!industry_profile(profile_) || courier(id).role!=CourierRole::Clay)
        return std::nullopt;
    const auto decision=courier_dispatch_status(id);
    return decision.status==CourierDispatchStatus::Ready ? decision.selected_target:std::nullopt;
}

CourierDispatchDecision World::courier_dispatch_status(CourierId id) const {
    if(courier(id).role==CourierRole::AuthoredLandTrader)return {courier(id).phase==CourierPhase::IdleAtWorkshop?CourierDispatchStatus::Disabled:CourierDispatchStatus::AlreadyMoving,{}};
    const auto& c=courier(id);
    if (c.role==CourierRole::OriginalFoodGrower) return physical_food_grower_dispatch_status(c);
    if (c.role==CourierRole::OriginalSeasonalHempGrower) return seasonal_hemp_dispatch_status(c);
    if(supplement_courier(c.role))return supplement_dispatch_status(c);
    if (c.role==CourierRole::OriginalPlantationGrower) return plantation_dispatch_status(c);
    if (c.role==CourierRole::OriginalMusicPerformer) return original_music_dispatch_status(c);
    if (!c.enabled) return {CourierDispatchStatus::Disabled,std::nullopt};
    if (c.route_pending) return {CourierDispatchStatus::NoRoad,c.target};
    if (c.phase!=CourierPhase::IdleAtWorkshop)
        return {CourierDispatchStatus::AlreadyMoving,c.target};
    if (c.cached_revision!=road_revision_ ||
        ((c.role==CourierRole::Household &&
         (profile_==RulesProfile::SettlementV4 || industry_profile(profile_)) &&
         household_routes_revision_!=road_revision_) ||
         (c.role==CourierRole::Food && food_routes_revision_!=road_revision_) ||
         (c.role==CourierRole::Service && service_routes_revision_!=road_revision_)))
        return {CourierDispatchStatus::WaitingForRoadRevision,std::nullopt};
    const auto& source=building(c.owner);
    if (!source.placed) return {CourierDispatchStatus::Disabled,std::nullopt};
    if (building_on_fire(source.id)) return {CourierDispatchStatus::OnFire,std::nullopt};
    if (operation_controls_supported() && operation_controllable_for_rules(source.kind) &&
        !source.operating_enabled)
        return {CourierDispatchStatus::OperationPaused,std::nullopt};
    if (city_profile(profile_) && !building_staffed_for_tick(c.owner))
        return {CourierDispatchStatus::Unstaffed,std::nullopt};

    if (original_auxiliary_courier(c.role)) return original_auxiliary_dispatch_status(c);
    if (original_production_enabled() && c.role==CourierRole::Clay && !original_clay_dispatch_available(c.id))
        return {CourierDispatchStatus::NoStock,std::nullopt};
    if (original_market_courier(c.role)) return original_market_dispatch_status(c);
    if (original_food_courier(c.role)) return original_food_dispatch_status(c);
    if (original_water_courier(c.role)) return original_water_dispatch_status(c);
    if (original_service_courier(c.role)) return original_service_dispatch_status(c);
    if (scalable(profile_)) {
        const bool service=service_role(c.role);
        const int source_stock=courier_source_stock(source,c.role);
        if (!service && source_stock<=0) return {CourierDispatchStatus::NoStock,std::nullopt};
        std::vector<const BuildingState*> targets;
        for (const auto& b:buildings_)
            if (b.placed && courier_can_target(c.role,b,profile_,rule_version_) && b.id!=source.id &&
                !(c.role==CourierRole::FireInspector && agriculture_draining(b.id))) targets.push_back(&b);
        if (targets.empty()) return {CourierDispatchStatus::NoTarget,std::nullopt};
        if (c.role==CourierRole::HealthWorker) {
            // Reachability comes exclusively from the ordinary topology cache.
            const BuildingState* sick=nullptr;
            const BuildingState* risky=nullptr;
            for (const auto* target:targets) {
                const auto* route=dynamic_route(c,target->id);
                if (!route || !*route) continue;
                if (household_sick(target->id)) {
                    if (!sick || target->id<sick->id) sick=target;
                } else if (!household_health_protected(target->id) &&
                    (!risky || target->health_risk>risky->health_risk ||
                     (target->health_risk==risky->health_risk && target->id<risky->id))) risky=target;
            }
            if (sick) return {CourierDispatchStatus::Ready,sick->id};
            if (risky) return {CourierDispatchStatus::Ready,risky->id};
        }
        std::size_t start=0;
        // Compiled solely into the excluded diagnostic adapter. The ordinary
        // app and registered production tests contain no alternative selector.
#ifdef OPENEMPEROR_SERVICE_SCHEDULER_EXPERIMENT
        if (c.role==CourierRole::Service && service_experiment::enabled()) {
            std::vector<service_experiment::Candidate> reachable;
            for (const auto* target:targets) {
                const auto* route=dynamic_route(c,target->id);
                if (route && *route) reachable.push_back({target->id,(**route).size()-1});
            }
            if (reachable.empty()) return {CourierDispatchStatus::NoRoad,std::nullopt};
            const auto chosen=service_experiment::choose(*this,c,reachable);
            return {chosen ? CourierDispatchStatus::Ready:CourierDispatchStatus::NoTarget,chosen};
        }
#endif
        if (c.last_dispatched_target) {
            const auto found=std::find_if(targets.begin(),targets.end(),[&](const auto* b) {
                return b->id==*c.last_dispatched_target;
            });
            if (found!=targets.end()) start=(static_cast<std::size_t>(found-targets.begin())+1)%targets.size();
        }
        if ((original_deadline_fire_dispatch_enabled() || original_deadline_service_dispatch_enabled() || original_deadline_food_dispatch_enabled()) &&
            c.role==CourierRole::FireInspector) {
            struct Incoming { BuildingId target{};std::uint64_t arrival=0; };
            std::array<Incoming,Rules::fire_watch_limit> incoming{};
            std::size_t incoming_count=0;
            const auto edge=static_cast<std::uint64_t>(active_rules().courier_edge_ticks);
            // Only matching, physically moving saved trips provide a bounded
            // ETA. Source pause/fire/staffing cannot stop an already begun trip;
            // a pending route provides no future-arrival promise.
            for (const auto& trip:original_production_->fire_protection->trips) {
                if (trip.courier_id==c.id) continue;
                const auto actor=std::find_if(couriers_.begin(),couriers_.end(),[&](const auto& other) {
                    return other.id==trip.courier_id;
                });
                if (actor==couriers_.end() || actor->role!=CourierRole::FireInspector || !actor->enabled ||
                    actor->phase!=CourierPhase::ToWarehouse || actor->route_pending || actor->owner!=trip.owner ||
                    actor->target!=trip.target || actor->path.empty() || actor->path_vertex+1>=actor->path.size() ||
                    trip.travelled.empty() || trip.travelled.back()!=actor->path[actor->path_vertex]) continue;
                const auto remaining=static_cast<std::uint64_t>(actor->path.size()-1-actor->path_vertex)*edge-
                    static_cast<std::uint64_t>(actor->edge_progress);
                if (incoming_count<incoming.size()) incoming[incoming_count++]={trip.target,
                    saturated_add(ticks_,remaining-1)};
            }
            std::optional<FireDeadlineChoice> selected;
            std::array<FireDeadlineChoice,Rules::original_production_building_limit> candidates{};
            std::size_t candidate_count=0;
            bool unserved=false;
            for (std::size_t step=0;step<targets.size();++step) {
                const auto& target=*targets[(start+step)%targets.size()];
                const auto* route=dynamic_route(c,target.id);
                const auto committed=std::find_if(incoming.begin(),incoming.begin()+incoming_count,
                    [&](const auto& trip){return trip.target==target.id;});
                if (!route || !*route || (**route).size()<2) {
                    if (committed==incoming.begin()+incoming_count) unserved=true;
                    continue;
                }
                const auto edges=static_cast<std::uint64_t>((**route).size()-1);
                if (!edge || edges>UINT64_MAX/edge/2) continue;
                const auto movement=edges*edge;
                const auto arrival=saturated_add(ticks_,movement-1);
                // A response that reaches a currently burning target before
                // natural expiry competes with prevention using that actual
                // expiry. A later arrival can only prevent the next incident.
                // There is deliberately no unconditional burning-first tier.
                const bool burning=building_on_fire(target.id);
                const auto deadline=burning && arrival<target.fire_until_tick ? target.fire_until_tick:
                    next_unvisited_fire(target,ticks_,burning);
                if (committed!=incoming.begin()+incoming_count &&
                    (committed->arrival<=deadline || committed->arrival<=arrival)) continue;
                unserved=true;
                const FireDeadlineChoice candidate{target.id,deadline,arrival,movement*2,
                    burning && arrival<target.fire_until_tick};
                if (candidate_count<candidates.size()) candidates[candidate_count++]=candidate;
                if (!selected || earlier_fire_choice(candidate,*selected)) selected=candidate;
            }
            if (selected && selected->arrival<=selected->deadline) {
                // One pivot, one bounded second scan. A short earlier-deadline
                // visit may fit before the selected long trip, while doing the
                // long physical return first would make that earlier visit
                // late. Exchange only when both original deadlines still fit;
                // total roundtrip work and the time after both visits agree.
                // This is no all-pairs graph, saved plan or special body class.
                const auto pivot=*selected;
                std::optional<FireDeadlineChoice> exchanged;
                for (std::size_t i=0;i<candidate_count;++i) {
                    const auto& candidate=candidates[i];
                    if (candidate.target==pivot.target || candidate.deadline>=pivot.deadline ||
                        candidate.arrival>candidate.deadline) continue;
                    const auto pivot_after=saturated_add(pivot.arrival,candidate.roundtrip);
                    if ((pivot.incident_response ? pivot_after>=pivot.deadline:pivot_after>pivot.deadline) ||
                        saturated_add(candidate.arrival,pivot.roundtrip)<=candidate.deadline) continue;
                    if (!exchanged || earlier_fire_choice(candidate,*exchanged)) exchanged=candidate;
                }
                if (exchanged) selected=exchanged;
            }
            if (selected) return {CourierDispatchStatus::Ready,selected->target};
            return {unserved ? CourierDispatchStatus::NoRoad:CourierDispatchStatus::NoTarget,std::nullopt};
        }
        if (original_inspector_coordination_enabled() && c.role==CourierRole::FireInspector) {
            // Derived from bounded, already validated physical trips. A moving
            // actor keeps its commitment if its source pauses, burns or loses
            // workers; an enabled but road-waiting actor makes no such promise.
            std::array<BuildingId,Rules::fire_watch_limit> incoming{};
            std::size_t incoming_count=0;
            for (const auto& trip:original_production_->fire_protection->trips) {
                if (trip.courier_id==c.id) continue;
                const auto actor=std::find_if(couriers_.begin(),couriers_.end(),[&](const auto& other) {
                    return other.id==trip.courier_id;
                });
                if (actor==couriers_.end() || actor->role!=CourierRole::FireInspector || !actor->enabled ||
                    actor->phase!=CourierPhase::ToWarehouse || actor->route_pending || actor->owner!=trip.owner ||
                    actor->target!=trip.target || actor->path.empty() || actor->path_vertex+1>=actor->path.size() ||
                    trip.travelled.empty() || trip.travelled.back()!=actor->path[actor->path_vertex]) continue;
                if (incoming_count<incoming.size()) incoming[incoming_count++]=trip.target;
            }
            bool unserved=false;
            for (int phase=0;phase<2;++phase)
            for (std::size_t step=0;step<targets.size();++step) {
                const auto& target=*targets[(start+step)%targets.size()];
                const bool burning=building_on_fire(target.id);
                if (burning!=(phase==0) ||
                    std::find(incoming.begin(),incoming.begin()+incoming_count,target.id)!=incoming.begin()+incoming_count ||
                    (!burning && target.fire_protection_until_tick>ticks_)) continue;
                unserved=true;
                const auto* route=dynamic_route(c,target.id);
                if (route && *route) return {CourierDispatchStatus::Ready,target.id};
            }
            return {unserved ? CourierDispatchStatus::NoRoad:CourierDispatchStatus::NoTarget,std::nullopt};
        }
        bool any_free=service;
        const int phases=c.role==CourierRole::FireInspector ? 2:1;
        for (int phase=0;phase<phases;++phase)
        for (std::size_t step=0;step<targets.size();++step) {
            const auto& target=*targets[(start+step)%targets.size()];
            if (phases==2 && building_on_fire(target.id)!=(phase==0)) continue;
            if (!service) {
                const int stock=original_production_enabled() && c.role==CourierRole::Pottery ?
                    original_ceramics_stock(target.id):courier_target_stock(target,c.role);
                const int reserved=food_role(c.role) ? target.reserved_food_incoming:
                    target.reserved_incoming;
                const int capacity=courier_target_capacity(c.role);
                if (original_production_enabled() && c.role==CourierRole::Pottery &&
                    original_market_headroom(target.id)<=0) continue;
                if (stock+reserved>=capacity) continue;
                any_free=true;
            }
            const auto* route=dynamic_route(c,target.id);
            if (route && *route) return {CourierDispatchStatus::Ready,target.id};
        }
        return {any_free ? CourierDispatchStatus::NoRoad:CourierDispatchStatus::TargetFull,
                std::nullopt};
    }

    if (c.role==CourierRole::Service && service_profile(profile_)) {
        if (next_household_id_==first_household_id)
            return {CourierDispatchStatus::NoTarget,std::nullopt};
        const unsigned start=last_dispatched_service_household_ ?
            static_cast<unsigned>(*last_dispatched_service_household_):household_id_end-1U;
        bool any_target=false;
        for (unsigned step=1;step<=household_limit;++step) {
            const unsigned value=first_household_id+
                (start-first_household_id+step)%household_limit;
            const auto candidate=static_cast<BuildingId>(value);
            const auto& target=building(candidate);
            if (!target.placed || !original_house_kind(target.kind)) continue;
            any_target=true;
            if (service_household_routes_[value-first_household_id])
                return {CourierDispatchStatus::Ready,candidate};
        }
        return {any_target ? CourierDispatchStatus::NoRoad:CourierDispatchStatus::NoTarget,
                std::nullopt};
    }
    const int source_stock=c.role==CourierRole::Household ? source.pottery_stock:source.output;
    if (source_stock<=0) return {CourierDispatchStatus::NoStock,std::nullopt};

    if (c.role==CourierRole::Clay && industry_profile(profile_)) {
        std::array<BuildingId,2> targets{};
        unsigned count=0;
        for (const auto& b:buildings_)
            if (b.placed && b.kind==Object::Pottery) targets[count++]=b.id;
        if (!count) return {CourierDispatchStatus::NoTarget,std::nullopt};
        unsigned start=0;
        if (c.last_dispatched_pottery)
            for (unsigned i=0;i<count;++i)
                if (targets[i]==*c.last_dispatched_pottery) start=(i+1)%count;
        bool any_free=false;
        for (unsigned step=0;step<count;++step) {
            const auto candidate=targets[(start+step)%count];
            const auto route_index=static_cast<unsigned>(candidate)-1U;
            const auto& target=building(candidate);
            if (target.input_clay+target.reserved_incoming>=Rules::pottery_input_capacity)
                continue;
            any_free=true;
            if (c.target_routes[route_index])
                return {CourierDispatchStatus::Ready,candidate};
        }
        return {any_free ? CourierDispatchStatus::NoRoad:CourierDispatchStatus::TargetFull,
                std::nullopt};
    }

    if (c.role==CourierRole::Household &&
        (profile_==RulesProfile::SettlementV4 || industry_profile(profile_))) {
        if (next_household_id_==first_household_id)
            return {CourierDispatchStatus::NoTarget,std::nullopt};
        const unsigned start=last_dispatched_household_ ?
            static_cast<unsigned>(*last_dispatched_household_) : household_id_end-1U;
        bool any_free=false;
        for (unsigned step=1;step<=household_limit;++step) {
            const unsigned value=first_household_id+
                (start-first_household_id+step)%household_limit;
            const auto candidate=static_cast<BuildingId>(value);
            const auto& target=building(candidate);
            if (!target.placed || !original_house_kind(target.kind)) continue;
            if (target.pottery_stock+target.reserved_incoming>=Rules::household_capacity)
                continue;
            any_free=true;
            if (household_routes_[value-first_household_id])
                return {CourierDispatchStatus::Ready,candidate};
        }
        return {any_free ? CourierDispatchStatus::NoRoad:CourierDispatchStatus::TargetFull,
                std::nullopt};
    }

    if (c.role==CourierRole::Food && food_profile(profile_)) {
        if (next_household_id_==first_household_id)
            return {CourierDispatchStatus::NoTarget,std::nullopt};
        const unsigned start=last_dispatched_food_household_ ?
            static_cast<unsigned>(*last_dispatched_food_household_):household_id_end-1U;
        bool any_free=false;
        for (unsigned step=1;step<=household_limit;++step) {
            const unsigned value=first_household_id+
                (start-first_household_id+step)%household_limit;
            const auto candidate=static_cast<BuildingId>(value);
            const auto& target=building(candidate);
            if (!target.placed || !original_house_kind(target.kind)) continue;
            if (target.food_stock+target.reserved_food_incoming>=Rules::household_food_capacity)
                continue;
            any_free=true;
            if (food_household_routes_[value-first_household_id])
                return {CourierDispatchStatus::Ready,candidate};
        }
        return {any_free ? CourierDispatchStatus::NoRoad:CourierDispatchStatus::TargetFull,
                std::nullopt};
    }

    const auto& target=building(c.target);
    if (!target.placed) return {CourierDispatchStatus::NoTarget,std::nullopt};
    if (!c.cached_route) return {CourierDispatchStatus::NoRoad,std::nullopt};
    const int target_stock=c.role==CourierRole::Clay ? target.input_clay:
        c.role==CourierRole::Food ? target.food_stock:target.pottery_stock;
    const int capacity=c.role==CourierRole::Clay ? Rules::pottery_input_capacity :
        c.role==CourierRole::Pottery ? Rules::warehouse_capacity:
        c.role==CourierRole::Food ? Rules::household_food_capacity:Rules::household_capacity;
    const int reserved=c.role==CourierRole::Food ? target.reserved_food_incoming:
        target.reserved_incoming;
    if (target_stock+reserved>=capacity)
        return {CourierDispatchStatus::TargetFull,std::nullopt};
    return {CourierDispatchStatus::Ready,c.target};
}

bool World::household_route_available(BuildingId id) const {
    const auto value=static_cast<unsigned>(id);
    if ((profile_!=RulesProfile::SettlementV4 && !industry_profile(profile_)) ||
        value<first_household_id ||
        value>=household_id_end || household_routes_revision_!=road_revision_)
        return false;
    return building(id).placed && household_routes_[value-first_household_id].has_value();
}

std::optional<bool> World::service_route_available(BuildingId id) const {
    if (!service_profile(profile_)) return std::nullopt;
    const auto& home=building(id);
    if (!home.placed || !original_house_kind(home.kind)) return std::nullopt;
    if (scalable(profile_)) {
        bool stale=false;
        for (const auto& c:couriers_) if (c.enabled && c.role==CourierRole::Service) {
            if (c.cached_revision!=road_revision_) { stale=true; continue; }
            const auto* route=dynamic_route(c,id);
            if (route && route->has_value()) return true;
        }
        return stale ? std::nullopt:std::optional<bool>{false};
    }
    if (!building(BuildingId::ServicePost).placed) return false;
    if (service_routes_revision_!=road_revision_) return std::nullopt;
    const auto value=static_cast<unsigned>(id);
    if (value<first_household_id || value>=household_id_end) return std::nullopt;
    return service_household_routes_[value-first_household_id].has_value();
}

void World::tick_production_v2() {
    if (ticks_==UINT64_MAX) throw std::overflow_error("sandbox tick counter exhausted");
    // Reserve deadline headroom before any mutation, including Inspector arrivals.
    if (fire_profile(profile_) && ticks_>=UINT64_MAX-Rules::fire_protection_ticks)
        throw std::overflow_error("Fire deadline tick exhausted");
    if (health_profile(profile_) &&
        ticks_>=UINT64_MAX-std::max(Rules::health_protection_ticks,Rules::illness_ticks))
        throw std::overflow_error("Health deadline tick exhausted");
    if (maintenance_profile(profile_)) preflight_maintenance_tick();
    if (city_profile(profile_)) capture_tick_staffing();
    ++ticks_;
    const auto& rules=active_rules();
    advance_clay_pottery_production();
    if (scalable(profile_)) {
        for (auto& farm:buildings_) if (farm.placed && farm.kind==Object::Farm &&
                                         building_staffed_for_tick(farm.id)) {
            if (farm.output<Rules::farm_output_capacity) {
                if (++farm.progress==rules.farm_ticks) {
                    if (food_produced_total_==UINT64_MAX || farm.food_produced==UINT64_MAX)
                        throw std::overflow_error("Food total exhausted");
                    farm.progress=0; ++farm.output; ++farm.food_produced; ++food_produced_total_;
                }
            } else farm.progress=0;
        }
    } else if (food_profile(profile_)) {
        auto& farm=mutable_building(BuildingId::Farm);
        if (farm.placed && building_staffed_for_tick(farm.id)) {
            if (farm.output<Rules::farm_output_capacity) {
                if (++farm.progress==rules.farm_ticks) {
                    if (food_produced_total_==UINT64_MAX || farm.food_produced==UINT64_MAX)
                        throw std::overflow_error("Food total exhausted");
                    farm.progress=0;
                    ++farm.output;
                    ++farm.food_produced;
                    ++food_produced_total_;
                }
            } else farm.progress=0;
        }
    }
    if (household_profile(profile_)) for (auto& home:buildings_) {
        if (!original_house_kind(home.kind)) continue;
        if (home.placed) {
            if (++home.demand_progress==Rules::household_demand_ticks) {
                home.demand_progress=0;
                const bool fulfilled=household_demand_status(home,ticks_).ready;
                if (fulfilled) {
                    if (home.fulfilled_demand==UINT64_MAX || home.consumed_total==UINT64_MAX ||
                        (food_profile(profile_) && home.food_consumed_total==UINT64_MAX))
                        throw std::overflow_error("household fulfilled counter exhausted");
                    const auto resulting_count=home.fulfilled_demand+1;
                    const std::int64_t tax=household_demand_tax(home,resulting_count);
                    if (city_profile(profile_) &&
                        (taxes_collected_total_>UINT64_MAX-
                             static_cast<std::uint64_t>(tax) || treasury_>INT64_MAX-tax ||
                         (desirability_profile(profile_) &&
                          home.taxes_paid_total>UINT64_MAX-static_cast<std::uint64_t>(tax))))
                        throw std::overflow_error("City tax counter exhausted");
                    --home.pottery_stock;
                    if (food_profile(profile_)) {
                        --home.food_stock;
                        ++home.food_consumed_total;
                    }
                    ++home.fulfilled_demand;
                    ++home.consumed_total;
                    home.last_demand_status=1;
                    if (!desirability_profile(profile_) && population_profile(profile_) &&
                        home.population<household_population_capacity(home.id))
                        ++home.population;
                    if (city_profile(profile_)) {
                        taxes_collected_total_+=static_cast<std::uint64_t>(tax);
                        treasury_+=tax;
                        if (desirability_profile(profile_))
                            home.taxes_paid_total+=static_cast<std::uint64_t>(tax);
                    }
                } else {
                    if (home.missed_demand==UINT64_MAX)
                        throw std::overflow_error("household missed counter exhausted");
                    ++home.missed_demand;
                    home.last_demand_status=2;
                    if (!desirability_profile(profile_) && population_profile(profile_) &&
                        household_move_in_grace_remaining(home.id)==0 &&
                        home.population>Rules::household_min_population)
                        --home.population;
                }
                if (desirability_profile(profile_)) {
                    const auto capacity=household_population_capacity(home.id);
                    if (home.population>capacity) --home.population;
                    else if (!fulfilled && household_move_in_grace_remaining(home.id)==0 &&
                             home.population>Rules::household_min_population) --home.population;
                    else if (fulfilled && home.population<capacity) ++home.population;
                }
            }
        }
    }
    bill_maintenance();
    // Stable courier ID order. Arrival is after production, demand and maintenance.
    for (auto& courier:couriers_) dispatch_v2(courier);
    for (auto& courier:couriers_) move_v2(courier);
    update_health();
    update_fire();
    tick_staffing_active_=false;
    if (!health_state_valid() || !fire_state_valid() || !production_balance_valid() || !navigation_valid() || !city_economy_valid() ||
        !food_balance_valid() || !service_state_valid() || !population_valid())
        throw std::logic_error("sandbox production or navigation invariant violated");
}

void World::advance_clay_pottery_production() {
    const auto& rules=active_rules();
    // Stable IDs within each kind: all Clay sources, then all Pottery works.
    // A newly started recipe gains no progress on its start tick.
    for (auto& source:buildings_) if (source.placed && source.kind==Object::ClaySource) {
        if (city_profile(profile_) && !building_staffed_for_tick(source.id)) continue;
        if (source.output<Rules::clay_output_capacity) {
            if (++source.progress==rules.clay_ticks) {
                if (clay_extracted_total_==UINT64_MAX)
                    throw std::overflow_error("Clay total exhausted");
                source.progress=0;
                ++source.output;
                ++clay_extracted_total_;
                ++source.clay_extracted;
            }
        } else source.progress=0;
    }
    for (auto& pottery:buildings_) if (pottery.placed && pottery.kind==Object::Pottery) {
        if (city_profile(profile_) && !building_staffed_for_tick(pottery.id)) continue;
        if (pottery.active_recipe_clay>0) {
            if (++pottery.progress==rules.pottery_recipe_ticks) {
                if (pottery_completed_total_==UINT64_MAX || pottery.recipes_completed==UINT64_MAX)
                    throw std::overflow_error("Pottery total exhausted");
                pottery.progress=0;
                pottery.active_recipe_clay=0;
                ++pottery.output;
                ++pottery.recipes_completed;
                ++pottery_completed_total_;
            }
        } else if (pottery.input_clay>=Rules::pottery_recipe_clay &&
                   pottery.output<Rules::pottery_output_capacity) {
            pottery.input_clay-=Rules::pottery_recipe_clay;
            pottery.active_recipe_clay=Rules::pottery_recipe_clay;
            pottery.progress=0;
        }
    }
}

void World::dispatch_v2(CourierState& courier) {
    if(courier.role==CourierRole::OriginalFoodGrower) {dispatch_physical_food_grower(courier);return;}
    if(courier.role==CourierRole::OriginalSeasonalHempGrower) {dispatch_seasonal_hemp(courier);return;}
    if(courier.role==CourierRole::OriginalPlantationGrower) {dispatch_plantation_grower(courier);return;}
    if (courier.role==CourierRole::OriginalMusicPerformer) {dispatch_original_music_performer(courier);return;}
    if(courier.role==CourierRole::AuthoredLandTrader)return; // Explicit paid order only, never automatic dispatch.
    if (original_water_courier(courier.role)) {dispatch_original_water(courier);return;}
    if (original_service_courier(courier.role)) {dispatch_original_service(courier);return;}
    if (original_auxiliary_courier(courier.role)) {dispatch_original_auxiliary(courier);return;}
    if (original_market_courier(courier.role)) {dispatch_original_market(courier);return;}
    if(supplement_courier(courier.role)) {dispatch_supplement(courier);return;}
    if (original_food_courier(courier.role)) {dispatch_original_food(courier);return;}
    const auto decision=courier_dispatch_status(courier.id);
    if (decision.status!=CourierDispatchStatus::Ready || !decision.selected_target) return;
    const bool cycle_house=courier.role==CourierRole::Household &&
        (profile_==RulesProfile::SettlementV4 || industry_profile(profile_));
    const bool cycle_pottery=courier.role==CourierRole::Clay &&
        industry_profile(profile_);
    const bool cycle_food=courier.role==CourierRole::Food && food_profile(profile_);
    const bool cycle_service=courier.role==CourierRole::Service && service_profile(profile_);
    const auto selected_home=cycle_house ? decision.selected_target:std::nullopt;
    const auto selected_pottery=cycle_pottery ? decision.selected_target:std::nullopt;
    const auto selected_food_home=cycle_food ? decision.selected_target:std::nullopt;
    const auto selected_service_home=cycle_service ? decision.selected_target:std::nullopt;
    const auto target_id=*decision.selected_target;
    auto& source=mutable_building(courier.owner);
    auto& target=mutable_building(target_id);
    const std::vector<Cell>* route=nullptr;
    if (scalable(profile_)) {
        const auto* cached=dynamic_route(courier,target_id);
        if (cached && *cached) route=&**cached;
    } else if (selected_service_home) {
        const auto& cached=service_household_routes_[
            static_cast<unsigned>(*selected_service_home)-first_household_id];
        if (cached) route=&*cached;
    } else if (selected_food_home) {
        const auto& cached=food_household_routes_[
            static_cast<unsigned>(*selected_food_home)-first_household_id];
        if (cached) route=&*cached;
    } else if (selected_home) {
        const auto& cached=household_routes_[static_cast<unsigned>(*selected_home)-first_household_id];
        if (cached) route=&*cached;
    } else if (selected_pottery) {
        const auto& cached=courier.target_routes[static_cast<unsigned>(*selected_pottery)-1];
        if (cached) route=&*cached;
    } else if (courier.cached_route) route=&*courier.cached_route;
    if (!source.placed || !target.placed ||
        courier.cached_revision!=road_revision_ || !route) return;
    if (service_role(courier.role) && scalable(profile_)) {
        if ((courier.role==CourierRole::Service ? source.kind!=Object::ServicePost:
                (courier.role==CourierRole::HealthWorker ? source.kind!=Object::HealthPost:
                 source.kind!=Object::FireWatch)) || !courier_can_target(courier.role,target,profile_,rule_version_) ||
            courier.good!=Good::Goods || courier.cargo || courier.reserved)
            throw std::logic_error("invalid Service visit relation");
        courier.path=*route; courier.target=target_id;
        courier.last_dispatched_target=target_id;
        courier.path_vertex=0; courier.edge_progress=0; courier.route_pending=false;
        courier.route_checked_revision.reset(); courier.phase=CourierPhase::ToWarehouse;
        if (original_fire_protection_enabled() && courier.role==CourierRole::FireInspector)
            record_original_fire_dispatch(courier);
        return;
    }
    if (selected_service_home) {
        if (source.kind!=Object::ServicePost || !original_house_kind(target.kind) ||
            courier.good!=Good::Goods || courier.cargo || courier.reserved)
            throw std::logic_error("invalid Service visit relation");
        courier.path=*route;
        courier.target=*selected_service_home;
        last_dispatched_service_household_=*selected_service_home;
        courier.path_vertex=0;
        courier.edge_progress=0;
        courier.route_pending=false;
        courier.route_checked_revision.reset();
        courier.phase=CourierPhase::ToWarehouse;
        return;
    }
    int* source_stock=nullptr;
    int* destination_reservation=&target.reserved_incoming;
    int destination_stock=0,capacity=0;
    switch (courier.role) {
    case CourierRole::Clay:
        if (source.kind!=Object::ClaySource || !courier_can_target(courier.role,target,profile_,rule_version_) ||
            courier.good!=Good::Clay) throw std::logic_error("invalid Clay delivery relation");
        source_stock=&source.output; destination_stock=target.input_clay;
        capacity=Rules::pottery_input_capacity; break;
    case CourierRole::Pottery:
        if (source.kind!=Object::Pottery || target.kind!=Object::Warehouse ||
            courier.good!=Good::Pottery) throw std::logic_error("invalid Pottery delivery relation");
        source_stock=&source.output; destination_stock=original_production_enabled() ?
            original_ceramics_stock(target.id):target.pottery_stock;
        capacity=original_production_enabled() ? destination_stock+target.reserved_incoming+
            original_market_headroom(target.id):Rules::warehouse_capacity; break;
    case CourierRole::Household:
        if (!household_profile(profile_) || source.kind!=Object::Warehouse ||
            !original_house_kind(target.kind) || courier.good!=Good::Pottery ||
            (profile_==RulesProfile::HouseholdV3 && target_id!=BuildingId::Household))
            throw std::logic_error("invalid household delivery relation");
        source_stock=&source.pottery_stock; destination_stock=target.pottery_stock;
        capacity=Rules::household_capacity; break;
    case CourierRole::Food:
        if (!food_profile(profile_) || source.kind!=Object::Farm ||
            !original_house_kind(target.kind) || courier.good!=Good::Food)
            throw std::logic_error("invalid Food delivery relation");
        source_stock=&source.output; destination_stock=target.food_stock;
        destination_reservation=&target.reserved_food_incoming;
        capacity=Rules::household_food_capacity; break;
    case CourierRole::MarketPotteryInbound:
        if (!market_profile(profile_) || source.kind!=Object::Warehouse ||
            target.kind!=Object::Market || courier.good!=Good::Pottery)
            throw std::logic_error("invalid Market Pottery inbound relation");
        source_stock=&source.pottery_stock; destination_stock=target.pottery_stock;
        capacity=Rules::market_pottery_capacity; break;
    case CourierRole::MarketFoodInbound:
        if (!market_profile(profile_) || source.kind!=Object::Farm ||
            target.kind!=Object::Market || courier.good!=Good::Food)
            throw std::logic_error("invalid Market Food inbound relation");
        source_stock=&source.output; destination_stock=target.food_stock;
        destination_reservation=&target.reserved_food_incoming;
        capacity=Rules::market_food_capacity; break;
    case CourierRole::MarketPotteryDistribution:
        if (!market_profile(profile_) || source.kind!=Object::Market ||
            !original_house_kind(target.kind) || courier.good!=Good::Pottery)
            throw std::logic_error("invalid Market Pottery distribution relation");
        source_stock=&source.pottery_stock; destination_stock=target.pottery_stock;
        capacity=Rules::household_capacity; break;
    case CourierRole::MarketFoodDistribution:
        if (!market_profile(profile_) || source.kind!=Object::Market ||
            !original_house_kind(target.kind) || courier.good!=Good::Food)
            throw std::logic_error("invalid Market Food distribution relation");
        source_stock=&source.food_stock; destination_stock=target.food_stock;
        destination_reservation=&target.reserved_food_incoming;
        capacity=Rules::household_food_capacity; break;
    case CourierRole::Service:
    case CourierRole::FireInspector:
    case CourierRole::HealthWorker:
    case CourierRole::OriginalDaoist:
    case CourierRole::OriginalBuddhist:
    case CourierRole::OriginalLuxuryToWarehouse:
    case CourierRole::OriginalAuxToWarehouse:
    case CourierRole::OriginalAuxSupplier:
    case CourierRole::OriginalVenueMusic:
    case CourierRole::OriginalMusic:
    case CourierRole::OriginalAcrobat:
    case CourierRole::OriginalDrama:
    case CourierRole::OriginalConfucian:
    case CourierRole::OriginalAncestor:
    case CourierRole::OriginalWater:
        throw std::logic_error("Cargo-free visit reached goods path");
    default: throw std::logic_error("unknown courier delivery relation");
    }
    const int free=capacity-destination_stock-*destination_reservation;
    const int amount=std::min({*source_stock,Rules::courier_capacity,free});
    if (amount<=0) return;
    // Route and all operands are validated before any authoritative mutation.
    courier.path=*route;
    *source_stock-=amount;
    courier.cargo=amount;
    courier.reserved=amount;
    *destination_reservation+=amount;
    if (selected_food_home) {
        courier.target=*selected_food_home;
        if (!scalable(profile_)) last_dispatched_food_household_=*selected_food_home;
    } else if (selected_home) {
        courier.target=*selected_home;
        if (!scalable(profile_)) last_dispatched_household_=*selected_home;
    } else if (selected_pottery) {
        courier.target=*selected_pottery;
        if (!scalable(profile_)) courier.last_dispatched_pottery=*selected_pottery;
    }
    if (scalable(profile_)) {
        courier.target=target_id;
        courier.last_dispatched_target=target_id;
    }
    courier.path_vertex=0;
    courier.edge_progress=0;
    courier.route_pending=false;
    courier.route_checked_revision.reset();
    courier.phase=CourierPhase::ToWarehouse;
    if (original_production_enabled() && courier.role==CourierRole::Clay) record_original_clay_dispatch(courier);
}

void World::mark_route_pending(CourierState& courier) {
    const auto current=courier.path.at(courier.path_vertex);
    if (courier.edge_progress>0) {
        const auto next=courier.path.at(courier.path_vertex+1);
        courier.path={current,next};
    } else courier.path={current};
    courier.path_vertex=0;
    courier.route_pending=true;
    courier.route_checked_revision.reset();
}

void World::reroute_v2(CourierState& courier) {
    if (!courier.route_pending || courier.edge_progress!=0 ||
        courier.route_checked_revision==road_revision_) return;
    const auto& destination=building(courier.phase==CourierPhase::ToWarehouse ?
        courier.target:courier.owner);
    if (courier.reroute_attempts==UINT64_MAX)
        throw std::overflow_error("courier reroute counter exhausted");
    ++courier.reroute_attempts;
    courier.route_checked_revision=road_revision_;
    const auto route=courier.role==CourierRole::OriginalSeasonalHempGrower ?
        seasonal_hemp_route(courier.path.at(courier.path_vertex),courier.owner,courier.target,
            courier.phase==CourierPhase::Returning):courier.role==CourierRole::OriginalFoodGrower ?
        physical_food_grower_route(courier.path.at(courier.path_vertex),courier.owner,courier.target,
            courier.phase==CourierPhase::Returning):courier.role==CourierRole::OriginalPlantationGrower ?
        plantation_route(courier.path.at(courier.path_vertex),courier.owner,courier.target,
            courier.phase==CourierPhase::Returning):scalable(profile_) ?
        find_route_to_building(courier.path.at(courier.path_vertex),destination.id):
        find_route(courier.path.at(courier.path_vertex),destination.cell);
    if (!route) return;
    courier.path=*route;
    courier.path_vertex=0;
    courier.edge_progress=0;
    courier.route_pending=false;
    courier.route_checked_revision.reset();
}

bool World::valid_return_path(const CourierState& courier) const {
    const auto& source=building(courier.owner);
    const auto& target=building(courier.target);
    if(courier.role==CourierRole::OriginalFoodGrower) {
        if(!physical_food_growers_enabled() || courier.path.size()<2 ||
            !building_contains(source.id,courier.path.front()) || courier.path.back()!=target.cell) return false;
        for(std::size_t i=1;i<courier.path.size();++i)
            if(!physical_food_grower_edge_allowed(courier.path[i-1],courier.path[i],source.id,target.id)) return false;
        return true;
    }
    if(courier.role==CourierRole::OriginalSeasonalHempGrower) {
        if(!seasonal_agriculture_enabled() || courier.path.size()<2 ||
            !building_contains(source.id,courier.path.front()) || courier.path.back()!=target.cell) return false;
        for(std::size_t i=1;i<courier.path.size();++i)
            if(!seasonal_hemp_edge_allowed(courier.path[i-1],courier.path[i],source.id,target.id)) return false;
        return true;
    }
    if(courier.role==CourierRole::OriginalPlantationGrower) {
        if(!original_plantations_enabled() || courier.path.size()<2 ||
            !building_contains(source.id,courier.path.front()) ||
            courier.path.back()!=target.cell) return false;
        for(std::size_t i=1;i<courier.path.size();++i)
            if(!plantation_edge_allowed(courier.path[i-1],courier.path[i],source.id,target.id)) return false;
        return true;
    }
    const bool source_endpoint=scalable(profile_) ?
        building_contains(source.id,courier.path.front()):
        courier.path.front()==source.cell;
    const bool target_endpoint=scalable(profile_) ?
        building_contains(target.id,courier.path.back()):
        courier.path.back()==target.cell;
    if (courier.path.size()<3 || !source_endpoint || !target_endpoint) return false;
    for (std::size_t i=1;i+1<courier.path.size();++i)
        if (!transport_cell(courier.path[i])) return false;
    for (std::size_t i=1;i<courier.path.size();++i)
        if (!permission_edge_allowed(courier.path[i-1],courier.path[i])) return false;
    return true;
}

void World::move_v2(CourierState& courier) {
    if (!courier.enabled || courier.phase==CourierPhase::IdleAtWorkshop) return;
    if (courier.role==CourierRole::OriginalFoodGrower && physical_food_grower_stationary(courier)) return;
    if (courier.route_pending && courier.edge_progress==0) {
        reroute_v2(courier);
        if (courier.route_pending) return;
    }
    if (courier.path.size()<2 || courier.path_vertex+1>=courier.path.size())
        throw std::logic_error("invalid active courier route");
    if (++courier.edge_progress<active_rules().courier_edge_ticks) return;
    courier.edge_progress=0;
    ++courier.path_vertex;
    if (original_fire_protection_enabled() && courier.role==CourierRole::FireInspector &&
        courier.phase==CourierPhase::ToWarehouse) record_original_fire_step(courier);
    if (courier.route_pending) {
        const auto reached=courier.path.at(courier.path_vertex);
        courier.path={reached};
        courier.path_vertex=0;
        return;
    }
    if (courier.path_vertex+1<courier.path.size()) return;
    if(courier.role==CourierRole::OriginalFoodGrower) {arrive_physical_food_grower(courier);return;}
    if(courier.role==CourierRole::OriginalSeasonalHempGrower) {arrive_seasonal_hemp(courier);return;}
    if(courier.role==CourierRole::OriginalPlantationGrower) {arrive_plantation_grower(courier);return;}
    if(courier.role==CourierRole::OriginalMusicPerformer) {arrive_original_music_performer(courier);return;}
    if(supplement_courier(courier.role)) {arrive_supplement(courier);return;}
    if(courier.role==CourierRole::AuthoredLandTrader) {arrive_land_trader(courier);return;}
    if (original_auxiliary_courier(courier.role)) {arrive_original_auxiliary(courier);return;}
    if (original_market_courier(courier.role)) {arrive_original_market(courier);return;}
    if (original_food_courier(courier.role)) {arrive_original_food(courier);return;}
    if (original_water_courier(courier.role)) {arrive_original_water(courier);return;}
    if (original_service_courier(courier.role)) {arrive_original_service(courier);return;}
    if (courier.phase==CourierPhase::ToWarehouse) {
        auto& target=mutable_building(courier.target);
        if (courier.role==CourierRole::HealthWorker) {
            if (!health_profile(profile_) || !courier_can_target(courier.role,target,profile_,rule_version_) ||
                courier.cargo || courier.reserved)
                throw std::logic_error("invalid Health Worker arrival");
            if (household_sick(target.id)) target.sick_until_tick=ticks_;
            target.health_risk=0;
            target.health_protection_until_tick=ticks_+Rules::health_protection_ticks;
        } else if (courier.role==CourierRole::FireInspector) {
            if (!fire_profile(profile_) || !courier_can_target(courier.role,target,profile_,rule_version_) ||
                courier.cargo || courier.reserved)
                throw std::logic_error("invalid Fire Inspector arrival");
            if (original_fire_protection_enabled()) record_original_fire_arrival(courier);
            target.fire_until_tick=ticks_;
            target.fire_risk=0;
            target.fire_protection_until_tick=ticks_+Rules::fire_protection_ticks;
        } else if (courier.role==CourierRole::Service) {
            if (!service_profile(profile_) || !original_house_kind(target.kind) ||
                courier.cargo || courier.reserved)
                throw std::logic_error("invalid Service arrival");
            if (ticks_>UINT64_MAX-Rules::service_coverage_ticks)
                throw std::overflow_error("Service coverage tick exhausted");
            target.service_until_tick=ticks_+Rules::service_coverage_ticks;
        } else {
            int& reservation=food_role(courier.role) ? target.reserved_food_incoming:
                target.reserved_incoming;
            if (courier.reserved!=courier.cargo || reservation<courier.reserved)
                throw std::logic_error("courier reservation mismatch");
            if (original_production_enabled() && courier.role==CourierRole::Pottery)
                receive_original_ceramics(target.id,courier.cargo);
            reservation-=courier.reserved;
            if (courier.role==CourierRole::Clay) {
                if (original_production_enabled()) record_original_clay_arrival(courier);
                target.input_clay+=courier.cargo;
            }
            else if (food_role(courier.role)) target.food_stock+=courier.cargo;
            else if (!original_production_enabled()) target.pottery_stock+=courier.cargo;
            courier.cargo=0;
            courier.reserved=0;
        }
        courier.phase=CourierPhase::Returning;
        if (valid_return_path(courier)) {
            std::reverse(courier.path.begin(),courier.path.end());
            courier.path_vertex=0;
        } else {
            courier.path={scalable(profile_) ? courier.path.back():target.cell};
            courier.path_vertex=0;
            courier.route_pending=true;
            courier.route_checked_revision.reset();
            reroute_v2(courier);
        }
    } else {
        courier.path.clear();
        courier.path_vertex=0;
        courier.phase=CourierPhase::IdleAtWorkshop;
        courier.route_pending=false;
        courier.route_checked_revision.reset();
    }
}

void World::move_courier() {
    if (phase_==CourierPhase::IdleAtWorkshop || path_.size()<2) return;
    ++edge_progress_;
    if (edge_progress_<Rules::edge_ticks) return;
    edge_progress_=0;
    ++path_vertex_;
    if (path_vertex_+1<path_.size()) return;
    if (phase_==CourierPhase::ToWarehouse) {
        const auto space=Rules::warehouse_capacity-warehouse_stock_;
        if (courier_cargo_>space) throw std::logic_error("warehouse capacity violated");
        warehouse_stock_+=courier_cargo_;
        courier_cargo_=0;
        std::reverse(path_.begin(),path_.end());
        path_vertex_=0;
        phase_=CourierPhase::Returning;
    } else {
        path_.clear();
        path_vertex_=0;
        phase_=CourierPhase::IdleAtWorkshop;
    }
}

void World::tick() {
    if (original_production_enabled()) {
        performance::increment(performance::Counter::SimulationTicks);
        if(grower_lifecycle_) capture_grower_lifecycle_staffing();
        tick_original_production();
        if(has_grower_navigation_session()) advance_grower_navigation();
        if(grower_lifecycle_) advance_grower_lifecycle();
        return;
    }
    if (original_economy_enabled()) {
        // Time only until paid supply, visits and house processing are bound.
        // Preflight exhaustion before changing any counter or World state.
        const auto next=original::advance_scheduler_tick(ticks_);
        performance::increment(performance::Counter::SimulationTicks);
        ticks_=next;
        return;
    }
    performance::increment(performance::Counter::SimulationTicks);
    if (production_profile(profile_)) { tick_production_v2(); return; }
    if (ticks_==UINT64_MAX) throw std::overflow_error("sandbox tick counter exhausted");
    ++ticks_;
    if (workshop_) {
        if (workshop_stock_<Rules::workshop_capacity) {
            if (++production_progress_==Rules::production_ticks) {
                production_progress_=0;
                ++workshop_stock_;
                ++total_produced_;
            }
        } else production_progress_=0;
    }
    if (phase_==CourierPhase::IdleAtWorkshop && workshop_stock_>0 && warehouse_ &&
        warehouse_stock_<Rules::warehouse_capacity) {
        if (const auto* route=route_for_revision()) {
            const int amount=std::min({workshop_stock_,Rules::courier_capacity,
                                       Rules::warehouse_capacity-warehouse_stock_});
            if (amount>0) {
                workshop_stock_-=amount;
                courier_cargo_=amount;
                path_=*route;
                path_vertex_=0;
                edge_progress_=0;
                phase_=CourierPhase::ToWarehouse;
            }
        }
    }
    move_courier();
    if (!goods_balance_valid()) throw std::logic_error("sandbox goods balance violated");
}

std::optional<Position> World::courier_position(CourierId id) const {
    const auto& c=courier(id);
    if ((c.role==CourierRole::OriginalMusicPerformer || c.role==CourierRole::OriginalVenueMusic || c.role==CourierRole::OriginalPlantationGrower || c.role==CourierRole::OriginalFoodGrower || c.role==CourierRole::OriginalSeasonalHempGrower) && c.phase==CourierPhase::IdleAtWorkshop) return std::nullopt;
    if (!c.enabled) return std::nullopt;
    const auto& source=building(c.owner);
    if (!source.placed) return std::nullopt;
    if (c.phase==CourierPhase::IdleAtWorkshop)
    {
        const auto cell=scalable(profile_) ?
            building_front_cell(profile_,rule_version_,source.kind,source.cell):source.cell;
        return Position{static_cast<double>(cell.x),static_cast<double>(cell.y)};
    }
    // Rule31 waits/tends at the actual Field cell with a one-cell route.
    // No next edge exists until the controller starts its physical return.
    if(c.role==CourierRole::OriginalFoodGrower && physical_food_growers_enabled() && physical_food_grower_stationary(c))
        return Position{static_cast<double>(c.path.front().x),static_cast<double>(c.path.front().y)};
    if (c.route_pending && c.edge_progress==0)
        return Position{static_cast<double>(c.path.at(c.path_vertex).x),
                        static_cast<double>(c.path.at(c.path_vertex).y)};
    const auto from=c.path[c.path_vertex],to=c.path[c.path_vertex+1];
    const double t=static_cast<double>(c.edge_progress)/active_rules().courier_edge_ticks;
    return Position{from.x+(to.x-from.x)*t,from.y+(to.y-from.y)*t};
}
const char* World::courier_blockage(CourierId id) const {
    const auto& c=courier(id);
    if (c.route_pending) return "Waiting for road connection";
    if (c.phase==CourierPhase::ToWarehouse) return "Delivery underway";
    if (c.phase==CourierPhase::Returning) return "Returning";
    return courier_dispatch_status_name(courier_dispatch_status(id).status);
}
const char* World::pottery_blockage() const {
    const auto& b=building(BuildingId::Pottery);
    if (!b.placed) return "No pottery building";
    if (city_profile(profile_) && !building_staffed(b.id)) return "Building unstaffed";
    if (b.active_recipe_clay>0) return "Processing Clay";
    if (b.output>=Rules::pottery_output_capacity) return "Pottery output full";
    if (b.input_clay<Rules::pottery_recipe_clay) return "No Clay input";
    return "Ready to process";
}
bool World::production_balance_valid() const {
    if (!production_profile(profile_)) return false;
    if (industry_profile(profile_)) return industry_balance_valid();
    for (unsigned id=1;id<household_id_end;++id) {
        const auto& instance=building(static_cast<BuildingId>(id));
        if (instance.id!=static_cast<BuildingId>(id) ||
            (instance.placed && (!in_bounds(instance.cell) ||
                object_at(instance.cell)!=instance.kind ||
                building_owner_at(instance.cell)!=instance.id))) return false;
    }
    const auto& source=building(BuildingId::ClaySource);
    const auto& pottery=building(BuildingId::Pottery);
    const auto& warehouse=building(BuildingId::Warehouse);
    const auto& clay=courier(CourierId::Clay);
    const auto& pots=courier(CourierId::Pottery);
    const auto& delivery=courier(CourierId::Household);
    if (next_household_id_<first_household_id || next_household_id_>household_id_end ||
        (profile_==RulesProfile::ProductionV2 && next_household_id_!=first_household_id) ||
        (profile_==RulesProfile::HouseholdV3 && next_household_id_>first_household_id+1) ||
        pottery_completed_total_>(UINT64_MAX-64U)/Rules::pottery_recipe_clay ||
        source.output<0 || source.output>Rules::clay_output_capacity ||
        source.progress<0 || source.progress>=Rules::clay_ticks ||
        pottery.input_clay<0 || pottery.input_clay>Rules::pottery_input_capacity ||
        pottery.output<0 || pottery.output>Rules::pottery_output_capacity ||
        pottery.progress<0 || pottery.progress>=Rules::pottery_recipe_ticks ||
        (pottery.active_recipe_clay!=0 && pottery.active_recipe_clay!=Rules::pottery_recipe_clay) ||
        (pottery.active_recipe_clay==0 && pottery.progress!=0) ||
        warehouse.pottery_stock<0 || warehouse.pottery_stock>Rules::warehouse_capacity ||
        clay.cargo<0 || clay.cargo>Rules::courier_capacity ||
        pots.cargo<0 || pots.cargo>Rules::courier_capacity ||
        delivery.cargo<0 || delivery.cargo>Rules::courier_capacity ||
        clay.reserved<0 || clay.reserved>Rules::courier_capacity ||
        pots.reserved<0 || pots.reserved>Rules::courier_capacity ||
        delivery.reserved<0 || delivery.reserved>Rules::courier_capacity ||
        pottery.reserved_incoming<0 || warehouse.reserved_incoming<0) return false;
    std::uint64_t home_stock=0,consumed=0;
    int household_reservations=0;
    for (unsigned id=first_household_id;id<household_id_end;++id) {
        const auto& home=building(static_cast<BuildingId>(id));
        if (home.id!=static_cast<BuildingId>(id) ||
            home.pottery_stock<0 || home.pottery_stock>Rules::household_capacity ||
            home.reserved_incoming<0 || home.reserved_incoming>Rules::household_capacity ||
            home.pottery_stock+home.reserved_incoming>Rules::household_capacity ||
            home.fulfilled_demand>UINT64_MAX-home.missed_demand ||
            home.consumed_total!=home.fulfilled_demand ||
            home.consumed_total>UINT64_MAX-consumed || ticks_<home.placed_tick ||
            home.input_clay || home.output || home.progress || home.clay_extracted ||
            home.active_recipe_clay || home.recipes_completed ||
            (home.placed && (id>=next_household_id_ || !original_house_kind(home.kind))) ||
            (!home.placed && (home.kind!=Object::Empty || home.pottery_stock ||
                home.reserved_incoming || home.placed_tick || home.demand_progress ||
                home.fulfilled_demand || home.missed_demand || home.last_demand_status)) ||
            (id<next_household_id_ && !home.placed) ||
            home.fulfilled_demand+home.missed_demand!=
                (home.placed ? (ticks_-home.placed_tick)/Rules::household_demand_ticks:0) ||
            home.demand_progress!=static_cast<int>(home.placed ?
                (ticks_-home.placed_tick)%Rules::household_demand_ticks:0) ||
            (home.fulfilled_demand+home.missed_demand==0 ? home.last_demand_status!=0 :
                home.last_demand_status==1 ? home.fulfilled_demand==0 :
                home.last_demand_status!=2 || home.missed_demand==0) ||
            (home.reserved_incoming>0 &&
             (delivery.phase!=CourierPhase::ToWarehouse ||
              delivery.target!=static_cast<BuildingId>(id)))) return false;
        home_stock+=static_cast<std::uint64_t>(home.pottery_stock);
        consumed+=home.consumed_total;
        household_reservations+=home.reserved_incoming;
    }
    if (consumed>UINT64_MAX-64U ||
        (profile_==RulesProfile::SettlementV4 && last_dispatched_household_ &&
         (static_cast<unsigned>(*last_dispatched_household_)<first_household_id ||
          static_cast<unsigned>(*last_dispatched_household_)>=next_household_id_)) ||
        (profile_!=RulesProfile::SettlementV4 && last_dispatched_household_) ||
        delivery.enabled!=(next_household_id_>first_household_id) ||
        household_reservations!=delivery.reserved ||
        clay.reserved!=(clay.phase==CourierPhase::ToWarehouse ? clay.cargo:0) ||
        pots.reserved!=(pots.phase==CourierPhase::ToWarehouse ? pots.cargo:0) ||
        delivery.reserved!=(delivery.phase==CourierPhase::ToWarehouse ? delivery.cargo:0) ||
        pottery.reserved_incoming!=clay.reserved ||
        warehouse.reserved_incoming!=pots.reserved || source.reserved_incoming!=0 ||
        pottery.input_clay+pottery.reserved_incoming>Rules::pottery_input_capacity ||
        warehouse.pottery_stock+warehouse.reserved_incoming>Rules::warehouse_capacity)
        return false;
    const auto clay_sum=static_cast<std::uint64_t>(source.output+clay.cargo+pottery.input_clay+
        pottery.active_recipe_clay)+2*pottery_completed_total_;
    const auto pottery_sum=static_cast<std::uint64_t>(pottery.output+pots.cargo+
        warehouse.pottery_stock+delivery.cargo)+home_stock+consumed;
    return source.clay_extracted==clay_extracted_total_ &&
        clay_extracted_total_==clay_sum && pottery_completed_total_==pottery_sum &&
        pottery.recipes_completed==pottery_completed_total_;
}

bool World::industry_balance_valid() const {
    if (scalable(profile_)) {
        const auto& rules=active_rules();
        const auto building_cap=original_production_enabled() ? Rules::original_production_building_limit:building_collection_limit(profile_);
        const auto courier_cap=original_production_enabled() ? Rules::original_production_courier_limit:courier_collection_limit(profile_);
        if (buildings_.size()>building_cap || couriers_.size()+(fishing_ ? fishing_->quays.size():0)+(hunting_ ? hunting_->tents.size()+3*hunting_->habitats.size():0)>courier_cap || next_building_id_==0 ||
            next_courier_id_==0 || (!buildings_.empty() &&
             next_building_id_<=static_cast<std::uint32_t>(buildings_.back().id)) ||
            (!couriers_.empty() && next_courier_id_<=static_cast<std::uint32_t>(couriers_.back().id)))
            return false;
        const auto add=[](std::uint64_t& total,std::uint64_t value) {
            if (value>UINT64_MAX-total) return false;
            total+=value; return true;
        };
        std::uint64_t clay=0,pottery=0,food=0;
        auto extracted=demolition_history_.clay_extracted;
        if (original_safe_demolition_enabled()) {
            if (!original_production_ || !original_production_->safe_demolition) return false;
            const auto& retired=original_production_->safe_demolition->retired;
            if (retired.size()>original_safe_demolition_retired_limit ||
                retired.size()>building_cap-buildings_.size()) return false;
            for (const auto& row:retired)
                if (!add(extracted,row.clay_extracted)) return false;
        }
        auto recipes=demolition_history_.pottery_completed;
        auto produced_food=demolition_history_.food_produced;
        auto consumed=demolition_history_.pottery_consumed;
        auto consumed_food=demolition_history_.food_consumed;
        std::size_t clay_count=0,pottery_count=0,warehouse_count=0,house_count=0,farm_count=0,
            service_count=0,market_count=0,fire_watch_count=0,well_count=0,health_post_count=0;
        std::vector<std::pair<BuildingId,int>> pottery_reservations,food_reservations;
        for (std::size_t i=0;i<buildings_.size();++i) {
            const auto& b=buildings_[i];
            if ((!b.placed && !agriculture_retired(b.id)) || static_cast<std::uint32_t>(b.id)==0 ||
                (i && !(buildings_[i-1].id<b.id)) || b.placed_tick>ticks_ ||
                b.reserved_incoming<0 || b.reserved_food_incoming<0) return false;
            for (const auto cell:building_cells(b.id))
                if (!in_bounds(cell) || object_at(cell)!=b.kind ||
                    building_owner_at(cell)!=b.id) return false;
            pottery_reservations.emplace_back(b.id,0); food_reservations.emplace_back(b.id,0);
            switch (b.kind) {
            case Object::ClaySource:
                ++clay_count; if (b.output<0 || b.output>Rules::clay_output_capacity ||
                    b.progress<0 || b.progress>=rules.clay_ticks ||
                    (b.output==Rules::clay_output_capacity && b.progress!=0)) return false;
                clay+=static_cast<std::uint64_t>(b.output); if (!add(extracted,b.clay_extracted)) return false; break;
            case Object::Pottery:
                ++pottery_count;
                if (b.input_clay<0 || b.input_clay+b.reserved_incoming>Rules::pottery_input_capacity ||
                    b.output<0 || b.output>Rules::pottery_output_capacity ||
                    (b.active_recipe_clay!=0 && b.active_recipe_clay!=Rules::pottery_recipe_clay) ||
                    b.progress<0 || b.progress>=rules.pottery_recipe_ticks ||
                    (b.active_recipe_clay==0 && b.progress!=0))
                    return false;
                clay+=static_cast<std::uint64_t>(b.input_clay+b.active_recipe_clay);
                pottery+=static_cast<std::uint64_t>(b.output); if (!add(recipes,b.recipes_completed)) return false; break;
            case Object::Warehouse:
                ++warehouse_count;
                if (b.pottery_stock<0 || (original_production_enabled() ?
                    b.pottery_stock!=0 || original_ceramics_stock(b.id)+b.reserved_incoming>Rules::warehouse_capacity:
                    b.pottery_stock+b.reserved_incoming>Rules::warehouse_capacity))
                    return false;
                pottery+=static_cast<std::uint64_t>(b.pottery_stock); break;
            case Object::OriginalElitePlot:
            case Object::OriginalEliteHouse:
                if (!original_production_enabled()) return false;
                [[fallthrough]];
            case Object::Household:
                ++house_count;
                if (b.pottery_stock<0 || b.pottery_stock+b.reserved_incoming>Rules::household_capacity ||
                    b.food_stock<0 || b.food_stock+b.reserved_food_incoming>Rules::household_food_capacity ||
                    (original_economy_enabled() ? b.population!=0:
                     b.population<Rules::household_min_population) ||
                    (desirability_profile(profile_) ? b.population>Rules::household_level2_capacity:
                     b.population>household_population_capacity(b.id)) ||
                    b.consumed_total!=b.fulfilled_demand ||
                    b.food_consumed_total!=b.fulfilled_demand) return false;
                pottery+=static_cast<std::uint64_t>(b.pottery_stock); food+=static_cast<std::uint64_t>(b.food_stock);
                if (!add(consumed,b.consumed_total) || !add(consumed_food,b.food_consumed_total))
                    return false;
                break;
            case Object::Farm:
                ++farm_count; if (b.output<0 || b.output>Rules::farm_output_capacity ||
                    b.progress<0 || b.progress>=rules.farm_ticks ||
                    (b.output==Rules::farm_output_capacity && b.progress!=0)) return false;
                food+=static_cast<std::uint64_t>(b.output); if (!add(produced_food,b.food_produced)) return false; break;
            case Object::OriginalBronzewareMaker42: {
                if (!original_production_enabled() || b.input_clay<0 || b.input_clay+b.reserved_incoming>Rules::pottery_input_capacity) return false;
                clay+=static_cast<std::uint64_t>(b.input_clay);
                const auto source=std::lower_bound(original_production_->industry.sources.begin(),original_production_->industry.sources.end(),b.id,
                    [](const auto& row,BuildingId id){return row.building_id<id;});
                if (source==original_production_->industry.sources.end() || source->building_id!=b.id || !add(clay,source->clay_used)) return false;
                break;
            }
            case Object::OriginalSaltMine37:
                if(!salt_spices_meals_enabled())return false;
                break;
            case Object::OriginalMill53:
            case Object::OriginalFoodShop66:
                if(!food_processing_enabled())return false;
                break;
            case Object::OriginalTheatre75:
                if (!original_music_venues_enabled()) return false;
                break;
            case Object::OriginalHuntersTent:
                if (!playable_hunting_enabled()) return false;
                break;
            case Object::OriginalFishingQuay:
                if (!playable_fishing_enabled()) return false;
                break;
            case Object::OriginalIrrigationPump:
                if (!irrigation_enabled()) return false;
                break;
            case Object::OriginalLoggingShed38:
            case Object::OriginalBronzeSmelter39:
            case Object::OriginalLacquerwareMaker44:
            case Object::OriginalPaperMaker45:
            case Object::OriginalWeaver47:
            case Object::OriginalTeaCuringShed237:
            case Object::OriginalLacquerRefinery238:
            case Object::OriginalSilkwormShed239:
            case Object::OriginalTeaBush26:
            case Object::OriginalLacquerTree27:
            case Object::OriginalMulberryTree28:
            case Object::OriginalHempFarm:
            case Object::OriginalHempField:
            case Object::OriginalFoodFarm:
            case Object::OriginalWheatField:
            case Object::OriginalMilletField:
            case Object::OriginalRiceField:
            case Object::OriginalCabbageField:
            case Object::OriginalSoybeanField:
            case Object::OriginalDaoistShrine215:
            case Object::OriginalBuddhistShrine217:
            case Object::OriginalMusicSchool211:
            case Object::OriginalAcrobatSchool212:
            case Object::OriginalDramaSchool213:
            case Object::OriginalConfucianAcademy219:
            case Object::OriginalAncestorShrine214:
            case Object::OriginalWaterWell72:
                if (!original_production_enabled()) return false;
                break;
            case Object::OriginalInfluenceSource:
                if (!original_influence_enabled()) return false;
                break;
            case Object::Well:
            case Object::FireWatch:
            case Object::HealthPost:
                if ((b.kind==Object::Well ? !water_profile(profile_):
                     b.kind==Object::HealthPost ? !health_profile(profile_):!fire_profile(profile_)) || b.input_clay || b.output || b.pottery_stock ||
                    b.food_stock || b.reserved_incoming || b.reserved_food_incoming || b.progress ||
                    b.active_recipe_clay || b.recipes_completed || b.clay_extracted || b.food_produced ||
                    b.demand_progress || b.fulfilled_demand || b.missed_demand || b.consumed_total ||
                    b.food_consumed_total || b.last_demand_status || b.population || b.service_until_tick)
                    return false;
                if (b.kind==Object::Well) ++well_count;
                else if (b.kind==Object::HealthPost) ++health_post_count;
                else ++fire_watch_count;
                break;
            case Object::ServicePost: ++service_count; break;
            case Object::Market:
                if (!market_profile(profile_) || b.pottery_stock<0 ||
                    b.pottery_stock+b.reserved_incoming>Rules::market_pottery_capacity ||
                    b.food_stock<0 ||
                    b.food_stock+b.reserved_food_incoming>Rules::market_food_capacity ||
                    b.input_clay || b.output || b.progress || b.active_recipe_clay ||
                    b.recipes_completed || b.demand_progress || b.fulfilled_demand ||
                    b.missed_demand || b.consumed_total || b.last_demand_status ||
                    b.clay_extracted || b.food_consumed_total || b.food_produced ||
                    b.service_until_tick || b.population) return false;
                ++market_count;
                pottery+=static_cast<std::uint64_t>(b.pottery_stock);
                food+=static_cast<std::uint64_t>(b.food_stock);
                break;
            default: return false;
            }
        }
        if (house_count>Rules::city_v10_household_limit || clay_count>Rules::city_v10_clay_source_limit ||
            pottery_count>Rules::city_v10_pottery_limit || warehouse_count>Rules::city_v10_warehouse_limit ||
            farm_count>Rules::city_v10_farm_limit || service_count>Rules::city_v10_service_post_limit ||
            market_count>(market_profile(profile_) ? Rules::city_v11_market_limit:0U) ||
            fire_watch_count>(fire_profile(profile_) ? Rules::fire_watch_limit:0U) ||
            well_count>(water_profile(profile_) ? Rules::well_limit:0U) ||
            health_post_count>(health_profile(profile_) ? Rules::health_post_limit:0U))
            return false;
        std::size_t clay_couriers=0,pottery_couriers=0,house_couriers=0,food_couriers=0,
            service_couriers=0,market_pottery_inbound=0,market_food_inbound=0,
            market_pottery_outbound=0,market_food_outbound=0,fire_couriers=0,health_couriers=0;
        for (std::size_t i=0;i<couriers_.size();++i) {
            const auto& c=couriers_[i];
            if (!c.enabled || static_cast<std::uint32_t>(c.id)==0 ||
                (i && !(couriers_[i-1].id<c.id)) || c.cargo<0 || c.cargo>Rules::courier_capacity ||
                c.reserved<0 || c.reserved>Rules::courier_capacity ||
                (c.role!=CourierRole::AuthoredLandTrader&&!supplement_courier(c.role)&&c.reserved!=(c.phase==CourierPhase::ToWarehouse ? c.cargo:0))) return false;
            const auto& owner=building(c.owner);
            const Object owner_kind=c.role==CourierRole::SaltMineCourier&&salt_spices_meals_enabled() ? Object::OriginalSaltMine37:
                c.role==CourierRole::SupplementCaravan&&salt_spices_meals_enabled() ? Object::OriginalMill53:
                c.role==CourierRole::OriginalFoodGrower&&physical_food_growers_enabled() ? Object::OriginalFoodFarm:
                c.role==CourierRole::OriginalSeasonalHempGrower&&seasonal_agriculture_enabled() ? Object::OriginalHempFarm:
                c.role==CourierRole::OriginalPlantationGrower&&original_plantations_enabled() ? owner.kind:
                c.role==CourierRole::AuthoredLandTrader&&authored_land_trade_enabled()?Object::Warehouse:
                c.role==CourierRole::OriginalWarehouseFood && food_warehouses_enabled() ? Object::Warehouse:
                c.role==CourierRole::OriginalAuxSupplier && original_production_enabled() ? Object::Warehouse:
                c.role==CourierRole::OriginalLuxuryToWarehouse && original_production_enabled() && original_industry_goods::output(owner.kind) ? owner.kind:
                c.role==CourierRole::OriginalAuxToWarehouse && original_production_enabled() && original_industry_source(owner.kind) && !original_industry_goods::output(owner.kind) ? owner.kind:
                c.role==CourierRole::OriginalFoodToMarket ? (playable_hunting_enabled() && owner.kind==Object::OriginalHuntersTent ? Object::OriginalHuntersTent:playable_fishing_enabled() && owner.kind==Object::OriginalFishingQuay ? Object::OriginalFishingQuay:Object::OriginalFoodFarm):
                c.role==CourierRole::OriginalMealsToShop && food_processing_enabled() ? Object::OriginalMill53:
                c.role==CourierRole::OriginalMealsToHouse && food_processing_enabled() ? Object::OriginalFoodShop66:
                c.role==CourierRole::OriginalFoodToHouse ? Object::Market:
                c.role==CourierRole::OriginalHempToWarehouse ? Object::OriginalHempFarm:
                c.role==CourierRole::OriginalWater ? Object::OriginalWaterWell72:
                c.role==CourierRole::OriginalVenueMusic && original_venue_house_service_enabled() ? Object::OriginalTheatre75:
                c.role==CourierRole::OriginalMusicPerformer && original_music_venues_enabled() ? Object::OriginalMusicSchool211:
                c.role==CourierRole::OriginalMusic ? Object::OriginalMusicSchool211:
                c.role==CourierRole::OriginalAcrobat ? Object::OriginalAcrobatSchool212:
                c.role==CourierRole::OriginalDrama ? Object::OriginalDramaSchool213:
                c.role==CourierRole::OriginalDaoist ? Object::OriginalDaoistShrine215:
                c.role==CourierRole::OriginalBuddhist ? Object::OriginalBuddhistShrine217:
                c.role==CourierRole::OriginalConfucian ? Object::OriginalConfucianAcademy219:
                c.role==CourierRole::OriginalAncestor ? Object::OriginalAncestorShrine214:
                c.role==CourierRole::Clay ? Object::ClaySource:
                c.role==CourierRole::Pottery ? Object::Pottery:
                c.role==CourierRole::Household || c.role==CourierRole::MarketPotteryInbound ?
                    Object::Warehouse:
                c.role==CourierRole::Food || c.role==CourierRole::MarketFoodInbound ? Object::Farm:
                c.role==CourierRole::MarketPotteryDistribution ||
                    c.role==CourierRole::MarketFoodDistribution ? Object::Market:
                c.role==CourierRole::Service ? Object::ServicePost:
                c.role==CourierRole::FireInspector ? Object::FireWatch:
                c.role==CourierRole::HealthWorker ? Object::HealthPost:Object::Empty;
            if (owner.kind!=owner_kind) return false;
            if(c.role==CourierRole::AuthoredLandTrader) {
                if(!authored_land_trade_enabled())return false;
                pottery+=static_cast<std::uint64_t>(c.cargo);
                const auto found=std::lower_bound(pottery_reservations.begin(),pottery_reservations.end(),c.owner,[](const auto& value,BuildingId key){return value.first<key;});
                if(found==pottery_reservations.end()||found->first!=c.owner)return false;
                found->second+=c.reserved;
            }
            else if (c.role==CourierRole::Clay) { ++clay_couriers; clay+=static_cast<std::uint64_t>(c.cargo); }
            else if (c.role==CourierRole::Pottery) { ++pottery_couriers; pottery+=static_cast<std::uint64_t>(c.cargo); }
            else if (c.role==CourierRole::Household) { ++house_couriers; pottery+=static_cast<std::uint64_t>(c.cargo); }
            else if (c.role==CourierRole::Food) { ++food_couriers; food+=static_cast<std::uint64_t>(c.cargo); }
            else if (c.role==CourierRole::Service) { ++service_couriers; if (c.cargo || c.reserved) return false; }
            else if (c.role==CourierRole::FireInspector) {
                ++fire_couriers; if (!fire_profile(profile_) || c.cargo || c.reserved) return false;
            }
            else if (c.role==CourierRole::HealthWorker) {
                ++health_couriers; if (!health_profile(profile_) || c.cargo || c.reserved) return false;
            }
            else if (c.role==CourierRole::MarketPotteryInbound) {
                ++market_pottery_inbound; pottery+=static_cast<std::uint64_t>(c.cargo);
            } else if (c.role==CourierRole::MarketFoodInbound) {
                ++market_food_inbound; food+=static_cast<std::uint64_t>(c.cargo);
            } else if (c.role==CourierRole::MarketPotteryDistribution) {
                ++market_pottery_outbound; pottery+=static_cast<std::uint64_t>(c.cargo);
            } else if (c.role==CourierRole::MarketFoodDistribution) {
                ++market_food_outbound; food+=static_cast<std::uint64_t>(c.cargo);
            }
            else if ((!supplement_courier(c.role) && !original_food_courier(c.role) && c.role!=CourierRole::OriginalHempToWarehouse &&
                      c.role!=CourierRole::OriginalAncestor && c.role!=CourierRole::OriginalWater &&
                      c.role!=CourierRole::OriginalDaoist && c.role!=CourierRole::OriginalBuddhist && c.role!=CourierRole::OriginalConfucian && c.role!=CourierRole::OriginalMusic &&
                      c.role!=CourierRole::OriginalAcrobat && c.role!=CourierRole::OriginalDrama && c.role!=CourierRole::OriginalMusicPerformer && c.role!=CourierRole::OriginalVenueMusic && c.role!=CourierRole::OriginalPlantationGrower && c.role!=CourierRole::OriginalFoodGrower && c.role!=CourierRole::OriginalSeasonalHempGrower &&
                      c.role!=CourierRole::OriginalLuxuryToWarehouse && c.role!=CourierRole::OriginalAuxToWarehouse && c.role!=CourierRole::OriginalAuxSupplier) || !original_production_enabled()) return false;
            if (c.phase==CourierPhase::ToWarehouse && !service_role(c.role)&&c.role!=CourierRole::AuthoredLandTrader&&!supplement_courier(c.role)) {
                auto& reservations=food_role(c.role) ? food_reservations:pottery_reservations;
                const auto found=std::lower_bound(reservations.begin(),reservations.end(),c.target,
                    [](const auto& value,BuildingId key) { return value.first<key; });
                if (found==reservations.end() || found->first!=c.target) return false;
                if (!courier_can_target(c.role,building(c.target),profile_,rule_version_)) return false;
                found->second+=c.reserved;
            }
            if (c.last_dispatched_target &&
                !courier_can_target(c.role,building(*c.last_dispatched_target),profile_,rule_version_)) return false;
        }
        if (clay_couriers!=clay_count || pottery_couriers!=pottery_count ||
            service_couriers!=service_count || fire_couriers!=fire_watch_count ||
            health_couriers!=health_post_count ||
            (market_profile(profile_) ?
                house_couriers!=0 || food_couriers!=0 ||
                    market_pottery_inbound!=warehouse_count || market_food_inbound!=farm_count ||
                    market_pottery_outbound!=market_count || market_food_outbound!=(original_production_enabled() ? 0:market_count):
                house_couriers!=warehouse_count || food_couriers!=farm_count ||
                    market_pottery_inbound!=0 || market_food_inbound!=0 ||
                    market_pottery_outbound!=0 || market_food_outbound!=0)) return false;
        for (const auto& b:buildings_) {
            const auto owned=[&](CourierRole role) {
                return std::count_if(couriers_.begin(),couriers_.end(),[&](const CourierState& c) {
                    return c.owner==b.id && c.role==role;
                });
            };
            if ((original_industry_source(b.kind) && owned(original_industry_goods::output(b.kind) ? CourierRole::OriginalLuxuryToWarehouse:CourierRole::OriginalAuxToWarehouse)!=1) ||
                (original_production_enabled() && b.kind==Object::Warehouse && owned(CourierRole::OriginalAuxSupplier)!=1) ||
                (food_warehouses_enabled() && b.kind==Object::Warehouse && owned(CourierRole::OriginalWarehouseFood)!=1) ||
                (b.kind==Object::ClaySource && owned(CourierRole::Clay)!=1) ||
                ((b.kind==Object::OriginalFoodFarm || b.kind==Object::OriginalFishingQuay || b.kind==Object::OriginalHuntersTent) && owned(CourierRole::OriginalFoodToMarket)!=1) ||
                (b.kind==Object::OriginalMill53 && owned(CourierRole::OriginalMealsToShop)!=1) ||
                (b.kind==Object::OriginalFoodShop66 && owned(CourierRole::OriginalMealsToHouse)!=1) ||
                (b.kind==Object::Pottery && owned(CourierRole::Pottery)!=1) ||
                (b.kind==Object::Warehouse && owned(market_profile(profile_) ?
                    CourierRole::MarketPotteryInbound:CourierRole::Household)!=1) ||
                (b.kind==Object::Farm && owned(market_profile(profile_) ?
                    CourierRole::MarketFoodInbound:CourierRole::Food)!=1) ||
                (b.kind==Object::ServicePost && owned(CourierRole::Service)!=1) ||
                (b.kind==Object::FireWatch && owned(CourierRole::FireInspector)!=1) ||
                (b.kind==Object::HealthPost && owned(CourierRole::HealthWorker)!=1) ||
                (b.kind==Object::OriginalTheatre75 && owned(CourierRole::OriginalVenueMusic)!=(original_venue_house_service_enabled() ? 1:0)) ||
                (b.kind==Object::OriginalMusicSchool211 && owned(original_music_venues_enabled() ? CourierRole::OriginalMusicPerformer:CourierRole::OriginalMusic)!=1) ||
                (b.kind==Object::OriginalAcrobatSchool212 && owned(CourierRole::OriginalAcrobat)!=1) ||
                (b.kind==Object::OriginalDramaSchool213 && owned(CourierRole::OriginalDrama)!=1) ||
                (b.kind==Object::OriginalDaoistShrine215 && owned(CourierRole::OriginalDaoist)!=1) ||
                (b.kind==Object::OriginalBuddhistShrine217 && owned(CourierRole::OriginalBuddhist)!=1) ||
                (b.kind==Object::OriginalConfucianAcademy219 && owned(CourierRole::OriginalConfucian)!=1) ||
                (b.kind==Object::OriginalAncestorShrine214 && owned(CourierRole::OriginalAncestor)!=1) ||
                (b.kind==Object::OriginalWaterWell72 && owned(CourierRole::OriginalWater)!=1) ||
                (b.kind==Object::Market &&
                    (owned(CourierRole::MarketPotteryDistribution)!=1 ||
                     owned(CourierRole::OriginalFoodToHouse)!=(original_production_enabled() ? 1:0) ||
                     owned(CourierRole::MarketFoodDistribution)!=(original_production_enabled() ? 0:1)))) return false;
        }
        for (std::size_t i=0;i<buildings_.size();++i)
            if (buildings_[i].reserved_incoming!=pottery_reservations[i].second ||
                buildings_[i].reserved_food_incoming!=food_reservations[i].second) return false;
        if (recipes>(UINT64_MAX-clay)/Rules::pottery_recipe_clay ||
            consumed>UINT64_MAX-pottery || consumed_food>UINT64_MAX-food) return false;
        clay+=static_cast<std::uint64_t>(Rules::pottery_recipe_clay)*recipes;
        const auto handed=original_production_enabled() ? original_production_->pottery_handed_off:0;
        if (handed>UINT64_MAX-pottery-consumed) return false;
        const auto trade=land_trade_?land_trade_balance():LandTradeBalance{};
        if(trade.exported>UINT64_MAX-pottery-consumed-handed||trade.imported>UINT64_MAX-pottery_completed_total_)return false;
        return extracted==clay_extracted_total_ && recipes==pottery_completed_total_ &&
            produced_food==food_produced_total_ &&
            clay==clay_extracted_total_ &&
            pottery+consumed+handed+trade.exported==pottery_completed_total_+trade.imported && food+consumed_food==food_produced_total_;
    }
    if (next_production_id_<8 || next_production_id_>10 ||
        next_courier_id_<4 || next_courier_id_>6 ||
        next_production_id_-8!=next_courier_id_-4 ||
        next_household_id_<4 || next_household_id_>8 ||
        clay_extracted_total_>2*(ticks_/Rules::clay_ticks) ||
        pottery_completed_total_>2*(ticks_/Rules::pottery_recipe_ticks)) return false;
    const auto add=[](std::uint64_t& total,std::uint64_t value) {
        if (total>UINT64_MAX-value) return false;
        total+=value; return true;
    };
    std::uint64_t clay=0,pottery=0,recipes=0,consumed=0,extracted=0;
    unsigned clay_count=0,pot_count=0;
    std::array<int,legacy_max_buildings> expected_reservations{};
    for (unsigned id=1;id<=legacy_max_buildings;++id) {
        const auto& b=building(static_cast<BuildingId>(id));
        if (b.id!=static_cast<BuildingId>(id)) return false;
        if (!b.placed) {
            if (b.kind!=Object::Empty || b.cell!=Cell{} || b.input_clay || b.output ||
                b.pottery_stock || b.reserved_incoming || b.progress || b.active_recipe_clay ||
                b.recipes_completed || b.placed_tick || b.demand_progress ||
                b.fulfilled_demand || b.missed_demand || b.consumed_total ||
                b.last_demand_status || b.clay_extracted || b.food_stock ||
                b.reserved_food_incoming || b.food_consumed_total || b.food_produced ||
                b.service_until_tick || b.population) return false;
            continue;
        }
        if (!in_bounds(b.cell) || object_at(b.cell)!=b.kind ||
            building_owner_at(b.cell)!=b.id) return false;
        if (b.kind==Object::ClaySource) {
            ++clay_count;
            if ((id!=1 && id<8) || b.output<0 || b.output>Rules::clay_output_capacity ||
                b.progress<0 || b.progress>=Rules::clay_ticks ||
                (b.output==Rules::clay_output_capacity && b.progress!=0) ||
                b.input_clay || b.pottery_stock || b.reserved_incoming ||
                b.active_recipe_clay || b.recipes_completed || b.placed_tick>ticks_ ||
                b.clay_extracted>(ticks_-b.placed_tick)/Rules::clay_ticks ||
                b.demand_progress || b.fulfilled_demand || b.missed_demand ||
                b.consumed_total || b.last_demand_status ||
                b.food_stock || b.reserved_food_incoming || b.food_consumed_total || b.food_produced ||
                b.service_until_tick || b.population ||
                !add(clay,static_cast<std::uint64_t>(b.output)) ||
                !add(extracted,b.clay_extracted)) return false;
        } else if (b.kind==Object::Pottery) {
            ++pot_count;
            if ((id!=2 && id<8) || b.input_clay<0 ||
                b.input_clay>Rules::pottery_input_capacity ||
                b.output<0 || b.output>Rules::pottery_output_capacity ||
                b.reserved_incoming<0 || b.reserved_incoming>Rules::pottery_input_capacity ||
                b.input_clay+b.reserved_incoming>Rules::pottery_input_capacity ||
                (b.active_recipe_clay!=0 && b.active_recipe_clay!=Rules::pottery_recipe_clay) ||
                b.progress<0 || b.progress>=Rules::pottery_recipe_ticks ||
                (b.active_recipe_clay==0 && b.progress!=0) ||
                b.pottery_stock || b.placed_tick>ticks_ ||
                b.recipes_completed>(ticks_-b.placed_tick)/Rules::pottery_recipe_ticks ||
                b.demand_progress ||
                b.fulfilled_demand || b.missed_demand || b.consumed_total ||
                b.last_demand_status || b.clay_extracted || b.food_stock ||
                b.reserved_food_incoming || b.food_consumed_total || b.food_produced ||
                b.service_until_tick || b.population ||
                !add(clay,static_cast<std::uint64_t>(b.input_clay+b.active_recipe_clay)) ||
                !add(pottery,static_cast<std::uint64_t>(b.output)) || !add(recipes,b.recipes_completed)) return false;
        } else if (b.kind==Object::Warehouse) {
            if (id!=3 || b.pottery_stock<0 || b.pottery_stock>Rules::warehouse_capacity ||
                b.reserved_incoming<0 ||
                b.pottery_stock+b.reserved_incoming>Rules::warehouse_capacity ||
                b.input_clay || b.output || b.progress || b.active_recipe_clay ||
                b.recipes_completed || b.placed_tick || b.demand_progress ||
                b.fulfilled_demand || b.missed_demand || b.consumed_total ||
                b.last_demand_status || b.clay_extracted || b.food_stock ||
                b.reserved_food_incoming || b.food_consumed_total || b.food_produced ||
                b.service_until_tick || b.population ||
                !add(pottery,static_cast<std::uint64_t>(b.pottery_stock))) return false;
        } else if (original_house_kind(b.kind)) {
            if (id<4 || id>=next_household_id_ ||
                b.pottery_stock<0 || b.reserved_incoming<0 ||
                b.pottery_stock+b.reserved_incoming>Rules::household_capacity ||
                b.input_clay || b.output || b.progress || b.active_recipe_clay ||
                b.recipes_completed || b.clay_extracted || b.placed_tick>ticks_ ||
                b.demand_progress<0 ||
                b.demand_progress>=Rules::household_demand_ticks ||
                b.fulfilled_demand>UINT64_MAX-b.missed_demand ||
                b.fulfilled_demand+b.missed_demand!=
                    (ticks_-b.placed_tick)/Rules::household_demand_ticks ||
                b.demand_progress!=static_cast<int>((ticks_-b.placed_tick)%
                    Rules::household_demand_ticks) ||
                b.consumed_total!=b.fulfilled_demand ||
                (!service_profile(profile_) && b.service_until_tick!=0) ||
                (service_profile(profile_) && b.service_until_tick!=0 &&
                 b.service_until_tick>ticks_ &&
                 b.service_until_tick-ticks_>Rules::service_coverage_ticks) ||
                (b.fulfilled_demand+b.missed_demand==0 ? b.last_demand_status!=0 :
                    b.last_demand_status==1 ? b.fulfilled_demand==0 :
                    b.last_demand_status!=2 || b.missed_demand==0) ||
                !add(pottery,static_cast<std::uint64_t>(b.pottery_stock)) || !add(consumed,b.consumed_total)) return false;
        } else return false;
    }
    if (clay_count>2 || pot_count>2 ||
        (buildings_[0].placed!=static_cast<bool>(clay_count)) ||
        (buildings_[1].placed!=static_cast<bool>(pot_count))) return false;
    for (unsigned id=4;id<8;++id)
        if (building(static_cast<BuildingId>(id)).placed!=(id<next_household_id_)) return false;
    for (unsigned id=8;id<10;++id)
        if (building(static_cast<BuildingId>(id)).placed!=(id<next_production_id_)) return false;
    if (last_dispatched_household_ &&
        (static_cast<unsigned>(*last_dispatched_household_)<4 ||
         static_cast<unsigned>(*last_dispatched_household_)>=next_household_id_)) return false;
    for (unsigned id=1;id<=legacy_max_couriers;++id) {
        const auto& c=courier(static_cast<CourierId>(id));
        if (c.id!=static_cast<CourierId>(id)) return false;
        const auto expected_owner=id==1 ? 1U:id==2 ? 2U:id==3 ? 3U:id+4U;
        const auto& owner=building(static_cast<BuildingId>(expected_owner));
        const auto role=id==3 ? CourierRole::Household:
            owner.kind==Object::ClaySource ? CourierRole::Clay:
            owner.kind==Object::Pottery ? CourierRole::Pottery:CourierRole::None;
        if (c.owner!=static_cast<BuildingId>(expected_owner) ||
            c.enabled!=(id==3 ? next_household_id_>4:owner.placed) ||
            (c.enabled && c.role!=role) ||
            (c.enabled && c.good!=(role==CourierRole::Clay ? Good::Clay:Good::Pottery)) ||
            c.cargo<0 || c.cargo>Rules::courier_capacity ||
            c.reserved<0 || c.reserved>Rules::courier_capacity ||
            c.reserved!=(c.phase==CourierPhase::ToWarehouse ? c.cargo:0) ||
            (c.phase==CourierPhase::ToWarehouse && c.cargo==0) ||
            (c.phase!=CourierPhase::IdleAtWorkshop && !c.enabled)) return false;
        if (!c.enabled) {
            if (c.role!=(id==1 ? CourierRole::Clay:id==2 ? CourierRole::Pottery:
                id==3 ? CourierRole::Household:CourierRole::None) ||
                c.phase!=CourierPhase::IdleAtWorkshop ||
                c.cargo || c.reserved || c.last_dispatched_pottery ||
                (id>=4 && (c.good!=Good::Clay || c.target!=BuildingId::Pottery ||
                           c.reroute_attempts))) return false;
            continue;
        }
        const auto& target=building(c.target);
        if (role==CourierRole::Clay) {
            if (target.kind!=Object::Pottery && (c.phase!=CourierPhase::IdleAtWorkshop ||
                c.target!=BuildingId::Pottery)) return false;
            if (c.last_dispatched_pottery &&
                building(*c.last_dispatched_pottery).kind!=Object::Pottery) return false;
        } else if (role==CourierRole::Pottery) {
            if (c.target!=BuildingId::Warehouse) return false;
            if (c.last_dispatched_pottery) return false;
        } else if (role==CourierRole::Household) {
            if (static_cast<unsigned>(c.target)<4 || static_cast<unsigned>(c.target)>=8 ||
                (c.phase!=CourierPhase::IdleAtWorkshop && !original_house_kind(target.kind)) ||
                c.last_dispatched_pottery) return false;
        } else return false;
        if (c.phase==CourierPhase::ToWarehouse) {
            auto& reservation=expected_reservations[static_cast<unsigned>(c.target)-1];
            reservation+=c.reserved;
        }
        if (role==CourierRole::Clay) {
            if (!add(clay,static_cast<std::uint64_t>(c.cargo))) return false;
        } else if (!add(pottery,static_cast<std::uint64_t>(c.cargo))) return false;
    }
    for (unsigned id=1;id<=legacy_max_buildings;++id)
        if (building(static_cast<BuildingId>(id)).reserved_incoming!=
            expected_reservations[id-1]) return false;
    if (extracted!=clay_extracted_total_ || recipes!=pottery_completed_total_ ||
        !add(pottery,consumed) ||
        pottery!=pottery_completed_total_ ||
        pottery_completed_total_>(UINT64_MAX-clay)/Rules::pottery_recipe_clay ||
        !add(clay,Rules::pottery_recipe_clay*pottery_completed_total_) ||
        clay!=clay_extracted_total_) return false;
    return food_balance_valid();
}

bool World::food_balance_valid() const {
    if (scalable(profile_)) return true; // Covered by the unified City-v10 balance audit.
    const auto& farm=building(BuildingId::Farm);
    const auto& food=courier(CourierId::Food);
    if (!food_profile(profile_)) {
        if (food_produced_total_ || last_dispatched_food_household_ ||
            farm!=BuildingState{BuildingId::Farm}) return false;
        CourierState empty;
        empty.id=CourierId::Food; empty.role=CourierRole::Food;
        empty.owner=BuildingId::Farm; empty.target=BuildingId::Household; empty.good=Good::Food;
        if (food.id!=empty.id || food.role!=empty.role || food.owner!=empty.owner ||
            food.target!=empty.target || food.good!=empty.good || food.enabled ||
            food.phase!=CourierPhase::IdleAtWorkshop || food.cargo || food.reserved ||
            !food.path.empty() || food.path_vertex || food.edge_progress || food.route_pending ||
            food.route_checked_revision || food.reroute_attempts) return false;
        for (const auto& b:buildings_)
            if (b.food_stock || b.reserved_food_incoming || b.food_consumed_total ||
                b.food_produced) return false;
        return true;
    }
    if (farm.id!=BuildingId::Farm || food.id!=CourierId::Food ||
        food.role!=CourierRole::Food || food.owner!=BuildingId::Farm ||
        food.good!=Good::Food || food.enabled!=farm.placed ||
        farm.food_produced!=food_produced_total_) return false;
    if (farm.placed) {
        if (farm.kind!=Object::Farm || !in_bounds(farm.cell) ||
            object_at(farm.cell)!=Object::Farm || building_owner_at(farm.cell)!=BuildingId::Farm ||
            farm.output<0 || farm.output>Rules::farm_output_capacity ||
            farm.progress<0 || farm.progress>=Rules::farm_ticks ||
            (farm.output==Rules::farm_output_capacity && farm.progress!=0) ||
            farm.placed_tick>ticks_ || farm.food_produced>(ticks_-farm.placed_tick)/Rules::farm_ticks ||
            farm.input_clay || farm.pottery_stock || farm.reserved_incoming ||
            farm.active_recipe_clay || farm.recipes_completed || farm.demand_progress ||
            farm.fulfilled_demand || farm.missed_demand || farm.consumed_total ||
            farm.last_demand_status || farm.clay_extracted || farm.food_stock ||
            farm.reserved_food_incoming || farm.food_consumed_total ||
            farm.service_until_tick || farm.population) return false;
    } else if (farm!=BuildingState{BuildingId::Farm}) return false;
    if (food.cargo<0 || food.cargo>Rules::courier_capacity ||
        food.reserved<0 || food.reserved>Rules::courier_capacity ||
        food.reserved!=(food.phase==CourierPhase::ToWarehouse ? food.cargo:0) ||
        (food.phase==CourierPhase::ToWarehouse && food.cargo==0) ||
        (!food.enabled && (food.phase!=CourierPhase::IdleAtWorkshop || food.cargo || food.reserved)))
        return false;
    std::uint64_t total=static_cast<std::uint64_t>(farm.output+food.cargo);
    int reserved=0;
    for (unsigned id=first_household_id;id<household_id_end;++id) {
        const auto& home=building(static_cast<BuildingId>(id));
        if (home.food_stock<0 || home.food_stock>Rules::household_food_capacity ||
            home.reserved_food_incoming<0 ||
            home.food_stock+home.reserved_food_incoming>Rules::household_food_capacity ||
            home.food_consumed_total!=home.fulfilled_demand ||
            (!home.placed && (home.food_stock || home.reserved_food_incoming ||
                              home.food_consumed_total || home.food_produced)) ||
            home.food_produced || total>UINT64_MAX-static_cast<std::uint64_t>(home.food_stock) ||
            total+static_cast<std::uint64_t>(home.food_stock)>
                UINT64_MAX-home.food_consumed_total) return false;
        total+=static_cast<std::uint64_t>(home.food_stock)+home.food_consumed_total;
        reserved+=home.reserved_food_incoming;
        if (home.reserved_food_incoming>0 &&
            (food.phase!=CourierPhase::ToWarehouse || food.target!=static_cast<BuildingId>(id)))
            return false;
    }
    for (unsigned id=1;id<=max_buildings;++id) {
        if (id>=first_household_id && id<household_id_end) continue;
        const auto& b=building(static_cast<BuildingId>(id));
        if (id!=static_cast<unsigned>(BuildingId::Farm) &&
            (b.food_stock || b.reserved_food_incoming || b.food_consumed_total || b.food_produced))
            return false;
    }
    if (reserved!=food.reserved || total!=food_produced_total_) return false;
    if (last_dispatched_food_household_ &&
        (static_cast<unsigned>(*last_dispatched_food_household_)<first_household_id ||
         static_cast<unsigned>(*last_dispatched_food_household_)>=next_household_id_)) return false;
    return true;
}

bool World::service_state_valid() const {
    if (scalable(profile_)) {
        for (const auto& b:buildings_)
            if (!original_house_kind(b.kind) && b.service_until_tick) return false;
        for (const auto& c:couriers_) if (c.role==CourierRole::Service &&
            (c.cargo || c.reserved || building(c.owner).kind!=Object::ServicePost)) return false;
        return true;
    }
    const auto& post=building(BuildingId::ServicePost);
    const auto& service=courier(CourierId::Service);
    CourierState empty;
    empty.id=CourierId::Service;
    empty.role=CourierRole::Service;
    empty.owner=BuildingId::ServicePost;
    empty.target=BuildingId::Household;
    empty.good=Good::Goods;
    if (!service_profile(profile_)) {
        if (last_dispatched_service_household_ || post!=BuildingState{BuildingId::ServicePost})
            return false;
        if (service.id!=empty.id || service.role!=empty.role || service.owner!=empty.owner ||
            service.target!=empty.target || service.good!=empty.good || service.enabled ||
            service.phase!=CourierPhase::IdleAtWorkshop || service.cargo || service.reserved ||
            !service.path.empty() || service.path_vertex || service.edge_progress ||
            service.route_pending || service.route_checked_revision || service.reroute_attempts ||
            service.last_dispatched_pottery) return false;
        for (const auto& b:buildings_) if (b.service_until_tick) return false;
        return true;
    }
    if (post.id!=BuildingId::ServicePost || service.id!=CourierId::Service ||
        service.role!=CourierRole::Service || service.owner!=BuildingId::ServicePost ||
        service.good!=Good::Goods || service.enabled!=post.placed ||
        service.cargo || service.reserved || service.last_dispatched_pottery) return false;
    if (service_routes_revision_!=std::numeric_limits<std::uint64_t>::max() &&
        service_routes_revision_!=road_revision_) return false;
    if (post.placed) {
        if (post.kind!=Object::ServicePost || !in_bounds(post.cell) ||
            object_at(post.cell)!=Object::ServicePost ||
            building_owner_at(post.cell)!=BuildingId::ServicePost || post.placed_tick>ticks_ ||
            post.input_clay || post.output || post.pottery_stock || post.reserved_incoming ||
            post.progress || post.active_recipe_clay || post.recipes_completed ||
            post.demand_progress || post.fulfilled_demand || post.missed_demand ||
            post.consumed_total || post.last_demand_status || post.clay_extracted ||
            post.food_stock || post.reserved_food_incoming || post.food_consumed_total ||
            post.food_produced || post.service_until_tick || post.population) return false;
    } else if (post!=BuildingState{BuildingId::ServicePost}) return false;
    if (!service.enabled && (service.phase!=CourierPhase::IdleAtWorkshop ||
        !service.path.empty() || service.path_vertex || service.edge_progress ||
        service.route_pending || service.route_checked_revision || service.reroute_attempts))
        return false;
    if (service.phase!=CourierPhase::IdleAtWorkshop) {
        const auto value=static_cast<unsigned>(service.target);
        if (value<first_household_id || value>=next_household_id_ ||
            building(service.target).kind!=Object::Household) return false;
    }
    if (last_dispatched_service_household_) {
        const auto value=static_cast<unsigned>(*last_dispatched_service_household_);
        if (value<first_household_id || value>=next_household_id_ ||
            !building(*last_dispatched_service_household_).placed) return false;
    }
    for (unsigned id=1;id<=max_buildings;++id) {
        const auto& b=building(static_cast<BuildingId>(id));
        const bool home=id>=first_household_id && id<household_id_end;
        if (!home && b.service_until_tick) return false;
        if (home && b.service_until_tick>ticks_ &&
            b.service_until_tick-ticks_>Rules::service_coverage_ticks) return false;
    }
    return true;
}

bool World::navigation_valid() const {
    if (!production_profile(profile_)) return true;
    // Duplicate cells are forbidden within a path, not across couriers. Reuse
    // one lazily allocated plane and clear only the path just checked.
    std::vector<std::uint8_t> visited;
    for (const auto& c:couriers_) {
        if (c.phase==CourierPhase::IdleAtWorkshop) {
            if (!c.path.empty() || c.path_vertex || c.edge_progress || c.route_pending ||
                c.route_checked_revision) return false;
            continue;
        }
        const auto& source=building(c.phase==CourierPhase::ToWarehouse ? c.owner:c.target);
        const auto& destination=building(c.phase==CourierPhase::ToWarehouse ? c.target:c.owner);
        if (!c.enabled || !source.placed || !destination.placed ||
            c.path.empty() || c.path.size()>objects_.size() ||
            c.edge_progress<0 || c.edge_progress>=active_rules().courier_edge_ticks ||
            c.path_vertex>=c.path.size() ||
            (c.route_checked_revision && *c.route_checked_revision>road_revision_)) return false;
        if (c.route_pending) {
            if (c.path_vertex!=0 || c.path.size()!=(c.edge_progress>0 ? 2U:1U) ||
                (c.edge_progress>0 && c.route_checked_revision)) return false;
        } else if (c.role==CourierRole::OriginalFoodGrower && physical_food_grower_stationary(c)) {
            if(c.path.size()!=1 || c.path_vertex || c.edge_progress || c.route_checked_revision ||
                c.phase!=CourierPhase::ToWarehouse || c.path.front()!=building(c.target).cell) return false;
        } else if (c.path.size()<2 || c.path_vertex+1>=c.path.size() ||
                   (scalable(profile_) ?
                    !building_contains(destination.id,c.path.back()):
                    c.path.back()!=destination.cell) || c.route_checked_revision) return false;
        if (visited.empty()) visited.resize(objects_.size(),0);
        for (std::size_t i=0;i<c.path.size();++i) {
            const auto point=c.path[i];
            if (!in_bounds(point) || visited[index(point)]++) return false;
            if (i>0 && std::abs(point.x-c.path[i-1].x)+
                           std::abs(point.y-c.path[i-1].y)!=1) return false;
            if (permissions_ && i>0 &&
                transport_edge_blocker(c.path[i-1],point)!=BuildBlocker::None) return false;
            if(c.role==CourierRole::OriginalFoodGrower) {
                if(!physical_food_growers_enabled() ||
                    (i>=c.path_vertex && !physical_food_grower_cell_allowed(point,c.owner,c.target)) ||
                    (i>c.path_vertex && !physical_food_grower_edge_allowed(c.path[i-1],point,c.owner,c.target))) return false;
                continue;
            }
            if(c.role==CourierRole::OriginalSeasonalHempGrower) {
                if(!seasonal_agriculture_enabled() ||
                    (i>=c.path_vertex && !seasonal_hemp_cell_allowed(point,c.owner,c.target)) ||
                    (i>c.path_vertex && !seasonal_hemp_edge_allowed(c.path[i-1],point,c.owner,c.target))) return false;
                continue;
            }
            if(c.role==CourierRole::OriginalPlantationGrower) {
                if(!original_plantations_enabled() ||
                    (i>=c.path_vertex && !plantation_cell_allowed(point,c.owner,c.target)) ||
                    (i>c.path_vertex && !plantation_edge_allowed(c.path[i-1],point,c.owner,c.target))) return false;
                continue;
            }
            if (i<c.path_vertex) continue; // Historical road may have been removed.
            if (permissions_ && i>c.path_vertex &&
                !permission_edge_allowed(c.path[i-1],point)) return false;
            if (i==c.path_vertex) {
                if (!transport_cell(point) && (scalable(profile_) ?
                    !building_contains(source.id,point) &&
                    !((original_market_courier(c.role) || original_food_courier(c.role) || original_auxiliary_courier(c.role)) && c.phase==CourierPhase::Returning &&
                      original_courier_cargo(c.id)>0 && building_footprint_contains(profile_,rule_version_,
                        building(c.owner).kind,building(c.owner).cell,point)):
                    point!=source.cell)) return false;
            } else if (c.route_pending) {
                if (!transport_cell(point) && (scalable(profile_) ?
                    !building_contains(destination.id,point):
                    point!=destination.cell)) return false;
            } else if (i+1==c.path.size()) {
                if (scalable(profile_) ?
                    !building_contains(destination.id,point):
                    point!=destination.cell) return false;
            } else if (!transport_cell(point)) return false;
        }
        for (const auto point:c.path) visited[index(point)]=0;
    }
    return true;
}

std::string World::canonical_state() const {
    std::ostringstream out;
    if (original_music_venues_enabled() && original_production_ && original_production_->culture) {
        const auto& state=*original_production_->culture;
        out<<"|music-venues:"<<state.next_performer_id;
        for (const auto& school:state.schools) {
            out<<"|school:"<<static_cast<std::uint32_t>(school.building_id)<<','<<static_cast<std::uint32_t>(school.courier_id)
               <<','<<unsigned(school.spawn_counter)<<','<<school.attempts<<','<<school.spawned<<','<<school.latest_trip.has_value();
            if (school.latest_trip) {
                const auto& trip=*school.latest_trip;
                out<<','<<static_cast<std::uint64_t>(trip.performer_id)<<','<<static_cast<std::uint32_t>(trip.venue_id)
                   <<','<<trip.dispatched_tick<<','<<trip.arrival_tick.has_value();
                if (trip.arrival_tick) out<<','<<*trip.arrival_tick;
                out<<','<<trip.accepted;
            }
        }
        for (const auto& venue:state.venues) {
            out<<"|venue:"<<static_cast<std::uint32_t>(venue.building_id)<<','<<unsigned(venue.music_timer)<<','<<venue.last_arrival.has_value();
            if (venue.last_arrival) {
                const auto& w=*venue.last_arrival;
                out<<','<<static_cast<std::uint64_t>(w.performer_id)<<','<<static_cast<std::uint32_t>(w.school_id)
                   <<','<<static_cast<std::uint32_t>(w.courier_id)<<','<<w.dispatched_tick<<','<<w.arrival_tick;
            }
        }
    }
    if (original_venue_house_service_enabled()) {
        const auto& service=*original_production_->culture->venue_house_service;
        out<<"|venue-house:"<<service.next_walker_id;
        for (const auto& row:service.sources) {
            out<<'|'<<static_cast<std::uint32_t>(row.building_id)<<','
                <<static_cast<std::uint32_t>(row.courier_id)<<','<<unsigned(row.spawn_counter)<<','<<row.attempts<<','<<row.spawned<<','<<row.first_music.has_value();
            if(row.first_music) {
                const auto& a=*row.first_music;
                out<<','<<static_cast<std::uint64_t>(a.performer_id)<<','<<static_cast<std::uint32_t>(a.school_id)<<','
                    <<static_cast<std::uint32_t>(a.courier_id)<<','<<a.dispatched_tick<<','<<a.arrival_tick;
            }
        }
        const auto music=[&](const OriginalMusicArrival& a) {
            out<<','<<static_cast<std::uint64_t>(a.performer_id)<<','<<static_cast<std::uint32_t>(a.school_id)<<','
                <<static_cast<std::uint32_t>(a.courier_id)<<','<<a.dispatched_tick<<','<<a.arrival_tick;
        };
        const auto evidence=[&](const auto& proof) {if (proof) {
            out<<"|venue-walker:"<<static_cast<std::uint64_t>(proof->walker_id)<<','<<proof->dispatched_tick;
            music(proof->dispatch_music);out<<','<<proof->arrival_music.has_value();
            if (proof->arrival_music) music(*proof->arrival_music);
        }};
        for (const auto& t:original_production_->services.trips) evidence(t.venue_walker);
        for (const auto& w:original_production_->services.witnesses) evidence(w.venue_walker);
        for (const auto& h:original_production_->housing.houses) {
            const auto evaluation=[&](const auto& e) {for(const auto& w:e.service_witnesses) if(w) evidence(w->venue_walker);};
            if(h.last_evaluation) evaluation(*h.last_evaluation);
            for(const auto& t:h.first_transitions) if(t) evaluation(t->evaluation);
        }
    }
    if(physical_food_growers_) {
        const auto& state=*physical_food_growers_;
        out<<physical_food_growers_contract<<':'<<physical_food_growers_revision<<','<<state.next_grower_id;
        const auto epoch=[&](const auto& tick){out<<','<<tick.has_value();if(tick)out<<','<<*tick;};
        for(const auto& farm:state.farms) {
            out<<"|pgf:"<<static_cast<unsigned>(farm.farm_id)<<','<<static_cast<unsigned>(farm.courier_id)<<','<<farm.spawned<<','<<farm.retired<<','<<farm.latest_trip.has_value();
            if(farm.latest_trip) {
                const auto& trip=*farm.latest_trip;
                out<<','<<trip.grower_id.value<<','<<static_cast<unsigned>(trip.field_id)<<','<<unsigned(trip.crop)<<','<<unsigned(trip.phase)<<','<<trip.dispatched_tick;
                epoch(trip.arrived_tick);epoch(trip.harvested_tick);epoch(trip.returned_tick);
                out<<','<<trip.work_before<<','<<trip.work_ticks<<','<<unsigned(trip.wait_left)<<','<<unsigned(trip.delivered)<<','<<trip.cancel_requested;
                if(seasonal_agriculture_enabled()){out<<','<<trip.wasted_work_before;epoch(trip.ready_tick);}
                if(irrigation_productivity_enabled())out<<','<<trip.irrigation_bonus_before;
            }
        }
        for(const auto& field:state.fields) {
            out<<"|pgp:"<<static_cast<unsigned>(field.field_id)<<','<<static_cast<unsigned>(field.farm_id)<<','<<field.returned<<','<<field.last_receipt.has_value();
            if(field.last_receipt) {
                const auto& receipt=*field.last_receipt;
                out<<','<<receipt.grower_id.value<<','<<static_cast<unsigned>(receipt.courier_id)<<','<<unsigned(receipt.crop)<<','<<receipt.dispatched_tick<<','<<receipt.arrived_tick
                   <<','<<receipt.harvested_tick<<','<<receipt.returned_tick<<','<<receipt.work_at_harvest;
                if(seasonal_agriculture_enabled())out<<','<<receipt.wasted_work_at_harvest<<','<<receipt.ready_tick;
                if(irrigation_productivity_enabled())out<<','<<receipt.irrigation_bonus_at_harvest;
            }
        }
        out<<'|';
    }
    if(multi_field_agriculture_) {
        out<<multi_field_agriculture_contract<<':'<<multi_field_agriculture_revision<<'|';
        for(const auto& farm:multi_field_agriculture_->farms)out<<"|mf:"<<static_cast<unsigned>(farm.farm_id)<<','<<static_cast<unsigned>(farm.last_field.value_or(static_cast<BuildingId>(0)));
        for(const auto& field:multi_field_agriculture_->fields)out<<"|mw:"<<static_cast<unsigned>(field.field_id)<<','<<static_cast<unsigned>(field.farm_id)<<','<<field.productive_ticks;
    }
    if(irrigation_productivity_) {
        out<<'|'<<irrigation_productivity_contract<<':'<<irrigation_productivity_revision;
        for(const auto& w:irrigation_productivity_->work)
            out<<';'<<static_cast<std::uint32_t>(w.building_id)<<','<<w.wet_work_ticks<<','<<w.bonus_work<<','<<w.clipped_bonus;
        const auto witness=[&](char kind,BuildingId owner,std::uint64_t id,const std::optional<IrrigationWorkWitness>& value){
            out<<';'<<kind<<static_cast<std::uint32_t>(owner)<<','<<id;
            if(value){const auto& v=*value;out<<','<<v.base_work<<','<<v.wet_work_ticks<<','<<v.bonus_work<<','<<v.clipped_bonus<<','<<v.wasted_work;}
            else out<<",missing";
        };
        for(const auto& p:plantations_->sources)if(p.latest_trip)
            witness('p',p.building_id,static_cast<std::uint64_t>(p.latest_trip->grower_id),p.latest_trip->irrigation_ready_work);
        for(const auto& p:plantations_->plants)if(p.last_receipt)
            witness('r',p.plant_id,static_cast<std::uint64_t>(p.last_receipt->grower_id),p.last_receipt->irrigation_ready_work);
        for(const auto& f:seasonal_agriculture_->hemp_farms){
            if(f.latest_trip)witness('h',f.farm_id,f.latest_trip->grower_id.value,f.latest_trip->irrigation_ready_work);
            if(f.last_receipt)witness('s',f.farm_id,f.last_receipt->grower_id.value,f.last_receipt->irrigation_ready_work);
        }
    }
    if(seasonal_agriculture_) {
        const auto& state=*seasonal_agriculture_;
        out<<'|'<<seasonal_agriculture_contract<<':'<<seasonal_agriculture_revision<<','<<state.next_hemp_grower_id;
        const auto epoch=[&](const auto& tick){out<<','<<tick.has_value();if(tick)out<<','<<*tick;};
        for(const auto& field:state.fields) {
            out<<"|sf:"<<static_cast<unsigned>(field.field_id)<<','<<static_cast<unsigned>(field.farm_id)<<','
               <<field.wasted_work<<','<<field.expired_ready<<','<<field.harvest_work<<','
               <<field.wasted_harvest_work<<','<<unsigned(field.harvest_progress);
            epoch(field.ready_tick);
        }
        for(const auto& plant:state.plants) {
            out<<"|sp:"<<static_cast<unsigned>(plant.plant_id)<<','<<static_cast<unsigned>(plant.source_id)<<','
               <<plant.wasted_work<<','<<plant.expired_ready;
            epoch(plant.ready_tick);
        }
        for(const auto& farm:state.hemp_farms) {
            out<<"|sh:"<<static_cast<unsigned>(farm.farm_id)<<','<<static_cast<unsigned>(farm.courier_id)<<','
               <<farm.productive_ticks<<','<<farm.wasted_work<<','<<farm.grown<<','<<farm.picked<<','
               <<farm.expired_ready<<','<<farm.spawned<<','<<farm.retired;
            epoch(farm.ready_tick);out<<','<<farm.latest_trip.has_value();
            if(farm.latest_trip) {
                const auto& trip=*farm.latest_trip;
                out<<','<<trip.grower_id.value<<','<<static_cast<unsigned>(trip.field_id)<<','
                   <<trip.dispatched_tick<<','<<trip.ready_tick;
                epoch(trip.picked_tick);epoch(trip.returned_tick);out<<','<<unsigned(trip.delivered);
            }
            out<<','<<farm.last_receipt.has_value();
            if(farm.last_receipt) {
                const auto& receipt=*farm.last_receipt;
                out<<','<<receipt.grower_id.value<<','<<static_cast<unsigned>(receipt.courier_id)<<','
                   <<static_cast<unsigned>(receipt.field_id)<<','<<receipt.dispatched_tick<<','
                   <<receipt.ready_tick<<','<<receipt.picked_tick<<','<<receipt.returned_tick;
            }
        }
    }
    if(source_cell_ramps_supported())out<<authored_source_cell_ramp_contract<<":20|";
    if(playable_hunting_enabled()) out<<playable_hunting_contract<<':'<<playable_hunting_revision<<'|';
    if(playable_fishing_enabled()) out<<playable_fishing_contract<<':'<<playable_fishing_revision<<'|';
    if(playable_agriculture_enabled()) out<<playable_agriculture_contract<<':'<<playable_agriculture_revision<<'|';
    if(original_agriculture_enabled()) out<<(original_plantations_enabled() ? original_plantations_contract:original_agriculture_contract)<<':'<<rule_version_<<':'<<original_terrain_facts_->source_map_sha256()<<'|';
    if (original_venue_house_service_enabled()) out<<original_venue_house_service_contract<<":23:"<<original_terrain_facts_->source_map_sha256()<<'|';
    else if (original_music_venues_enabled()) out<<original_music_venues_contract<<":22:"
        <<original_terrain_facts_->source_map_sha256()<<'|';
    else if (original_safe_demolition_enabled()) out<<original_safe_demolition_contract<<":19:"
        <<original_terrain_facts_->source_map_sha256()<<'|';
    else if (original_deadline_food_dispatch_enabled()) out<<original_deadline_food_dispatch_contract<<":18:"
        <<original_terrain_facts_->source_map_sha256()<<'|';
    else if (original_deadline_service_dispatch_enabled()) out<<original_deadline_service_dispatch_contract<<":17:"
        <<original_terrain_facts_->source_map_sha256()<<'|';
    else if (original_deadline_fire_dispatch_enabled()) out<<original_deadline_fire_dispatch_contract<<":16:"
        <<original_terrain_facts_->source_map_sha256()<<'|';
    else if (original_inspector_coordination_enabled()) out<<original_inspector_coordination_contract<<":15:"
        <<original_terrain_facts_->source_map_sha256()<<'|';
    else if (original_cardinal_water_enabled()) out<<original_cardinal_water_contract<<":14:"
        <<original_terrain_facts_->source_map_sha256()<<'|';
    if (original_market_logistics_enabled()) out<<"original-market-logistics:13|";
    out<<static_cast<int>(profile_)<<':'<<ticks_<<':'<<command_sequence_<<':'<<road_revision_
       <<':'<<roads_placed_total_<<':'<<roads_removed_total_
       <<':'<<static_cast<unsigned>(next_household_id_)<<':'
       <<static_cast<unsigned>(next_production_id_)<<':'
       <<static_cast<unsigned>(next_courier_id_)<<':'<<next_building_id_<<':'
       <<static_cast<unsigned>(last_dispatched_household_.value_or(static_cast<BuildingId>(0)))
       <<':'<<static_cast<unsigned>(last_dispatched_food_household_.value_or(static_cast<BuildingId>(0)))
       <<':'<<static_cast<unsigned>(last_dispatched_service_household_.value_or(static_cast<BuildingId>(0)))
       <<':'<<clay_extracted_total_<<':'<<pottery_completed_total_
       <<':'<<food_produced_total_
       <<':'<<treasury_<<':'<<taxes_collected_total_<<':'<<construction_spent_total_
       <<':'<<total_produced_<<':'<<workshop_stock_<<':'<<production_progress_
       <<':'<<courier_cargo_<<':'<<warehouse_stock_<<':'<<static_cast<int>(phase_)
       <<':'<<path_vertex_<<':'<<edge_progress_;
    if (maintenance_profile(profile_)) out<<":maintenance:"<<maintenance_spent_total_;
    if(land_trade_) {
        const auto& t=*land_trade_;out<<":land-trade:"<<authored_land_trade_contract<<':'<<t.source_map_sha256<<':'<<t.model_source.format_version<<':'<<t.model_source.sha256<<':'<<t.model_source.byte_count<<':'<<int(t.model_source.difficulty)<<':'<<t.next_order_id;
        if(t.binding)out<<":binding:"<<std::uint32_t(t.binding->warehouse)<<':'<<std::uint32_t(t.binding->gateway)<<':'<<std::uint32_t(t.binding->courier)<<':'<<t.binding->configured_tick;
        for(const auto& order:t.orders) {out<<":order:"<<std::uint32_t(order.id)<<':'<<int(order.direction)<<':'<<order.ordered_tick<<':';if(order.boundary_tick)out<<*order.boundary_tick;else out<<'-';out<<':';if(order.completed_tick)out<<*order.completed_tick;else out<<'-';}
    }
    if (demolition_supported()) out<<":v4:"<<demolition_history_.buildings<<':'
        <<demolition_history_.clay_extracted<<':'<<demolition_history_.pottery_completed<<':'
        <<demolition_history_.food_produced<<':'<<demolition_history_.pottery_consumed<<':'
        <<demolition_history_.food_consumed<<':'<<demolition_history_.taxes<<':'
        <<demolition_history_.construction_spent;
    for (const auto& b:buildings_) {
        out<<'|'<<static_cast<int>(b.id)<<','<<static_cast<int>(b.kind)<<','<<b.placed
           <<','<<b.cell.x<<','<<b.cell.y
           <<','<<b.input_clay<<','<<b.output<<','<<b.pottery_stock<<','<<b.reserved_incoming
           <<','<<b.progress<<','<<b.active_recipe_clay<<','<<b.recipes_completed
           <<','<<b.placed_tick<<','<<b.demand_progress<<','<<b.fulfilled_demand
           <<','<<b.missed_demand<<','<<b.consumed_total<<','<<b.last_demand_status
           <<','<<b.clay_extracted<<','<<b.food_stock<<','<<b.reserved_food_incoming
           <<','<<b.food_consumed_total<<','<<b.food_produced<<','<<b.service_until_tick
           <<','<<b.population<<','<<b.operating_enabled<<','
           <<static_cast<int>(b.workforce_priority);
        if (desirability_profile(profile_)) out<<",taxes:"<<b.taxes_paid_total;
        if (health_profile(profile_)) out<<",health:"<<b.health_risk<<','
            <<b.health_protection_until_tick<<','<<b.sick_until_tick;
        if (fire_profile(profile_)) out<<",fire:"<<b.fire_risk<<','
            <<b.fire_protection_until_tick<<','<<b.fire_until_tick;
    }
    for (const auto& c:couriers_) {
        out<<'|'<<static_cast<int>(c.id)<<','<<static_cast<int>(c.role)<<','
           <<static_cast<int>(c.last_dispatched_pottery.value_or(static_cast<BuildingId>(0)))<<','
           <<static_cast<std::uint32_t>(c.last_dispatched_target.value_or(
                static_cast<BuildingId>(0)))<<','
           <<static_cast<int>(c.owner)<<','
           <<static_cast<int>(c.target)<<','<<static_cast<int>(c.good)<<','
           <<c.enabled<<','<<static_cast<int>(c.phase)
           <<','<<c.cargo<<','<<c.reserved<<','<<c.path_vertex<<','<<c.edge_progress
           <<','<<c.route_pending<<','<<c.route_checked_revision.value_or(UINT64_MAX)
           <<','<<c.reroute_attempts
           <<','<<c.cached_revision<<','<<c.path.size();
        for (const auto cell:c.path) out<<','<<cell.x<<','<<cell.y;
        out<<','<<static_cast<bool>(c.cached_route);
        if (c.cached_route) out<<','<<c.cached_route->size();
        if (c.cached_route) for (const auto cell:*c.cached_route) out<<','<<cell.x<<','<<cell.y;
    }
    for (const auto cell:path_) out<<','<<cell.x<<','<<cell.y;
    for (const auto object:objects_) out<<static_cast<int>(object);
    out<<'|';
    for (const auto owner:owners_) out<<static_cast<int>(owner);
    out<<'|';
    for (const auto allowed:buildable_) out<<static_cast<int>(allowed!=0);
    if (permissions_) out<<"|permissions:"<<permissions_->canonical_state();
    if(ramps_supported()) {
        out<<"|ramps:"<<next_ramp_id_;
        for(const auto& r:ramps_)out<<'|'<<r.id.value<<','<<r.endpoint_a.x<<','<<r.endpoint_a.y
            <<','<<r.endpoint_b.x<<','<<r.endpoint_b.y<<','<<int(r.height_a)<<','<<int(r.height_b)
            <<','<<r.paid_cost<<','<<r.placed_tick;
    }
    if(source_cell_ramps_supported()) {
        out<<"|source-cell-ramps:"<<next_source_cell_ramp_id_;
        for(const auto& ramp:source_cell_ramps_)out<<'|'<<ramp.id.value<<','<<ramp.source_cell.x<<','<<ramp.source_cell.y
            <<','<<ramp.high_neighbor.x<<','<<ramp.high_neighbor.y<<','<<int(ramp.low_height)<<','<<int(ramp.high_height)
            <<','<<ramp.paid_cost<<','<<ramp.placed_tick;
    }
    if(bridges_supported()) {
        out<<"|bridges:"<<next_bridge_id_;
        for(const auto& bridge:bridges_) {
            out<<'|'<<bridge.id.value<<','<<unsigned(bridge.axis)<<','<<bridge.bank_a.x<<','<<bridge.bank_a.y
                <<','<<bridge.bank_b.x<<','<<bridge.bank_b.y<<','<<int(bridge.deck_height)<<','<<bridge.paid_cost<<','<<bridge.placed_tick;
            for(const auto cell:bridge.water_cells)out<<','<<cell.x<<','<<cell.y;
        }
    }
    if (original_economy_) {
        out<<"|original-economy:"<<bool(original_economy_->model_source);
        if (const auto& source=original_economy_->model_source;source)
            out<<','<<source->format_version<<','<<source->sha256<<','<<source->byte_count
               <<','<<static_cast<std::size_t>(source->difficulty);
        for (const auto& record:original_economy_->houses) {
            const auto& house=record.house;
            out<<'|'<<static_cast<std::uint32_t>(record.building_id)<<','
               <<static_cast<std::uint16_t>(house.type)<<','<<int(house.desirability)
               <<','<<house.occupants<<','<<unsigned(house.devolve_counter)<<','<<house.water
               <<','<<unsigned(house.herbalist)<<','<<unsigned(house.acupuncture)
               <<','<<unsigned(house.music)<<','<<unsigned(house.acrobat)<<','<<unsigned(house.drama)
               <<','<<unsigned(house.ancestor)<<','<<unsigned(house.confucian)
               <<','<<unsigned(house.daoist)<<','<<unsigned(house.buddhist)
               <<','<<unsigned(house.food_quality)<<','<<house.hemp<<','<<house.ceramics
               <<','<<house.tea<<','<<house.silk<<','<<house.bronzeware<<','<<house.lacquerware
               <<','<<unsigned(record.cycle_phase)<<','<<unsigned(record.original_status)
               <<','<<record.access_enabled;
        }
    }
    if (original_influence_) {
        out<<"|original-influence:";
        for (const auto& source:original_influence_->sources)
            out<<'|'<<static_cast<std::uint32_t>(source.building_id)<<','<<static_cast<unsigned>(source.type);
        out<<"|removed-influence:";
        for (const auto& removed:original_influence_->removed_sources)
            out<<'|'<<static_cast<std::uint32_t>(removed.building_id)<<','<<static_cast<unsigned>(removed.type)
               <<','<<removed.placed_tick<<','<<removed.removed_tick;
    }
    if (original_goods_) {
        out<<"|original-goods:";
        for (const auto& total:original_goods_->totals)
            out<<'|'<<total.produced<<','<<total.imported<<','<<total.consumed<<','<<total.demolished;
        // The OE-13 runtime validator permits no stock, cargo or reservation rows.
        out<<'|'<<original_goods_->stocks.size()<<','<<original_goods_->cargo.size()<<','
            <<original_goods_->reservations.size();
        if (original_production_enabled()) for (const auto& stock:original_goods_->stocks) {
            out<<'|'<<static_cast<std::uint32_t>(stock.building_id);
            for (const auto amount:stock.amounts) out<<','<<amount;
        }
        if (original_production_enabled()) {
            out<<"|original-goods-cargo:";
            for (const auto& cargo:original_goods_->cargo)
                out<<'|'<<static_cast<std::uint32_t>(cargo.transfer.courier_id)<<','<<cargo.transfer.sequence
                   <<','<<static_cast<unsigned>(cargo.good)<<','<<static_cast<std::uint32_t>(cargo.source)
                   <<','<<static_cast<std::uint32_t>(cargo.target)<<','<<cargo.amount;
            out<<"|original-goods-reservations:";
            for (const auto& row:original_goods_->reservations)
                out<<'|'<<static_cast<std::uint32_t>(row.transfer.courier_id)<<','<<row.transfer.sequence
                   <<','<<static_cast<unsigned>(row.good)<<','<<static_cast<std::uint32_t>(row.source)
                   <<','<<static_cast<std::uint32_t>(row.target)<<','<<static_cast<unsigned>(row.phase)
                   <<','<<row.reserved<<','<<row.loaded<<','<<row.delivered<<','<<row.returned;
        }
    }
    if (original_production_)
        out<<"|original-production:"<<original_production_->development_revision<<','
           <<original_production_->residents_admitted<<','<<original_production_->pottery_handed_off;
    if(plantations_) {
        out<<"|plantations:"<<plantations_revision<<','<<plantations_catalog<<','<<plantations_->next_grower_id;
        for(const auto& p:plantations_->plants) {
            out<<"|pp:"<<static_cast<std::uint32_t>(p.plant_id)<<','<<static_cast<std::uint32_t>(p.source_id)<<','<<p.growth
               <<','<<p.productive_ticks<<','<<p.grown<<','<<p.harvested<<','<<p.returned<<','<<p.last_receipt.has_value();
            if(p.last_receipt) {const auto& w=*p.last_receipt;out<<','<<static_cast<std::uint64_t>(w.grower_id)<<','
                <<static_cast<std::uint32_t>(w.courier_id)<<','<<w.dispatched_tick<<','<<w.picked_tick<<','<<w.returned_tick;
                if(seasonal_agriculture_enabled())out<<','<<w.ready_tick;}
        }
        for(const auto& source:plantations_->sources) {
            out<<"|ps:"<<static_cast<std::uint32_t>(source.building_id)<<','<<static_cast<std::uint32_t>(source.courier_id)
               <<','<<source.spawned<<','<<source.latest_trip.has_value();
            if(source.latest_trip) {const auto& t=*source.latest_trip;out<<','<<static_cast<std::uint64_t>(t.grower_id)<<','
                <<static_cast<std::uint32_t>(t.plant_id)<<','<<t.dispatched_tick<<','<<t.picked_tick.has_value();
                if(t.picked_tick)out<<','<<*t.picked_tick;out<<','<<t.returned_tick.has_value();
                if(t.returned_tick)out<<','<<*t.returned_tick;out<<','<<unsigned(t.delivered);
                if(seasonal_agriculture_enabled())out<<','<<t.ready_tick;}
        }
    }
    if(agriculture_reconfiguration_) {
        out<<'|'<<agriculture_reconfiguration_contract<<':'<<agriculture_reconfiguration_revision;
        for(const auto& e:agriculture_reconfiguration_->entries) {
            out<<'|'<<static_cast<std::uint32_t>(e.building_id)<<','<<e.started_tick<<','<<e.started_sequence<<','<<(e.removed_tick?std::to_string(*e.removed_tick):"-")<<','<<(e.removed_sequence?std::to_string(*e.removed_sequence):"-");
            if(e.initial_work){const auto& w=e.initial_work->work;out<<','<<w.base_work<<','<<w.wet_work_ticks<<','<<w.bonus_work<<','<<w.clipped_bonus<<','<<w.wasted_work<<','<<e.initial_work->harvested;}else out<<",-";
        }
    }
    if(food_warehouses_) {
        out<<'|'<<food_warehouses_contract<<':'<<food_warehouses_revision;
        const auto arrival=[&](const std::optional<FoodProcessingArrival>& value){
            out<<','<<bool(value);if(value)out<<','<<static_cast<std::uint32_t>(value->transfer.courier_id)<<','<<value->transfer.sequence
                <<','<<static_cast<std::uint32_t>(value->source)<<','<<value->tick<<','<<value->amount;
        };
        for(const auto& node:food_warehouses_->warehouses) {
            out<<"|food-warehouse:"<<static_cast<std::uint32_t>(node.warehouse_id);
            for(const auto& value:node.first_received)arrival(value);
            for(const auto& value:node.first_delivered) {
                out<<','<<bool(value);if(value)out<<','<<static_cast<std::uint32_t>(value->transfer.courier_id)<<','<<value->transfer.sequence
                    <<','<<static_cast<std::uint32_t>(value->target)<<','<<value->tick<<','<<value->amount;
            }
        }
        for(const auto& node:food_warehouses_->markets) {
            out<<"|food-warehouse-market:"<<static_cast<std::uint32_t>(node.market_id);
            for(const auto& value:node.first_received)arrival(value);
        }
    }
    if(food_processing_) {
        out<<'|'<<food_processing_contract<<':'<<food_processing_revision;
        const auto batch=[&](const FoodProcessingBatch& b){out<<','<<b.sequence<<','<<b.started_tick<<','<<unsigned(b.grade)<<','<<b.work;for(auto n:b.ingredients)out<<','<<unsigned(n);if(salt_spices_meals_enabled())for(auto n:b.supplements)out<<','<<unsigned(n);};
        const auto arrival=[&](const std::optional<FoodProcessingArrival>& value){out<<','<<bool(value);if(value)out<<','<<static_cast<std::uint32_t>(value->transfer.courier_id)<<','<<value->transfer.sequence<<','<<static_cast<std::uint32_t>(value->source)<<','<<value->tick<<','<<value->amount;};
        const auto receipt=[&](const std::optional<FoodProcessingReceipt>& value){out<<','<<bool(value);if(value){batch(value->batch);out<<','<<value->completed_tick;}};
        const auto quality=[&](const auto& w){out<<','<<static_cast<std::uint32_t>(w.transfer.courier_id)<<','<<w.transfer.sequence<<','<<w.tick<<','<<unsigned(w.previous_quality);for(auto n:w.accepted)out<<','<<n;for(auto n:w.consumed_before)out<<','<<n;};
        for(const auto& m:food_processing_->mills){out<<"|mill:"<<static_cast<std::uint32_t>(m.mill_id)<<','<<unsigned(m.requested_grade)<<','<<m.started<<','<<m.completed<<','<<m.productive_ticks;
            for(const auto& grade:m.ingredients_consumed)for(auto n:grade)out<<','<<n;
            for(auto n:m.completed_by_grade)out<<','<<n;
            for(const auto& value:m.first_ingredients)arrival(value);
            for(const auto& value:m.first_completions)receipt(value);
            out<<','<<bool(m.active);if(m.active)batch(*m.active);
            out<<','<<bool(m.last_receipt);if(m.last_receipt){batch(m.last_receipt->batch);out<<','<<m.last_receipt->completed_tick;}if(salt_spices_meals_enabled()){out<<"|grade5-mill:"<<static_cast<std::uint32_t>(m.mill_id)<<','<<m.grade5.completed;for(auto n:m.grade5.ingredients_consumed)out<<','<<n;for(const auto& r:m.grade5.first_completions)receipt(r);}}
        for(const auto& shop:food_processing_->shops){out<<"|food-shop:"<<static_cast<std::uint32_t>(shop.shop_id)<<','<<static_cast<std::uint32_t>(shop.market_id);for(const auto& value:shop.first_meals)arrival(value);if(salt_spices_meals_enabled())arrival(shop.first_grade5);}
        for(const auto& house:food_processing_->houses){const auto& w=house.first_receipt;out<<"|meal-house:"<<static_cast<std::uint32_t>(house.house_id)<<','<<static_cast<std::uint32_t>(w.transfer.courier_id)<<','<<w.transfer.sequence<<','<<w.tick<<','<<unsigned(w.previous_quality);
            for(auto n:w.accepted)out<<','<<n;for(auto n:w.consumed_before)out<<','<<n;
            for(const auto& value:house.first_by_grade)arrival(value);
            out<<','<<bool(house.first_consumption);if(house.first_consumption)out<<','<<house.first_consumption->tick<<','<<unsigned(house.first_consumption->grade);if(salt_spices_meals_enabled()){arrival(house.first_grade5);out<<','<<bool(house.first_grade5_consumption);if(house.first_grade5_consumption){const auto& g=*house.first_grade5_consumption;out<<','<<g.tick;for(auto n:g.received_before)out<<','<<n;for(auto n:g.consumed_before)out<<','<<n;quality(g.arrival);}}}

    }
    if(hemp_reconfiguration_enabled()) {
        out<<'|'<<hemp_reconfiguration_contract<<':'<<hemp_reconfiguration_revision;
        if(!hemp_reconfiguration_)out<<",missing";
        else for(const auto& e:hemp_reconfiguration_->epochs) {
            out<<";he:"<<static_cast<unsigned>(e.field_id)<<','<<static_cast<unsigned>(e.farm_id)<<','<<e.binding_sequence;
            for(const auto value:hemp_counter_values(e.start))out<<','<<value;
            out<<','<<e.end.has_value();if(e.end)for(const auto value:hemp_counter_values(*e.end))out<<','<<value;
        }
    }
    if(advanced_food_logistics_) {
        const auto& a=*advanced_food_logistics_;out<<'|'<<advanced_food_logistics_contract<<':'<<advanced_food_logistics_revision;
        for(const auto& r:a.warehouses)out<<"|food-route:"<<static_cast<std::uint32_t>(r.warehouse_id)<<','<<unsigned(r.route)<<','<<static_cast<std::uint32_t>(r.relay_target)<<','<<r.configured_tick<<','<<r.command_sequence;
        for(const auto& r:a.shops)out<<"|meal-route:"<<static_cast<std::uint32_t>(r.shop_id)<<','<<unsigned(r.route)<<','<<r.configured_tick<<','<<r.command_sequence;
        for(const auto& r:a.markets){out<<"|market-meals:"<<static_cast<std::uint32_t>(r.market_id);for(const auto& f:r.first_meals){out<<','<<bool(f);if(f)out<<','<<static_cast<std::uint32_t>(f->transfer.courier_id)<<','<<f->transfer.sequence<<','<<static_cast<std::uint32_t>(f->source)<<','<<f->tick<<','<<f->amount;}}
        for(const auto& r:a.dispatches)out<<"|food-route-dispatch:"<<static_cast<std::uint32_t>(r.transfer.courier_id)<<','<<r.transfer.sequence<<','<<static_cast<std::uint32_t>(r.source)<<','<<static_cast<std::uint32_t>(r.target)<<','<<r.dispatch_tick<<','<<r.configured_tick<<','<<r.command_sequence<<','<<r.accepted_tick<<','<<r.returned_tick<<','<<unsigned(r.route)<<','<<static_cast<std::uint32_t>(r.relay_target);
    }
    if(salt_spices_meals_){
        const auto& s=*salt_spices_meals_;out<<'|'<<salt_spices_meals_contract<<':'<<salt_spices_meals_revision<<','<<s.model_source.format_version<<','<<s.model_source.sha256<<','<<s.model_source.byte_count<<','<<int(s.model_source.difficulty)<<','<<s.source_map_sha256<<','<<s.next_order_id<<','<<s.next_caravan_id;
        const auto tick=[&](const auto& t){out<<','<<bool(t);if(t)out<<','<<*t;};
        for(const auto& m:s.mines){out<<"|salt-mine:"<<static_cast<std::uint32_t>(m.mine_id)<<','<<m.productive_ticks;tick(m.first_extracted_tick);out<<','<<m.extracted_ticks.size();for(auto at:m.extracted_ticks)out<<','<<at;}
        for(const auto& r:s.stocks){out<<"|supplement-stock:"<<static_cast<std::uint32_t>(r.building_id);for(auto n:r.amounts)out<<','<<n;for(auto n:r.received)out<<','<<n;for(auto n:r.departed)out<<','<<n;for(auto n:r.returned)out<<','<<n;for(auto n:r.recipe_consumed)out<<','<<n;for(const auto& a:r.first_received){out<<','<<bool(a);if(a)out<<','<<static_cast<std::uint32_t>(a->transfer.courier_id)<<','<<a->transfer.sequence<<','<<static_cast<std::uint32_t>(a->source)<<','<<a->tick<<','<<a->amount;}}
        for(const auto& t:s.trips){out<<"|supplement-trip:"<<static_cast<std::uint32_t>(t.transfer.courier_id)<<','<<t.transfer.sequence<<','<<static_cast<std::uint32_t>(t.source)<<','<<static_cast<std::uint32_t>(t.target)<<','<<int(t.phase)<<','<<int(t.resource)<<','<<t.loaded<<','<<t.delivered<<','<<t.returned<<','<<t.dispatched_tick;tick(t.arrived_tick);tick(t.settled_tick);}
        for(const auto& b:s.bindings)out<<"|supplement-binding:"<<static_cast<std::uint32_t>(b.mill_id)<<','<<static_cast<std::uint32_t>(b.gateway_id)<<','<<static_cast<std::uint32_t>(b.courier_id)<<','<<b.configured_tick<<','<<b.configured_sequence;
        for(const auto& d:s.recipe_commits){out<<"|supplement-recipe:"<<static_cast<std::uint32_t>(d.mill_id)<<','<<d.sequence<<','<<d.tick<<','<<d.amounts[0]<<','<<d.amounts[1];tick(d.completed_tick);}
        for(const auto& o:s.orders){out<<"|supplement-order:"<<static_cast<std::uint32_t>(o.id)<<','<<static_cast<std::uint32_t>(o.caravan_id)<<','<<static_cast<std::uint32_t>(o.mill_id)<<','<<static_cast<std::uint32_t>(o.gateway_id)<<','<<static_cast<std::uint32_t>(o.courier_id)<<','<<int(o.resource)<<','<<o.ordered_tick<<','<<o.ordered_sequence;tick(o.boundary_tick);tick(o.completed_tick);}
    }
    if(agriculture_) {
        out<<"|agriculture:"<<agriculture_revision<<','<<agriculture_catalog;
        for(const auto& f:agriculture_->farms) out<<"|af:"<<static_cast<std::uint32_t>(f.farm_id);
        for(const auto& f:agriculture_->fields) out<<"|ac:"<<static_cast<std::uint32_t>(f.field_id)<<','<<static_cast<std::uint32_t>(f.farm_id)<<','<<int(f.crop)<<','<<f.quantity<<','<<f.productive_events<<','<<f.harvested<<','<<f.last_harvest_cycle;
        const auto amounts=[&](const auto& a){for(auto n:a) out<<','<<n;};
        const auto witness=[&](const auto& w){out<<','<<bool(w);if(w){out<<','<<static_cast<std::uint32_t>(w->transfer.courier_id)<<','<<w->transfer.sequence<<','<<w->tick<<','<<int(w->previous_quality);amounts(w->accepted);amounts(w->consumed_before);}};
        for(const auto& row:agriculture_->stocks) {out<<"|as:"<<static_cast<std::uint32_t>(row.building_id)<<','<<row.missed_demands;amounts(row.amounts);amounts(row.received);amounts(row.departed);amounts(row.returned);amounts(row.consumed);witness(row.quality_witness);}
        for(const auto& t:agriculture_->trips) {out<<"|at:"<<static_cast<std::uint32_t>(t.transfer.courier_id)<<','<<t.transfer.sequence<<','<<static_cast<std::uint32_t>(t.source)<<','<<static_cast<std::uint32_t>(t.target)<<','<<int(t.phase);amounts(t.loaded);amounts(t.delivered);amounts(t.returned);}
        for(const auto& e:agriculture_->housing_evaluations){out<<"|ah:"<<static_cast<std::uint32_t>(e.building_id)<<','<<e.tick;amounts(e.received);amounts(e.consumed);witness(e.quality_witness);}
    }
    if(processed_food_) {
        out<<"|processed-food:"<<food_processing_revision<<','<<processed_food_catalog;
        for(const auto& f:processed_food_->farms) out<<"|af:"<<static_cast<std::uint32_t>(f.farm_id);
        for(const auto& f:processed_food_->fields) out<<"|ac:"<<static_cast<std::uint32_t>(f.field_id)<<','<<static_cast<std::uint32_t>(f.farm_id)<<','<<int(f.crop)<<','<<f.quantity<<','<<f.productive_events<<','<<f.harvested<<','<<f.last_harvest_cycle;
        const auto amounts=[&](const auto& a){for(auto n:a) out<<','<<n;};
        const auto witness=[&](const auto& w){out<<','<<bool(w);if(w){out<<','<<static_cast<std::uint32_t>(w->transfer.courier_id)<<','<<w->transfer.sequence<<','<<w->tick<<','<<int(w->previous_quality);amounts(w->accepted);amounts(w->consumed_before);}};
        for(const auto& row:processed_food_->stocks) {out<<"|as:"<<static_cast<std::uint32_t>(row.building_id)<<','<<row.missed_demands;amounts(row.amounts);amounts(row.received);amounts(row.departed);amounts(row.returned);amounts(row.consumed);witness(row.quality_witness);}
        for(const auto& t:processed_food_->trips) {out<<"|at:"<<static_cast<std::uint32_t>(t.transfer.courier_id)<<','<<t.transfer.sequence<<','<<static_cast<std::uint32_t>(t.source)<<','<<static_cast<std::uint32_t>(t.target)<<','<<int(t.phase);amounts(t.loaded);amounts(t.delivered);amounts(t.returned);}
        for(const auto& e:processed_food_->housing_evaluations){out<<"|ah:"<<static_cast<std::uint32_t>(e.building_id)<<','<<e.tick;amounts(e.received);amounts(e.consumed);witness(e.quality_witness);}
    }
    if(hunting_food_) {
        out<<"|hunting-food:"<<playable_hunting_revision<<','<<hunting_food_catalog;
        for(const auto& f:hunting_food_->farms) out<<"|af:"<<static_cast<std::uint32_t>(f.farm_id);
        for(const auto& f:hunting_food_->fields) out<<"|ac:"<<static_cast<std::uint32_t>(f.field_id)<<','<<static_cast<std::uint32_t>(f.farm_id)<<','<<int(f.crop)<<','<<f.quantity<<','<<f.productive_events<<','<<f.harvested<<','<<f.last_harvest_cycle;
        const auto amounts=[&](const auto& a){for(auto n:a) out<<','<<n;};
        const auto witness=[&](const auto& w){out<<','<<bool(w);if(w){out<<','<<static_cast<std::uint32_t>(w->transfer.courier_id)<<','<<w->transfer.sequence<<','<<w->tick<<','<<int(w->previous_quality);amounts(w->accepted);amounts(w->consumed_before);}};
        for(const auto& row:hunting_food_->stocks) {out<<"|as:"<<static_cast<std::uint32_t>(row.building_id)<<','<<row.missed_demands;amounts(row.amounts);amounts(row.received);amounts(row.departed);amounts(row.returned);amounts(row.consumed);witness(row.quality_witness);}
        for(const auto& t:hunting_food_->trips) {out<<"|at:"<<static_cast<std::uint32_t>(t.transfer.courier_id)<<','<<t.transfer.sequence<<','<<static_cast<std::uint32_t>(t.source)<<','<<static_cast<std::uint32_t>(t.target)<<','<<int(t.phase);amounts(t.loaded);amounts(t.delivered);amounts(t.returned);}
        for(const auto& e:hunting_food_->housing_evaluations){out<<"|ah:"<<static_cast<std::uint32_t>(e.building_id)<<','<<e.tick;amounts(e.received);amounts(e.consumed);witness(e.quality_witness);}
    }
    if(fishing_food_) {
        out<<"|fishing-food:"<<playable_fishing_revision<<','<<fishing_food_catalog;
        for(const auto& f:fishing_food_->farms) out<<"|af:"<<static_cast<std::uint32_t>(f.farm_id);
        for(const auto& f:fishing_food_->fields) out<<"|ac:"<<static_cast<std::uint32_t>(f.field_id)<<','<<static_cast<std::uint32_t>(f.farm_id)<<','<<int(f.crop)<<','<<f.quantity<<','<<f.productive_events<<','<<f.harvested<<','<<f.last_harvest_cycle;
        const auto amounts=[&](const auto& a){for(auto n:a) out<<','<<n;};
        const auto witness=[&](const auto& w){out<<','<<bool(w);if(w){out<<','<<static_cast<std::uint32_t>(w->transfer.courier_id)<<','<<w->transfer.sequence<<','<<w->tick<<','<<int(w->previous_quality);amounts(w->accepted);amounts(w->consumed_before);}};
        for(const auto& row:fishing_food_->stocks) {out<<"|as:"<<static_cast<std::uint32_t>(row.building_id)<<','<<row.missed_demands;amounts(row.amounts);amounts(row.received);amounts(row.departed);amounts(row.returned);amounts(row.consumed);witness(row.quality_witness);}
        for(const auto& t:fishing_food_->trips) {out<<"|at:"<<static_cast<std::uint32_t>(t.transfer.courier_id)<<','<<t.transfer.sequence<<','<<static_cast<std::uint32_t>(t.source)<<','<<static_cast<std::uint32_t>(t.target)<<','<<int(t.phase);amounts(t.loaded);amounts(t.delivered);amounts(t.returned);}
        for(const auto& e:fishing_food_->housing_evaluations){out<<"|ah:"<<static_cast<std::uint32_t>(e.building_id)<<','<<e.tick;amounts(e.received);amounts(e.consumed);witness(e.quality_witness);}
    }
    if(hunting_) {
        const auto& state=*hunting_;
        out<<"|hunting:"<<state.next_animal_id<<','<<state.next_hunter_id<<','<<state.launched<<','<<state.retired;
        for(const auto& row:state.tents) out<<"|ht:"<<static_cast<std::uint32_t>(row.tent_id)<<','<<row.unloaded<<','<<(row.hunter ? row.hunter->value:0);
        for(const auto& row:state.habitats) out<<"|hh:"<<row.centre.x<<','<<row.centre.y<<','<<int(row.species)<<','<<row.regeneration_progress<<','<<row.births<<','<<row.killed<<','<<row.source_marker;
        for(const auto& row:state.animals) {out<<"|ha:"<<row.id.value<<','<<row.habitat_index<<','<<int(row.species)<<','<<row.current.x<<','<<row.current.y<<','<<bool(row.next);if(row.next)out<<','<<row.next->x<<','<<row.next->y;out<<','<<int(row.edge_progress)<<','<<row.born_tick<<','<<(row.reserved_by ? row.reserved_by->value:0);}
        for(const auto& row:state.hunters) {
            out<<"|hr:"<<row.id.value<<','<<static_cast<std::uint32_t>(row.tent_id)<<','<<(row.target ? row.target->value:0)<<','<<row.target_cell.x<<','<<row.target_cell.y<<','<<row.habitat_index<<','<<int(row.phase)<<','<<int(row.movement)<<','<<row.current.x<<','<<row.current.y<<','<<row.path_vertex<<','<<int(row.edge_progress)<<','<<row.work_progress<<','<<row.cargo<<','<<row.reserved<<','<<row.route_revision<<','<<row.launched_tick<<','<<row.return_requested<<','<<bool(row.kill_cell);
            if(row.kill_cell)out<<','<<row.kill_cell->x<<','<<row.kill_cell->y;out<<','<<bool(row.killed_tick);if(row.killed_tick)out<<','<<*row.killed_tick;
            for(const auto cell:row.path)out<<','<<cell.x<<','<<cell.y;
        }
    }
    if(fishing_) {
        out<<"|fishing:"<<fishing_->next_boat_id<<','<<fishing_->launched<<','<<fishing_->retired;
        for(const auto& q:fishing_->quays)out<<"|fq:"<<static_cast<std::uint32_t>(q.quay_id)<<','<<unsigned(q.orientation)<<','<<q.unloaded<<','<<(q.boat ? q.boat->value:0);
        for(const auto& f:fishing_->sites)out<<"|fs:"<<f.cell.x<<','<<f.cell.y<<','<<f.stock<<','<<f.regeneration_progress<<','<<f.regenerated<<','<<f.caught<<','<<f.source_marker;
        for(const auto& v:fishing_->boats) {
            out<<"|fb:"<<v.id.value<<','<<v.launched_tick<<','<<static_cast<std::uint32_t>(v.quay_id)<<','<<v.site_index<<','<<unsigned(v.phase)<<','<<unsigned(v.movement)<<','<<v.current.x<<','<<v.current.y<<','<<v.path_vertex<<','<<unsigned(v.edge_progress)<<','<<v.work_progress<<','<<v.cargo<<','<<v.reserved<<','<<v.route_revision<<','<<v.return_requested;
            for(const auto cell:v.path)out<<','<<cell.x<<','<<cell.y;
        }
    }
    if (original_production_) for (const auto& farm:original_production_->hemp_farms)
        out<<"|original-hemp:"<<static_cast<std::uint32_t>(farm.farm_id)<<','
           <<(farm.field_id ? static_cast<std::uint32_t>(*farm.field_id):0)<<','<<farm.harvested;
    if (original_production_) for (const auto& row:original_production_->house_consumption) {
        out<<"|original-consumption:"<<static_cast<std::uint32_t>(row.building_id);
        for (const auto amount:row.consumed) out<<','<<amount;
    }
    if (original_production_) for (const auto& row:original_production_->finance.houses) {
        out<<"|original-finance:"<<static_cast<std::uint32_t>(row.building_id);
        for (const auto& bucket:row.rows) out<<','<<bucket.events<<','<<bucket.resident_units;
        out<<','<<bool(row.last_assessment);
        if (row.last_assessment) out<<','<<row.last_assessment->tick<<','<<static_cast<unsigned>(row.last_assessment->type)<<','<<row.last_assessment->occupants;
    }
    if (original_production_) {
        const auto parts=[&](const auto& values){for (const auto n:values) out<<','<<n;};
        const auto& food=original_production_->food;
        out<<"|original-food:"<<food.farms.size()<<','<<food.stocks.size()<<','<<food.trips.size();
        for (const auto& farm:food.farms)
            out<<"|food-farm:"<<static_cast<std::uint32_t>(farm.farm_id)<<','
               <<(farm.field_id ? static_cast<std::uint32_t>(*farm.field_id):0)<<','
               <<static_cast<unsigned>(farm.crop)<<','<<farm.harvested;
        for (const auto& row:food.stocks) {
            out<<"|food-stock:"<<static_cast<std::uint32_t>(row.building_id);
            parts(row.amounts);parts(row.received);parts(row.departed);parts(row.returned);parts(row.consumed);
            out<<','<<row.missed_demands<<','<<bool(row.quality_witness);
            if (row.quality_witness) {
                const auto& q=*row.quality_witness;
                out<<','<<static_cast<std::uint32_t>(q.transfer.courier_id)<<','<<q.transfer.sequence<<','<<q.tick;
                parts(q.accepted);parts(q.consumed_before);out<<','<<static_cast<unsigned>(q.previous_quality);
            }
        }
        for (const auto& trip:food.trips) {
            out<<"|food-trip:"<<static_cast<std::uint32_t>(trip.transfer.courier_id)<<','<<trip.transfer.sequence<<','
               <<static_cast<std::uint32_t>(trip.source)<<','<<static_cast<std::uint32_t>(trip.target)<<','
               <<static_cast<unsigned>(trip.phase);
            parts(trip.loaded);parts(trip.delivered);parts(trip.returned);
        }
        const auto& services=original_production_->services;
        out<<"|original-services:"<<services.providers.size()<<','<<services.trips.size()<<','<<services.witnesses.size();
        for (const auto& row:services.providers)
            out<<"|service-provider:"<<static_cast<std::uint32_t>(row.building_id)<<','<<static_cast<unsigned>(row.type);
        for (const auto& row:services.trips)
            out<<"|service-trip:"<<static_cast<std::uint32_t>(row.transfer.courier_id)<<','<<row.transfer.sequence<<','
               <<static_cast<std::uint32_t>(row.target)<<','<<row.dispatched_tick<<','<<bool(row.arrival_tick)<<','
               <<row.arrival_tick.value_or(0)<<','<<row.visit_applied;
        for (const auto& row:services.witnesses)
            out<<"|service-witness:"<<static_cast<std::uint32_t>(row.building_id)<<','<<static_cast<unsigned>(row.role)<<','
               <<static_cast<std::uint32_t>(row.provider_id)<<','<<static_cast<std::uint32_t>(row.transfer.courier_id)<<','
               <<row.transfer.sequence<<','<<row.arrival_tick;
        const auto water_witness=[&](const OriginalWaterWitness& w) {
            out<<','<<static_cast<std::uint32_t>(w.building_id)<<','<<static_cast<std::uint32_t>(w.provider_id)<<','
               <<static_cast<std::uint32_t>(w.transfer.courier_id)<<','<<w.transfer.sequence<<','<<w.arrival_tick;
        };
        const auto evaluation=[&](const OriginalHousingEvaluation& e) {
            const auto& h=e.input;
            out<<','<<e.tick<<','<<static_cast<unsigned>(h.type)<<','<<int(h.desirability)<<','<<h.occupants<<','
               <<unsigned(h.devolve_counter)<<','<<h.water<<','<<unsigned(h.herbalist)<<','<<unsigned(h.acupuncture)<<','
               <<unsigned(h.music)<<','<<unsigned(h.acrobat)<<','<<unsigned(h.drama)<<','<<unsigned(h.ancestor)<<','
               <<unsigned(h.confucian)<<','<<unsigned(h.daoist)<<','<<unsigned(h.buddhist)<<','<<unsigned(h.food_quality)<<','
               <<h.hemp<<','<<h.ceramics<<','<<h.tea<<','<<h.silk<<','<<h.bronzeware<<','<<h.lacquerware;
            for (const auto& w:e.service_witnesses) {
                out<<','<<bool(w);
                if (w) out<<','<<static_cast<std::uint32_t>(w->building_id)<<','<<static_cast<unsigned>(w->role)<<','
                    <<static_cast<std::uint32_t>(w->provider_id)<<','<<static_cast<std::uint32_t>(w->transfer.courier_id)<<','
                    <<w->transfer.sequence<<','<<w->arrival_tick;
            }
            out<<','<<bool(e.water_evaluation_witness);if (e.water_evaluation_witness) water_witness(*e.water_evaluation_witness);
            out<<','<<bool(e.food_quality_witness);
            if (e.food_quality_witness) {
                const auto& w=*e.food_quality_witness;
                out<<','<<static_cast<std::uint32_t>(w.transfer.courier_id)<<','<<w.transfer.sequence<<','<<w.tick<<','<<unsigned(w.previous_quality);
                parts(w.accepted);parts(w.consumed_before);
            }
            parts(e.food_received);parts(e.food_consumed);parts(e.goods_consumed_before);
        };
        for (const auto& source:original_production_->housing.neutral_source_origins)
            out<<"|housing-source-origin:"<<static_cast<std::uint32_t>(source.building_id)<<','<<source.origin.x<<','<<source.origin.y;
        for (const auto& row:original_production_->housing.houses) {
            out<<"|housing-history:"<<static_cast<std::uint32_t>(row.building_id)<<','<<bool(row.first_admission_tick)<<','<<row.first_admission_tick.value_or(0);
            for (const auto& consumed:row.consumption_rows) {out<<','<<consumed.events;parts(consumed.consumed);}
            out<<','<<bool(row.last_evaluation);if (row.last_evaluation) evaluation(*row.last_evaluation);
            for (const auto& first:row.first_transitions) {
                out<<','<<bool(first);
                if (first) {out<<','<<static_cast<unsigned>(first->kind)<<','<<first->admitted;evaluation(first->evaluation);}
            }
        }
        for (const auto& row:original_production_->water.providers)
            out<<"|water-provider:"<<static_cast<std::uint32_t>(row.building_id);
        for (const auto& row:original_production_->water.trips)
            out<<"|water-trip:"<<static_cast<std::uint32_t>(row.transfer.courier_id)<<','<<row.transfer.sequence<<','
               <<static_cast<std::uint32_t>(row.target)<<','<<row.dispatched_tick<<','<<bool(row.arrival_tick)<<','<<row.arrival_tick.value_or(0)<<','<<row.visit_applied;
        for (const auto& row:original_production_->water.houses) {
            out<<"|water-house:"<<static_cast<std::uint32_t>(row.building_id)<<','<<unsigned(row.normal_timer)<<','<<unsigned(row.special_timer)<<','<<bool(row.current_witness);
            if (row.current_witness) water_witness(*row.current_witness);
            out<<','<<bool(row.evaluation_witness);if (row.evaluation_witness) water_witness(*row.evaluation_witness);
        }
        const auto& industry=original_production_->industry;
        out<<"|original-industry:"<<industry.sources.size()<<','<<industry.managed_ore.size()<<','
           <<industry.auxiliary.size()<<','<<industry.aux_trips.size()<<','<<industry.clay_trips.size();
        for (const auto& row:industry.sources) {
            out<<"|industry-source:"<<static_cast<std::uint32_t>(row.building_id)<<','<<bool(row.plant_id)<<','
               <<static_cast<std::uint32_t>(row.plant_id.value_or(static_cast<BuildingId>(0)))<<','
               <<row.completed<<','<<row.progress;
            parts(row.goods_inputs_used);parts(row.aux_inputs_used);
            out<<','<<row.clay_received<<','<<row.clay_used<<','<<bool(row.last_clay_arrival);
            if (row.last_clay_arrival) {
                const auto& receipt=*row.last_clay_arrival;
                out<<','<<static_cast<std::uint32_t>(receipt.transfer.courier_id)<<','<<receipt.transfer.sequence<<','
                   <<static_cast<std::uint32_t>(receipt.source)<<','<<receipt.amount<<','<<receipt.arrival_tick;
            }
        }
        for (const auto& row:industry.managed_ore)
            out<<"|managed-ore:"<<static_cast<std::uint32_t>(row.building_id)<<','<<row.stock<<','<<row.progress<<','
               <<row.extracted<<','<<row.used;
        for (const auto& row:industry.auxiliary) {
            out<<"|auxiliary-stock:"<<static_cast<std::uint32_t>(row.building_id);
            parts(row.amounts);parts(row.received);parts(row.departed);parts(row.returned);parts(row.consumed);
        }
        for (const auto& row:industry.aux_trips)
            out<<"|auxiliary-trip:"<<static_cast<std::uint32_t>(row.transfer.courier_id)<<','<<row.transfer.sequence<<','
               <<static_cast<std::uint32_t>(row.source)<<','<<static_cast<std::uint32_t>(row.target)<<','
               <<static_cast<unsigned>(row.material)<<','<<static_cast<unsigned>(row.phase)<<','
               <<row.loaded<<','<<row.delivered<<','<<row.returned<<','<<row.dispatched_tick<<','
               <<bool(row.arrival_tick)<<','<<row.arrival_tick.value_or(0);
        for (const auto& row:industry.clay_trips)
            out<<"|native-clay-trip:"<<static_cast<std::uint32_t>(row.transfer.courier_id)<<','<<row.transfer.sequence<<','
               <<static_cast<std::uint32_t>(row.source)<<','<<static_cast<std::uint32_t>(row.target)<<','
               <<row.loaded<<','<<row.delivered<<','<<row.dispatched_tick<<','
               <<bool(row.arrival_tick)<<','<<row.arrival_tick.value_or(0);
        if (original_production_->safe_demolition) {
            out<<"|safe-demolition:"<<original_production_->safe_demolition->retired.size();
            for (const auto& row:original_production_->safe_demolition->retired) {
                out<<"|retired-purchase:"<<static_cast<std::uint32_t>(row.building_id)<<','
                   <<static_cast<unsigned>(row.kind)<<','<<row.origin_x<<','<<row.origin_y<<','
                   <<row.placed_tick<<','<<row.removed_tick<<','<<row.clay_extracted<<','
                   <<bool(row.courier_id)<<','<<static_cast<std::uint32_t>(row.courier_id.value_or(static_cast<CourierId>(0)))<<','
                   <<bool(row.clay_trip);
                if (row.clay_trip) {
                    const auto& trip=*row.clay_trip;
                    out<<','<<static_cast<std::uint32_t>(trip.transfer.courier_id)<<','<<trip.transfer.sequence<<','
                       <<static_cast<std::uint32_t>(trip.source)<<','<<static_cast<std::uint32_t>(trip.target)<<','
                       <<trip.loaded<<','<<trip.delivered<<','<<trip.dispatched_tick<<','
                       <<bool(trip.arrival_tick)<<','<<trip.arrival_tick.value_or(0);
                }
            }
        }
    }
    return out.str();
}

std::optional<Position> World::courier_position() const {
    if (!workshop_) return std::nullopt;
    if (phase_==CourierPhase::IdleAtWorkshop || path_.size()<2)
        return Position{static_cast<double>(workshop_->x),static_cast<double>(workshop_->y)};
    const auto from=path_[path_vertex_],to=path_[path_vertex_+1];
    const double t=static_cast<double>(edge_progress_)/Rules::edge_ticks;
    return Position{from.x+(to.x-from.x)*t,from.y+(to.y-from.y)*t};
}
const char* World::blockage() {
    if (profile_!=RulesProfile::LogisticsV1) return "Use production status";
    if (!workshop_) return "Place a workshop";
    if (!warehouse_) return "Place a warehouse";
    if (warehouse_stock_==Rules::warehouse_capacity) return "Warehouse full";
    if (!route_for_revision()) return "No road connection";
    if (workshop_stock_==0 && phase_==CourierPhase::IdleAtWorkshop) return "Producing goods";
    return "Operating";
}
bool World::goods_balance_valid() const {
    return profile_==RulesProfile::LogisticsV1 &&
        workshop_stock_>=0 && workshop_stock_<=Rules::workshop_capacity &&
        courier_cargo_>=0 && courier_cargo_<=Rules::courier_capacity &&
        warehouse_stock_>=0 && warehouse_stock_<=Rules::warehouse_capacity &&
        total_produced_==static_cast<std::uint64_t>(workshop_stock_+courier_cargo_+warehouse_stock_);
}

WorldSnapshot World::snapshot() const {
    WorldSnapshot s;
    s.navigation_session_present=has_grower_navigation_session();
    s.width=width_; s.height=height_; s.profile=profile_;
    s.rule_version=rule_version_;
    s.ticks=ticks_; s.command_sequence=command_sequence_; s.road_revision=road_revision_;
    s.roads_placed_total=roads_placed_total_; s.roads_removed_total=roads_removed_total_;
    s.next_household_id=next_household_id_;
    s.next_production_id=next_production_id_;
    s.next_courier_id=next_courier_id_;
    s.next_building_id=next_building_id_;
    s.last_dispatched_household=last_dispatched_household_;
    s.last_dispatched_food_household=last_dispatched_food_household_;
    s.last_dispatched_service_household=last_dispatched_service_household_;
    s.food_produced_total=food_produced_total_;
    s.treasury=treasury_;
    s.taxes_collected_total=taxes_collected_total_;
    s.construction_spent_total=construction_spent_total_;
    s.maintenance_spent_total=maintenance_spent_total_;
    s.demolition_history=demolition_history_;
    s.bridges=bridges_;s.next_bridge_id=next_bridge_id_;
    s.ramps=ramps_;s.next_ramp_id=next_ramp_id_;
    s.source_cell_ramps=source_cell_ramps_;s.next_source_cell_ramp_id=next_source_cell_ramp_id_;
    s.original_economy=original_economy_;
    s.original_influence=original_influence_;
    s.original_goods=original_goods_;
    s.original_production=original_production_;
    s.agriculture=agriculture_;
    s.hunting_food=hunting_food_;s.hunting=hunting_;s.processed_food=processed_food_;s.food_processing=food_processing_;s.salt_spices_meals=salt_spices_meals_;s.advanced_food_logistics=advanced_food_logistics_;s.hemp_reconfiguration=hemp_reconfiguration_;s.food_warehouses=food_warehouses_;s.agriculture_reconfiguration=agriculture_reconfiguration_;
    s.multi_field_agriculture=multi_field_agriculture_;
    s.physical_food_growers=physical_food_growers_;
    s.seasonal_agriculture=seasonal_agriculture_;
    s.irrigation_productivity=irrigation_productivity_;
    s.fishing_food=fishing_food_;s.fishing=fishing_;
    s.plantations=plantations_;
    s.irrigation=irrigation_;
    s.land_trade=land_trade_;
    for (int y=0;y<height_;++y) for (int x=0;x<width_;++x)
        if (object_at({x,y})==Object::Road) s.roads.push_back({x,y});
    s.workshop=workshop_; s.warehouse=warehouse_;
    s.total_produced=total_produced_; s.clay_extracted_total=clay_extracted_total_;
    s.pottery_completed_total=pottery_completed_total_;
    s.workshop_stock=workshop_stock_; s.production_progress=production_progress_;
    s.courier_cargo=courier_cargo_; s.warehouse_stock=warehouse_stock_;
    s.phase=phase_; s.path=path_; s.path_vertex=path_vertex_; s.edge_progress=edge_progress_;
    s.buildings.reserve(buildings_.size());
    for (std::size_t i=0;i<buildings_.size();++i) {
        const auto& b=buildings_[i];
        s.buildings.push_back({b.id,b.kind,b.cell,b.placed,b.input_clay,b.output,b.pottery_stock,
                        b.reserved_incoming,b.progress,b.active_recipe_clay,b.recipes_completed,
                        b.placed_tick,b.demand_progress,b.fulfilled_demand,b.missed_demand,
                        b.consumed_total,b.last_demand_status,b.clay_extracted,b.food_stock,
                        b.reserved_food_incoming,b.food_consumed_total,b.food_produced,
                        b.service_until_tick,b.population,b.operating_enabled,
                        b.workforce_priority,b.fire_risk,b.fire_protection_until_tick,b.fire_until_tick,b.taxes_paid_total,b.health_risk,b.health_protection_until_tick,b.sick_until_tick});
    }
    s.couriers.reserve(couriers_.size());
    for (std::size_t i=0;i<couriers_.size();++i) {
        const auto& c=couriers_[i];
        s.couriers.push_back({c.id,c.role,c.owner,c.target,c.good,c.enabled,c.phase,c.cargo,c.reserved,
                       c.path,c.path_vertex,c.edge_progress,c.route_pending,
                       c.route_checked_revision,c.reroute_attempts,c.last_dispatched_pottery,
                       c.last_dispatched_target});
    }
    return s;
}

World World::restore(const WorldSnapshot& s,std::vector<std::uint8_t> mask) {
    return restore_impl(s,std::move(mask),{});
}
World World::restore(const WorldSnapshot& s,std::shared_ptr<const MapPermissions> permissions) {
    return restore_impl(s,{},std::move(permissions));
}
World World::restore_impl(const WorldSnapshot& s,std::vector<std::uint8_t> mask,
                          std::shared_ptr<const MapPermissions> permissions,
                          bool original_development,
                          std::shared_ptr<const original::OriginalRulesModel> model,
                          std::shared_ptr<const OriginalTerrainFacts> terrain,std::shared_ptr<const LandTradeBoundaryFacts> trade_boundary) {
    if(s.navigation_session_present)
        throw std::invalid_argument("Transient grower navigation cannot be restored as historical saved authority");
    performance::increment(performance::Counter::WorldRestores);
    validate_hemp_reconfiguration_snapshot(s);
    validate_salt_spices_meals_snapshot(s);
    validate_advanced_food_logistics_snapshot(s);
    validate_agriculture_reconfiguration_snapshot(s);
    validate_irrigation_productivity_snapshot(s);validate_food_processing_snapshot(s);validate_food_warehouses_snapshot(s);
    validate_seasonal_agriculture_snapshot(s);
    validate_physical_food_growers_snapshot(s);
    validate_multi_field_agriculture_snapshot(s);
    validate_authored_land_trade_snapshot(s);
    validate_original_plantations_snapshot(s);
    validate_irrigation_snapshot(s);
    validate_fishing_snapshot(s);
    validate_hunting_snapshot(s);
    if (!rule_version_supported(s.profile,s.rule_version))
        throw std::invalid_argument("unsupported sandbox rule version");
    validate_original_economy_snapshot(s);
    if (simulation::original_influence_enabled(s.profile,s.rule_version))
        validate_original_influence_snapshot(s);
    if (original_development) {
        if (!simulation::original_economy_enabled(s.profile,s.rule_version) || !s.original_economy)
            throw std::invalid_argument("original model restore requires City-v16 rule 7 authority");
        const auto& source=s.original_economy->model_source;
        if (source ? (!model || original_model_source(*model)!=*source):bool(model))
            throw std::invalid_argument("saved original model source requires exactly matching prepared rules model");
    }
    if (permissions && (permissions->width()!=s.width || permissions->height()!=s.height))
        throw std::invalid_argument("saved map permissions dimensions mismatch");
    World w=permissions ? World(s.width,s.height,permissions->building_mask(),s.profile,
        s.rule_version,permissions,original_development,std::move(model),std::move(terrain),std::move(trade_boundary)):
        World(s.width,s.height,std::move(mask),s.profile,s.rule_version,{},original_development,std::move(model),std::move(terrain),std::move(trade_boundary));
    w.original_economy_=s.original_economy;
    w.original_influence_=s.original_influence;
    w.original_goods_=s.original_goods;
    w.original_production_=s.original_production;
    w.agriculture_=s.agriculture;
    w.hunting_food_=s.hunting_food;w.hunting_=s.hunting;w.processed_food_=s.processed_food;w.food_processing_=s.food_processing;w.salt_spices_meals_=s.salt_spices_meals;w.advanced_food_logistics_=s.advanced_food_logistics;w.hemp_reconfiguration_=s.hemp_reconfiguration;w.food_warehouses_=s.food_warehouses;w.agriculture_reconfiguration_=s.agriculture_reconfiguration;
    w.multi_field_agriculture_=s.multi_field_agriculture;
    w.physical_food_growers_=s.physical_food_growers;
    w.seasonal_agriculture_=s.seasonal_agriculture;
    w.irrigation_productivity_=s.irrigation_productivity;
    w.fishing_food_=s.fishing_food;w.fishing_=s.fishing;
    w.plantations_=s.plantations;
    w.irrigation_=s.irrigation;
    w.land_trade_=s.land_trade;
    if (!maintenance_profile(s.profile) && s.maintenance_spent_total)
        throw std::invalid_argument("maintenance authority requires City-v16");
    w.maintenance_spent_total_=s.maintenance_spent_total;
    for (const auto& b:s.buildings)
        if ((!desirability_profile(s.profile) || !original_house_kind(b.kind)) && b.taxes_paid_total)
            throw std::invalid_argument("tax payment authority requires a City-v13 Household");
    for (const auto& b:s.buildings)
        if ((!health_profile(s.profile) || !original_house_kind(b.kind)) &&
            (b.health_risk || b.health_protection_until_tick || b.sick_until_tick))
            throw std::invalid_argument("health authority requires a City-v15 Household");
    if (health_profile(s.profile) && !w.original_economy_enabled() &&
        s.ticks>UINT64_MAX-std::max(Rules::health_protection_ticks,Rules::illness_ticks))
        throw std::invalid_argument("health deadline headroom exhausted");
    for (const auto& b:s.buildings)
        if (!fire_profile(s.profile) && (b.fire_risk || b.fire_protection_until_tick || b.fire_until_tick))
            throw std::invalid_argument("non-fire profile contains fire state");
    if (!w.demolition_supported() && s.demolition_history!=DemolitionHistory{})
        throw std::invalid_argument("demolition history requires City-v11 rule version 4");
    w.demolition_history_=s.demolition_history;
    const auto fail=[](const char* message)->void { throw std::invalid_argument(message); };
    const auto materialized=w.original_production_enabled() ? static_cast<std::uint64_t>(
        std::count_if(s.buildings.begin(),s.buildings.end(),[](const auto& b){return b.kind==Object::OriginalEliteHouse;})):0;
    if (s.ticks==UINT64_MAX || s.command_sequence==UINT64_MAX ||
        (s.road_revision>s.command_sequence && s.road_revision-s.command_sequence>materialized) ||
        s.roads.size()>w.objects_.size() || s.command_sequence<s.roads.size())
        fail("invalid sandbox counters or road count");
    const auto put=[&](Cell cell,Object object,BuildingId owner,bool publish=true) {
        if(publish && object!=Object::Road && (w.bridge_at(cell)||w.bridge_bank_at(cell)||w.ramp_endpoint(cell)))fail("saved building overlaps bridge span or bank");
        if(publish && object!=Object::Road&&w.source_cell_ramp_claim(cell))fail("saved building overlaps source-cell ramp axial claim");
        const bool pump_water=((object==Object::OriginalIrrigationPump && w.irrigation_enabled()) ||
            (object==Object::OriginalFishingQuay && w.playable_fishing_enabled())) &&
            w.permissions_ && w.permissions_->bridge_water(cell);
        if (object==Object::Road ? (!w.road_buildable(cell) || w.fixed_passage(cell) || w.original_road(cell)):
            (!w.buildable(cell) && !pump_water)) fail(w.permissions_ ? "saved object outside permitted map cells":
                "saved object outside buildable mask");
        if(!publish) return; // Closed leaves retain source admission, never current claims.
        const auto i=w.index(cell);
        if (w.objects_[i]!=Object::Empty) fail("overlapping or duplicate saved objects");
        w.objects_[i]=object;
        if (object!=Object::Road) w.owners_[i]=static_cast<std::uint32_t>(owner);
    };
    for (const auto cell:s.roads) put(cell,Object::Road,BuildingId::ClaySource);
    w.restore_bridges(s);
    w.restore_ramps(s);
    w.restore_source_cell_ramps(s);
    w.ticks_=s.ticks; w.command_sequence_=s.command_sequence; w.road_revision_=s.road_revision;
    w.roads_placed_total_=s.roads_placed_total;
    w.roads_removed_total_=s.roads_removed_total;
    w.next_household_id_=s.next_household_id;
    w.next_production_id_=s.next_production_id;
    w.next_courier_id_=s.next_courier_id;
    w.next_building_id_=s.next_building_id;
    w.last_dispatched_household_=s.last_dispatched_household;
    w.last_dispatched_food_household_=s.last_dispatched_food_household;
    w.last_dispatched_service_household_=s.last_dispatched_service_household;
    w.food_produced_total_=s.food_produced_total;
    const auto route=[&](const std::vector<Cell>& path,std::size_t vertex,int edge,
                         CourierPhase phase,Cell source,Cell target,bool pending,bool grower=false,bool stationary=false) {
        if (phase==CourierPhase::IdleAtWorkshop) {
            if (!path.empty() || vertex!=0 || edge!=0) fail("idle courier has active route");
            return;
        }
        if(stationary) {
            if(phase!=CourierPhase::ToWarehouse || pending || path.size()!=1 || vertex || edge ||
                path.front()!=target || !w.in_bounds(path.front())) fail("invalid stationary Food Grower route");
            return;
        }
        if (path.empty() || path.size()>w.objects_.size() || edge<0 ||
            edge>=w.active_rules().courier_edge_ticks ||
            (pending ? (vertex!=0 || path.size()!=(edge>0 ? 2U:1U)) :
             (path.size()<(grower ? 2U:3U) || vertex>=path.size()-1 ||
              path.front()!=(phase==CourierPhase::ToWarehouse ? source:target) ||
              path.back()!=(phase==CourierPhase::ToWarehouse ? target:source))))
            fail("invalid active courier route endpoints or progress");
        std::vector<std::uint8_t> visited(w.objects_.size(),0);
        for (std::size_t i=0;i<path.size();++i) {
            if (!w.in_bounds(path[i])) fail("route waypoint outside grid");
            if (visited[w.index(path[i])]++) fail("route repeats a waypoint");
            if (i>0) {
                const auto dx=std::abs(path[i].x-path[i-1].x);
                const auto dy=std::abs(path[i].y-path[i-1].y);
                if (dx+dy!=1) fail("route has nonorthogonal edge");
                if (w.permissions_ && w.transport_edge_blocker(path[i-1],path[i])!=BuildBlocker::None)
                    fail("route has a forbidden map transport edge");
            }
            if (!grower && !pending && i>0 && i+1<path.size() &&
                (!w.permissions_ || i>=vertex) && !w.transport_cell(path[i]))
                fail(w.permissions_ ? "route interior is not a transport cell":"route interior is not a placed road");
        }
    };
    if (scalable(s.profile)) {
        const auto building_cap=w.original_production_enabled() ? Rules::original_production_building_limit:building_collection_limit(s.profile);
        const auto courier_cap=w.original_production_enabled() ? Rules::original_production_courier_limit:courier_collection_limit(s.profile);
        if (s.buildings.size()>building_cap || s.couriers.size()+(s.fishing ? s.fishing->quays.size():0)+(s.hunting ? s.hunting->tents.size()+3*s.hunting->habitats.size():0)>courier_cap || s.next_building_id==0 ||
            s.next_courier_id==0) fail("invalid City-v10 entity counts or next IDs");
        for (std::size_t i=0;i<s.buildings.size();++i) {
            const auto& b=s.buildings[i];
            if (static_cast<std::uint32_t>(b.id)==0 || (i && !(s.buildings[i-1].id<b.id)) ||
                (!b.placed && !w.agriculture_retired(b.id)) || b.kind==Object::Empty || b.kind==Object::Road ||
                b.kind==Object::Workshop ||
                ((original_elite_house_kind(b.kind) || original_industry_model(b.kind) || b.kind==Object::OriginalHempFarm || b.kind==Object::OriginalHempField || b.kind==Object::OriginalFoodFarm ||
                  b.kind==Object::OriginalWheatField || b.kind==Object::OriginalMilletField ||
                  b.kind==Object::OriginalRiceField || b.kind==Object::OriginalCabbageField || b.kind==Object::OriginalSoybeanField ||
                  (b.kind==Object::OriginalMusicSchool211 || b.kind==Object::OriginalAcrobatSchool212 ||
                   b.kind==Object::OriginalDramaSchool213 || b.kind==Object::OriginalDaoistShrine215 || b.kind==Object::OriginalBuddhistShrine217 ||
                   b.kind==Object::OriginalConfucianAcademy219 || b.kind==Object::OriginalAncestorShrine214 || b.kind==Object::OriginalWaterWell72)) && !w.original_production_enabled()) ||
                (b.kind==Object::OriginalTheatre75 && !w.original_music_venues_enabled()) ||
                (b.kind==Object::OriginalIrrigationPump && !w.irrigation_enabled()) ||
                (b.kind==Object::OriginalFishingQuay && !w.playable_fishing_enabled()) ||
                ((b.kind==Object::OriginalMill53 || b.kind==Object::OriginalFoodShop66) && !w.food_processing_enabled()) ||
                (b.kind==Object::OriginalHuntersTent && !w.playable_hunting_enabled()) ||
                (b.kind==Object::OriginalInfluenceSource && !w.original_influence_enabled()) || (b.kind==Object::Market && !market_profile(s.profile)) ||
                (b.kind==Object::FireWatch && !fire_profile(s.profile)) ||
                (b.kind==Object::Well && !water_profile(s.profile)) ||
                (b.kind==Object::HealthPost && !health_profile(s.profile)))
                fail("invalid scalable City building identity or kind");
            const bool valid_priority=b.workforce_priority==WorkforcePriority::High ||
                b.workforce_priority==WorkforcePriority::Normal ||
                b.workforce_priority==WorkforcePriority::Low;
            if (!valid_priority ||
                (w.operation_controls_supported() ?
                    (!w.operation_controllable_for_rules(b.kind) &&
                     (!b.operating_enabled || b.workforce_priority!=WorkforcePriority::Normal)):
                    (!b.operating_enabled || b.workforce_priority!=WorkforcePriority::Normal)))
                fail("invalid building operation controls");
            if (w.original_cardinal_water_enabled() && original_house_kind(b.kind) &&
                !w.original_terrain_facts_->supports_cardinal_footprint(b.cell,
                    building_footprint(s.profile,s.rule_version,b.kind).width))
                fail("saved Rule14 House cardinal perimeter exceeds its bound original terrain");
            for (const auto cell:building_footprint_cells(s.profile,s.rule_version,b.kind,b.cell)) {
                if (b.kind==Object::OriginalEliteHouse && w.permissions_ &&
                    w.permissions_->cell_height(cell)!=w.permissions_->cell_height(b.cell))
                    fail("saved materialized Elite House has a nonlevel foundation");
                put(cell,b.kind,b.id,b.placed);
            }
            if (b.kind==Object::OriginalFishingQuay) {
                const auto q=std::find_if(s.fishing->quays.begin(),s.fishing->quays.end(),[&](const auto& row){return row.quay_id==b.id;});
                if(q==s.fishing->quays.end()) fail("Saved Quay lost orientation");
                const auto shape=original::fishing_quay_geometry(b.cell,q->orientation);
                put(shape.dock,b.kind,b.id,b.placed);
            }
            w.buildings_.push_back({b.id,b.kind,b.cell,b.placed,b.input_clay,b.output,
                b.pottery_stock,b.reserved_incoming,b.progress,b.active_recipe_clay,
                b.recipes_completed,b.placed_tick,b.demand_progress,b.fulfilled_demand,
                b.missed_demand,b.consumed_total,b.last_demand_status,b.clay_extracted,
                b.food_stock,b.reserved_food_incoming,b.food_consumed_total,b.food_produced,
                b.service_until_tick,b.population,b.operating_enabled,b.workforce_priority,b.fire_risk,b.fire_protection_until_tick,b.fire_until_tick,b.taxes_paid_total,b.health_risk,b.health_protection_until_tick,b.sick_until_tick});
        }
        if ((!s.buildings.empty() && s.next_building_id<=
             static_cast<std::uint32_t>(s.buildings.back().id)) ||
            (!s.couriers.empty() && s.next_courier_id<=
             static_cast<std::uint32_t>(s.couriers.back().id)))
            fail("City-v10 next ID does not exceed existing IDs");
        for (std::size_t i=0;i<s.couriers.size();++i) {
            const auto& c=s.couriers[i];
            if (static_cast<std::uint32_t>(c.id)==0 || (i && !(s.couriers[i-1].id<c.id)) ||
                !c.enabled) fail("invalid City-v10 courier identity");
            try { (void)w.building(c.owner); (void)w.building(c.target); }
            catch (const std::out_of_range&) { fail("City-v10 courier references missing building"); }
            CourierState out;
            out.id=c.id; out.role=c.role; out.owner=c.owner; out.target=c.target;
            out.good=c.good; out.enabled=c.enabled; out.phase=c.phase; out.cargo=c.cargo;
            out.reserved=c.reserved; out.path=c.path; out.path_vertex=c.path_vertex;
            out.edge_progress=c.edge_progress; out.route_pending=c.route_pending;
            out.route_checked_revision=c.route_checked_revision;
            out.reroute_attempts=c.reroute_attempts;
            out.last_dispatched_pottery=c.last_dispatched_pottery;
            out.last_dispatched_target=c.last_dispatched_target;
            if (c.last_dispatched_target) {
                try { (void)w.building(*c.last_dispatched_target); }
                catch (const std::out_of_range&) { fail("City-v10 courier cursor is missing"); }
            }
            const auto& owner=w.building(c.owner);
            const auto& target=w.building(c.target);
            const Object expected_owner=c.role==CourierRole::SaltMineCourier&&w.salt_spices_meals_enabled()?Object::OriginalSaltMine37:
                c.role==CourierRole::SupplementCaravan&&w.salt_spices_meals_enabled()?Object::OriginalMill53:
                c.role==CourierRole::OriginalFoodGrower&&w.physical_food_growers_enabled() ? Object::OriginalFoodFarm:
                c.role==CourierRole::OriginalSeasonalHempGrower&&w.seasonal_agriculture_enabled() ? Object::OriginalHempFarm:
                c.role==CourierRole::OriginalPlantationGrower&&w.original_plantations_enabled() ? owner.kind:
                c.role==CourierRole::AuthoredLandTrader&&w.authored_land_trade_enabled()?Object::Warehouse:
                c.role==CourierRole::OriginalWarehouseFood && w.food_warehouses_enabled() ? Object::Warehouse:
                c.role==CourierRole::OriginalAuxSupplier && w.original_production_enabled() ? Object::Warehouse:
                c.role==CourierRole::OriginalLuxuryToWarehouse && w.original_production_enabled() && original_industry_goods::output(owner.kind) ? owner.kind:
                c.role==CourierRole::OriginalAuxToWarehouse && w.original_production_enabled() && original_industry_source(owner.kind) && !original_industry_goods::output(owner.kind) ? owner.kind:
                c.role==CourierRole::OriginalFoodToMarket && w.original_production_enabled() ? (w.playable_hunting_enabled() && owner.kind==Object::OriginalHuntersTent ? Object::OriginalHuntersTent:w.playable_fishing_enabled() && owner.kind==Object::OriginalFishingQuay ? Object::OriginalFishingQuay:Object::OriginalFoodFarm):
                c.role==CourierRole::OriginalMealsToShop && w.food_processing_enabled() ? Object::OriginalMill53:
                c.role==CourierRole::OriginalMealsToHouse && w.food_processing_enabled() ? Object::OriginalFoodShop66:
                c.role==CourierRole::OriginalFoodToHouse && w.original_production_enabled() ? Object::Market:
                c.role==CourierRole::OriginalHempToWarehouse && w.original_production_enabled() ? Object::OriginalHempFarm:
                c.role==CourierRole::OriginalWater && w.original_production_enabled() ? Object::OriginalWaterWell72:
                c.role==CourierRole::OriginalVenueMusic && w.original_venue_house_service_enabled() ? Object::OriginalTheatre75:
                c.role==CourierRole::OriginalMusicPerformer && w.original_music_venues_enabled() ? Object::OriginalMusicSchool211:
                c.role==CourierRole::OriginalMusic && w.original_production_enabled() ? Object::OriginalMusicSchool211:
                c.role==CourierRole::OriginalAcrobat && w.original_production_enabled() ? Object::OriginalAcrobatSchool212:
                c.role==CourierRole::OriginalDrama && w.original_production_enabled() ? Object::OriginalDramaSchool213:
                c.role==CourierRole::OriginalDaoist && w.original_production_enabled() ? Object::OriginalDaoistShrine215:
                c.role==CourierRole::OriginalBuddhist && w.original_production_enabled() ? Object::OriginalBuddhistShrine217:
                c.role==CourierRole::OriginalConfucian && w.original_production_enabled() ? Object::OriginalConfucianAcademy219:
                c.role==CourierRole::OriginalAncestor && w.original_production_enabled() ? Object::OriginalAncestorShrine214:
                c.role==CourierRole::Clay ? Object::ClaySource:
                c.role==CourierRole::Pottery ? Object::Pottery:
                c.role==CourierRole::Household || c.role==CourierRole::MarketPotteryInbound ?
                    Object::Warehouse:
                c.role==CourierRole::Food || c.role==CourierRole::MarketFoodInbound ? Object::Farm:
                c.role==CourierRole::Service ? Object::ServicePost:
                c.role==CourierRole::FireInspector ? Object::FireWatch:
                c.role==CourierRole::HealthWorker ? Object::HealthPost:
                c.role==CourierRole::MarketPotteryDistribution ||
                    c.role==CourierRole::MarketFoodDistribution ? Object::Market:Object::Empty;
            const Good expected_good=w.supplement_courier(c.role)?Good::Goods:(c.role==CourierRole::OriginalFoodGrower || w.original_food_courier(c.role)) ? Good::Food:
                (c.role==CourierRole::OriginalHempToWarehouse || c.role==CourierRole::OriginalAuxToWarehouse || c.role==CourierRole::OriginalAuxSupplier) ? Good::Goods:
                c.role==CourierRole::Clay ? Good::Clay:
                service_role(c.role) ? Good::Goods:
                food_role(c.role) ? Good::Food:Good::Pottery;
            if (expected_owner==Object::Empty || owner.kind!=expected_owner || c.good!=expected_good ||
                (!market_profile(s.profile) && static_cast<unsigned>(c.role)>5U) ||
                (c.role==CourierRole::FireInspector && !fire_profile(s.profile)) ||
                (c.role==CourierRole::HealthWorker && !health_profile(s.profile)))
                fail("invalid scalable City courier owner, role, or good");
            if (c.phase!=CourierPhase::IdleAtWorkshop &&
                !courier_can_target(c.role,target,s.profile,s.rule_version))
                fail("invalid scalable City courier target");
            if (c.last_dispatched_target) {
                if (!courier_can_target(c.role,w.building(*c.last_dispatched_target),s.profile,s.rule_version) ||
                    c.target!=*c.last_dispatched_target)
                    fail("invalid scalable City courier cursor target");
            } else if (c.phase==CourierPhase::IdleAtWorkshop && c.target!=c.owner)
                fail("unused scalable City courier target is not its owner");
            if (c.phase!=CourierPhase::IdleAtWorkshop && !c.route_pending && !c.path.empty()) {
                const auto& route_source=c.phase==CourierPhase::ToWarehouse ? owner:target;
                const auto& route_target=c.phase==CourierPhase::ToWarehouse ? target:owner;
                const bool building_origin=w.building_contains(route_source.id,c.path.front());
                // A resumed rule-3 route begins at its actual transport cell.
                // A road behind the current vertex may subsequently have been
                // removed; current/future graph and progress are validated below.
                const bool resumed_origin=w.permissions_ && w.road_buildable(c.path.front()) &&
                    (w.transport_cell(c.path.front()) || c.path_vertex>0);
                const bool grower_origin=(c.role==CourierRole::OriginalSeasonalHempGrower && w.seasonal_agriculture_enabled() &&
                    w.seasonal_hemp_cell_allowed(c.path.front(),owner.id,target.id)) || (c.role==CourierRole::OriginalPlantationGrower && w.original_plantations_enabled() &&
                    w.plantation_cell_allowed(c.path.front(),owner.id,target.id)) ||
                    (c.role==CourierRole::OriginalFoodGrower && w.physical_food_growers_enabled() &&
                    w.physical_food_grower_cell_allowed(c.path.front(),owner.id,target.id));
                if ((!building_origin && !resumed_origin && !grower_origin) ||
                    !w.building_contains(route_target.id,c.path.back()))
                    fail("invalid City-v10 route footprint endpoints");
            }
            route(c.path,c.path_vertex,c.edge_progress,c.phase,
                  c.path.empty() ? owner.cell:
                      (c.phase==CourierPhase::ToWarehouse ? c.path.front():c.path.back()),
                  c.path.empty() ? target.cell:
                      (c.phase==CourierPhase::ToWarehouse ? c.path.back():c.path.front()),
                  c.route_pending,c.role==CourierRole::OriginalPlantationGrower || c.role==CourierRole::OriginalFoodGrower || c.role==CourierRole::OriginalSeasonalHempGrower,
                  c.role==CourierRole::OriginalFoodGrower && w.physical_food_grower_stationary(out));
            w.couriers_.push_back(std::move(out));
        }
        const auto retired_count=w.original_safe_demolition_enabled() && s.original_production &&
            s.original_production->safe_demolition ? s.original_production->safe_demolition->retired.size():0;
        if (retired_count>original_safe_demolition_retired_limit || s.demolition_history.buildings>=UINT32_MAX ||
            s.roads_placed_total<s.roads_removed_total ||
            s.roads_placed_total-s.roads_removed_total!=s.roads.size() ||
            s.road_revision<s.roads_placed_total ||
            s.road_revision-s.roads_placed_total<s.roads_removed_total ||
            s.road_revision-s.roads_placed_total-s.roads_removed_total!=
                s.buildings.size()+2*s.demolition_history.buildings+s.bridges.size()+s.ramps.size()+s.source_cell_ramps.size()+
                    (w.original_influence_enabled() ? 2*s.original_influence->removed_sources.size():0)+materialized+2*retired_count+
                    (s.irrigation ? s.irrigation->ditches_placed_total+s.irrigation->ditches_removed_total:0)+
                    (s.agriculture_reconfiguration ? static_cast<std::uint64_t>(std::count_if(s.agriculture_reconfiguration->entries.begin(),s.agriculture_reconfiguration->entries.end(),[](const auto& e){return e.removed_tick.has_value();})):0) ||
            (w.demolition_supported() && (s.demolition_history.buildings>=UINT32_MAX ||
                s.buildings.size()+s.demolition_history.buildings+1+
                    (w.original_influence_enabled() ? s.original_influence->removed_sources.size():0)+retired_count!=s.next_building_id)))
            fail("City-v10 placement revision mismatch");
        w.clay_extracted_total_=s.clay_extracted_total;
        w.pottery_completed_total_=s.pottery_completed_total;
        w.treasury_=s.treasury;
        w.taxes_collected_total_=s.taxes_collected_total;
        w.construction_spent_total_=s.construction_spent_total;
        if (w.irrigation_enabled()) {w.rebuild_irrigation_cache();w.validate_irrigation_state();}
        if(w.playable_fishing_enabled()) w.validate_fishing_context();
        if(w.playable_hunting_enabled()) w.validate_hunting_context();
        if (!w.health_state_valid() || !w.fire_state_valid() || !w.industry_balance_valid() || !w.navigation_valid() || !w.city_economy_valid() ||
            !w.service_state_valid() || !w.population_valid())
            fail("invalid City-v10 state or conservation totals");
        w.refresh_routes();
        if (w.original_influence_enabled()) {
            w.original_influence_cache_build_count_=0;
            w.rebuild_original_influence_cache();
        }
        return w;
    }
    if (industry_profile(s.profile)) {
        if (s.workshop || s.warehouse || s.total_produced || s.workshop_stock ||
            s.production_progress || s.courier_cargo || s.warehouse_stock ||
            s.phase!=CourierPhase::IdleAtWorkshop || !s.path.empty() ||
            s.path_vertex || s.edge_progress) fail("industry contains logistics state");
        unsigned placed=0;
        for (std::size_t i=0;i<s.buildings.size();++i) {
            const auto& b=s.buildings[i];
            if (b.id!=static_cast<BuildingId>(i+1)) fail("invalid industry building ID");
            if (b.placed) { put(b.cell,b.kind,b.id); ++placed; }
            w.buildings_[i]={b.id,b.kind,b.cell,b.placed,b.input_clay,b.output,
                b.pottery_stock,b.reserved_incoming,b.progress,b.active_recipe_clay,
                b.recipes_completed,b.placed_tick,b.demand_progress,b.fulfilled_demand,
                b.missed_demand,b.consumed_total,b.last_demand_status,b.clay_extracted,
                b.food_stock,b.reserved_food_incoming,b.food_consumed_total,b.food_produced,
                b.service_until_tick,b.population};
        }
        if (s.roads_placed_total<s.roads_removed_total ||
            s.roads_placed_total-s.roads_removed_total!=s.roads.size() ||
            s.road_revision<s.roads_placed_total ||
            s.road_revision-s.roads_placed_total<s.roads_removed_total ||
            s.road_revision-s.roads_placed_total-s.roads_removed_total!=placed)
            fail("industry placement revision mismatch");
        for (std::size_t i=0;i<s.couriers.size();++i) {
            const auto& c=s.couriers[i];
            if (c.id!=static_cast<CourierId>(i+1) ||
                static_cast<unsigned>(c.owner)<1 || static_cast<unsigned>(c.owner)>max_buildings ||
                static_cast<unsigned>(c.target)<1 || static_cast<unsigned>(c.target)>max_buildings)
                fail("invalid industry courier ID or reference");
            auto& out=w.couriers_[i];
            out.id=c.id; out.role=c.role; out.owner=c.owner; out.target=c.target;
            out.good=c.good; out.enabled=c.enabled; out.phase=c.phase;
            out.cargo=c.cargo; out.reserved=c.reserved; out.path=c.path;
            out.path_vertex=c.path_vertex; out.edge_progress=c.edge_progress;
            out.route_pending=c.route_pending; out.route_checked_revision=c.route_checked_revision;
            out.reroute_attempts=c.reroute_attempts;
            out.last_dispatched_pottery=c.last_dispatched_pottery;
        }
        w.clay_extracted_total_=s.clay_extracted_total;
        w.pottery_completed_total_=s.pottery_completed_total;
        w.treasury_=s.treasury;
        w.taxes_collected_total_=s.taxes_collected_total;
        w.construction_spent_total_=s.construction_spent_total;
        if (!w.health_state_valid() || !w.fire_state_valid() || !w.industry_balance_valid() || !w.navigation_valid() || !w.city_economy_valid() ||
            !w.food_balance_valid() || !w.service_state_valid() || !w.population_valid())
            fail("invalid industry totals, targets, reservations or navigation");
        w.refresh_routes();
        return w;
    }
    if (s.treasury || s.taxes_collected_total || s.construction_spent_total)
        fail("older profile contains City economy state");
    if (s.next_production_id!=8 || s.next_courier_id!=4)
        fail("older profile contains industry IDs");
    for (std::size_t i=7;i<s.buildings.size();++i)
        if (s.buildings[i]!=BuildingSnapshot{static_cast<BuildingId>(i+1)})
            fail("older profile contains industry building");
    for (std::size_t i=3;i<s.couriers.size();++i) {
        CourierSnapshot empty;
        empty.id=static_cast<CourierId>(i+1);
        empty.owner=static_cast<BuildingId>(i+5);
        if (i==5) {
            empty.role=CourierRole::Food;
            empty.target=BuildingId::Household;
            empty.good=Good::Food;
        } else if (i==6) {
            empty.role=CourierRole::Service;
            empty.owner=BuildingId::ServicePost;
            empty.target=BuildingId::Household;
            empty.good=Good::Goods;
        }
        if (s.couriers[i]!=empty) fail("older profile contains industry courier");
    }
    if (s.profile==RulesProfile::LogisticsV1) {
        if (s.next_household_id!=first_household_id || s.last_dispatched_household)
            fail("logistics contains household dispatch state");
        if (s.workshop) put(*s.workshop,Object::Workshop,BuildingId::ClaySource);
        if (s.warehouse) put(*s.warehouse,Object::Warehouse,BuildingId::Warehouse);
        if (s.roads_removed_total!=0 || s.roads_placed_total!=s.roads.size() ||
            s.road_revision!=s.roads.size()+static_cast<unsigned>(s.workshop.has_value())+
            static_cast<unsigned>(s.warehouse.has_value()) ||
            (!s.warehouse && s.warehouse_stock!=0))
            fail("logistics placement revision or warehouse state mismatch");
        if (s.total_produced>s.ticks/static_cast<std::uint64_t>(Rules::production_ticks) ||
            s.workshop_stock<0 || s.workshop_stock>Rules::workshop_capacity ||
            s.warehouse_stock<0 || s.warehouse_stock>Rules::warehouse_capacity ||
            s.courier_cargo<0 || s.courier_cargo>Rules::courier_capacity ||
            s.production_progress<0 || s.production_progress>=Rules::production_ticks ||
            (!s.workshop && (s.total_produced || s.workshop_stock || s.production_progress)) ||
            s.total_produced!=static_cast<std::uint64_t>(s.workshop_stock+s.courier_cargo+s.warehouse_stock) ||
            s.clay_extracted_total || s.pottery_completed_total)
            fail("invalid logistics stocks, progress or goods balance");
        for (std::size_t i=0;i<s.buildings.size();++i) {
            const BuildingSnapshot zero{static_cast<BuildingId>(i+1)};
            if (s.buildings[i]!=zero) fail("v1 contains production building state");
        }
        for (std::size_t i=0;i<3;++i) {
            CourierSnapshot zero;
            zero.id=static_cast<CourierId>(i+1);
            zero.role=i==0 ? CourierRole::Clay:i==1 ? CourierRole::Pottery:CourierRole::Household;
            zero.owner=i==0 ? BuildingId::ClaySource:i==1 ? BuildingId::Pottery:BuildingId::Warehouse;
            zero.target=i==0 ? BuildingId::Pottery:i==1 ? BuildingId::Warehouse:BuildingId::Household;
            zero.good=i==0 ? Good::Clay:Good::Pottery;
            if (s.couriers[i]!=zero) fail("v1 contains production courier state");
        }
        if (s.phase!=CourierPhase::IdleAtWorkshop && s.phase!=CourierPhase::ToWarehouse &&
            s.phase!=CourierPhase::Returning) fail("invalid logistics courier phase");
        if (s.phase!=CourierPhase::IdleAtWorkshop && (!s.workshop || !s.warehouse))
            fail("active logistics courier has missing building");
        if (s.phase==CourierPhase::ToWarehouse && (s.courier_cargo==0 ||
            s.warehouse_stock+s.courier_cargo>Rules::warehouse_capacity))
            fail("invalid outbound logistics cargo");
        if (s.phase!=CourierPhase::ToWarehouse && s.courier_cargo!=0)
            fail("idle or returning logistics courier has cargo");
        route(s.path,s.path_vertex,s.edge_progress,s.phase,s.workshop.value_or(Cell{}),
              s.warehouse.value_or(Cell{}),false);
        w.workshop_=s.workshop; w.warehouse_=s.warehouse;
        w.total_produced_=s.total_produced; w.workshop_stock_=s.workshop_stock;
        w.production_progress_=s.production_progress; w.courier_cargo_=s.courier_cargo;
        w.warehouse_stock_=s.warehouse_stock; w.phase_=s.phase;
        w.path_=s.path; w.path_vertex_=s.path_vertex; w.edge_progress_=s.edge_progress;
    } else {
        if (s.workshop || s.warehouse || s.total_produced || s.workshop_stock ||
            s.production_progress || s.courier_cargo || s.warehouse_stock ||
            s.phase!=CourierPhase::IdleAtWorkshop || !s.path.empty() || s.path_vertex || s.edge_progress)
            fail("production contains logistics state");
        const std::array<Object,7> kinds{Object::ClaySource,Object::Pottery,Object::Warehouse,
            Object::Household,Object::Household,Object::Household,Object::Household};
        for (std::size_t i=0;i<7;++i) {
            const auto& b=s.buildings[i];
            if (b.id!=static_cast<BuildingId>(i+1)) fail("duplicate or invalid building identity");
            if (i>=3 && s.profile!=RulesProfile::SettlementV4 &&
                (i>3 || s.profile!=RulesProfile::HouseholdV3) &&
                b!=BuildingSnapshot{static_cast<BuildingId>(i+1)})
                fail("older profile contains extra household");
            if (i<3 && (b.placed_tick || b.demand_progress || b.fulfilled_demand ||
                         b.missed_demand || b.consumed_total || b.last_demand_status))
                fail("non-household demand state");
            if (b.placed) {
                if (b.kind!=kinds[i]) fail("building kind does not match identity");
                put(b.cell,b.kind,b.id);
            } else if (b.kind!=Object::Empty || b.cell!=Cell{} || b.input_clay || b.output ||
                       b.pottery_stock || b.reserved_incoming || b.progress ||
                       b.active_recipe_clay || b.recipes_completed || b.placed_tick ||
                       b.demand_progress || b.fulfilled_demand || b.missed_demand ||
                       b.consumed_total || b.last_demand_status)
                fail("unplaced building has state");
            auto& out=w.buildings_[i];
            out={b.id,b.kind,b.cell,b.placed,b.input_clay,b.output,b.pottery_stock,
                 b.reserved_incoming,b.progress,b.active_recipe_clay,b.recipes_completed,
                 b.placed_tick,b.demand_progress,b.fulfilled_demand,b.missed_demand,
                 b.consumed_total,b.last_demand_status,b.clay_extracted};
        }
        const auto placed=static_cast<unsigned>(s.buildings[0].placed)+
            static_cast<unsigned>(s.buildings[1].placed)+
            static_cast<unsigned>(s.buildings[2].placed)+
            static_cast<unsigned>(s.buildings[3].placed)+
            static_cast<unsigned>(s.buildings[4].placed)+
            static_cast<unsigned>(s.buildings[5].placed)+
            static_cast<unsigned>(s.buildings[6].placed);
        if (s.roads_placed_total<s.roads_removed_total ||
            s.roads_placed_total-s.roads_removed_total!=s.roads.size() ||
            s.road_revision<s.roads_placed_total ||
            s.road_revision-s.roads_placed_total<s.roads_removed_total ||
            s.road_revision-s.roads_placed_total-s.roads_removed_total!=placed)
            fail("production placement revision mismatch");
        const auto& source=s.buildings[0];
        const auto& pots=s.buildings[1];
        const auto& warehouse=s.buildings[2];
        if (source.input_clay || source.pottery_stock || source.reserved_incoming ||
            source.active_recipe_clay || source.recipes_completed ||
            source.output<0 || source.output>Rules::clay_output_capacity ||
            source.progress<0 || source.progress>=Rules::clay_ticks ||
            (source.output==Rules::clay_output_capacity && source.progress!=0) ||
            pots.pottery_stock || pots.input_clay<0 || pots.input_clay>Rules::pottery_input_capacity ||
            pots.output<0 || pots.output>Rules::pottery_output_capacity ||
            pots.reserved_incoming<0 || pots.reserved_incoming>Rules::pottery_input_capacity ||
            pots.progress<0 || pots.progress>=Rules::pottery_recipe_ticks ||
            (pots.active_recipe_clay!=0 && pots.active_recipe_clay!=Rules::pottery_recipe_clay) ||
            (pots.active_recipe_clay==0 && pots.progress!=0) ||
            (pots.active_recipe_clay!=0 && pots.output>=Rules::pottery_output_capacity) ||
            warehouse.input_clay || warehouse.output || warehouse.progress ||
            warehouse.active_recipe_clay || warehouse.recipes_completed ||
            warehouse.pottery_stock<0 || warehouse.pottery_stock>Rules::warehouse_capacity ||
            warehouse.reserved_incoming<0 || warehouse.reserved_incoming>Rules::warehouse_capacity ||
            s.buildings[3].input_clay || s.buildings[3].output || s.buildings[3].progress ||
            s.buildings[3].active_recipe_clay || s.buildings[3].recipes_completed ||
            s.buildings[3].pottery_stock<0 ||
            s.buildings[3].pottery_stock>Rules::household_capacity ||
            s.buildings[3].reserved_incoming<0 ||
            s.buildings[3].reserved_incoming>Rules::household_capacity)
            fail("invalid production building state");
        for (std::size_t i=0;i<3;++i) {
            const auto& c=s.couriers[i];
            const auto owner=i==0 ? BuildingId::ClaySource:i==1 ? BuildingId::Pottery:BuildingId::Warehouse;
            const auto target=i==0 ? BuildingId::Pottery:i==1 ? BuildingId::Warehouse:
                s.profile==RulesProfile::SettlementV4 ? c.target:BuildingId::Household;
            const auto good=i==0 ? Good::Clay:Good::Pottery;
            CourierSnapshot inactive_household;
            inactive_household.id=CourierId::Household;
            inactive_household.role=CourierRole::Household;
            inactive_household.owner=BuildingId::Warehouse;
            inactive_household.target=BuildingId::Household;
            inactive_household.good=Good::Pottery;
            if (c.id!=static_cast<CourierId>(i+1) || c.owner!=owner || c.target!=target ||
                c.role!=(i==0 ? CourierRole::Clay:i==1 ? CourierRole::Pottery:
                          CourierRole::Household) || c.last_dispatched_pottery ||
                c.good!=good || c.enabled!=(i==2 ? s.next_household_id>first_household_id:
                                            s.buildings[i].placed) ||
                (i==2 && s.profile==RulesProfile::ProductionV2 && c!=inactive_household) ||
                (i==2 && s.profile==RulesProfile::SettlementV4 &&
                 (static_cast<unsigned>(c.target)<first_household_id ||
                  static_cast<unsigned>(c.target)>=household_id_end ||
                  (s.next_household_id==first_household_id ?
                      c.target!=BuildingId::Household :
                      static_cast<unsigned>(c.target)>=s.next_household_id))) ||
                c.cargo<0 || c.cargo>Rules::courier_capacity ||
                c.reserved<0 || c.reserved>Rules::courier_capacity ||
                (c.phase!=CourierPhase::IdleAtWorkshop && c.phase!=CourierPhase::ToWarehouse &&
                 c.phase!=CourierPhase::Returning)) fail("invalid courier identity or cargo");
            if (c.phase!=CourierPhase::IdleAtWorkshop && (!s.buildings[i].placed ||
                !s.buildings[static_cast<std::size_t>(target)-1].placed))
                fail("active courier has missing source or target");
            if ((c.phase==CourierPhase::ToWarehouse && (c.cargo==0 || c.reserved!=c.cargo)) ||
                (c.phase!=CourierPhase::ToWarehouse && (c.cargo || c.reserved)))
                fail("invalid courier cargo reservation");
            auto& out=w.couriers_[i];
            out.id=c.id; out.owner=c.owner; out.target=c.target; out.good=c.good;
            out.role=c.role;
            out.enabled=c.enabled; out.phase=c.phase; out.cargo=c.cargo; out.reserved=c.reserved;
            out.path=c.path; out.path_vertex=c.path_vertex; out.edge_progress=c.edge_progress;
            out.route_pending=c.route_pending;
            out.route_checked_revision=c.route_checked_revision;
            out.reroute_attempts=c.reroute_attempts;
        }
        w.clay_extracted_total_=s.clay_extracted_total;
        w.pottery_completed_total_=s.pottery_completed_total;
        if (s.clay_extracted_total>s.ticks/static_cast<std::uint64_t>(Rules::clay_ticks) ||
            s.pottery_completed_total>s.ticks/static_cast<std::uint64_t>(Rules::pottery_recipe_ticks) ||
            s.pottery_completed_total>UINT64_MAX/Rules::pottery_recipe_clay ||
            !w.production_balance_valid() || !w.navigation_valid())
            fail("invalid production totals, reservations, navigation or balances");
        w.refresh_routes(); // Future dispatch only; active paths remain untouched.
    }
    return w;
}

void World::import_snapshot(const WorldSnapshot& s) {
    if(authored_land_trade_enabled()||(s.profile==RulesProfile::CityV16&&s.rule_version==kAuthoredLandTradeRuleVersion)) {
        if(!authored_land_trade_enabled()||s.profile!=profile_||s.rule_version!=rule_version_)
            throw std::invalid_argument("land trade snapshot import cannot cross generations");
        auto replacement=restore_authored_land_trade(s,permissions_,original_rules_model_,land_trade_boundary_);
        *this=std::move(replacement);return;
    }
    World replacement=permissions_ ? restore(s,permissions_):restore(s,buildable_);
    *this=std::move(replacement);
}

void TickDriver::update(double frame_seconds,World& world) {
    if (paused_ || !std::isfinite(frame_seconds) || frame_seconds<=0) return;
    accumulator_=std::min(0.4,accumulator_+std::min(frame_seconds,0.25)*speed_);
    constexpr double step=1.0/Rules::ticks_per_second;
    for (int i=0;i<8 && accumulator_+1e-12>=step;++i) {
        accumulator_-=step;
        world.tick();
    }
    accumulator_=std::max(0.0,accumulator_);
}
void TickDriver::toggle_pause() { paused_=!paused_; accumulator_=0; }
void TickDriver::set_speed(int speed) {
    if (speed!=1 && speed!=2 && speed!=4) throw std::invalid_argument("sandbox speed must be 1, 2 or 4");
    speed_=speed;
}
void TickDriver::step_once(World& world) { if (paused_) world.tick(); }

} // namespace openemperor::simulation
