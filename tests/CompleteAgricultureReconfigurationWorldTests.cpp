#include "CompleteAgricultureReconfigurationFixture.h"
#include <iostream>

namespace {
namespace t=oe_complete_agriculture_reconfiguration_fixture;
namespace sim=t::sim;
using t::check;
struct Purchase {sim::CommandType command;sim::Cell origin;};
template<class Mutate>void reject_snapshot(const t::Fixture& fixture,const sim::World& world,
        Mutate mutate,const char* reason_fragment){
    const auto before=world.snapshot();auto hostile=before;mutate(hostile);bool refused=false;
    try{(void)fixture.restore(hostile);}
    catch(const std::invalid_argument& error){
        refused=true;check(std::string(error.what()).find(reason_fragment)!=std::string::npos,
            std::string("Hostile owner snapshot hit an unrelated refusal: ")+error.what());
    }
    check(refused&&world.snapshot()==before,"Hostile owner snapshot was accepted or mutated live authority");
}
void reject_predrain_allocation(const t::Fixture& fixture,const sim::World& world,
        sim::BuildingId owner,std::uint64_t actual_allocation_tick,const char* why){
    check(actual_allocation_tick>world.building(owner).placed_tick,
        "Hostile drain boundary needs an actually later allocation than paid placement");
    reject_snapshot(fixture,world,[&](auto& hostile){
        auto& entries=hostile.agriculture_reconfiguration->entries;
        const auto entry=std::find_if(entries.begin(),entries.end(),[&](const auto& e){return e.building_id==owner;});
        check(entry!=entries.end()&&!entry->removed_tick,"Hostile allocation needs its actual pending owner drain");
        entry->started_tick=actual_allocation_tick-1;
    },why);
}

void empty_paid_owner_is_removed_without_fabricated_work(Purchase type) {
    t::Fixture fixture;auto world=fixture.world();
    if(type.command==sim::CommandType::PlaceOriginalFoodShop)
        t::purchase(world,sim::CommandType::PlaceMarket,{97,110});
    const auto id=t::purchase(world,type.command,type.origin);
    const auto original=world.snapshot();const auto paid=world.building(id);
    check(!world.ticks()&&!world.total_population()&&world.demolition_status(id).allowed,
        "Genuinely empty paid owner required invented production, people or cargo");
    (void)t::roundtrip(fixture,world,"before-empty55.json");
    t::remove(world,id);const auto closed=world.snapshot();
    check(closed.agriculture_reconfiguration->entries.size()==1&&
        !closed.agriculture_reconfiguration->entries.front().initial_work&&
        world.building(id).kind==paid.kind&&world.building(id).cell==paid.cell,
        "Owner closure duplicated crop work or erased the paid source identity");
    (void)t::roundtrip(fixture,world,"empty-closed55.json");
    if(type.command==sim::CommandType::PlaceOriginalMill)
        t::refused(world,sim::set_mill_recipe(id,4),"Closed Mill accepted a mutation of its retained recipe settings");
    const auto price=world.construction_cost(type.command);const auto funds=world.treasury();
    const auto replacement=t::purchase(world,type.command,type.origin);
    check(replacement>id&&static_cast<unsigned>(replacement)==closed.next_building_id&&
        world.treasury()==funds-price&&!world.building(id).placed&&world.building(replacement).placed&&
        world.buildings().size()==original.buildings.size()+1,
        "Owner rebuild reused identity, escaped its normal price or reset retained rows");
    auto restored=t::roundtrip(fixture,world,"empty-rebuilt55.json");
    for(int n=0;n<64;++n){world.tick();restored.tick();check(world.snapshot()==restored.snapshot(),
        "Closed owner/rebuild changed after independent continuation");}
    t::valid(world);
}
void every_empty_owner_class_has_a_terminal_paid_lifecycle() {
    for(const auto type:std::array{
        Purchase{sim::CommandType::PlaceOriginalFoodFarm,{90,110}},
        Purchase{sim::CommandType::PlaceOriginalTeaCuringShed,{90,110}},
        Purchase{sim::CommandType::PlaceOriginalLacquerRefinery,{90,110}},
        Purchase{sim::CommandType::PlaceOriginalSilkwormShed,{90,110}},
        Purchase{sim::CommandType::PlaceOriginalFishingQuay,{114,30}},
        Purchase{sim::CommandType::PlaceOriginalHuntersTent,{84,44}},
        Purchase{sim::CommandType::PlaceOriginalMill,{90,110}},
        Purchase{sim::CommandType::PlaceOriginalFoodShop,{98,110}},
        Purchase{sim::CommandType::PlaceWarehouse,{90,110}}}) {
        try{empty_paid_owner_is_removed_without_fabricated_work(type);}
        catch(const std::exception& e){throw std::runtime_error("Owner command "+
            std::to_string(static_cast<unsigned>(type.command))+": "+e.what());}
    }
}
void farm_waits_for_actual_children_and_loaded_grower_return() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,2> kinds{0,4};
    const auto city=t::q::build(world,kinds);
    check(world.demolition_status(city.farm).blocker==sim::DemolitionBlocker::DependentField,
        "Farm with paid active fields did not expose its child-identity blocker");
    t::refused(world,sim::demolish_building(city.farm),"Farm removal discarded paid child identities");
    t::until(world,[&]{const auto& a=t::inherited::worker(world,city.farm);return a.latest_trip&&
        !a.latest_trip->returned_tick&&sim::physical_food_trip_cargo(*a.latest_trip)>0;},
        "No actual loaded crop Grower before owner drain");
    const auto worker=t::inherited::worker(world,city.farm);const auto trip=*worker.latest_trip;
    const auto receipts=t::inherited::receipt(world,trip.field_id).returned;
    t::refused(world,sim::begin_agriculture_drain(city.farm),
        "Farm drain skipped explicit pending child work observations");
    for(const auto field:city.fields)t::drain(world,field);
    t::drain(world,city.farm);t::refused(world,sim::demolish_building(city.farm),
        "Owner drain erased actual Grower cargo/children");
    auto restored=t::roundtrip(fixture,world,"farm-loaded-drain55.json");
    for(int n=0;n<1000&&t::inherited::receipt(world,trip.field_id).returned==receipts;++n){
        world.tick();restored.tick();check(world.snapshot()==restored.snapshot(),
            "Loaded Farm drain/return diverged after exact restore");}
    check(t::inherited::receipt(world,trip.field_id).returned==receipts+1,
        "Owner drain lost or duplicated the genuine physical Farm receipt");
    for(const auto field:city.fields){
        if(!world.demolition_status(field).allowed&&!world.agriculture_draining(field))t::drain(world,field);
        t::until(world,[&]{return world.demolition_status(field).allowed;},
            "Parent-drained Field failed real settlement or seasonal expiry");t::remove(world,field);
    }
    t::until(world,[&]{return world.demolition_status(city.farm).allowed;},
        "Draining Farm failed physical stock evacuation/worker return");
    const auto retired=t::inherited::worker(world,city.farm);t::remove(world,city.farm);
    t::ticks(world,816);check(t::inherited::worker(world,city.farm)==retired,
        "Closed Farm launched an actor or changed retained worker history");
    check(fixture.restore(world.snapshot()).snapshot()==world.snapshot(),
        "Retired Farm and closed child authority failed exact source-bound restore");
}
void loaded_fishing_and_hunting_return_then_evacuate_physically() {
    t::Fixture fixture;auto world=fixture.world();const auto city=t::q::h::build(world,false);
    t::until(world,[&]{return std::any_of(world.fishing_state()->boats.begin(),world.fishing_state()->boats.end(),
        [](const auto& a){return a.cargo>0;});},"No genuine loaded Boat before Quay drain");
    const auto boat=*std::find_if(world.fishing_state()->boats.begin(),world.fishing_state()->boats.end(),
        [](const auto& a){return a.cargo>0;});
    std::uint64_t fish=0;for(const auto& q:world.fishing_state()->quays)if(q.quay_id==city.quay)fish=q.unloaded;
    t::drain(world,city.quay);t::refused(world,sim::demolish_building(city.quay),
        "Loaded Quay demolition erased a boat, cargo or reserved dock capacity");
    reject_predrain_allocation(fixture,world,city.quay,boat.launched_tick,"Boat launched after");
    auto restored=t::roundtrip(fixture,world,"quay-loaded-drain55.json");
    for(int n=0;n<3000&&std::any_of(world.fishing_state()->boats.begin(),world.fishing_state()->boats.end(),
            [&](const auto& a){return a.id==boat.id;});++n){world.tick();restored.tick();
        check(world.snapshot()==restored.snapshot(),"Physical Boat return changed after drain restore");}
    std::uint64_t returned_fish=0;for(const auto& q:world.fishing_state()->quays)if(q.quay_id==city.quay)returned_fish=q.unloaded;
    check(returned_fish>=fish+static_cast<unsigned>(boat.cargo),"Quay drain lost already caught Fish");
    t::until(world,[&]{return world.demolition_status(city.quay).allowed;},
        "Real Quay stock evacuation/physical courier settlement never completed");t::remove(world,city.quay);
    t::until(world,[&]{return std::any_of(world.hunting_state()->hunters.begin(),world.hunting_state()->hunters.end(),
        [](const auto& a){return a.cargo>0;});},"No genuine loaded Hunter before Tent drain");
    const auto hunter=*std::find_if(world.hunting_state()->hunters.begin(),world.hunting_state()->hunters.end(),
        [](const auto& a){return a.cargo>0;});
    std::uint64_t meat=0;for(const auto& a:world.hunting_state()->tents)if(a.tent_id==city.tent)meat=a.unloaded;
    t::drain(world,city.tent);t::refused(world,sim::demolish_building(city.tent),
        "Loaded Tent demolition erased real Meat or a Hunter lifetime");
    t::until(world,[&]{for(const auto& a:world.hunting_state()->tents)if(a.tent_id==city.tent)return a.unloaded>meat;return false;},
        "Loaded Hunter did not physically return and unload after Tent drain");
    check(std::none_of(world.hunting_state()->hunters.begin(),world.hunting_state()->hunters.end(),
        [&](const auto& a){return a.id==hunter.id;}),"Unloaded Hunter lifetime remained active");
    t::until(world,[&]{return world.demolition_status(city.tent).allowed;},
        "Real Tent stock evacuation/physical courier settlement never completed");t::remove(world,city.tent);
    (void)t::roundtrip(fixture,world,"quay-tent-closed55.json");
}
void actual_loaded_hunter_cannot_postdate_its_owner_drain() {
    t::Fixture fixture;auto world=fixture.world();const auto city=t::q::h::build(world,false);
    t::until(world,[&]{return std::any_of(world.hunting_state()->hunters.begin(),world.hunting_state()->hunters.end(),
        [](const auto& hunter){return hunter.cargo>0;});},"Hostile boundary control lacks genuine carried Meat");
    const auto hunter=*std::find_if(world.hunting_state()->hunters.begin(),world.hunting_state()->hunters.end(),
        [](const auto& actor){return actor.cargo>0;});
    t::drain(world,city.tent);
    reject_predrain_allocation(fixture,world,city.tent,hunter.launched_tick,"Hunter launched after");
    check(fixture.restore(world.snapshot()).snapshot()==world.snapshot(),
        "Legitimate loaded Hunter drain failed after isolated hostile boundary refusal");
}
void plantation_owner_keeps_child_identity_and_real_material_return() {
    t::Fixture fixture;auto world=fixture.world();const auto city=t::q::material_city(world);
    t::refused(world,sim::begin_agriculture_drain(city.tea_source),
        "Plantation owner drain skipped explicit remaining paid child commitments");
    t::until(world,[&]{const auto& source=t::p::source(world,city.tea_source);
        return source.latest_trip&&source.latest_trip->plant_id==city.tea_plant&&
            source.latest_trip->picked_tick&&!source.latest_trip->returned_tick;},
        "No actual loaded Tea Grower before source drainage");
    const auto initial=t::p::plant(world,city.tea_plant).returned;
    t::drain(world,city.tea_plant);t::drain(world,city.tea_source);
    t::refused(world,sim::demolish_building(city.tea_source),
        "Plantation shed retirement erased child identity or physical material cargo");
    auto restored=t::roundtrip(fixture,world,"material-owner-loaded55.json");
    for(unsigned n=0;n<2000&&t::p::plant(world,city.tea_plant).returned==initial;++n){
        world.tick();restored.tick();check(world.snapshot()==restored.snapshot(),
            "Loaded material source return diverged after exact55 restore");}
    check(t::p::plant(world,city.tea_plant).returned==initial+1,
        "Source drain lost or duplicated the actual material Grower receipt");
    t::until(world,[&]{return world.demolition_status(city.tea_plant).allowed;},
        "Draining material plant did not become settled after source return");t::remove(world,city.tea_plant);
    t::until(world,[&]{return world.demolition_status(city.tea_source).allowed;},
        "Draining material shed never physically evacuated goods/returned its courier");
    t::remove(world,city.tea_source);const auto retained=t::p::source(world,city.tea_source);
    const auto funds=world.treasury();const auto price=world.construction_cost(sim::CommandType::PlaceOriginalTeaCuringShed);
    const auto replacement=t::purchase(world,sim::CommandType::PlaceOriginalTeaCuringShed,world.building(city.tea_source).cell);
    check(replacement>city.tea_source&&world.treasury()==funds-price,
        "Material owner replacement reused a source identity or refunded its full model price");
    t::ticks(world,816);check(t::p::source(world,city.tea_source)==retained,
        "Retired material source changed actor lifetime/work history");
    (void)t::roundtrip(fixture,world,"material-owner-rebuilt55.json");
}
void recipe_inputs_stock_and_incoming_cargo_cannot_be_deleted() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> kinds{0};
    const auto city=t::w::build(world,true,kinds);t::f::buy(world,sim::set_mill_recipe(city.mill,1));
    t::until(world,[&]{return t::w::mill(world,city.mill).active.has_value();},
        "No actual debited staffed recipe before owner drain");
    // Retained raw ingredients have no legal reverse route. Pause the paid
    // producer and use ordinary recipes before requesting owner drainage.
    for(const auto field:city.fields)t::operate(world,field,false);
    t::operate(world,city.warehouse,false);
    t::until(world,[&]{const auto& held=t::stock(world,city.mill).amounts;
        return t::w::mill(world,city.mill).active.has_value()&&
            std::all_of(held.begin(),held.begin()+sim::processed_food_first_meal,[](int n){return n==0;});},
        "Paid Mill never consumed retained raw ingredients through real recipes");
    const auto started=t::w::mill(world,city.mill).started;
    t::refused(world,sim::demolish_building(city.mill),"Mill removal erased already debited ingredients");
    t::drain(world,city.mill);t::refused(world,sim::demolish_building(city.mill),
        "Beginning Mill drain discarded the active real recipe");
    reject_predrain_allocation(fixture,world,city.mill,t::w::mill(world,city.mill).active->started_tick,
        "Mill committed a new recipe after Drain");
    t::until(world,[&]{return !t::w::mill(world,city.mill).active;},
        "Draining Mill did not finish committed staffed recipe work");
    check(t::w::mill(world,city.mill).started==started&&t::w::mill(world,city.mill).completed>0,
        "Draining Mill started another recipe or failed to finish existing work");
    t::operate(world,city.warehouse,true);
    t::until(world,[&]{return t::w::volume(t::stock(world,city.warehouse).amounts)>0;},
        "No actual nonempty Food Warehouse refusal control");
    t::refused(world,sim::demolish_building(city.warehouse),"Warehouse demolition discarded physically stored Food");
    t::drain(world,city.warehouse);const auto before=world.snapshot();
    check(!world.demolition_status(city.warehouse).allowed&&
        !world.demolition_status(city.warehouse).reason.empty(),"Nonempty Warehouse hid its precise settlement diagnostic");
    t::refused(world,sim::demolish_building(city.warehouse),"Pending Warehouse drain discarded stock or reservations");
    (void)t::roundtrip(fixture,world,"recipe-warehouse-drain55.json");
    check(world.snapshot()==before,"Read-only drain status/save changed genuine stock or work authority");
    // Mill input leftovers may have no legal reverse route. That is a supported
    // stock refusal, never a reason to erase an ingredient or invent a return.
    if(!world.demolition_status(city.mill).allowed)check(!world.demolition_status(city.mill).reason.empty(),
        "Nonterminal Mill has no actionable stock/cargo/relationship reason");
    t::valid(world);
}
void historical38_refuses_and_lifetime_journal_is_not_recycled() {
    t::Fixture fixture;auto old=sim::World::create_quality_aware_food_dispatch(fixture.policy,fixture.model,fixture.terrain);
    const auto historical=t::purchase(old,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    t::refused(old,sim::begin_agriculture_drain(historical),"Rule38 silently acquired owner drain authority");
    t::refused(old,sim::demolish_building(historical),"Rule38 silently acquired owner removal authority");
    auto world=fixture.world();const auto farm=t::purchase(world,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    for(int n=0;n<8;++n){const auto field=t::crop(world,farm,0,{93,110});t::remove(world,field);}
    check(world.agriculture_reconfiguration_state()->entries.size()==8,
        "Owner successor changed the bounded eight-row lifetime journal");
    t::refused(world,sim::begin_agriculture_drain(farm),"Owner drain recycled a closed lifetime journal entry");
    t::refused(world,sim::demolish_building(farm),"Owner removal bypassed full retained provenance");
    check(world.demolition_status(farm).blocker==sim::DemolitionBlocker::HistoryCapacity,
        "Full lifetime journal lacks its actual capacity diagnostic");t::valid(world);
}
void disconnected_partial_crop_expires_at_the_real_season_boundary() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> kinds{0};
    const auto city=t::q::build(world,kinds);const auto field=city.fields.front();
    const std::array<sim::Cell,3> cuts{{{90,109},{91,109},{92,109}}};
    const auto removable=[&]{auto probe=world;for(const auto cell:cuts)
        if(!probe.execute({sim::CommandType::RemoveRoad,cell}).accepted)return false;
        return !probe.find_building_route(city.farm,city.market);};
    t::until(world,[&]{const auto progress=world.agriculture_field_progress(field);
        return progress>0&&progress<30&&removable();},"No actual partial crop before paid road cut");
    t::drain(world,field);t::drain(world,city.farm);
    const auto work=t::inherited::work(world,field);const auto harvested=t::inherited::field(world,field).harvested;
    const auto progress=world.agriculture_field_progress(field);
    for(const auto cell:cuts)t::f::buy(world,{sim::CommandType::RemoveRoad,cell});
    t::refused(world,sim::demolish_building(city.farm),"Disconnected owner discarded pending child work");
    t::refused(world,sim::demolish_building(field),"Disconnected Field discarded partial earned work");
    auto restored=t::roundtrip(fixture,world,"disconnected-season55.json");
    for(unsigned n=0;n<64;++n){world.tick();restored.tick();check(world.snapshot()==restored.snapshot(),
        "Road-cut pending owner continuation diverged after restore");}
    check(t::inherited::work(world,field)==work&&t::inherited::field(world,field).harvested==harvested&&
        world.agriculture_field_progress(field)==progress,"Broken road granted work or discarded partial crop");
    t::until(world,[&]{return !world.agriculture_field_progress(field)&&world.demolition_status(field).allowed;},
        "Disconnected pending crop did not expire/return through the real seasonal boundary",12000);
    check(t::inherited::field(world,field).harvested==harvested,
        "Seasonal drain expiry fabricated a harvest or source receipt");
    t::remove(world,field);t::until(world,[&]{return world.demolition_status(city.farm).allowed;},
        "Physically settled disconnected empty Farm remained unremovable");t::remove(world,city.farm);
    (void)t::roundtrip(fixture,world,"expired-disconnected-owner55.json");
}
void natural_fire_blocks_owner_removal_until_real_expiry() {
    t::Fixture fixture;auto world=fixture.world();
    const auto owner=t::purchase(world,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    t::until(world,[&]{return world.building_on_fire(owner);},
        "Unprotected paid owner never reached its natural fire incident",12000);
    check(world.demolition_status(owner).blocker==sim::DemolitionBlocker::OnFire,
        "Burning paid owner hid the actual fire blocker");
    t::drain(world,owner);t::refused(world,sim::demolish_building(owner),
        "Draining owner removal erased a current real fire");
    auto restored=t::roundtrip(fixture,world,"burning-owner55.json");
    for(unsigned n=0;n<32;++n){world.tick();restored.tick();check(world.snapshot()==restored.snapshot(),
        "Burning pending owner continuation diverged after restore");}
    t::until(world,[&]{return world.demolition_status(owner).allowed;},
        "Owner remained blocked after actual fire expiry and empty settlement");
    t::remove(world,owner);const auto closed=world.building(owner);t::ticks(world,1000);
    check(world.building(owner)==closed&&!world.building_on_fire(owner),
        "Retired owner's closed fire/upkeep history continued to mutate");
}
void actual_incoming_delivery_keeps_its_physical_return_reservation() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> kinds{0};
    const auto city=t::w::build(world,true,kinds);std::optional<sim::ProcessedFoodTrip> incoming;
    t::until(world,[&]{
        for(const auto& trip:world.processed_food_state()->trips){
            if(trip.target==city.warehouse&&trip.phase==sim::OriginalGoodsTransferPhase::Loaded&&
                sim::food_batch::volume(trip.loaded)>0){incoming=trip;return true;}
        }
        return false;},
        "No actual loaded incoming Warehouse delivery");
    const auto actor=world.courier(incoming->transfer.courier_id);const auto before=world.snapshot();
    t::drain(world,city.warehouse);
    check(world.snapshot().couriers==before.couriers&&world.processed_food_state()==before.processed_food,
        "Drain cancelled an actual incoming route/cargo or released reserved capacity");
    t::refused(world,sim::demolish_building(city.warehouse),
        "Warehouse removal erased a genuine incoming delivery reservation");
    auto restored=t::roundtrip(fixture,world,"incoming-owner55.json");
    bool settled=false;
    for(unsigned n=0;n<4000&&!settled;++n){world.tick();restored.tick();
        check(world.snapshot()==restored.snapshot(),"Incoming drain/physical return replay diverged");
        const auto& current=t::w::trip(world,actor.id);
        settled=current.transfer!=incoming->transfer||current.phase!=sim::OriginalGoodsTransferPhase::Loaded;}
    check(settled,"Committed incoming cargo neither arrived nor physically returned after target drain");
    t::valid(world);
}
void incomplete_owner_authorities_refuse_before_dereferencing() {
    t::Fixture fixture;auto world=fixture.world();
    const auto owner=t::purchase(world,sim::CommandType::PlaceWarehouse,{90,110});t::drain(world,owner);
    reject_snapshot(fixture,world,[](auto& hostile){hostile.food_processing.reset();},
        "Complete owner closure requires every inherited typed authority");
    reject_snapshot(fixture,world,[](auto& hostile){hostile.fishing.reset();},
        "Complete owner closure requires every inherited typed authority");
    reject_snapshot(fixture,world,[](auto& hostile){hostile.hunting.reset();},
        "Complete owner closure requires every inherited typed authority");
    check(fixture.restore(world.snapshot()).snapshot()==world.snapshot(),
        "Legitimate owner context failed after missing-authority refusals");
}
} // namespace
int main(){try{const auto run=[](const char* label,auto test){
        try{test();}catch(const std::exception& e){throw std::runtime_error(std::string(label)+": "+e.what());}};
    run("empty owners",every_empty_owner_class_has_a_terminal_paid_lifecycle);
    run("Farm physical return",farm_waits_for_actual_children_and_loaded_grower_return);
    run("Quay/Tent physical return",loaded_fishing_and_hunting_return_then_evacuate_physically);
    run("Hunter drain boundary",actual_loaded_hunter_cannot_postdate_its_owner_drain);
    run("plantation physical return",plantation_owner_keeps_child_identity_and_real_material_return);
    run("recipe and Warehouse stock",recipe_inputs_stock_and_incoming_cargo_cannot_be_deleted);
    run("historical and journal bounds",historical38_refuses_and_lifetime_journal_is_not_recycled);
    run("disconnected season expiry",disconnected_partial_crop_expires_at_the_real_season_boundary);
    run("natural fire",natural_fire_blocks_owner_removal_until_real_expiry);
    run("incoming delivery",actual_incoming_delivery_keeps_its_physical_return_reservation);
    run("missing owner authorities",incomplete_owner_authorities_refuse_before_dereferencing);
    std::cout<<"Complete Agriculture owner retirement, physical settlement, paid rebuild and historical limits passed\n";
    return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
