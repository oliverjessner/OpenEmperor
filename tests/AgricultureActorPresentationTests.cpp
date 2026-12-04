// Paid authored scenes only: presentation never creates, moves or credits actors.
#include "AgricultureReconfigurationFixture.h"
#include "AdvancedFoodLogisticsFixture.h"
#include "app/AgricultureActorPresentation.h"
#include "core/PerformanceDiagnostics.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>

namespace {
namespace t=oe_agriculture_reconfiguration_fixture;
namespace a=oe_advanced_food_logistics_fixture;
namespace sim=openemperor::simulation;
namespace oe=openemperor;
using t::check;
using Kind=oe::AgricultureActorKind;
using Action=oe::AgricultureActorAction;
using Cache=oe::AgricultureActorPresentationCache;
using Visual=oe::AgricultureActorVisual;

std::vector<Visual> rows(const Cache& cache){return {cache.entries().begin(),cache.entries().end()};}
template<class Fixture>void exact_restore(const Fixture& fixture,const sim::World& world){
    const auto before=world.snapshot();auto restored=fixture.restore(before);Cache a,b;
    a.prepare(world);b.prepare(restored);check(rows(a)==rows(b),"Fresh restore changed actual actor poses or lifetime identities");
    for(int i=0;i<5;++i)a.prepare(world);
    check(rows(a)==rows(b)&&world.snapshot()==before,"Preparation calls changed pose or World authority");
}
void animals_are_real_bounded_and_historical_visuals_stay_exact(){
    t::Fixture fixture;auto world=fixture.world();Cache cache;const auto before=world.snapshot();cache.prepare(world);
    check(cache.entries().size()==world.hunting_state()->animals.size()&&cache.entries().size()<=58,"Fresh cache invented visible idle channels or expanded the movement budget");
    for(const auto& animal:world.hunting_state()->animals){const auto* shown=cache.find_animal(animal.id);
        check(shown&&shown->id==animal.id.value&&shown->lifetime_id==animal.id.value&&shown->position==world.hunting_animal_position(animal.id)&&!shown->pose.moving&&!shown->pose.working&&!shown->pose.cargo,"Initial wildlife presentation invented movement, work or cargo");
        const auto expected=animal.species==sim::HuntingSpecies::WildPig75?Kind::WildPig:animal.species==sim::HuntingSpecies::Pheasant76?Kind::Pheasant:Kind::Antelope;
        check(shown->pose.kind==expected,"Real wildlife species lost its presentation identity");}
    check(world.snapshot()==before,"Preparing actual wildlife mutated World");
    t::until(world,[&]{return std::any_of(world.hunting_state()->animals.begin(),world.hunting_state()->animals.end(),[](const auto& a){return a.next&&a.edge_progress;});},"No actual animal edge for visual acceptance",80);
    cache.prepare(world);for(const auto& animal:world.hunting_state()->animals)if(animal.next&&animal.edge_progress){const auto* shown=cache.find_animal(animal.id);
        check(shown&&shown->pose.moving&&shown->pose.action==Action::Walking&&shown->pose.phase==animal.edge_progress%4&&shown->position==world.hunting_animal_position(animal.id),"Animal pose did not follow its real begun edge");}
    exact_restore(fixture,world);const auto copy=rows(cache);
    oe::performance::set_enabled(true);oe::performance::reset();
    for(int frame=0;frame<3000;++frame)for(const auto& row:cache.entries())(void)cache.find_animal({row.id});
    for(std::size_t i=0;i<static_cast<std::size_t>(oe::performance::Counter::Count);++i)
        check(!oe::performance::counter(static_cast<oe::performance::Counter>(i)),"Cached actor queries performed World/navigation/resource work");
    oe::performance::set_enabled(false);check(rows(cache)==copy,"Frame queries animated stationary cached poses");
    t::w::Fixture historical;const auto old=historical.world();cache.prepare(old);check(cache.entries().empty(),"Rule35 gained successor actor visuals");
    cache.prepare(world);cache.clear();check(cache.entries().empty(),"Actor cache retained a retired session");
}
void actual_food_work_cargo_and_idle_visibility(){
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> wheat{0};const auto city=t::q::build(world,wheat);
    const auto courier=t::worker(world,city.farm).courier_id;Cache cache;cache.prepare(world);check(!cache.find_courier(courier),"Idle Farm channel acquired a visible Grower");
    std::array<bool,4> phases{};bool loaded=false,cart=false,retired=false;std::uint64_t lifetime=0;
    for(int n=0;n<12000&&!(loaded&&cart&&retired&&std::all_of(phases.begin(),phases.end(),[](bool v){return v;}));++n){
        world.tick();cache.prepare(world);const auto& worker=t::worker(world,city.farm);
        if(worker.latest_trip&&!worker.latest_trip->returned_tick){const auto trip=*worker.latest_trip;const auto* shown=cache.find_courier(courier);
            check(shown&&shown->pose.kind==Kind::FoodGrower&&shown->lifetime_id==trip.grower_id.value&&shown->owner==city.farm&&shown->target==trip.field_id&&shown->position==*world.courier_position(courier),"Physical Food Grower lost its actual channel/lifetime/position/field");
            phases[static_cast<unsigned>(trip.phase)-1]=true;lifetime=trip.grower_id.value;
            if(trip.phase==sim::PhysicalFoodGrowerPhase::Waiting)check(!shown->pose.moving&&!shown->pose.working&&shown->pose.phase==0,"Waiting Grower falsely tended or walked in place");
            if(trip.phase==sim::PhysicalFoodGrowerPhase::Working){const auto& season=*world.seasonal_agriculture_state();const auto field=std::find_if(season.fields.begin(),season.fields.end(),[&](const auto& f){return f.field_id==trip.field_id;});
                check(field!=season.fields.end()&&shown->pose.action==Action::Working&&!shown->pose.moving&&shown->pose.phase==(std::uint64_t(trip.work_ticks)+field->harvest_progress)%4,"Grower tending pose ignored actual work/harvest counters");}
            if(trip.harvested_tick){check(shown->pose.cargo==1&&shown->pose.action==Action::Returning&&!shown->pose.working,"Loaded Grower lost real unreturned cargo or invented harvest animation");if(!loaded)exact_restore(fixture,world);loaded=true;}
        }else if(lifetime){check(!cache.find_courier(courier),"Retired Grower lifetime remained visible at the source");retired=true;}
        for(const auto& shown:cache.entries())if(shown.pose.kind==Kind::FoodCourier&&shown.pose.cargo>0){const auto id=static_cast<sim::CourierId>(shown.id);
            check(shown.pose.cargo==world.original_food_cargo(id)&&shown.position==*world.courier_position(id)&&shown.lifetime_id>0,"Food cart presentation borrowed stock or lost its real transfer identity");cart=true;}
    }
    check(loaded&&cart&&retired&&std::all_of(phases.begin(),phases.end(),[](bool v){return v;}),"Paid Food scene did not exercise waiting/tending/loaded return/retirement/cart presentation");t::valid(world);
}
void actual_plantation_and_hemp_pickups_have_no_invented_work_loop(){
    t::Fixture fixture;auto world=fixture.world();const auto city=t::q::material_city(world);
    for(int y=108;y<=111;++y)t::f::buy(world,{sim::CommandType::PlaceRoad,{119,y}});
    t::f::buy(world,{sim::CommandType::PlaceRoad,{120,110}});
    const auto hemp=t::purchase(world,sim::CommandType::PlaceOriginalHempFarm,{120,111});
    sim::Command field{sim::CommandType::PlaceOriginalHempField,{122,111}};field.building_id=hemp;t::f::buy(world,field);
    Cache cache;bool plant=false,hemp_loaded=false;
    for(int n=0;n<15000&&!(plant&&hemp_loaded);++n){world.tick();cache.prepare(world);
        for(const auto& shown:cache.entries())if(shown.pose.kind==Kind::PlantationGrower||shown.pose.kind==Kind::HempGrower){
            check(!shown.pose.working&&shown.pose.action!=Action::Working&&shown.lifetime_id>0,"Instant pickup invented a sustained plantation/Hemp work loop");
            if(shown.pose.cargo){check(shown.pose.cargo==1&&shown.pose.action==Action::Returning&&shown.target.has_value(),"Picked material cargo lacks its actual return/plant identity");
                if(shown.pose.kind==Kind::PlantationGrower&&shown.owner==city.tea_source)plant=true;
                if(shown.pose.kind==Kind::HempGrower&&shown.owner==hemp)hemp_loaded=true;}}
    }
    check(plant&&hemp_loaded,"Paid Tea/Hemp sources did not earn actual picked cargo for actor visuals");exact_restore(fixture,world);t::valid(world);
}
void actual_boat_hunter_phases_and_paused_unload_freeze(){
    t::Fixture fixture;auto world=fixture.world();const auto city=t::q::h::build(world,false);Cache cache;
    std::array<bool,4> boats{},hunters{};bool frozen=false;
    for(int n=0;n<14000&&!(frozen&&std::all_of(boats.begin(),boats.end(),[](bool v){return v;})&&std::all_of(hunters.begin(),hunters.end(),[](bool v){return v;}));++n){
        world.tick();cache.prepare(world);
        std::optional<sim::FishingBoatId> pause_boat;oe::AgricultureActorPose paused_pose;sim::Position paused_position;std::uint16_t paused_work=0;
        for(const auto& boat:world.fishing_state()->boats){const auto* shown=cache.find_boat(boat.id);check(shown&&shown->pose.kind==Kind::Boat&&shown->id==boat.id.value&&shown->owner==boat.quay_id&&shown->position==world.fishing_boat_position(boat.id)&&shown->pose.cargo==boat.cargo,"Boat display changed actual identity/position/cargo");boats[static_cast<unsigned>(boat.phase)]=true;
            if(boat.phase==sim::FishingBoatPhase::Fishing||boat.phase==sim::FishingBoatPhase::Unloading)check(!shown->pose.moving&&shown->pose.phase==boat.work_progress%4,"Stationary Boat pose used frame time instead of saved work");
            if(!frozen&&boat.phase==sim::FishingBoatPhase::Unloading&&boat.cargo&&boat.work_progress>0){pause_boat=boat.id;paused_pose=shown->pose;paused_position=shown->position;paused_work=boat.work_progress;}
        }
        for(const auto& hunter:world.hunting_state()->hunters){const auto* shown=cache.find_hunter(hunter.id);check(shown&&shown->pose.kind==Kind::Hunter&&shown->id==hunter.id.value&&shown->owner==hunter.tent_id&&shown->position==world.hunting_hunter_position(hunter.id)&&shown->pose.cargo==hunter.cargo,"Hunter display changed actual identity/position/cargo");hunters[static_cast<unsigned>(hunter.phase)]=true;
            if(hunter.phase==sim::HuntingHunterPhase::Hunting||hunter.phase==sim::HuntingHunterPhase::Unloading)check(!shown->pose.moving&&shown->pose.phase==hunter.work_progress%4,"Stationary Hunter pose used unrelated clock/counters");}
        if(pause_boat){
            // Values above are copied before any command/tick invalidates rows.
            t::operate(world,city.quay,false);t::ticks(world,12);cache.prepare(world);const auto* paused=cache.find_boat(*pause_boat);
            check(paused&&paused->pose==paused_pose&&paused->position==paused_position,"Source-paused unloading Boat animated despite frozen work/edge counters");
            const auto current=std::find_if(world.fishing_state()->boats.begin(),world.fishing_state()->boats.end(),[&](const auto& b){return b.id==*pause_boat;});check(current!=world.fishing_state()->boats.end()&&current->work_progress==paused_work,"Pause control did not freeze actual Boat unloading");
            exact_restore(fixture,world);t::operate(world,city.quay,true);frozen=true;
        }
    }
    check(frozen&&std::all_of(boats.begin(),boats.end(),[](bool v){return v;})&&std::all_of(hunters.begin(),hunters.end(),[](bool v){return v;}),"Paid hunting/fishing scene missed an actual lifecycle phase or frozen-unload control");exact_restore(fixture,world);t::valid(world);
}

const sim::SupplementTrip* latest_salt(const sim::World& world,sim::CourierId id) {
    for(auto at=world.salt_spices_meals_state()->trips.rbegin();at!=world.salt_spices_meals_state()->trips.rend();++at)
        if(at->transfer.courier_id==id)return &*at;
    return nullptr;
}
void real_salt_and_prepaid_spices_have_distinct_paid_lifetimes() {
    a::Fixture fixture;auto world=fixture.world();const auto city=a::build_with_supplements(world,false);
    a::operate(world,city.warehouse1,false);a::operate(world,city.mine,false);
    const auto salt=a::channel(world,city.mine,sim::CourierRole::SaltMineCourier);
    const auto caravan=a::channel(world,city.mill,sim::CourierRole::SupplementCaravan);
    Cache cache;cache.prepare(world);
    check(!cache.find_courier(salt)&&!cache.find_courier(caravan),"Idle paid supplement channels invented visible actors before actual dispatch");
    a::until(world,[&]{return world.validate(sim::import_spices(city.mill)).accepted;},"Actual paid endpoints never staffed the finite Spices order");
    const auto funds=world.treasury();t::f::buy(world,sim::import_spices(city.mill));a::operate(world,city.mine,true);
    check(world.treasury()==funds-12&&a::supplements(world,city.mill).received[1]==0&&
        a::supplements(world,city.mill).amounts[1]==0,"Spices prepayment skipped12 Funds or created Mill stock before actual travel");
    const auto first_lifetime=static_cast<std::uint32_t>(world.salt_spices_meals_state()->orders.back().caravan_id);
    bool outward=false,boundary=false,completed=false,salt_loaded=false,salt_empty_return=false,salt_settled=false;
    bool source_paused=false,source_resumed=false,gateway_paused=false,gateway_resumed=false,second_salt=false,second_caravan=false;
    std::uint64_t first_salt_lifetime=0;std::uint64_t completion_tick=0;
    const auto observe=[&] {
        const auto snapshot=world.snapshot();const auto routes=world.route_refresh_count();cache.prepare(world);
        check(cache.entries().size()<=58,"Actual supplement actors expanded the fixed movement-channel cache");
        const auto check_edge=[&](const Visual& shown,const sim::CourierState& actor) {
            check(shown.position==*world.courier_position(actor.id)&&shown.id==static_cast<std::uint32_t>(actor.id)&&
                shown.owner==actor.owner&&shown.target==(actor.phase==sim::CourierPhase::Returning?actor.owner:actor.target)&&
                shown.pose.moving==(actor.edge_progress>0)&&!shown.pose.working&&shown.pose.cargo==actor.cargo&&
                shown.pose.phase==actor.edge_progress%4,
                "Supplement display replaced current paid position, begun edge, leg destination, cargo or pose counter");
            if(actor.path_vertex+1<actor.path.size()) {
                const auto from=actor.path[actor.path_vertex],to=actor.path[actor.path_vertex+1];
                check(shown.pose.dx==(to.x>from.x)-(to.x<from.x)&&shown.pose.dy==(to.y>from.y)-(to.y<from.y),
                    "Supplement display direction differs from the real retained path edge");
            }
        };
        const auto& cart=world.courier(salt);const auto* trip=latest_salt(world,salt);const auto* shown=cache.find_courier(salt);
        if(cart.phase==sim::CourierPhase::IdleAtWorkshop) {
            check(!shown,"Settled Salt lifetime remained visible at its source");
            if(trip&&trip->settled_tick){salt_settled=true;check(trip->delivered+trip->returned==trip->loaded,"Settled Salt trip lost its actual one-time physical credit");}
        } else {
            check(shown&&trip&&!trip->settled_tick&&shown->pose.kind==Kind::SaltCourier&&
                shown->lifetime_id==trip->transfer.sequence&&shown->pose.cargo==trip->loaded-trip->delivered-trip->returned,
                "Salt display borrowed stock, selected an old retained trip or lost its distinct transfer lifetime");
            check_edge(*shown,cart);
            if(!first_salt_lifetime)first_salt_lifetime=shown->lifetime_id;
            if(cart.phase==sim::CourierPhase::ToWarehouse&&cart.cargo&&cart.edge_progress)salt_loaded=true;
            if(cart.phase==sim::CourierPhase::Returning&&trip->phase==sim::OriginalGoodsTransferPhase::Completed) {
                check(!shown->pose.cargo&&trip->arrived_tick&&trip->delivered==trip->loaded&&shown->pose.action==Action::Returning,
                    "Accepted empty Salt return disappeared, retained cargo or acquired another arrival");salt_empty_return=true;
            }
            second_salt=second_salt||shown->lifetime_id>first_salt_lifetime;
        }
        const auto& actor=world.courier(caravan);const auto* visual=cache.find_courier(caravan);
        const auto& order=world.salt_spices_meals_state()->orders.back();
        if(actor.phase==sim::CourierPhase::IdleAtWorkshop) {
            check(!visual&&order.completed_tick,"Completed Caravan remained visible or lacks its physical return witness");
            if(!completed) {
                check(boundary&&a::supplements(world,city.mill).received[1]==2,
                    "Spices received counter did not credit exactly the first physical two-portion return");
                completed=true;completion_tick=world.ticks();exact_restore(fixture,world);
            }
        } else {
            check(visual&&!order.completed_tick&&visual->pose.kind==Kind::SpicesCaravan&&
                visual->lifetime_id==static_cast<std::uint32_t>(order.caravan_id),
                "Caravan display reused its fixed channel or an earlier completed order as a live lifetime");
            check_edge(*visual,actor);
            if(!order.boundary_tick) {
                check(actor.phase==sim::CourierPhase::ToWarehouse&&!visual->pose.cargo&&actor.reserved==2,
                    "Prepaid outbound Caravan displayed its future reservation as physically loaded Spices");outward=true;
            } else {
                check(outward&&actor.phase==sim::CourierPhase::Returning&&visual->pose.cargo==2&&
                    a::supplements(world,city.mill).received[1]==(completed?2U:0U),
                    "Boundary-loaded Caravan credited Mill stock or hid the actual two-portion return load");
                if(!boundary)exact_restore(fixture,world);boundary=true;
            }
            second_caravan=second_caravan||visual->lifetime_id>first_lifetime;
        }
        if(completed&&world.ticks()>completion_tick)check(a::supplements(world,city.mill).received[1]==2,
            "Opening or preparing the completed Caravan credited Spices more than once");
        check(world.snapshot()==snapshot&&world.route_refresh_count()==routes,"Actor preparation mutated paid authority or performed a route refresh");
    };
    for(unsigned tick=0;tick<15000;++tick) {
        observe();
        if(salt_loaded&&!source_paused) {
            const auto pose=*cache.find_courier(salt);a::operate(world,city.mine,false);cache.prepare(world);
            check(cache.find_courier(salt)&&*cache.find_courier(salt)==pose,
                "Pausing the Mine changed its genuine loaded courier, position, cargo or lifetime");source_paused=true;
        }
        if(salt_settled&&!source_resumed){a::operate(world,city.mine,true);source_resumed=true;}
        // The established paid Grade5 fixture pauses Warehouse Food intake
        // after the Caravan's real return, retaining its immutable license.
        if(completed&&!gateway_paused){a::operate(world,city.gateway,false);gateway_paused=true;}
        if(gateway_paused&&!gateway_resumed&&a::supplements(world,city.mill).recipe_consumed[1]==2) {
            check(a::supplements(world,city.mill).recipe_consumed[0]==2&&
                std::count_if(world.salt_spices_meals_state()->recipe_commits.begin(),world.salt_spices_meals_state()->recipe_commits.end(),
                    [&](const auto& debit){return debit.mill_id==city.mill&&debit.amounts==sim::SupplementAmounts{1,1};})==2,
                "Second import headroom did not come from two real three-raw-plus-Salt/Spices Grade5 commitments");
            a::operate(world,city.gateway,true);gateway_resumed=true;
        }
        if(completed&&!second_caravan&&world.salt_spices_meals_state()->orders.size()==1&&
            world.validate(sim::import_spices(city.mill)).accepted) {
            const auto prior=world.treasury();t::f::buy(world,sim::import_spices(city.mill));cache.prepare(world);
            const auto* shown=cache.find_courier(caravan);
            check(gateway_resumed&&shown&&shown->lifetime_id>first_lifetime&&world.treasury()==prior-12&&
                shown->id==static_cast<std::uint32_t>(caravan)&&!shown->pose.cargo,
                "Second paid order reused a completed actor lifetime, changed channel or skipped empty prepaid travel");second_caravan=true;
        }
        if(outward&&boundary&&completed&&salt_loaded&&salt_empty_return&&salt_settled&&second_salt&&second_caravan)break;
        world.tick();
    }
    check(outward&&boundary&&completed&&salt_loaded&&salt_empty_return&&salt_settled&&source_paused&&source_resumed&&second_salt&&second_caravan,
        "Paid supplement presentation lacks real prepayment/boundary/return/empty Salt settlement or channel-reuse lifetimes");
    exact_restore(fixture,world);a::valid(world);const auto before=world.snapshot();const auto shown=rows(cache);
    oe::performance::set_enabled(true);oe::performance::reset();
    for(unsigned frame=0;frame<3000;++frame){(void)cache.find_courier(salt);(void)cache.find_courier(caravan);}
    for(unsigned n=0;n<static_cast<unsigned>(oe::performance::Counter::Count);++n)
        check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Supplement cached-frame lookup performed resource, World or navigation work");
    oe::performance::set_enabled(false);check(world.snapshot()==before&&rows(cache)==shown,"Cached supplement lookup animated or mutated a paid actor");
    auto historical=sim::World::create_salt_spices_meals(fixture.policy,fixture.model,fixture.terrain,fixture.boundary);
    const auto old=a::s::build(historical,true);const auto old_salt=a::channel(historical,old.mine,sim::CourierRole::SaltMineCourier);
    a::s::until(historical,[&]{return historical.courier(old_salt).cargo>0;},"Historical40 never earned its real Salt load");cache.prepare(historical);
    check(!cache.find_courier(old_salt),"Rule40 gained Rule41 supplement actor visuals");
}
}
int main(){try{animals_are_real_bounded_and_historical_visuals_stay_exact();actual_food_work_cargo_and_idle_visibility();actual_plantation_and_hemp_pickups_have_no_invented_work_loop();actual_boat_hunter_phases_and_paused_unload_freeze();real_salt_and_prepaid_spices_have_distinct_paid_lifetimes();std::cout<<"Agriculture actor saved-state poses, paid work/cargo/phases, bounded caches and exact restore passed\n";return 0;}catch(const std::exception& error){oe::performance::set_enabled(false);std::cerr<<error.what()<<'\n';return 1;}}
