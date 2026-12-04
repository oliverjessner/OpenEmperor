#include "HempReconfigurationFixture.h"
#include "IrrigationProductivityFixture.h"
#include <iostream>
#include <string_view>

namespace {
namespace t=oe_hemp_reconfiguration_fixture;
namespace sim=t::sim;
using t::check;
template<class Mutate>void reject(const t::Fixture& fixture,const sim::World& world,Mutate mutate) {
    const auto before=world.snapshot();auto hostile=before;mutate(hostile);bool refused=false;
    try{(void)fixture.restore(hostile);}catch(const std::invalid_argument&){refused=true;}
    check(refused&&world.snapshot()==before,"Hostile Hemp epoch restore was admitted or changed the live World");
}
void restored_ticks(const t::Fixture& fixture,sim::World& world,int count) {
    auto other=fixture.restore(world.snapshot());
    for(int n=0;n<count;++n){world.tick();other.tick();check(world.snapshot()==other.snapshot(),"Exact Hemp restored continuation changed authority");}t::valid(world);
}
sim::Command field_at(sim::BuildingId farm,sim::Cell cell){sim::Command command{sim::CommandType::PlaceOriginalHempField,cell};command.building_id=farm;return command;}
std::int32_t hemp_stock(const sim::World& world,sim::BuildingId id) {
    for(const auto& row:world.original_goods_state()->stocks)if(row.building_id==id)
        return row.amounts[static_cast<std::size_t>(openemperor::original::Goods::Hemp)];
    throw std::runtime_error("Actual paid Hemp stock owner lost its sole Goods ledger row");
}
void empty_and_lifetime() {
    t::Fixture fixture;auto world=fixture.world();check(world.hemp_reconfiguration_state()->epochs.empty(),"Fresh42 invented a Field binding");
    const auto farm=t::purchase(world,sim::CommandType::PlaceOriginalHempFarm,{90,110});
    auto command=field_at(farm,{92,110});t::f::buy(world,command);const auto first=*world.building_owner_at(command.cell);
    const auto inspect=[&](std::size_t lifetime,bool capacity){const auto before=world.snapshot();
        const auto info=world.inspect_agriculture_placement(command);
        const auto parent=std::find_if(info.parents.begin(),info.parents.begin()+info.parent_count,[&](const auto& p){return p.id==farm;});
        check(world.snapshot()==before&&info.lifetime_children==lifetime&&info.global_children_limit==2&&parent!=info.parents.begin()+info.parent_count&&
            parent->lifetime_children==lifetime&&parent->active_children==0&&parent->has_capacity==capacity&&
            info.validation.accepted==capacity,"Closed Hemp Field query confused active capacity with its counted lifetime");};
    t::remove(world,first);inspect(1,true);const auto first_end=*world.hemp_reconfiguration_state()->epochs.front().end;
    check(first_end==sim::HempEpochCounters{},"Unused Field removal invented or reset productive counters");
    const auto funds=world.treasury();const auto paid=world.construction_cost(command.type);t::f::buy(world,command);
    const auto second=*world.building_owner_at(command.cell);check(second>first&&world.treasury()==funds-paid&&world.ticks()==0,
        "Replacement reused an identity, refunded cost or advanced the clock");
    check(world.hemp_reconfiguration_state()->epochs.back().start==first_end&&
        world.hemp_reconfiguration_state()->epochs.back().binding_sequence>*world.agriculture_reconfiguration_state()->entries.front().removed_sequence,
        "Same-tick replacement lost its actual paid binding sequence");
    t::remove(world,second);inspect(2,false);t::refused(world,command,"Third lifetime Hemp Field was admitted after both real closures");
    t::remove(world,farm);const auto replacement=t::purchase(world,sim::CommandType::PlaceOriginalHempFarm,{90,110});
    check(replacement>second,"Second paid Farm reused its first retired identity");
    t::refused(world,field_at(replacement,{92,110}),"New Farm reset the shared two-Field lifetime bound");t::remove(world,replacement);
    t::refused(world,{sim::CommandType::PlaceOriginalHempFarm,{90,110}},"Third lifetime Farm was admitted after both closures");
    restored_ticks(fixture,world,100);
}
struct SmallScene {sim::BuildingId farm{},field{},warehouse{},watch{};sim::CourierId grower{},cart{};};
SmallScene small_scene(sim::World& world,bool with_hemp=true) {
    for(int x=89;x<=123;++x)t::f::buy(world,{sim::CommandType::PlaceRoad,{x,109}});
    t::purchase(world,sim::CommandType::PlaceHousehold,{90,110});t::purchase(world,sim::CommandType::PlaceHousehold,{93,110});
    t::purchase(world,sim::CommandType::PlaceOriginalWaterWell,{96,110});
    t::purchase(world,sim::CommandType::PlaceOriginalAncestorShrine,{99,110});
    SmallScene scene;scene.watch=t::purchase(world,sim::CommandType::PlaceFireWatch,{102,110});
    scene.warehouse=t::purchase(world,sim::CommandType::PlaceWarehouse,{105,110});
    if(with_hemp) {
        scene.farm=t::purchase(world,sim::CommandType::PlaceOriginalHempFarm,{108,110});
        t::f::buy(world,field_at(scene.farm,{110,110}));scene.field=*world.building_owner_at({110,110});
        scene.grower=t::a::channel(world,scene.farm,sim::CourierRole::OriginalSeasonalHempGrower);
        scene.cart=t::a::channel(world,scene.farm,sim::CourierRole::OriginalHempToWarehouse);
    }
    t::valid(world);return scene;
}
void partial_and_ready_drain() {
    for(const bool ready:{false,true}) {
        t::Fixture fixture;auto world=fixture.world();const auto scene=small_scene(world);
        t::until(world,[&]{return world.building(scene.farm).progress==(ready?79:20);},"Hemp never earned the actual partial readiness boundary");
        if(ready) {
            world.tick();const auto& cycle=t::hemp(world,scene.farm);
            check(world.building(scene.farm).progress==80&&cycle.latest_trip&&!cycle.latest_trip->picked_tick,
                "Ready Hemp control skipped actual work or its ordinary outward dispatch");
        }
        const auto initial=*world.hemp_field_epoch_view(scene.field);t::drain(world,scene.field);
        t::refused(world,sim::demolish_building(scene.field),"Partial/ready Hemp was erased without actual settlement");
        bool dispatched=false;
        t::until(world,[&]{const auto& cycle=t::hemp(world,scene.farm);if(cycle.latest_trip&&
                (ready?cycle.latest_trip->dispatched_tick==initial.through_tick:cycle.latest_trip->dispatched_tick>initial.through_tick))dispatched=true;
            return world.demolition_status(scene.field).allowed;},"Hemp Drain failed to finish its earned cycle and real return");
        check(dispatched&&t::origin(world,scene.farm).harvested==1,"Drain lost its required real settlement dispatch and receipt");
        const auto after=*world.hemp_field_epoch_view(scene.field);
        check(after.counters.productive_ticks-initial.counters.productive_ticks<=80-initial.progress,
            "Draining Hemp started extra work beyond its already earned cycle");
        t::remove(world,scene.field);restored_ticks(fixture,world,80);
    }
}
void loaded_grower_return() {
    t::Fixture fixture;auto world=fixture.world();const auto scene=small_scene(world);
    t::until(world,[&]{return world.seasonal_hemp_grower_cargo(scene.grower)==1;},"No genuine loaded Hemp Grower");
    const auto loaded=world.snapshot();const auto trip=*t::hemp(world,scene.farm).latest_trip;
    t::drain(world,scene.field);t::operate(world,scene.farm,false);
    t::f::buy(world,{sim::CommandType::RemoveRoad,{108,109}});t::f::buy(world,{sim::CommandType::RemoveRoad,{109,109}});
    check(world.building_entrances(scene.farm).empty()&&world.seasonal_hemp_grower_cargo(scene.grower)==1,
        "Road cut or Source pause discarded actual loaded Hemp cargo");
    t::until(world,[&]{return t::hemp(world,scene.farm).latest_trip->returned_tick.has_value();},"Paused roadless Source failed its genuine loaded return");
    check(t::origin(world,scene.farm).harvested==1&&t::hemp(world,scene.farm).last_receipt->grower_id==trip.grower_id,
        "Actual loaded return lost or duplicated the sole Hemp receipt");
    t::remove(world,scene.field);restored_ticks(fixture,world,32);
    auto staffing=fixture.restore(loaded);t::drain(staffing,scene.field);
    t::f::buy(staffing,sim::set_building_workforce_priority(scene.farm,sim::WorkforcePriority::Low));
    const auto extra_farm=t::purchase(staffing,sim::CommandType::PlaceOriginalHempFarm,{114,110});
    const auto extra_mill=t::purchase(staffing,sim::CommandType::PlaceOriginalMill,{117,110});
    for(const auto id:{extra_farm,extra_mill})t::f::buy(staffing,sim::set_building_workforce_priority(id,sim::WorkforcePriority::High));
    staffing.tick();check(staffing.workers_assigned(scene.farm)<staffing.workforce_required(scene.farm),"Paid High-priority jobs did not create an actual Hemp staff shortage");
    t::until(staffing,[&]{return t::hemp(staffing,scene.farm).latest_trip->returned_tick.has_value();},"Actual staff loss discarded a loaded Hemp return");
    check(t::origin(staffing,scene.farm).harvested==1,"Unstaffed loaded return failed its single real source credit");t::valid(staffing);
    // Align only real paid placement, growth and ordinary clock passage. The
    // new Farm's unprotected first ignition is 995+100*20=2995; no fire timer,
    // actor position, resident or quantity is modified by this test.
    auto fire=fixture.world();auto burning=small_scene(fire,false);t::operate(fire,burning.watch,false);t::ticks(fire,995);
    burning.farm=t::purchase(fire,sim::CommandType::PlaceOriginalHempFarm,{108,110});
    t::f::buy(fire,field_at(burning.farm,{110,110}));burning.field=*fire.building_owner_at({110,110});
    burning.grower=t::a::channel(fire,burning.farm,sim::CourierRole::OriginalSeasonalHempGrower);
    t::f::buy(fire,sim::set_building_workforce_priority(burning.farm,sim::WorkforcePriority::High));
    t::until(fire,[&]{return fire.building(burning.farm).progress==79;},"Natural-fire control failed to earn its genuine 79 growth ticks");
    check(fire.ticks()<2987&&!t::hemp(fire,burning.farm).latest_trip,"Natural-fire control missed its ordinary pre-ignition growth horizon");
    t::operate(fire,burning.farm,false);t::ticks(fire,static_cast<int>(2987-fire.ticks()));t::operate(fire,burning.farm,true);fire.tick();
    check(fire.ticks()==2988&&fire.building(burning.farm).progress==80&&t::hemp(fire,burning.farm).latest_trip&&
        t::hemp(fire,burning.farm).latest_trip->dispatched_tick==2988,"Natural-fire control did not dispatch from its actual ready tick");
    t::drain(fire,burning.field);t::drain(fire,burning.farm);t::ticks(fire,7);
    check(fire.ticks()==2995&&fire.building_on_fire(burning.farm)&&fire.seasonal_hemp_grower_cargo(burning.grower)==1&&
        fire.courier(burning.grower).phase==sim::CourierPhase::Returning&&t::origin(fire,burning.farm).harvested==0,
        "Ordinary Source ignition did not overlap genuine loaded returning Hemp cargo");
    const auto fire_trip=*t::hemp(fire,burning.farm).latest_trip;
    t::refused(fire,sim::demolish_building(burning.farm),"Natural fire or physical loaded return permitted Source deletion");
    t::until(fire,[&]{return t::hemp(fire,burning.farm).latest_trip->returned_tick.has_value();},"Burning Source discarded its actual loaded return");
    check(fire.building_on_fire(burning.farm)&&t::origin(fire,burning.farm).harvested==1&&
        t::hemp(fire,burning.farm).last_receipt->grower_id==fire_trip.grower_id,"Burning Source failed its one actual receipt while retaining fire");
    check(fixture.restore(fire.snapshot()).snapshot()==fire.snapshot(),"Actual burning Source plus settled physical receipt failed exact restore");t::valid(fire);
}
void goods_and_source_settlement() {
    t::Fixture fixture;auto world=fixture.world();const auto scene=small_scene(world);
    t::refused(world,sim::begin_agriculture_drain(scene.farm),"Hemp Farm drained before its explicit live child Drain");
    t::until(world,[&]{return world.seasonal_hemp_grower_cargo(scene.grower)==1;},"No physical Hemp before Source Drain");
    t::drain(world,scene.field);t::drain(world,scene.farm);
    t::refused(world,sim::demolish_building(scene.farm),"Farm removal erased its live child or real actor");
    t::until(world,[&]{return world.demolition_status(scene.field).allowed;},"Hemp leaf did not physically settle");t::remove(world,scene.field);
    t::until(world,[&]{return world.original_courier_cargo(scene.cart)>0&&world.courier(scene.cart).edge_progress>0;},"Draining Hemp Farm did not physically evacuate its actual Goods");
    const auto courier=world.courier(scene.cart);check(!world.demolition_status(scene.farm).allowed,"Loaded Goods allowed premature source closure");
    check(courier.path_vertex+2<courier.path.size(),"Paid Goods fixture has no genuine future road for cut control");
    const auto cut=courier.path[courier.path_vertex+2];t::f::buy(world,{sim::CommandType::RemoveRoad,cut});
    check(world.original_courier_cargo(scene.cart)==1&&!world.demolition_status(scene.farm).allowed,"Goods road cut discarded a physical return or released the Source");
    t::f::buy(world,{sim::CommandType::PlaceRoad,cut});
    t::until(world,[&]{return world.demolition_status(scene.farm).allowed;},"Repaired Goods route did not genuinely settle source stock/channels");
    check(hemp_stock(world,scene.farm)==0&&
        hemp_stock(world,scene.warehouse)>0,"Farm Goods evacuation did not reach its real Warehouse");
    t::remove(world,scene.farm);const auto closed=world.hemp_reconfiguration_state()->epochs;
    restored_ticks(fixture,world,900);check(world.hemp_reconfiguration_state()->epochs==closed,"Closed Hemp epochs changed after later finance/service ticks");
    // There is no Market/Paper consumer in this independent paid scene, so
    // thirty-two genuinely delivered portions fill the sole recipient normally.
    auto full=fixture.world();const auto pressure=small_scene(full);
    t::until(full,[&]{return hemp_stock(full,pressure.warehouse)==sim::Rules::warehouse_capacity&&
        hemp_stock(full,pressure.farm)>0;},"Actual Warehouse never filled through real Hemp cart arrivals");
    t::drain(full,pressure.field);t::drain(full,pressure.farm);
    t::until(full,[&]{return full.demolition_status(pressure.field).allowed;},"Backpressured Field failed to settle its already earned cycle");t::remove(full,pressure.field);
    const auto held=hemp_stock(full,pressure.farm);
    check(held>0&&!full.demolition_status(pressure.farm).allowed,"Full actual recipient erased Source stock or permitted retirement");
    t::refused(full,sim::demolish_building(pressure.farm),"Full Warehouse permitted Source stock discard");t::ticks(full,300);
    check(hemp_stock(full,pressure.farm)==held&&
        hemp_stock(full,pressure.warehouse)==sim::Rules::warehouse_capacity,
        "Recipient backpressure lost physical Goods during Drain");
    const auto second_warehouse=t::purchase(full,sim::CommandType::PlaceWarehouse,{115,110});
    t::until(full,[&]{return full.demolition_status(pressure.farm).allowed;},"Real second paid recipient failed to evacuate blocked Hemp stock");
    check(hemp_stock(full,second_warehouse)==held,"Backpressured Goods did not arrive at the actual new Warehouse");
    t::remove(full,pressure.farm);restored_ticks(fixture,full,32);
}
void earned_rebinding_history() {
    t::Fixture fixture;auto world=fixture.world();const auto scene=t::earn_rebuilt_partial(world);
    const auto& epochs=world.hemp_reconfiguration_state()->epochs;check(epochs.size()==2&&epochs[0].end&&epochs[1].start==*epochs[0].end,
        "Real replacement failed exact retained counter adjacency");
    const auto old=*world.hemp_field_epoch_view(scene.field1),current=*world.hemp_field_epoch_view(scene.field2);
    check(old.closed&&old.counters.returned==1&&current.counters.productive_ticks>0&&current.counters.productive_ticks<80&&
        current.counters.returned==0&&current.progress==static_cast<std::uint32_t>(world.building(scene.farm).progress),"Replacement borrowed old work or returned Goods");
    reject(fixture,world,[](auto& s){s.hemp_reconfiguration->epochs.erase(s.hemp_reconfiguration->epochs.begin());});
    reject(fixture,world,[](auto& s){s.hemp_reconfiguration->epochs[1].binding_sequence=*s.agriculture_reconfiguration->entries.front().removed_sequence;});
    reject(fixture,world,[](auto& s){++s.hemp_reconfiguration->epochs[1].start.productive_ticks;});
    reject(fixture,world,[&](auto& s){s.seasonal_agriculture->hemp_farms.front().latest_trip->field_id=scene.field2;});
    reject(fixture,world,[&](auto& s){s.seasonal_agriculture->hemp_farms.front().last_receipt->field_id=scene.field2;});
    reject(fixture,world,[](auto& s){s.agriculture_reconfiguration->entries.front().removed_tick.reset();});
    reject(fixture,world,[](auto& s){s.agriculture_reconfiguration->entries.front().removed_sequence.reset();});
    auto restored=fixture.restore(world.snapshot());check(restored.snapshot()==world.snapshot(),"Actual old-trip/receipt plus new partial Field was rejected");
    t::earn_replacement_trip(world,scene);check(t::hemp(world,scene.farm).last_receipt->field_id==scene.field1,"New trip replaced its old actual receipt before source return");
    restored_ticks(fixture,world,12);
}
void inspector_obligations() {
    t::Fixture fixture;auto world=fixture.world();const auto scene=small_scene(world);t::remove(world,scene.field);
    sim::CourierId inspector{};
    t::until(world,[&]{for(const auto& c:world.couriers()){
        if(c.role==sim::CourierRole::FireInspector&&c.target==scene.farm&&
            c.phase==sim::CourierPhase::ToWarehouse&&c.edge_progress){inspector=c.id;return true;}
        }return false;},
        "No actual empty outward Fire Inspector visited the unused Hemp Farm");
    const auto assert_obligation=[&](sim::CourierPhase phase){const auto before=world.snapshot();const auto status=world.demolition_status(scene.farm);
        const auto row=std::find_if(status.obligations.begin(),status.obligations.end(),[&](const auto& o){return o.courier_id==inspector;});
        check(world.snapshot()==before&&status.removal_supported&&!status.allowed&&row!=status.obligations.end()&&
            row->role==sim::CourierRole::FireInspector&&row->phase==phase&&row->owner==scene.watch&&row->retained_target==scene.farm&&
            row->incoming&&!row->owned&&row->cargo==0&&row->reserved==0,
            "Empty Inspector service obligation was hidden, invented payload or changed World authority");
        t::refused(world,sim::demolish_building(scene.farm),"Empty active Inspector released its real retained target");};
    assert_obligation(sim::CourierPhase::ToWarehouse);
    check(!world.demolition_status(scene.watch).removal_supported,"Temporary Inspector service widened Watch retirement support");
    t::drain(world,scene.farm);
    t::until(world,[&]{return world.courier(inspector).phase==sim::CourierPhase::Returning;},"Actual Inspector never arrived and began its empty return");
    assert_obligation(sim::CourierPhase::Returning);t::operate(world,scene.watch,false);
    t::until(world,[&]{return world.courier(inspector).phase==sim::CourierPhase::IdleAtWorkshop;},"Empty returning Inspector failed to settle at its real Watch");
    const auto retained=world.courier(inspector).target;const auto cursor=world.courier(inspector).last_dispatched_target;
    check(retained==scene.farm&&cursor==scene.farm&&std::any_of(world.original_production_state()->fire_protection->arrivals.begin(),
        world.original_production_state()->fire_protection->arrivals.end(),[&](const auto& a){return a.trip.courier_id==inspector&&a.trip.target==scene.farm;}),
        "Idle control lacks the actual retained service identity and real arrival history");
    t::until(world,[&]{return world.building_on_fire(scene.farm);},"Paused real Watch never exposed the Farm's ordinary fire boundary");
    const auto burning=world.demolition_status(scene.farm);check(burning.removal_supported&&!burning.allowed&&burning.blocker==sim::DemolitionBlocker::OnFire,
        "Actual fire was confused with unsupported type or permitted premature closure");
    t::refused(world,sim::demolish_building(scene.farm),"Burning Farm was erased");
    t::until(world,[&]{return world.demolition_status(scene.farm).allowed;},"Expired real fire left an unused Farm permanently blocked");
    t::remove(world,scene.farm);check(world.courier(inspector).target==retained&&world.courier(inspector).last_dispatched_target==cursor,
        "Source retirement cleared valid idle historical Inspector references");restored_ticks(fixture,world,900);
}
void irrigated_local_epochs() {
    namespace water=oe_irrigation_productivity_fixture;
    t::Fixture fixture;
    for(const auto cell:openemperor::original::pump_geometry(water::pump_origin,0).water)
        fixture.raw.at(std::size_t(cell.y)*228U+std::size_t(cell.x))=4U;
    fixture.rebind_source();auto world=fixture.world();const auto scene=small_scene(world);
    const auto pump=oe_irrigation_fixture::pump(world,water::pump_origin);
    // Both branches cross the y109 paid road perpendicularly. The Field is
    // supplied only through its actual five-cell perimeter, not source radius.
    for(int y=93;y<=109;++y)t::f::buy(world,{sim::CommandType::PlaceRoad,{87,y}});
    t::f::buy(world,{sim::CommandType::PlaceRoad,{88,109}});
    std::vector<sim::Cell> ditches;for(int x=85;x<=110;++x)ditches.push_back({x,94});
    for(int y=95;y<=109;++y)ditches.push_back({110,y});
    const auto batch=world.execute_irrigation_batch(ditches);check(batch.accepted&&batch.changed&&ditches.size()>=21,"Actual paid wet Hemp network refused: "+batch.reason);
    t::until(world,[&]{return world.irrigation_productivity_status(scene.field).water_available&&water::work(world,scene.field).bonus_work>0;},
        "Real phase27 supply never earned a Hemp irrigation bonus");
    t::until(world,[&]{return world.seasonal_hemp_grower_cargo(scene.grower)==1;},"Wet Hemp never earned a physical picked return");
    t::drain(world,scene.field);t::until(world,[&]{return world.demolition_status(scene.field).allowed;},"Wet first Field did not settle physically");
    t::remove(world,scene.field);const auto first=*world.hemp_field_epoch_view(scene.field);const auto old_water=water::work(world,scene.field);
    check(first.closed&&old_water.bonus_work>0&&first.counters.returned==1,"Closed wet Field lost earned bonus or actual receipt");
    const auto command=field_at(scene.farm,{110,110});t::f::buy(world,command);const auto second=*world.building_owner_at(command.cell);
    t::until(world,[&]{return world.building(scene.farm).progress>0&&world.building(scene.farm).progress<80;},"Wet replacement never earned local partial work");
    const auto local=*world.hemp_field_epoch_view(second);const auto& own_water=water::work(world,second);
    check(local.counters.picked==0&&local.counters.returned==0&&local.counters.productive_ticks+own_water.bonus_work-local.counters.wasted_work==local.progress&&
        water::work(world,scene.field)==old_water&&t::hemp(world,scene.farm).last_receipt->field_id==scene.field,
        "Replacement borrowed old Field's water/work/receipt or rewrote closed wet counters");
    reject(fixture,world,[&](auto& s){for(auto& row:s.irrigation_productivity->work)if(row.building_id==second)row=sim::IrrigationProductivityWork{second,old_water.wet_work_ticks,old_water.bonus_work,old_water.clipped_bonus};});
    reject(fixture,world,[&](auto& s){s.seasonal_agriculture->hemp_farms.front().last_receipt->field_id=second;});
    check(world.building(pump).placed,"Water proof lost its actual paid Pump");restored_ticks(fixture,world,100);
}
void shop_same_tick_boundary() {
    t::Fixture fixture;auto world=fixture.world();
    const auto first_market=t::purchase(world,sim::CommandType::PlaceMarket,{100,110});
    const auto second_market=t::purchase(world,sim::CommandType::PlaceMarket,{103,110});
    const auto first=t::purchase(world,sim::CommandType::PlaceOriginalFoodShop,{98,109});
    const auto second=t::purchase(world,sim::CommandType::PlaceOriginalFoodShop,{101,110});
    check(world.food_processing_state()->shops[0].market_id==first_market&&world.food_processing_state()->shops[1].market_id==second_market&&world.ticks()==0,
        "Paid Shop witness fixture did not bind each actual sole unbound Market");
    t::drain(world,first);const auto blocked=world.demolition_status(first);
    check(!blocked.allowed&&blocked.blocker==sim::DemolitionBlocker::HistoricalReference,"Rule42 lost the conservative same-tick dependent Shop horizon");
    t::refused(world,sim::demolish_building(first),"Same-tick closure erased a later Shop's actual active-parent placement witness");
    world.tick();t::remove(world,first);check(world.building(second).placed&&fixture.restore(world.snapshot()).snapshot()==world.snapshot(),
        "Strict later-tick Shop closure changed historical binding or failed exact restore");t::valid(world);
}
void historical_boundaries() {
    t::a::Fixture old_fixture;auto old=old_fixture.world();
    const auto farm=t::purchase(old,sim::CommandType::PlaceOriginalHempFarm,{90,110});const auto command=field_at(farm,{92,110});t::f::buy(old,command);
    const auto field=*old.building_owner_at(command.cell);const auto before=old.snapshot();
    check(!old.hemp_reconfiguration_enabled()&&!old.hemp_reconfiguration_state()&&!old.demolition_status(farm).removal_supported&&
        !old.demolition_status(field).removal_supported,"Historical41 acquired new Hemp removal authority");
    t::refused(old,sim::begin_agriculture_drain(field),"Historical41 admitted new Hemp Field Drain");
    t::refused(old,sim::demolish_building(field),"Historical41 admitted new Hemp Field retirement");
    check(old.snapshot()==before&&old_fixture.restore(before).snapshot()==before,"Historical Hemp refusal changed literal authority");
    auto hostile=before;hostile.hemp_reconfiguration=sim::HempReconfigurationState{};bool refused=false;
    try{(void)old_fixture.restore(hostile);}catch(const std::invalid_argument&){refused=true;}check(refused,"Historical41 accepted foreign Hemp epoch authority");
    t::Fixture fixture;auto current=fixture.world();
    reject(fixture,current,[](auto& s){s.hemp_reconfiguration.reset();});
    reject(fixture,current,[](auto& s){s.rule_version=43;});
    refused=false;try{(void)sim::World::restore_advanced_food_logistics(current.snapshot(),fixture.policy,fixture.model,fixture.terrain,fixture.boundary);}
    catch(const std::invalid_argument&){refused=true;}check(refused,"Rule41 restore silently accepted successor42");
    refused=false;try{(void)sim::World::create_hemp_reconfiguration(fixture.policy,fixture.model,fixture.terrain,{});}
    catch(const std::invalid_argument&){refused=true;}check(refused,"Rule42 created a source-unbound boundary context");
    check(fixture.restore(current.snapshot()).snapshot()==current.snapshot(),"Exact empty42 failed its own canonical restore");t::valid(current);
}
} // namespace

int main(int argc,char** argv) {
    struct Case {std::string_view name;void(*run)();};
    constexpr Case cases[]{{"empty-and-lifetime",empty_and_lifetime},{"partial-and-ready-drain",partial_and_ready_drain},
        {"loaded-grower-return",loaded_grower_return},{"goods-and-source-settlement",goods_and_source_settlement},
        {"inspector-obligations",inspector_obligations},{"earned-rebinding-history",earned_rebinding_history},
        {"irrigated-local-epochs",irrigated_local_epochs},{"shop-same-tick-boundary",shop_same_tick_boundary},
        {"historical-boundaries",historical_boundaries}};
    try {
        if(argc==3&&std::string_view(argv[1])=="--case") {
            for(const auto& test:cases)if(test.name==argv[2]){test.run();std::cout<<"Hemp reconfiguration "<<test.name<<" passed\n";return 0;}
            throw std::invalid_argument("Unknown Hemp reconfiguration World case");
        }
        if(argc!=1)throw std::invalid_argument("Use --case NAME or no arguments");
        for(const auto& test:cases){test.run();}std::cout<<"Hemp reconfiguration World cases passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"Hemp reconfiguration World failure: "<<e.what()<<'\n';return 1;}
}
