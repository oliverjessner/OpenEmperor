#include "AgricultureReconfigurationFixture.h"
#include "AdvancedFoodLogisticsFixture.h"
#include "app/AgricultureVisualState.h"
#include "core/PerformanceDiagnostics.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {
namespace t=oe_agriculture_reconfiguration_fixture;
namespace a=oe_advanced_food_logistics_fixture;
namespace sim=t::sim;
namespace visual=openemperor::agriculture_visual;
namespace perf=openemperor::performance;
using t::check;

const visual::State& state(const visual::Cache& cache,sim::BuildingId id) {
    const auto* row=cache.find(id);check(row!=nullptr,"A live paid agriculture body lost its cached visual state");return *row;
}
std::vector<std::pair<sim::BuildingId,int>> staffing(const sim::World& world) {
    std::vector<std::pair<sim::BuildingId,int>> result;
    for(const auto& body:world.buildings())if(body.placed)result.emplace_back(body.id,world.workers_assigned(body.id));
    return result;
}
void no_forbidden_work() {
    for(std::size_t i=0;i<static_cast<std::size_t>(perf::Counter::Count);++i)
        check(perf::counter(static_cast<perf::Counter>(i))==0,"Agriculture visual preparation/lookup performed forbidden resource, World or route work");
}
void pure(const sim::World& world) {
    const auto before=world.snapshot();const auto routes=world.route_refresh_count();const auto workers=staffing(world);const auto expected=visual::prepare(world);
    perf::set_enabled(true);perf::reset();const auto prepared=visual::prepare(world,workers);
    check(prepared==expected,"Current cached staffing changed actual World visual observations");
    for(unsigned sample=0;sample<8;++sample)
        check(visual::prepare(world,workers)==prepared,"Repeated preparation changed the same paid World visual epoch");
    std::uint64_t observed=0;
    for(unsigned sample=0;sample<3000;++sample)for(std::size_t i=0;i<prepared.count;++i) {
        const auto* row=prepared.find(prepared.rows[i].id);check(row==&prepared.rows[i],"Bounded typed visual lookup selected another paid identity");
        observed+=static_cast<unsigned>(row->id)+row->progress;
        check(visual::phase_name(row->phase)[0]!='\0',"A supported visual phase has no label");
    }
    check(!prepared.count||observed>0,"Cached observation loop was empty");no_forbidden_work();perf::set_enabled(false);
    check(world.snapshot()==before&&world.route_refresh_count()==routes,"Read-only agriculture visuals mutated actual paid authority or refreshed routes");
}
template<class Fixture>void exact_restore(const Fixture& fixture,const sim::World& world) {
    const auto expected=visual::prepare(world);const auto restored=fixture.restore(world.snapshot());
    check(restored.snapshot()==world.snapshot()&&visual::prepare(restored)==expected,
        "Visual state depends on a previous frame, wall clock or unsaved stage instead of the current restored World");
}

bool blocker(const visual::State& row,const char* reason) {
    return std::find(row.blockers.begin(),row.blockers.end(),reason)!=row.blockers.end();
}

void current_reconfiguration_lineage_has_paid_visuals_without_widening_history() {
    a::Fixture fixture;constexpr std::array<std::size_t,1> crops{0};
    const auto examine=[&](sim::World world,bool supported) {
        const auto city=t::q::build(world,crops);const auto before=world.snapshot();const auto cache=visual::prepare(world);
        check(cache.tick==world.ticks()&&cache.sequence==world.command_sequence()&&world.snapshot()==before,
            "Visual lineage selection advanced or changed its paid World");
        if(supported) {
            check(world.agriculture_reconfiguration_enabled()&&cache.find(city.farm)&&cache.find(city.fields.front()),
                "An explicit reconfiguration successor lost actual paid Farm/Field visuals");
            const auto& row=state(cache,city.fields.front());
            check(row.source==city.farm&&row.progress==0&&!row.worker&&!row.cargo&&
                row.road_connected==!world.building_entrances(city.farm).empty(),
                "Current visual lineage inferred work, cargo or road access instead of observing its source");
        } else check(!world.agriculture_reconfiguration_enabled()&&cache.count==0,
            "Rule35 or an older non-reconfiguration contract acquired successor visuals");
        pure(world);
    };
    examine(sim::World::create_original_agriculture(fixture.policy,fixture.model,fixture.terrain),false);
    examine(sim::World::create_food_warehouses(fixture.policy,fixture.model,fixture.terrain),false);
    examine(sim::World::create_agriculture_reconfiguration(fixture.policy,fixture.model,fixture.terrain),true);
    examine(sim::World::create_irrigated_harvest(fixture.policy,fixture.model,fixture.terrain),true);
    examine(sim::World::create_quality_aware_food_dispatch(fixture.policy,fixture.model,fixture.terrain),true);
    examine(sim::World::create_complete_agriculture_reconfiguration(fixture.policy,fixture.model,fixture.terrain),true);
    examine(sim::World::create_salt_spices_meals(fixture.policy,fixture.model,fixture.terrain,fixture.boundary),true);
    examine(fixture.world(),true);
}

void rule41_missing_field_staff_season_and_real_crop_receipt_are_distinct() {
    a::Fixture fixture;auto world=fixture.world();
    // The independently established Rice window opens at slot5, Millet at6.
    // Let an empty World reach Rice's opening; no injected people/work/date.
    a::ticks(world,5*816);
    const auto city=t::q::build(world,std::span<const std::size_t>{});
    auto cache=visual::prepare(world);const auto& missing=state(cache,city.farm);
    check(!world.total_population()&&missing.workers==0&&missing.required_workers==world.workforce_required(city.farm)&&
        missing.required_workers>0&&!missing.staffed&&!missing.working&&missing.blocked&&missing.road_connected&&
        blocker(missing,"Full actual source staffing required")&&blocker(missing,"No active paid Field bound to this Farm")&&
        missing.reason=="Full actual source staffing required",
        "A real empty Farm concealed missing Field or zero staff behind an invented sole cause");
    a::operate(world,city.farm,false);
    std::vector<sim::Cell> entrances;
    for(const auto& entrance:world.building_entrances(city.farm))
        if(std::find(entrances.begin(),entrances.end(),entrance.road_cell)==entrances.end())entrances.push_back(entrance.road_cell);
    check(!entrances.empty(),"Disconnected-Farm regression requires actual existing paid Road entrances");
    for(const auto cell:entrances)t::f::buy(world,{sim::CommandType::RemoveRoad,cell});
    cache=visual::prepare(world);const auto& disconnected=state(cache,city.farm);
    check(!disconnected.operating&&!disconnected.road_connected&&world.building_entrances(city.farm).empty()&&
        blocker(disconnected,"Actual source or plot operation is paused")&&
        blocker(disconnected,"Full actual source staffing required")&&blocker(disconnected,"No paid source road access")&&
        blocker(disconnected,"No active paid Field bound to this Farm")&&
        disconnected.reason=="Actual source or plot operation is paused",
        "Paused unstaffed disconnected Farm concealed simultaneous actual blockers or fabricated road access");
    pure(world);
    for(const auto cell:entrances)t::f::buy(world,{sim::CommandType::PlaceRoad,cell});
    a::operate(world,city.farm,true);
    const auto rice=t::crop(world,city.farm,2,{93,110});const auto millet=t::crop(world,city.farm,1,{93,111});
    cache=visual::prepare(world);const auto& unstaffed=state(cache,rice);const auto& resting=state(cache,millet);
    check(sim::seasonal_growing(openemperor::original::ModelBuilding::RiceField,world.ticks())&&
        !sim::seasonal_growing(openemperor::original::ModelBuilding::MilletField,world.ticks())&&
        unstaffed.workers==0&&!unstaffed.staffed&&!unstaffed.working&&unstaffed.blocked&&
        blocker(unstaffed,"Full actual source staffing required")&&!blocker(unstaffed,"Actual seasonal rest; no new growth work")&&
        resting.workers==0&&blocker(resting,"Full actual source staffing required")&&
        blocker(resting,"Actual seasonal rest; no new growth work")&&resting.reason=="Full actual source staffing required"&&
        !blocker(state(cache,city.farm),"No active paid Field bound to this Farm"),
        "Open Rice with zero staff or simultaneous Millet staffing/season blockers were misreported");
    pure(world);
    bool staffed_rest=false,field_work=false,harvest_work=false,loaded_return=false,owner_receipt=false;
    for(unsigned tick=0;tick<5000;++tick) {
        world.tick();cache=visual::prepare(world);
        const auto& row=state(cache,rice);const auto& farm=state(cache,city.farm);const auto& other=state(cache,millet);
        check(row.source==city.farm&&row.workers==world.workers_assigned(city.farm)&&
            row.road_connected==!world.building_entrances(city.farm).empty(),
            "Rule41 crop display lost its actual paid source/staff/road context");
        if(other.staffed&&!sim::seasonal_growing(openemperor::original::ModelBuilding::MilletField,world.ticks())) {
            check(other.workers==other.required_workers&&!other.working&&other.blocked&&
                blocker(other,"Actual seasonal rest; no new growth work")&&!blocker(other,"Full actual source staffing required"),
                "A fully staffed out-of-season Millet field invented a labor shortage or work");
            staffed_rest=true;
        }
        const auto& receipt=t::receipt(world,rice);const auto& season=t::i::s::field(world,rice);
        if(!receipt.returned&&row.working&&row.progress>0&&row.progress<80) {
            const auto& actor=t::worker(world,city.farm);
            check(actor.latest_trip&&actor.latest_trip->field_id==rice&&
                actor.latest_trip->phase==sim::PhysicalFoodGrowerPhase::Working&&row.worker==actor.courier_id&&
                !row.cargo&&!receipt.returned&&!season.harvest_progress,
                "Field work display substituted readiness, future cargo or a Farm receipt for a real at-field Grower");
            field_work=true;
        }
        if(row.phase==visual::Phase::Harvesting&&!receipt.returned) {
            check(field_work&&row.working&&row.progress==80&&row.harvest_progress==season.harvest_progress&&
                row.harvest_progress>0&&row.harvest_progress<row.harvest_target&&row.harvest_target==5&&!row.cargo&&
                !a::stock(world,city.farm).amounts[2],
                "Harvest work display granted picked cargo or source stock before actual harvest completion");
            harvest_work=true;
        }
        if(row.cargo&&!receipt.returned) {
            const auto& actor=t::worker(world,city.farm);
            check(field_work&&harvest_work&&actor.latest_trip&&actor.latest_trip->field_id==rice&&
                actor.latest_trip->phase==sim::PhysicalFoodGrowerPhase::Returning&&row.phase==visual::Phase::Picked&&
                row.returning&&row.cargo==1&&farm.cargo==row.cargo&&farm.returning&&!row.working&&
                !a::stock(world,city.farm).amounts[2]&&t::field(world,rice).harvested==1,
                "Loaded Rice return was confused with field work, another crop or already credited Farm stock");
            if(!loaded_return){exact_restore(fixture,world);pure(world);}loaded_return=true;
        }
        if(!owner_receipt&&receipt.returned) {
            const auto& stock=a::stock(world,city.farm);
            check(loaded_return&&receipt.returned==1&&!row.cargo&&!farm.cargo&&!row.worker&&
                stock.amounts[2]==1&&farm.output==std::accumulate(stock.amounts.begin(),stock.amounts.end(),0),
                "Actual first Farm receipt was hidden in Grower cargo or appeared before physical return");
            exact_restore(fixture,world);pure(world);owner_receipt=true;
        }
        if(staffed_rest&&field_work&&harvest_work&&loaded_return&&owner_receipt)break;
    }
    check(staffed_rest&&field_work&&harvest_work&&loaded_return&&owner_receipt,
        "Paid Rule41 visual sequence lacks staffed seasonal rest, real field/harvest work, loaded return or source receipt");
    a::valid(world);pure(world);
}

void rule41_four_paid_buildings_and_actual_finite_salt_observations() {
    a::Fixture fixture;auto world=fixture.world();const auto city=a::build(world,{},true);
    for(int y=110;y<=113;++y)t::f::buy(world,{sim::CommandType::PlaceRoad,{114,y}});
    const auto tent=a::purchase(world,sim::CommandType::PlaceOriginalHuntersTent,{114,114});
    const std::array ids{tent,city.mine,city.mill,city.shop};
    const auto inspect=[&] {
        const auto cache=visual::prepare(world);
        for(const auto id:ids) {
            const auto& body=world.building(id);const auto& row=state(cache,id);
            check(row.id==id&&row.source==id&&row.kind==body.kind&&row.cell==body.cell&&
                row.operating==body.operating_enabled&&row.burning==world.building_on_fire(id)&&
                row.workers==world.workers_assigned(id)&&row.required_workers==world.workforce_required(id)&&
                row.staffed==world.building_staffed(id)&&row.road_connected==!world.building_entrances(id).empty()&&
                !row.draining&&!row.reason.empty(),
                "Rule41 four-building state lost actual paid identity, staffing, road, operation or fire facts");
        }
        const auto actual=world.supplement_status(city.mine);const auto& mine=state(cache,city.mine);
        check(mine.target==80&&mine.progress==actual.mining_progress&&mine.output==actual.held[0]&&
            mine.incoming==actual.incoming[0]&&mine.return_reserved==actual.physical_cargo&&
            mine.cargo==0&&!mine.worker&&!mine.worker_lifetime&&!mine.returning,
            "Salt visual duplicated real cart cargo into Grower cargo or changed actual finite mining/stock observations");
        const bool mining=actual.blocker=="Actual staffed mining; Salt requires physical Mill arrival";
        check(mine.working==mining&&mine.phase==(mining?visual::Phase::Mining:visual::Phase::Waiting)&&
            (mining?!mine.blocked:mine.blocked&&blocker(mine,actual.blocker.c_str())),
            "Salt display fabricated productive work or concealed the actual World refusal");
        return cache;
    };
    const auto initial=inspect();
    check(!world.total_population()&&!state(initial,city.mine).staffed&&state(initial,city.mine).progress==0&&
        state(initial,city.mine).output==0&&state(initial,tent).cargo==0,
        "Paid four-building construction invented staff, mining, stock or a Hunter load");
    for(const auto id:ids) {
        a::operate(world,id,false);const auto cache=inspect();const auto& row=state(cache,id);
        check(!row.operating&&row.blocked&&!row.working&&blocker(row,"Actual source or plot operation is paused"),
            "Paused four-building state concealed operation or retained invented productive activity");
        a::operate(world,id,true);
    }
    const auto protected_mine=world.snapshot();const auto refused=world.execute(sim::begin_agriculture_drain(city.mine));
    check(!refused.accepted&&!refused.changed&&world.snapshot()==protected_mine&&!state(visual::prepare(world),city.mine).draining,
        "A protected Salt Mine acquired a fake drain state");
    pure(world);exact_restore(fixture,world);
    bool working=false,mined=false,cart=false;
    for(unsigned tick=0;tick<5000;++tick) {
        world.tick();const auto cache=inspect();const auto actual=world.supplement_status(city.mine);
        const auto& row=state(cache,city.mine);
        working=working||(row.working&&row.progress>0);mined=mined||actual.mined>0;
        if(actual.physical_cargo) {
            check(actual.mined>0&&row.cargo==0&&row.return_reserved==actual.physical_cargo,
                "Salt transport appeared before real mining or became a second visible owner inventory");cart=true;
        }
        if(working&&mined&&cart)break;
    }
    check(working&&mined&&cart,"Paid Salt visual test lacks actual staffed work, finite mining or a real Salt cart");
    const auto earned=world.supplement_status(city.mine);a::operate(world,city.mine,false);
    for(unsigned tick=0;tick<5;++tick){world.tick();const auto cache=inspect();
        check(!state(cache,city.mine).working&&world.supplement_status(city.mine).mined==earned.mined&&
            world.supplement_status(city.mine).mining_progress==earned.mining_progress,
            "Paused Salt display advanced actual mining while physical trips were allowed to continue");}
    exact_restore(fixture,world);pure(world);a::valid(world);
    auto historical=sim::World::create_salt_spices_meals(fixture.policy,fixture.model,fixture.terrain,fixture.boundary);
    const auto old=a::s::build(historical,true);const auto before=historical.snapshot();const auto cache=visual::prepare(historical);
    check(cache.find(old.mill)&&cache.find(old.shop)&&!cache.find(old.mine)&&historical.snapshot()==before,
        "Rule40 historical visuals acquired the Rule41-only Salt descriptor");pure(historical);
    // Rule41 inherits the real Rule39 owner drain. Exercise it on a separate
    // freshly paid, genuinely empty city, before any work or actor allocation.
    auto draining=fixture.world();const auto owners=a::build(draining);
    const auto empty_tent=a::purchase(draining,sim::CommandType::PlaceOriginalHuntersTent,{114,114});
    for(const auto id:std::array{empty_tent,owners.mill,owners.shop}) {
        t::f::buy(draining,sim::begin_agriculture_drain(id));const auto drained=visual::prepare(draining);
        check(draining.agriculture_draining(id)&&state(drained,id).draining&&draining.building(id).placed,
            "A real Rule41 owner drain was absent from its paid visual identity");
    }
    exact_restore(fixture,draining);pure(draining);a::valid(draining);
}

void exact_generation_identity_retirement_and_pure_cache() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,5> crops{0,1,2,3,4};const auto city=t::q::build(world,crops);
    const auto initial=visual::prepare(world);
    check(initial.tick==0&&initial.sequence==world.command_sequence()&&initial.count<=82,"Visual cache invented a clock or expanded the body budget");
    for(const auto id:city.fields) {
        const auto& row=state(initial,id);check(row.source==city.farm&&row.id==id&&row.kind==world.building(id).kind&&
            row.cell==world.building(id).cell&&row.phase==visual::Phase::Initial&&row.progress==0&&row.target==80&&
            !row.working&&!row.worker&&!row.cargo&&!row.wet,
            "Initial field state inferred growth/work/cargo from placement time or another Field");
    }
    check(initial.find(sim::BuildingId{})==nullptr&&initial.find(static_cast<sim::BuildingId>(UINT32_MAX))==nullptr,
        "Unknown ID borrowed another body's visual state");pure(world);
    const auto old=city.fields.front();const auto cell=world.building(old).cell;
    t::f::buy(world,sim::demolish_building(old));const auto replacement=t::crop(world,city.farm,4,cell);const auto rebuilt=visual::prepare(world);
    check(!rebuilt.find(old)&&replacement>old&&state(rebuilt,replacement).source==city.farm&&state(rebuilt,replacement).phase==visual::Phase::Initial,
        "Retired visual survived or a same-cell replacement inherited a closed crop phase");exact_restore(fixture,world);pure(world);t::valid(world);
    auto historical=sim::World::create_food_warehouses(fixture.policy,fixture.model,fixture.terrain);
    t::q::build(historical,std::span<const std::size_t>(crops.data(),1));const auto before=historical.snapshot();
    check(visual::prepare(historical).count==0&&historical.snapshot()==before,"Presentation-only work changed Rule35 historical visuals/authority");
}

void nine_real_crop_phases_and_exact_work_binding() {
    t::Fixture fixture;auto world=fixture.world();const auto city=t::i::build(world);
    const std::array<sim::BuildingId,9> ids{city.fields[0],city.fields[1],city.fields[2],city.fields[3],city.fields[4],
        city.hemp_field,city.materials.tea_plant,city.materials.lacquer_plant,city.materials.mulberry_plant};
    std::array<bool,9> growing{},ready{},picked{},regrowing{};bool harvesting=false,food_restore=false,material_restore=false;
    const auto initial=visual::prepare(world);for(const auto id:ids)check(state(initial,id).progress==0,"Paid cohort received initial growth");
    for(unsigned tick=0;tick<14000;++tick) {
        world.tick();const auto cache=visual::prepare(world);
        for(std::size_t i=0;i<ids.size();++i) {
            const auto& row=state(cache,ids[i]);
            const auto source=i<5?city.farms[i]:i==5?city.hemp_farm:i==6?city.materials.tea_source:
                i==7?city.materials.lacquer_source:city.materials.mulberry_source;
            check(row.source==source&&row.target==80&&row.progress<=80,"Visual growth lost its actual paid source or bounded work units");
            growing[i]=growing[i]||(row.progress>0&&row.progress<80);
            ready[i]=ready[i]||row.phase==visual::Phase::Ready||row.phase==visual::Phase::Harvesting;
            picked[i]=picked[i]||row.cargo>0;
            regrowing[i]=regrowing[i]||row.phase==visual::Phase::Regrowing;
            check(row.wet==world.irrigation_field_status(world.building(ids[i]).cell).water_available,
                "Water overlay came from proximity or a stale visual epoch");
            if(i<5) {
                const auto& season=t::i::s::field(world,ids[i]);
                check(row.progress==static_cast<unsigned>(world.agriculture_field_progress(ids[i])),"Another field's progress selected the current crop stage");
                if(row.phase==visual::Phase::Harvesting) {
                    check(row.progress==80&&row.harvest_progress==season.harvest_progress&&row.harvest_progress>0&&row.harvest_target==5,
                        "Ready growth was substituted for actual physical harvest work");harvesting=true;
                }
                if(row.cargo) {
                    const auto& actor=t::worker(world,source);check(actor.latest_trip&&actor.latest_trip->field_id==ids[i]&&
                        row.worker==actor.courier_id&&row.worker_lifetime==actor.latest_trip->grower_id.value&&
                        row.cargo==sim::physical_food_trip_cargo(*actor.latest_trip)&&row.returning&&row.phase==visual::Phase::Picked,
                        "Field overlay displayed a phantom/misbound physical Grower or Farm receipt");
                    if(!food_restore){exact_restore(fixture,world);food_restore=true;}
                }
            } else {
                check(!row.working,"Stationary material growth invented a physical tending/work animation");
                if(i>5)check(row.progress==t::p::plant(world,ids[i]).growth,"Material stage borrowed time or another plant's progress");
                else check(row.progress==static_cast<unsigned>(world.building(city.hemp_farm).progress),"Hemp visual borrowed Food work");
                if(row.cargo&&!material_restore){exact_restore(fixture,world);material_restore=true;}
            }
        }
        if(std::all_of(growing.begin(),growing.end(),[](bool value){return value;})&&
           std::all_of(ready.begin(),ready.end(),[](bool value){return value;})&&
           std::all_of(picked.begin(),picked.end(),[](bool value){return value;})&&
           std::all_of(regrowing.begin(),regrowing.end(),[](bool value){return value;}))break;
    }
    for(std::size_t i=0;i<ids.size();++i)check(growing[i]&&ready[i]&&picked[i]&&regrowing[i],
        "A supported crop never earned growing/ready/actual picked/regrowing display witnesses");
    check(harvesting&&food_restore&&material_restore,"Actual harvest work or loaded restore evidence was absent");
    pure(world);t::valid(world);
}

void drain_pause_and_loaded_return_never_reset_crop_state() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> crops{0};const auto city=t::q::build(world,crops);const auto field=city.fields.front();
    t::until(world,[&]{return world.agriculture_field_progress(field)>0&&world.agriculture_field_progress(field)<80;},"Visual control lacks real partial Food work");
    const auto earned=world.agriculture_field_progress(field);t::f::buy(world,sim::begin_agriculture_drain(field));t::operate(world,city.farm,false);
    auto cache=visual::prepare(world);check(state(cache,field).draining&&!state(cache,field).operating&&state(cache,field).blocked&&
        !state(cache,field).working&&state(cache,field).progress==static_cast<unsigned>(earned),"Paused/draining visual discarded earned work or continued an invented worker loop");
    t::ticks(world,12);check(state(visual::prepare(world),field).progress==static_cast<unsigned>(earned),"A paused display advanced the crop clock");
    t::operate(world,city.farm,true);
    t::until(world,[&]{return state(visual::prepare(world),field).cargo==1;},"Drain never physically harvested its retained crop");
    cache=visual::prepare(world);check(state(cache,field).draining&&state(cache,field).phase==visual::Phase::Picked&&state(cache,field).returning,
        "Loaded drain visual lost its actual return phase");exact_restore(fixture,world);
    t::operate(world,city.farm,false);const auto cargo=state(visual::prepare(world),field).cargo;
    check(cargo==1,"Pausing a loaded source erased actual crop cargo");
    t::until(world,[&]{return world.demolition_status(field).allowed;},"Actual return did not settle a drained visual crop");
    cache=visual::prepare(world);check(state(cache,field).cargo==0&&state(cache,field).progress==0&&state(cache,field).draining&&
        state(cache,field).blocked&&!state(cache,field).working&&t::receipt(world,field).returned>0,
        "Settled drain visual invented regrowth, unreturned stock or another worker");
    t::f::buy(world,sim::demolish_building(field));check(!visual::prepare(world).find(field),"Closed loaded crop remained visibly live");pure(world);t::valid(world);
}

void pump_uses_actual_supply_staff_fire_and_recovery() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> crops{0};const auto city=t::q::build(world,crops,false);
    const auto water=t::i::network(world);const auto field=city.fields.front();
    const auto same=[&] {
        const auto actual=world.irrigation_pump_status(water.pump);const auto cache=visual::prepare(world);const auto& row=state(cache,water.pump);
        check(row.staffed==actual.staffed&&row.workers==actual.assigned_workers&&row.operating==actual.operating&&
            row.burning==actual.burning&&row.wet==actual.supplying&&row.working==(actual.supplying&&!row.blocked)&&row.reason==actual.reason,
            "Pump visual reimplemented full-staff, intake, refill or supply policy");
        check(state(cache,field).wet==world.irrigation_field_status(world.building(field).cell).water_available,"Field wet overlay survived actual Pump loss");
    };
    same();check(!state(visual::prepare(world),water.pump).wet,"Fresh unstaffed Pump displayed free supply");
    t::until(world,[&]{return world.irrigation_field_status(world.building(field).cell).water_available;},"Actual paid Pump never supplied crop");same();
    t::operate(world,water.pump,false);same();check(!state(visual::prepare(world),water.pump).wet,"Paused Pump retained visual water");
    t::operate(world,water.pump,true);same();check(!state(visual::prepare(world),water.pump).wet,"Pump restart visually skipped actual refill phase");
    t::until(world,[&]{return world.irrigation_field_status(world.building(field).cell).water_available;},"Pump restart never physically refilled");same();
    t::until(world,[&]{return world.building_on_fire(water.pump);},"Unprotected Pump did not earn actual fire witness",5000);same();
    check(state(visual::prepare(world),water.pump).blocked&&!state(visual::prepare(world),water.pump).working,"Burning Pump displayed active supply/work");exact_restore(fixture,world);
    const auto watch=t::purchase(world,sim::CommandType::PlaceFireWatch,{89,105});
    t::until(world,[&]{
        for(const auto& arrival:world.original_production_state()->fire_protection->arrivals) {
            if(arrival.trip.owner==watch&&arrival.trip.target==water.pump&&arrival.extinguished)return true;
        }
        return false;
    },
        "Paid Inspector never physically restored real Pump fire",12000);
    same();check(!state(visual::prepare(world),water.pump).burning&&!state(visual::prepare(world),water.pump).wet,
        "Extinguish display granted water before actual phase27");
    t::until(world,[&]{return world.irrigation_field_status(world.building(field).cell).water_available;},"Extinguished Pump never earned actual refill");same();pure(world);t::valid(world);
}

void committed_processing_and_sole_food_storage_remain_observations() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> crops{0};const auto city=t::w::build(world,true,crops);
    t::f::buy(world,sim::set_mill_recipe(city.mill,1));bool processing=false,warehouse_stock=false,warehouse_incoming=false,completed=false;
    for(unsigned tick=0;tick<14000;++tick) {
        world.tick();const auto cache=visual::prepare(world);const auto mill=t::w::mill(world,city.mill);const auto& row=state(cache,city.mill);
        const auto& storage=t::stock(world,city.warehouse);const auto& wh=state(cache,city.warehouse);int raw=0,meals=0;
        for(std::size_t i=0;i<storage.amounts.size();++i)(i<7?raw:meals)+=storage.amounts[i];
        check(wh.input==raw&&wh.output==meals&&wh.incoming==world.food_warehouse_status(city.warehouse).incoming&&
            wh.return_reserved==world.food_warehouse_status(city.warehouse).return_reserved,
            "Food Warehouse visuals created a parallel stock or inferred an arrival");
        warehouse_stock=warehouse_stock||raw+meals>0;warehouse_incoming=warehouse_incoming||wh.incoming>0;
        if(mill.active) {
            check(row.phase==visual::Phase::Processing&&row.progress==mill.active->work&&row.target==20U*mill.active->grade,
                "Mill visual fabricated recipe timing or lost committed debited work");
            if(!processing) {
                processing=true;t::operate(world,city.mill,false);const auto paused=visual::prepare(world);
                check(state(paused,city.mill).blocked&&!state(paused,city.mill).working&&state(paused,city.mill).progress==row.progress,
                    "Paused Mill display advanced work or discarded committed inputs");exact_restore(fixture,world);t::operate(world,city.mill,true);
            }
        }
        completed=completed||mill.completed>0;
        if(processing&&warehouse_stock&&warehouse_incoming&&completed)break;
    }
    check(processing&&warehouse_stock&&warehouse_incoming&&completed,"Processing/warehouse visual test lacked real work, inbound cargo, stock or completed meals");
    t::operate(world,city.warehouse,false);const auto cache=visual::prepare(world);
    check(state(cache,city.warehouse).blocked&&!state(cache,city.warehouse).working,"Paused Warehouse displayed active operation");pure(world);t::valid(world);
}
} // namespace

int main() {
    try {
        exact_generation_identity_retirement_and_pure_cache();
        nine_real_crop_phases_and_exact_work_binding();
        drain_pause_and_loaded_return_never_reset_crop_state();
        pump_uses_actual_supply_staff_fire_and_recovery();
        committed_processing_and_sole_food_storage_remain_observations();
        current_reconfiguration_lineage_has_paid_visuals_without_widening_history();
        rule41_missing_field_staff_season_and_real_crop_receipt_are_distinct();
        rule41_four_paid_buildings_and_actual_finite_salt_observations();
        std::cout<<"Agriculture visual state: exact36 identities, nine earned crop phases, real cargo/return, Pump fire/refill, committed processing, sole stock, Rule41 blockers/physical receipts and pure cached lookups PASS\n";
        return 0;
    } catch(const std::exception& error) {
        perf::set_enabled(false);std::cerr<<error.what()<<'\n';return 1;
    }
}
