// Pure guidance facts from genuine paid Rule42 Worlds, never injected fire,
// population, timers, paths or inventories. Root runs these registered cases.
#include "FireBootstrapFixture.h"
#include "maps/SandboxPlacement.h"
#include "persistence/RecoveryStore.h"
#include "core/PerformanceDiagnostics.h"

#include <algorithm>
#include <iostream>
#include <string_view>

namespace {
namespace f=oe_fire_bootstrap_fixture;
namespace h=f::h;
namespace sim=f::sim;
namespace save=h::save;
using f::check;
using Guidance=sim::CityStartGuidance;
using Id=sim::BuildingId;
void source_policy(f::Fixture& fixture) {
    fixture.policy=openemperor::maps::read_sandbox_map_permissions(fixture.root.data,fixture.map_relative,
        fixture.mask(),sim::kBridgesMapPermissionsPolicyVersion);
}
const sim::StarterFireBuilding& building(const Guidance& value,Id id) {
    const auto at=std::find_if(value.fire_buildings.begin(),value.fire_buildings.end(),[&](const auto& row){return row.id==id;});
    check(at!=value.fire_buildings.end(),"Actual fire-eligible owner is missing from guidance");return *at;
}
const sim::StarterFireWatch& watch(const Guidance& value,Id id) {
    const auto at=std::find_if(value.fire_watches.begin(),value.fire_watches.end(),[&](const auto& row){return row.id==id;});
    check(at!=value.fire_watches.end(),"Actual paid Watch is missing from guidance");return *at;
}
Guidance inspect(const sim::World& world) {
    const auto before=world.snapshot();const auto routes=world.route_refresh_count();
    auto value=sim::inspect_city_start(world);
    check(value.applicable&&value.original_bootstrap&&value.tick==world.ticks()&&value.command_sequence==world.command_sequence()&&
        value.fire_eligible==world.fire_eligible_buildings()&&value.fire_protected==world.protected_buildings()&&value.fire_burning==world.burning_buildings(),
        "Rule42 guidance lost exact completed clock, counts or explicit generation");
    check(world.snapshot()==before&&world.route_refresh_count()==routes,"Guidance changed paid state or routes");
    for(const auto& row:value.fire_buildings) {
        const auto& actual=world.building(row.id);
        check(actual.placed&&row.kind==actual.kind&&row.risk==actual.fire_risk&&row.operating==actual.operating_enabled&&
            row.burning==world.building_on_fire(row.id)&&row.protected_now==world.building_fire_protected(row.id)&&
            row.burn_remaining==world.fire_remaining(row.id)&&row.protection_remaining==world.fire_protection_remaining(row.id),
            "Guidance invented risk, operation, active fire or protection");
        for(const auto& incoming:row.incoming)check(incoming.target==row.id&&incoming.phase==sim::CourierPhase::ToWarehouse,
            "Returning/foreign Inspector was classified as incoming protection");
    }
    for(const auto& row:value.fire_watches)check(row.workers_assigned==world.workers_assigned(row.id)&&
        row.workers_required==world.workforce_required(row.id)&&row.operating==world.building(row.id).operating_enabled&&
        row.burning==world.building_on_fire(row.id)&&row.road_connected==!world.building_entrances(row.id).empty()&&
        row.dispatch_status==world.courier_dispatch_status(f::inspector(world,row.id)).status,
        "Watch guidance replaced actual staff, operation, fire, access or dispatch status");
    return value;
}
void eta(const sim::World& world,const sim::StarterFireVisit& visit,sim::CourierId id) {
    const auto& actor=world.courier(id);check(actor.path_vertex<actor.path.size(),"Moving Inspector has no actual current path vertex");
    const auto edges=actor.path.size()-actor.path_vertex-1;
    const auto remaining=static_cast<std::uint64_t>(edges)*static_cast<std::uint64_t>(world.active_rules().courier_edge_ticks)-static_cast<std::uint64_t>(actor.edge_progress);
    check(visit.courier_id==id&&visit.owner==actor.owner&&visit.target==actor.target&&visit.phase==actor.phase&&
        visit.edge_progress==actor.edge_progress&&visit.remaining_edges==edges&&visit.route_usable&&!visit.route_pending&&
        visit.eta_remaining==remaining&&visit.eta_tick==world.ticks()+remaining&&visit.dispatch_tick<=world.ticks(),
        "Inspector ETA differs from completed-tick plus actual remaining physical edges (no dispatch-boundary subtraction)");
}
void pause_other_watches(sim::World& world,const f::Scene& scene) {
    for(std::size_t n=1;n<scene.watches.size();++n)f::operate(world,scene.watches[n],false);
}
void exact_checkpoint(const f::Fixture& fixture,const sim::World& world,const char* label) {
    const auto before=world.snapshot();const auto path=fixture.root.path/(std::string(label)+".json");
    save::write_save(path,fixture.document(world),fixture.root.data,fixture.mask());const auto bytes=h::f::read_text(path);
    const auto document=save::read_save(path);auto loaded=fixture.restore(document);
    check(document.source_schema_version==58&&loaded.snapshot()==before,"In-flight/active-fire save changed complete58 state");
    save::write_save(path,fixture.document(loaded),fixture.root.data,fixture.mask());check(h::f::read_text(path)==bytes,"Canonical58 continuation bytes changed");
    save::RecoveryStore recovery(fixture.root.path/(std::string(label)+"-recovery"),fixture.root.data,
        save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto history=recovery.create_history(fixture.document(world),fixture.mask());
    const auto entry=recovery.write_checkpoint(history,fixture.document(world),fixture.mask());
    check(entry.loadable()&&entry.schema==58&&entry.rule_version==42&&h::f::read_text(entry.path)==bytes,
        "Recovery did not preserve the complete actual Inspector/fire checkpoint");
    auto restored=fixture.restore(save::read_save(entry.path));auto expected=world;
    for(unsigned n=0;n<40;++n){restored.tick();expected.tick();check(restored.snapshot()==expected.snapshot(),"Saved Inspector/fire continuation diverged");}
    check(world.snapshot()==before,"Checkpoint verification mutated the live source World");
}
void risk_boundaries() {
    f::Fixture fixture;source_policy(fixture);auto empty=fixture.world();const auto fresh=inspect(empty);
    check(fresh.fire_eligible==0&&fresh.fire_buildings.empty()&&!fresh.earliest_ignition_tick&&
        !fresh.next_step.empty()&&!fresh.bootstrap_steps.empty(),"Empty paid start lacks honest construction guidance");
    auto world=fixture.world();const auto scene=f::build(world,false);f::operate(world,scene.farm,false);
    for(const auto tick:{0ULL,19ULL,20ULL,1999ULL,2000ULL}) {
        f::through(world,tick);const auto value=inspect(world);const auto& home=building(value,scene.homes.front());const auto& farm=building(value,scene.farm);
        check(!farm.operating&&value.fire_protected==0&&value.fire_watches.empty()&&!value.fire_warning.empty(),
            "No-Watch or paused-producer risk was hidden or granted protection");
        if(tick<2000)check(!home.burning&&!farm.burning&&home.risk==static_cast<int>(tick/20)&&farm.risk==home.risk&&
            home.next_ignition_tick==2000&&farm.next_ignition_tick==2000&&value.earliest_ignition_tick==2000,
            "Placement-relative 0/19/20/1999 risk boundary or early warning is off by one");
        else check(home.burning&&farm.burning&&home.risk==0&&home.burn_remaining==600&&farm.burn_remaining==600,
            "First ordinary fire was suppressed, randomized or shifted after completed2000");
    }
    f::through(world,2600);const auto expired=inspect(world);const auto& home=building(expired,scene.homes.front());
    check(!home.burning&&!home.protected_now&&home.protection_remaining==0&&home.risk==1&&home.next_ignition_tick==4580&&
        world.original_production_state()->fire_protection->arrivals.empty(),
        "Natural fire expiry was labelled Inspector protection or omitted its same-tick risk update");
}
void watch_controls_and_trips() {
    f::Fixture fixture;source_policy(fixture);auto world=fixture.world();const auto scene=f::build(world);pause_other_watches(world,scene);
    auto initial=inspect(world);check(watch(initial,scene.watches.front()).workers_assigned==0&&
        !watch(initial,scene.watches.front()).visit&&!watch(initial,scene.watches.front()).blocker.empty(),"Unstaffed new Watch fabricated a usable trip");
    const auto id=f::earn_outward(world,scene);const auto owner=world.courier(id).owner,target=world.courier(id).target;
    auto moving=inspect(world);const auto& active=watch(moving,owner);check(active.visit.has_value(),"Actual outward Inspector vanished");eta(world,*active.visit,id);
    const auto incoming=std::find_if(building(moving,target).incoming.begin(),building(moving,target).incoming.end(),[&](const auto& row){return row.courier_id==id;});
    check(incoming!=building(moving,target).incoming.end()&&!world.building_fire_protected(target),"Dispatch/proximity granted protection or lost incoming visit");
    const auto dispatch=active.visit->dispatch_tick;f::operate(world,owner,false);auto paused=inspect(world);
    check(!watch(paused,owner).operating&&watch(paused,owner).visit&&watch(paused,owner).visit->dispatch_tick==dispatch,
        "Pausing Source erased its already dispatched service lifetime");eta(world,*watch(paused,owner).visit,id);
    exact_checkpoint(fixture,world,"outward-paused-source");
    const auto cut=f::cut_future_road(world,id);const auto& actor=world.courier(id);check(actor.route_pending,"Real future route cut failed to mark actual pending route");
    const auto broken=inspect(world);const auto& blocked=watch(broken,owner);
    check(blocked.visit&&blocked.visit->route_pending&&!blocked.visit->route_usable&&!blocked.visit->eta_tick&&!blocked.visit->eta_remaining,
        "Unusable interrupted path retained a promised ETA");
    check(std::any_of(building(broken,target).incoming.begin(),building(broken,target).incoming.end(),[&](const auto& row){
        return row.courier_id==id&&!row.eta_tick&&!row.route_usable;}),"Route cut erased the real service obligation instead of its unusable ETA");
    h::f::buy(world,{sim::CommandType::PlaceRoad,cut});
    f::until(world,[&]{const auto& current=world.courier(id);return !current.route_pending&&current.phase==sim::CourierPhase::ToWarehouse;},
        "Repaired actual Inspector never drained its begun edge and resumed the outward route");
    const auto repaired=inspect(world);
    check(watch(repaired,owner).visit&&watch(repaired,owner).visit->dispatch_tick==dispatch,"Repair invented another Inspector dispatch");eta(world,*watch(repaired,owner).visit,id);
    f::until(world,[&]{return world.courier(id).phase==sim::CourierPhase::Returning;},"Actual Inspector never reached its selected paid target");
    const auto returning=inspect(world);check(watch(returning,owner).visit&&world.building_fire_protected(target)&&
        std::none_of(building(returning,target).incoming.begin(),building(returning,target).incoming.end(),[&](const auto& row){return row.courier_id==id;}),
        "Actual return was confused with incoming protection");eta(world,*watch(returning,owner).visit,id);
    f::until(world,[&]{return world.courier(id).phase==sim::CourierPhase::IdleAtWorkshop;},"Paused-source Inspector did not really settle");
    const auto settled=inspect(world);check(!watch(settled,owner).visit,"Idle channel retained a fictional active service visit");
    auto disconnected=fixture.world();const auto no_watch=f::build(disconnected,false);
    const auto isolated=f::purchase(disconnected,sim::CommandType::PlaceFireWatch,{118,113});f::through(disconnected,600);
    const auto no_road=inspect(disconnected);check(!watch(no_road,isolated).road_connected&&!watch(no_road,isolated).visit&&
        !watch(no_road,isolated).blocker.empty()&&!no_road.fire_warning.empty(),"Disconnected Watch claimed a usable visit or hid repair guidance");(void)no_watch;
}
void fire_arrival_vs_expiry() {
    f::Fixture fixture;source_policy(fixture);auto world=fixture.world();const auto scene=f::delayed_watch(world);
    const auto burning=inspect(world);check(burning.fire_burning>0&&building(burning,scene.homes.front()).burn_remaining==600,
        "Staggered paid control failed its genuine first fire");exact_checkpoint(fixture,world,"active-natural-fire");
    f::operate(world,scene.watches.front(),true);const auto id=f::earn_outward(world,scene);const auto target=world.courier(id).target;
    check(world.building_on_fire(target),"Actual late Inspector did not select a burning target");f::operate(world,scene.watches.front(),false);
    const auto outward=inspect(world);eta(world,*watch(outward,scene.watches.front()).visit,id);exact_checkpoint(fixture,world,"active-fire-outward");
    f::until(world,[&]{return world.courier(id).phase==sim::CourierPhase::Returning;},"Real late Inspector never physically arrived");
    const auto extinguished=inspect(world);const auto& row=building(extinguished,target);
    check(world.ticks()<2600&&!row.burning&&row.protected_now&&row.protection_remaining==2400&&
        world.building(target).fire_until_tick==world.ticks()&&std::any_of(world.original_production_state()->fire_protection->arrivals.begin(),
        world.original_production_state()->fire_protection->arrivals.end(),[&](const auto& event){return event.trip.courier_id==id&&event.trip.target==target&&event.tick==world.ticks()&&event.extinguished;}),
        "Natural expiry or dispatch was reported as an actual Inspector extinguishing arrival");exact_checkpoint(fixture,world,"real-extinguishing-return");
    auto watch_fire=fixture.world();const auto late=f::delayed_watch(watch_fire);f::through(watch_fire,2500);
    const auto on_fire=inspect(watch_fire);check(watch(on_fire,late.watches.front()).burning&&!watch(on_fire,late.watches.front()).visit&&
        !watch(on_fire,late.watches.front()).blocker.empty(),"Actually burning paused Watch was presented as ready protection");
}
void historical_and_purity() {
    h::a::Fixture prior;auto old=prior.world();const auto original=sim::inspect_city_start(old);
    check(!original.original_bootstrap&&original.fire_buildings.empty()&&original.fire_watches.empty()&&original.fire_warning.empty(),
        "Rule42 fire/bootstrap presentation leaked into historical41");
    sim::World classic(32,32,std::vector<std::uint8_t>(32U*32U,1),sim::RulesProfile::CityV11,3);
    const auto legacy=sim::inspect_city_start(classic);check(legacy.applicable&&!legacy.original_bootstrap&&legacy.fire_buildings.empty()&&
        legacy.fire_watches.empty()&&legacy.fire_warning.empty()&&!legacy.missing_supply_buildings.empty(),"Historical classic start guidance changed generation or lost supply facts");
    f::Fixture fixture;source_policy(fixture);auto world=fixture.world();const auto scene=f::build(world);pause_other_watches(world,scene);(void)f::earn_outward(world,scene);
    const auto before=world.snapshot();const auto routes=world.route_refresh_count();openemperor::performance::set_enabled(true);openemperor::performance::reset();
    for(unsigned n=0;n<100;++n){const auto value=sim::inspect_city_start(world);check(value.original_bootstrap&&value.tick==world.ticks(),"Read-only guidance cache changed its completed clock");}
    for(const auto counter:{openemperor::performance::Counter::WorldCopies,openemperor::performance::Counter::WorldRestores,
        openemperor::performance::Counter::WorldExecutes,openemperor::performance::Counter::BfsCalls,openemperor::performance::Counter::RouteRefreshes,
        openemperor::performance::Counter::SimulationTicks,openemperor::performance::Counter::FileReads,openemperor::performance::Counter::FileWrites,
        openemperor::performance::Counter::AssetDecodes,openemperor::performance::Counter::TextureUploads})
        check(openemperor::performance::counter(counter)==0,"Pure guidance performed World/navigation/file/asset work");
    openemperor::performance::set_enabled(false);check(world.snapshot()==before&&world.route_refresh_count()==routes,"Pure guidance mutated paid authority or routes");
}
} // namespace
int main(int argc,char** argv){try{
    if(argc!=3||std::string_view(argv[1])!="--case")throw std::invalid_argument("Use --case risk-boundaries|watch-controls-and-trips|fire-arrival-vs-expiry|historical-and-purity");
    const std::string_view name=argv[2];if(name=="risk-boundaries")risk_boundaries();else if(name=="watch-controls-and-trips")watch_controls_and_trips();
    else if(name=="fire-arrival-vs-expiry")fire_arrival_vs_expiry();else if(name=="historical-and-purity")historical_and_purity();else throw std::invalid_argument("Unknown fire guidance case");
    std::cout<<"Actual paid fire guidance "<<name<<" passed\n";return 0;
}catch(const std::exception& error){openemperor::performance::set_enabled(false);std::cerr<<error.what()<<'\n';return 1;}}
