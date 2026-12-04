#include "FireBootstrapFixture.h"
#include <iostream>
#include <string_view>

namespace {
namespace f=oe_fire_bootstrap_fixture;
namespace sim=f::sim;
using f::check;
void continuation(const f::Fixture& fixture,sim::World& world,int ticks) {
    auto restored=fixture.restore(world.snapshot());
    for(int n=0;n<ticks;++n){world.tick();restored.tick();check(world.snapshot()==restored.snapshot(),"Real Inspector/fire restored continuation changed authority");}f::valid(world);
}
void no_watch_deadline() {
    f::Fixture fixture;auto world=fixture.world();const auto scene=f::build(world,false);
    f::through(world,1900);const auto before=world.snapshot();const auto guidance=sim::inspect_city_start(world);
    check(world.snapshot()==before&&guidance.original_bootstrap&&!guidance.fire_warning.empty()&&guidance.fire_watches.empty(),
        "No-Watch warning was absent before natural ignition or changed World authority");
    const auto row=std::find_if(guidance.fire_buildings.begin(),guidance.fire_buildings.end(),[&](const auto& b){return b.id==scene.homes.front();});
    check(row!=guidance.fire_buildings.end()&&!row->protected_now&&!row->burning&&row->risk==95&&row->next_ignition_tick==2000,
        "No-Watch warning invented protection or changed the ordinary 2000-tick risk deadline");
    f::through(world,1999);check(!world.building_on_fire(scene.homes.front()),"Unvisited paid House ignited before its actual deadline");
    world.tick();check(world.building_on_fire(scene.homes.front())&&world.fire_remaining(scene.homes.front())==600,
        "No-Watch control suppressed or changed genuine ignition");
    f::through(world,2600);check(!world.building_on_fire(scene.homes.front())&&!world.building_fire_protected(scene.homes.front())&&
        world.original_production_state()->fire_protection->arrivals.empty(),"Natural expiry was mislabeled as Inspector protection");f::valid(world);
}
void watch_controls() {
    f::Fixture fixture;auto world=fixture.world();const auto scene=f::build(world);
    check(world.workers_assigned(scene.watches.front())==0,"Unstaffed control injected initial residents");
    for(const auto watch:scene.watches)f::operate(world,watch,false);
    f::through(world,2000);for(const auto watch:scene.watches)check(world.building_on_fire(watch),"Paused installed Watch stopped its genuine risk clock");
    f::operate(world,scene.watches.front(),true);const auto id=f::inspector(world,scene.watches.front());
    check(world.courier(id).phase==sim::CourierPhase::IdleAtWorkshop&&world.courier_dispatch_status(id).status==sim::CourierDispatchStatus::OnFire,
        "Burning real Watch dispatched or hid its source-fire blocker");
    f::through(world,2600);check(!world.building_on_fire(scene.watches.front()),"Real Watch fire failed to expire on its ordinary clock");
    auto cut=fixture.world();const auto layout=f::build(cut);f::operate(cut,layout.watches.back(),false);
    const auto courier=f::earn_outward(cut,layout);const auto target=cut.courier(courier).target;
    const auto arrivals=cut.original_production_state()->fire_protection->arrivals.size();const auto cell=f::cut_future_road(cut,courier);
    check(cut.courier(courier).route_pending&&!cut.building_fire_protected(target),"Cut real path retained a false usable visit/protection");
    for(int n=0;n<20;++n){cut.tick();}check(cut.original_production_state()->fire_protection->arrivals.size()==arrivals,
        "Broken physical route teleported its Inspector arrival");
    f::h::f::buy(cut,{sim::CommandType::PlaceRoad,cell});f::until(cut,[&]{return cut.building_fire_protected(target);},"Repaired real route never earned actual arrival protection");f::valid(cut);
}
void inflight_and_protected() {
    f::Fixture fixture;auto world=fixture.world();const auto scene=f::build(world);const auto courier=f::earn_outward(world,scene);
    const auto target=world.courier(courier).target;const auto before=world.snapshot();const auto status=sim::inspect_city_start(world);
    const auto b=std::find_if(status.fire_buildings.begin(),status.fire_buildings.end(),[&](const auto& x){return x.id==target;});
    check(world.snapshot()==before&&b!=status.fire_buildings.end()&&!b->protected_now&&!b->incoming.empty()&&
        b->incoming.front().courier_id==courier&&b->incoming.front().route_usable&&b->incoming.front().eta_tick,
        "Actual inflight Inspector was confused with effective protection or lacked a physical ETA");
    const auto dispatch=world.original_production_state()->fire_protection->trips;
    f::until(world,[&]{return world.building_fire_protected(target);},"Actual Inspector never earned its arrival protection");
    check(world.courier(courier).phase==sim::CourierPhase::Returning&&world.fire_protection_remaining(target)==2400&&!dispatch.empty(),
        "Dispatch or proximity assigned protection before real accepted arrival");
    f::operate(world,world.courier(courier).owner,false);
    f::until(world,[&]{return world.courier(courier).phase==sim::CourierPhase::IdleAtWorkshop;},"Inspector failed its real empty physical return");
    check(world.courier(courier).target==target&&world.courier(courier).last_dispatched_target==target,
        "Idle service completion erased valid historical target/cursor IDs");continuation(fixture,world,80);
}
void save_fire_continuation() {
    f::Fixture fixture;auto world=fixture.world();const auto scene=f::delayed_watch(world);continuation(fixture,world,1);
    const auto active=fixture.restore(world.snapshot());check(active.building_on_fire(scene.homes.front()),"Actual active fire snapshot failed exact restore");
    f::earn_extinguish(world,scene);const auto& arrival=world.original_production_state()->fire_protection->arrivals.back();
    check(arrival.extinguished&&arrival.tick<2600&&world.building_fire_protected(arrival.trip.target)&&!world.building_on_fire(arrival.trip.target),
        "Actual pre-expiry accepted Inspector arrival was confused with natural fire expiry");continuation(fixture,world,100);
}
}
int main(int argc,char** argv) {
    struct Case{std::string_view name;void(*run)();};
    constexpr Case cases[]{{"no-watch-deadline",no_watch_deadline},{"watch-controls",watch_controls},
        {"inflight-and-protected",inflight_and_protected},{"save-fire-continuation",save_fire_continuation}};
    try {if(argc==3&&std::string_view(argv[1])=="--case"){
        for(const auto& c:cases)if(c.name==argv[2]){c.run();std::cout<<"Fire bootstrap "<<c.name<<" passed\n";return 0;}
        throw std::invalid_argument("Unknown Fire bootstrap World case");}
        check(argc==1,"Use --case NAME or no arguments");for(const auto& c:cases){c.run();}std::cout<<"Fire bootstrap World cases passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"Fire bootstrap World failure: "<<e.what()<<'\n';return 1;}
}
