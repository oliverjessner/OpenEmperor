#pragma once

// Independent authored source geometry/model. All people, visits, fires and
// protection below are earned through ordinary paid commands and World ticks.
#include "HempReconfigurationFixture.h"
#include "simulation/CityStartGuidance.h"

namespace oe_fire_bootstrap_fixture {
namespace h=oe_hemp_reconfiguration_fixture;
namespace sim=h::sim;
using Fixture=h::Fixture;
using h::check;using h::purchase;using h::operate;using h::valid;
inline constexpr int ceiling=12000;
struct Scene {
    std::vector<sim::BuildingId> homes,watches;
    sim::BuildingId water{},ancestor{},market{},farm{},field{};
};
inline Scene build(sim::World& world,bool watches=true) {
    check(!world.ticks()&&world.buildings().empty(),"Fire fixture requires a genuinely empty Rule42 World");
    for(int x=89;x<=123;++x)h::f::buy(world,{sim::CommandType::PlaceRoad,{x,109}});
    Scene scene;
    for(int x:{90,93,96,99})scene.homes.push_back(purchase(world,sim::CommandType::PlaceHousehold,{x,110}));
    scene.water=purchase(world,sim::CommandType::PlaceOriginalWaterWell,{102,110});
    scene.ancestor=purchase(world,sim::CommandType::PlaceOriginalAncestorShrine,{105,110});
    scene.market=purchase(world,sim::CommandType::PlaceMarket,{108,110});
    scene.farm=purchase(world,sim::CommandType::PlaceOriginalFoodFarm,{111,110});
    sim::Command wheat{sim::CommandType::PlaceOriginalWheatField,{114,110}};wheat.building_id=scene.farm;h::f::buy(world,wheat);
    scene.field=*world.building_owner_at(wheat.cell);
    if(watches)for(int x:{118,121})scene.watches.push_back(purchase(world,sim::CommandType::PlaceFireWatch,{x,110}));
    check(!world.total_population()&&!world.ticks(),"Paid bootstrap fixture invented residents or time");valid(world);return scene;
}
template<class Predicate>inline void until(sim::World& world,Predicate done,const char* why) {
    while(world.ticks()<ceiling&&!done())world.tick();
    check(done(),std::string(why)+" tick="+std::to_string(world.ticks()));valid(world);
}
inline void through(sim::World& world,std::uint64_t tick) {
    check(world.ticks()<=tick&&tick<=ceiling,"Fire fixture cannot rewind or shorten its real horizon");
    while(world.ticks()<tick)world.tick();valid(world);
}
inline sim::CourierId inspector(const sim::World& world,sim::BuildingId watch) {
    for(const auto& c:world.couriers())if(c.owner==watch&&c.role==sim::CourierRole::FireInspector)return c.id;
    throw std::runtime_error("Actual paid Watch lost its sole Inspector channel");
}
inline sim::CourierId earn_outward(sim::World& world,const Scene& scene) {
    sim::CourierId result{};
    until(world,[&]{for(const auto id:scene.watches){const auto& c=world.courier(inspector(world,id));
        if(c.phase==sim::CourierPhase::ToWarehouse&&c.edge_progress&&c.path_vertex+3<c.path.size()){result=c.id;return true;}}
        return false;},"Actual paid Watch never earned a genuine begun outward Inspector visit");return result;
}
inline sim::Cell cut_future_road(sim::World& world,sim::CourierId id) {
    const auto& c=world.courier(id);
    for(std::size_t n=c.path_vertex+2;n+1<c.path.size();++n)if(world.road_cell(c.path[n])&&world.validate({sim::CommandType::RemoveRoad,c.path[n]}).accepted){
        const auto cell=c.path[n];h::f::buy(world,{sim::CommandType::RemoveRoad,cell});return cell;}
    throw std::runtime_error("Actual Inspector route has no removable unbegun future paid road");
}
inline Scene delayed_watch(sim::World& world) {
    auto scene=build(world,false);through(world,500);
    scene.watches.push_back(purchase(world,sim::CommandType::PlaceFireWatch,{118,110}));
    operate(world,scene.watches.front(),false);through(world,2000);
    check(world.building_on_fire(scene.homes.front())&&!world.building_on_fire(scene.watches.front()),
        "Different paid placement ages did not earn a burning target and a still-usable real Watch");return scene;
}
inline void earn_extinguish(sim::World& world,const Scene& scene) {
    operate(world,scene.watches.front(),true);
    until(world,[&]{for(const auto& a:world.original_production_state()->fire_protection->arrivals){
        if(a.trip.owner==scene.watches.front()&&a.extinguished)return true;}return false;},
        "Re-enabled paid Watch never physically extinguished an actual active fire");
}
} // namespace oe_fire_bootstrap_fixture
