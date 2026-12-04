#pragma once

// Authored independent inputs; every positive work/cargo/receipt is earned by
// ordinary paid World commands and ticks. No snapshot quantity is manufactured.
#include "AdvancedFoodLogisticsFixture.h"
#include "simulation/HempReconfigurationContext.h"

namespace oe_hemp_reconfiguration_fixture {
namespace a=oe_advanced_food_logistics_fixture;
namespace sim=openemperor::simulation;
namespace save=openemperor::persistence;
namespace f=a::f;
using a::check;using a::purchase;using a::operate;using a::refused;
struct Fixture:a::Fixture {
    using a::Fixture::Fixture;
    sim::World world() const {return sim::World::create_hemp_reconfiguration(policy,model,terrain,boundary);}
    sim::World restore(const sim::WorldSnapshot& value) const {return sim::World::restore_hemp_reconfiguration(value,policy,model,terrain,boundary);}
    sim::World restore(const save::SaveDocument& value) const {return save::restore_hemp_reconfiguration(value,root.data,mask(),policy,model,terrain,boundary);}
};
inline const sim::SeasonalHempFarm& hemp(const sim::World& world,sim::BuildingId farm) {
    for(const auto& row:world.seasonal_agriculture_state()->hemp_farms)if(row.farm_id==farm)return row;
    throw std::runtime_error("Paid Hemp Farm lost its retained seasonal authority");
}
inline const sim::OriginalHempFarmState& origin(const sim::World& world,sim::BuildingId farm) {
    for(const auto& row:world.original_production_state()->hemp_farms)if(row.farm_id==farm)return row;
    throw std::runtime_error("Paid Hemp Farm lost its sole Goods origin");
}
inline void valid(const sim::World& world) {
    check(world.rule_version()==42&&world.hemp_reconfiguration_enabled()&&world.advanced_food_logistics_enabled()&&
        world.hemp_reconfiguration_state()&&world.processed_food_state()&&!world.hunting_food_state()&&!world.fishing_food_state()&&
        !world.original_agriculture_state()&&world.original_production_state()->food==sim::OriginalFoodState{},"Hemp successor lost its exact inherited sole Food authority");
    check(world.population_valid()&&world.city_economy_valid()&&world.production_balance_valid()&&world.navigation_valid()&&world.fire_state_valid(),
        "Hemp successor shared invariant failure tick="+std::to_string(world.ticks()));
    check(world.buildings().size()<=82&&a::channels(world)<=58&&world.agriculture_reconfiguration_state()->entries.size()<=8&&
        world.hemp_reconfiguration_state()->epochs.size()<=2,"Hemp successor expanded lifetime budgets");
    a::conservation(world);const auto snapshot=world.snapshot();
    sim::World::validate_hemp_reconfiguration_snapshot(snapshot);
    sim::World::validate_agriculture_reconfiguration_snapshot(snapshot);
    sim::World::validate_irrigation_productivity_snapshot(snapshot);
    sim::World::validate_advanced_food_logistics_snapshot(snapshot);
}
template<class Predicate>inline void until(sim::World& world,Predicate done,const char* why,int limit=40000) {
    for(int n=0;n<limit&&!done();++n)world.tick();
    check(done(),std::string(why)+" tick="+std::to_string(world.ticks()));valid(world);
}
inline void ticks(sim::World& world,int count){for(int n=0;n<count;++n)world.tick();valid(world);}
struct Scene {
    a::Scene city;
    sim::BuildingId farm{},field1{},field2{},warehouse{};
    sim::CourierId grower{},cart{};
};
inline Scene build(sim::World& world) {
    check(world.hemp_reconfiguration_enabled()&&!world.ticks(),"Fresh Hemp fixture requires actual explicit Rule42");
    Scene scene;constexpr std::array<std::size_t,1> wheat{0};scene.city=a::build(world,wheat);
    for(int y=110;y<=113;++y)f::buy(world,{sim::CommandType::PlaceRoad,{114,y}});
    scene.farm=purchase(world,sim::CommandType::PlaceOriginalHempFarm,{114,114});
    sim::Command field{sim::CommandType::PlaceOriginalHempField,{116,114}};field.building_id=scene.farm;f::buy(world,field);
    scene.field1=*world.building_owner_at(field.cell);scene.warehouse=scene.city.warehouse1;
    scene.grower=a::channel(world,scene.farm,sim::CourierRole::OriginalSeasonalHempGrower);
    scene.cart=a::channel(world,scene.farm,sim::CourierRole::OriginalHempToWarehouse);
    check(!world.total_population()&&!world.ticks(),"Hemp fixture injected residents or work");valid(world);return scene;
}
inline void drain(sim::World& world,sim::BuildingId id) {
    const auto funds=world.treasury();const auto tick=world.ticks();f::buy(world,sim::begin_agriculture_drain(id));
    check(world.agriculture_draining(id)&&world.treasury()==funds&&world.ticks()==tick,"Hemp Drain granted funds or time");valid(world);
}
inline void remove(sim::World& world,sim::BuildingId id) {
    check(world.demolition_status(id).allowed,"Hemp removal lacks actual terminal settlement");
    const auto before=world.snapshot();f::buy(world,sim::demolish_building(id));
    check(!world.building(id).placed&&world.agriculture_retired(id)&&world.treasury()==before.treasury&&world.ticks()==before.ticks&&
        world.next_building_id()==before.next_building_id&&world.buildings().size()==before.buildings.size()&&world.couriers().size()==before.couriers.size(),
        "Hemp retirement refunded or erased counted identities");valid(world);
}
inline void earn_loaded_return(sim::World& world,const Scene& scene) {
    until(world,[&]{const auto& farm=hemp(world,scene.farm);return farm.latest_trip&&farm.latest_trip->field_id==scene.field1&&
        farm.latest_trip->picked_tick&&!farm.latest_trip->returned_tick&&world.seasonal_hemp_grower_cargo(scene.grower)==1;},
        "Actual first Hemp Field never earned its physical loaded Grower return");
}
inline Scene earn_rebuilt_partial(sim::World& world) {
    auto scene=build(world);earn_loaded_return(world,scene);drain(world,scene.field1);
    until(world,[&]{return world.demolition_status(scene.field1).allowed;},"Hemp Field never physically settled after Drain");
    check(origin(world,scene.farm).harvested>0&&hemp(world,scene.farm).last_receipt,"Hemp first Field never earned an actual Farm receipt");
    remove(world,scene.field1);sim::Command field{sim::CommandType::PlaceOriginalHempField,{116,114}};field.building_id=scene.farm;
    f::buy(world,field);scene.field2=*world.building_owner_at(field.cell);
    until(world,[&]{return world.building(scene.farm).progress>0&&world.building(scene.farm).progress<80;},"Replacement Hemp Field never earned actual partial work");
    check(scene.field2>scene.field1&&hemp(world,scene.farm).latest_trip->field_id==scene.field1&&
        hemp(world,scene.farm).last_receipt->field_id==scene.field1,"Hemp replacement erased or reassigned old trip/receipt identities");return scene;
}
inline void earn_replacement_trip(sim::World& world,const Scene& scene) {
    if(!world.building(scene.farm).operating_enabled)operate(world,scene.farm,true);
    until(world,[&]{const auto& farm=hemp(world,scene.farm);return farm.latest_trip&&farm.latest_trip->field_id==scene.field2&&
        farm.latest_trip->picked_tick&&!farm.latest_trip->returned_tick;},"Replacement Hemp Field never earned a new physical loaded trip");
    check(hemp(world,scene.farm).last_receipt&&hemp(world,scene.farm).last_receipt->field_id==scene.field1,
        "New Hemp trip incorrectly rewrote the previous actual Field receipt");
}
} // namespace oe_hemp_reconfiguration_fixture
