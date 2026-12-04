#include "SaltSpicesMealsFixture.h"
#include <chrono>
#include <iostream>
#include <string_view>

namespace {
namespace t=oe_salt_spices_meals_fixture;
namespace sim=t::sim;
using t::check;
template<class Action>void rejects(Action action,const char* why) {
    try{action();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
sim::CourierId channel(const sim::World& w,sim::BuildingId owner,sim::CourierRole role) {
    for(const auto& c:w.couriers())if(c.owner==owner&&c.role==role)return c.id;
    throw std::runtime_error("Paid source lacks its actual fixed courier channel");
}
const sim::ProcessedFoodTrip& food_trip(const sim::World& w,sim::CourierId id) {
    for(const auto& trip:w.processed_food_state()->trips)if(trip.transfer.courier_id==id)return trip;
    throw std::runtime_error("Actual Food courier lost its sole typed transaction");
}
void explicit_paid_model_and_historical_boundary() {
    t::Fixture f;auto w=f.world();const auto original=w.snapshot();
    check(w.rule_version()==40&&sim::rule_version_supported(w.profile(),40)&&sim::rule_version_supported(w.profile(),41)&&sim::rule_version_supported(w.profile(),42)&&!sim::rule_version_supported(w.profile(),43),
        "Salt/Spices lost its separately selected generation boundary");
    check(w.construction_cost(sim::CommandType::PlaceOriginalSaltMine)==73,
        "Salt Mine ignored independent prepared source cost");
    const auto mine=t::purchase(w,sim::CommandType::PlaceOriginalSaltMine,{115,110});
    check(w.workforce_required(mine)==17&&w.building_cells(mine).size()==4&&
        w.treasury()==original.treasury-73&&w.total_population()==0&&w.ticks()==0&&
        w.salt_spices_meals_state()->mines.size()==1&&t::supplements(w,mine).amounts==sim::SupplementAmounts{},
        "Paid Salt Mine granted stock/work/population or lost price, staffing or complete geometry");
    t::ticks(w,100);check(w.salt_spices_meals_state()->mines.front().productive_ticks==0,
        "Unstaffed disconnected Salt Mine invented extraction");
    auto old=sim::World::create_complete_agriculture_reconfiguration(f.policy,f.model,f.terrain);
    const auto city=t::p::build(old);t::refused(old,sim::set_mill_recipe(city.mill,5),"Rule39 admitted Grade5");
    t::refused(old,{sim::CommandType::PlaceOriginalSaltMine,{115,110}},"Rule39 admitted Salt Mine");
    t::refused(old,sim::import_spices(city.mill),"Rule39 admitted supplement import");
    rejects([&]{(void)f.restore(old.snapshot());},"Rule39 silently migrated to40");
    rejects([&]{(void)sim::World::restore_complete_agriculture_reconfiguration(w.snapshot(),f.policy,f.model,f.terrain);},
        "Historical Rule39 restore accepted40 authority");
    const auto historical_model=t::save::prepare_food_processing_rules_model(f.root.data);
    rejects([&]{(void)sim::World::create_salt_spices_meals(f.policy,historical_model,f.terrain,f.boundary);},
        "Historical prepared model acquired Salt Mine capability");t::valid(w);
}
void grade5_recipe_real_arrivals_and_consumption(bool salted) {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,salted,!salted);
    t::until(w,[&]{return w.building_staffed(city.mill)&&w.building_staffed(city.gateway);},
        "Ordinary paid immigration never staffed supplement endpoints");
    check(t::mill(w,city.mill).grade5.completed==0&&!t::mill(w,city.mill).active,
        "Grade5 started without any paid Spices origin");
    t::order(w,city.mill);const auto paid=w.snapshot();
    check(t::supplements(w,city.mill).amounts[1]==0&&!paid.salt_spices_meals->orders.back().boundary_tick,
        "Order/departure prematurely credited purchased Spices");
    t::refused(w,sim::import_spices(city.mill),"One live Caravan admitted a second order or payment");
    t::until(w,[&]{return w.salt_spices_meals_state()->orders.back().boundary_tick.has_value();},
        "Actual outbound Caravan never reached its source-bound gateway");
    const auto& loaded=w.salt_spices_meals_state()->orders.back();
    check(!loaded.completed_tick&&t::supplements(w,city.mill).amounts[1]==0&&
        w.supplement_status(city.mill).physical_cargo==2,
        "Boundary load teleported Spices or lost actual reserved return cargo");
    auto restored=f.restore(w.snapshot());check(restored.snapshot()==w.snapshot(),"Loaded Caravan snapshot restore changed authority");
    t::until(w,[&]{const auto& m=t::mill(w,city.mill);return m.active&&m.active->grade==5;},
        "Real raw/supplement arrivals never committed the selected Grade5 recipe");
    const auto batch=*t::mill(w,city.mill).active;
    check(std::accumulate(batch.ingredients.begin(),batch.ingredients.end(),0U)==(salted?3U:4U)&&
        batch.supplements==std::array<std::uint8_t,2>{static_cast<std::uint8_t>(salted),1}&&
        batch.work>=1&&batch.work<100&&batch.sequence==t::mill(w,city.mill).started,
        "Grade5 committed an invalid alternative, duplicate base, supplement debit or invented work");
    check(w.salt_spices_meals_state()->orders.back().completed_tick&&
        t::supplements(w,city.mill).first_received[1]&&
        t::supplements(w,city.mill).first_received[1]->tick<=batch.started_tick,
        "Recipe consumed Spices before an actual Mill return receipt");
    if(!salted)check(t::supplements(w,city.mill).recipe_consumed[0]==0&&w.salt_spices_meals_state()->mines.empty(),
        "Four-base+Spices recipe required or manufactured Salt");
    t::operate(w,city.mill,false);const auto paused=t::mill(w,city.mill);t::ticks(w,17);
    check(t::mill(w,city.mill)==paused,"Paused Grade5 batch advanced work, output or repeated input debits");
    if(salted) {
        t::operate(w,city.mine,false);const auto mine=w.salt_spices_meals_state()->mines.front();t::ticks(w,13);
        check(w.salt_spices_meals_state()->mines.front()==mine,"Paused Salt Mine earned extraction");
        t::operate(w,city.mine,true);
    }
    t::operate(w,city.mill,true);
    const auto previous=paused.grade5.completed;
    t::until(w,[&]{return t::mill(w,city.mill).grade5.completed>previous;},"100 real staffed work ticks never completed Grade5");
    const auto& receipt=*t::mill(w,city.mill).grade5.first_completions[salted?1:0];
    check(receipt.batch.grade==5&&receipt.batch.ingredients==batch.ingredients&&receipt.batch.supplements==batch.supplements&&
        receipt.batch.work==100&&receipt.completed_tick>=batch.started_tick+99,
        "Completed Grade5 lost its exact committed inputs, selected alternative or work horizon");
    t::until(w,[&]{return t::consumed5(w)>0&&t::consumption_witness5(w);},
        "Real Mill→Shop→occupied House Grade5 arrival never reached the sole consumption event");
    const auto& shop=w.food_processing_state()->shops.front();check(shop.first_grade5.has_value(),"Shop lost immutable Grade5 physical arrival");
    for(const auto& h:w.food_processing_state()->houses)if(h.first_grade5_consumption) {
        check(h.first_grade5&&h.first_grade5_consumption->tick>=h.first_grade5->tick&&
            h.first_grade5_consumption->received_before[11]>h.first_grade5_consumption->consumed_before[11]&&
            w.household_population(h.house_id)>0,"Grade5 House consumption lacks earlier real arrival or occupied recipient");
    }
    if(salted) {
        // Continue this same genuinely earned city for another12k ticks, with
        // independent fresh restores. Exhausted finite supply remains exhausted.
        auto b=f.restore(w.snapshot());
        for(int tick=0;tick<12000;++tick) {
            w.tick();b.tick();
            if(tick%503==0) {t::valid(w);check(w.snapshot()==b.snapshot(),"12k Grade5 restored continuation diverged");b=f.restore(b.snapshot());}
        }
        check(w.snapshot()==b.snapshot()&&t::consumed5(w)>0,"12k continuation erased actual Grade5 receipts/consumption");
    } else {
        // Supplements do not replace or silently rewrite the four existing
        // recipes. The same four paid Fields earn their ordinary inputs.
        for(std::uint8_t grade=1;grade<=4;++grade) {
            const auto completed=sim::food_processing_completed_grade(t::mill(w,city.mill),grade);
            t::f::buy(w,sim::set_mill_recipe(city.mill,grade));
            t::until(w,[&]{return sim::food_processing_completed_grade(t::mill(w,city.mill),grade)>completed;},
                "Rule40 broke an existing Grade1–4 recipe");
            const auto* ordinary=sim::food_processing_first_completed_grade(t::mill(w,city.mill),grade);
            check(ordinary&&ordinary->batch.supplements==std::array<std::uint8_t,2>{},
                "Rule40 rewrote historical base-only recipes to consume supplements");
        }
        const auto legal=w.snapshot();check(legal.salt_spices_meals->recipe_commits.size()>=2,
            "Mixed-grade chronology control lacks two genuinely completed Grade5 recipes");
        auto bad=legal;const auto& later=*t::mill(w,city.mill).first_completions[0];
        bad.salt_spices_meals->recipe_commits[1].completed_tick=later.batch.started_tick+1;
        rejects([&]{(void)f.restore(bad);},"Earlier Grade5 completion overlapped an actually retained later Grade1 batch");
        check(w.snapshot()==legal,"Rejected mixed-grade completion forgery changed actual earned history");
    }t::valid(w);
}
void missing_inputs_full_storage_and_route_are_atomic() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,false,false);
    t::until(w,[&]{return w.building_staffed(city.mill)&&w.building_staffed(city.gateway);},"Missing-input control lacks paid staff");
    t::order(w,city.mill);
    t::until(w,[&]{return w.salt_spices_meals_state()->orders.back().completed_tick.has_value();},"Missing-Salt control failed real paid Spices return");
    t::until(w,[&]{const auto& raw=t::stock(w,city.mill).amounts;return raw[0]>0&&raw[1]>0&&raw[3]>0;},
        "Missing-Salt control never earned all three actual base ingredients");
    t::ticks(w,100);check(!t::mill(w,city.mill).active&&!t::mill(w,city.mill).grade5.completed&&
        t::supplements(w,city.mill).amounts[1]==2&&t::supplements(w,city.mill).recipe_consumed==sim::SupplementCounters{},
        "Three raw Foods+Spices manufactured missing Salt or consumed incomplete inputs");
    t::refused(w,sim::import_spices(city.mill),"Full supplement capacity admitted another prepaid order");
    const auto status=w.demolition_status(city.mill);
    check(!status.allowed&&!status.drain_supported&&status.reason.find("Salt/Spices")!=std::string::npos,
        "Actual held supplements lost their actionable Mill retirement refusal");
    t::refused(w,sim::begin_agriculture_drain(city.mill),"Mill Drain discarded or stranded actual held Spices");
    t::refused(w,sim::set_mill_recipe(city.mill,6),"Invalid grade changed paid recipe state");
    auto blocked=f.world();const auto other=t::build(blocked,true,true);
    t::f::buy(blocked,{sim::CommandType::RemoveRoad,{114,50}});
    t::refused(blocked,sim::import_spices(other.mill),"Disconnected gateway admitted a paid order");
    t::until(blocked,[&]{const auto& raw=t::stock(blocked,other.mill).amounts;
        return raw[0]>0&&raw[1]>0&&raw[2]>0&&raw[3]>0&&t::supplements(blocked,other.mill).amounts[0]>0;},
        "Salt-only control never earned all four distinct raw bases and actual Salt");
    const auto before=blocked.snapshot();t::ticks(blocked,100);
    check(!t::mill(blocked,other.mill).grade5.completed&&!t::mill(blocked,other.mill).active&&
        blocked.salt_spices_meals_state()->orders.empty()&&t::supplements(blocked,other.mill).received[0]>0,
        "Four raw Foods+actual Salt without Spices created Grade5 or failed to earn its Salt control");
    (void)before;t::valid(blocked);
}
void genuinely_paid_insufficient_funds_refuse_without_new_order() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,false,true);
    t::until(w,[&]{return w.building_staffed(city.mill)&&w.building_staffed(city.gateway);},"Insufficient-Funds control lacks actual staff");
    // Ordinary World road drags spend the real treasury. Each distinct cell
    // is genuinely built and paid; batching only shares derived route refresh.
    const auto initial_funds=w.treasury(),unit=w.construction_cost(sim::CommandType::PlaceRoad);
    const auto initial_spent=w.construction_spent_total(),initial_sequence=w.command_sequence(),
        initial_roads=w.roads_placed_total(),initial_tick=w.ticks();
    const auto initial_population=w.total_population();
    check(initial_funds>=12&&unit>0&&unit<=12,"Paid Funds control lacks a payable ordinary road budget");
    const auto needed=static_cast<std::size_t>((initial_funds-12)/unit+1);
    check(needed<=60U*200U,"Paid Funds control exceeds its bounded empty road-drag region");
    std::vector<sim::Cell> paid_cells;paid_cells.reserve(needed);
    // This disconnected serpentine stays away from all paid city bodies and
    // their access roads. The normal World batch validator admits every cell
    // and cardinal edge against the actual immutable map permissions.
    for(int y=1;y<=200&&paid_cells.size()<needed;++y)
        for(int column=0;column<60&&paid_cells.size()<needed;++column) {
            const sim::Cell cell{y%2 ? 1+column:60-column,y};
            check(w.object_at(cell)==sim::Object::Empty&&!w.building_owner_at(cell),
                "Paid road-drag setup selected an existing physical claim");
            paid_cells.push_back(cell);
        }
    for(std::size_t offset=0;offset<paid_cells.size();offset+=256) {
        const auto cells=std::span<const sim::Cell>(paid_cells).subspan(offset,std::min<std::size_t>(256,paid_cells.size()-offset));
        const auto planned=w.validate_road_batch(cells);
        const auto cost=static_cast<std::int64_t>(cells.size())*unit;
        check(planned.accepted&&planned.new_road_count==cells.size()&&planned.total_cost==cost,
            "Ordinary World refused a bounded contiguous paid road drag");
        const auto cash=w.treasury();const auto spent=w.construction_spent_total(),sequence=w.command_sequence(),roads=w.roads_placed_total();
        const auto result=w.execute_road_batch(cells);
        check(result.accepted&&result.changed&&w.treasury()==cash-cost&&
            w.construction_spent_total()==spent+static_cast<std::uint64_t>(cost)&&
            w.command_sequence()==sequence+cells.size()&&w.roads_placed_total()==roads+cells.size()&&w.ticks()==initial_tick,
            "Paid World road drag skipped a debit, construction receipt, command identity or zero-tick boundary");
        for(const auto cell:cells)check(w.object_at(cell)==sim::Object::Road&&!w.building_owner_at(cell),
            "Paid World road drag failed to materialize an actual purchased road cell");
    }
    const auto paid=static_cast<std::uint64_t>(needed)*static_cast<std::uint64_t>(unit);
    check(w.treasury()==initial_funds-static_cast<std::int64_t>(paid)&&
        w.construction_spent_total()==initial_spent+paid&&w.command_sequence()==initial_sequence+needed&&
        w.roads_placed_total()==initial_roads+needed&&w.ticks()==initial_tick&&w.total_population()==initial_population&&
        w.building_staffed(city.mill)&&w.building_staffed(city.gateway),
        "Paid road-drag precondition changed staffing, residents or ticks, or lost exact spending and physical receipts");
    std::cout<<"Paid road-drag setup cells="<<needed<<" spent="<<paid<<" treasury="<<w.treasury()<<" extra_ticks=0"<<std::endl;
    t::valid(w);
    check(w.treasury()>=0&&w.treasury()<12,"Paid road purchases did not establish the real insufficient-Funds boundary");
    const auto before=w.snapshot();const auto result=w.execute(sim::import_spices(city.mill));
    check(!result.accepted&&!result.changed&&result.reason.find("Funds")!=std::string::npos&&w.snapshot()==before,
        "Insufficient-Funds import changed payment, order, identity or reservation authority");
}
void supplement_endpoint_closure_preserves_paid_lifetimes() {
    t::Fixture f;auto empty=f.world();const auto city=t::build(empty,false,true);
    const auto funds=empty.treasury();const auto tick=empty.ticks();
    t::refused(empty,sim::begin_agriculture_drain(city.gateway),"Gateway Drain detached a live permanently bound Mill");
    t::f::buy(empty,sim::begin_agriculture_drain(city.mill));
    check(empty.demolition_status(city.mill).allowed,"Empty bound Mill cannot close after its genuine idle Drain");
    t::f::buy(empty,sim::demolish_building(city.mill));
    t::f::buy(empty,sim::begin_agriculture_drain(city.gateway));
    check(empty.demolition_status(city.gateway).allowed,"Gateway did not become removable after bound Mill actually retired");
    t::f::buy(empty,sim::demolish_building(city.gateway));
    check(empty.treasury()==funds&&empty.ticks()==tick&&empty.salt_spices_meals_state()->bindings.size()==1&&
        empty.agriculture_reconfiguration_state()->entries.size()==2&&!empty.building(city.mill).placed&&!empty.building(city.gateway).placed,
        "Closed supplement endpoints erased their binding, refunded money or skipped retirement history");
    t::ticks(empty,900);
    auto restored=f.restore(empty.snapshot());check(restored.snapshot()==empty.snapshot(),"Closed endpoint exact40 restore changed retained binding");t::valid(empty);
    auto late=empty.snapshot();auto& closed=*std::find_if(late.salt_spices_meals->stocks.begin(),late.salt_spices_meals->stocks.end(),
        [&](const auto& row){return row.building_id==city.mill;});
    const auto& binding=late.salt_spices_meals->bindings.front();
    closed.first_received[1]=sim::SupplementArrival{{binding.courier_id,1},city.gateway,10,1};
    closed.amounts[1]=1;closed.received[1]=1;
    rejects([&]{(void)f.restore(late);},"Closed bound Mill borrowed a later supplement arrival after actual Drain/removal");
}
void natural_fire_and_real_staff_gate_supplements() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,true,false);
    t::refused(w,sim::import_spices(city.mill),"An initially unstaffed city admitted a paid Caravan launch");
    for(const auto watch:city.watches)t::operate(w,watch,false);
    t::operate(w,city.mine,false);
    t::until(w,[&]{return w.building(city.mine).fire_risk>=95;},"Unprotected paid Mine never approached its actual fire deadline",5000);
    check(!w.building_on_fire(city.mine)&&w.building_staffed(city.mill),"Natural-fire control lost pre-ignition staffed production context");
    t::operate(w,city.mine,true);
    t::until(w,[&]{return w.building_on_fire(city.mine);},"Unprotected paid Mine never actually ignited",500);
    const auto mine=w.salt_spices_meals_state()->mines.front();
    check(mine.productive_ticks>0&&mine.productive_ticks<sim::salt_mine_work_per_portion*sim::salt_mine_deposit&&
        t::supplements(w,city.mine).amounts[0]<sim::salt_mine_capacity,
        "Natural Mine-fire control was vacuously stopped by a full stock or exhausted deposit");
    t::ticks(w,1);check(w.building_on_fire(city.mine)&&w.salt_spices_meals_state()->mines.front()==mine,
        "Actually burning Mine earned work, extraction or stock");
    check(w.building_on_fire(city.mill)||w.building_on_fire(city.gateway),"Import fire control lacks an actual burning endpoint");
    t::refused(w,sim::import_spices(city.mill),"Actually burning source/gateway changed prepaid import authority");t::valid(w);
}
void actual_mill_fire_preserves_committed_grade5_inputs() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,true,false);t::order(w,city.mill);
    t::until(w,[&]{return t::mill(w,city.mill).active&&t::mill(w,city.mill).active->grade==5;},
        "Mill-fire control lacks actual Grade5 physical inputs and work");
    t::operate(w,city.mill,false);for(const auto watch:city.watches)t::operate(w,watch,false);
    t::until(w,[&]{return w.building_on_fire(city.mill);},"Paid Mill never entered actual unprotected fire",10000);
    const auto committed=t::mill(w,city.mill);const auto consumed=t::stock(w,city.mill).consumed;
    const auto supplements=t::supplements(w,city.mill).recipe_consumed;
    check(committed.active.has_value(),"Paused Grade5 batch disappeared before actual Mill fire");
    t::operate(w,city.mill,true);t::ticks(w,20);
    check(w.building_on_fire(city.mill)&&t::mill(w,city.mill)==committed&&
        t::stock(w,city.mill).consumed==consumed&&t::supplements(w,city.mill).recipe_consumed==supplements,
        "Actually burning Mill advanced Grade5 work, fabricated output or repeated raw/supplement debits");
    const auto restored=f.restore(w.snapshot());check(restored.snapshot()==w.snapshot(),"Burning Grade5 exact restore lost its actual recipe/input history");
}
void isolated_mine_partial_work_cannot_borrow_after_its_last_extraction() {
    t::Fixture f;auto w=f.world();const auto city=t::p::build(w);t::operate(w,city.mill,false);
    const auto mine=t::purchase(w,sim::CommandType::PlaceOriginalSaltMine,{115,110});
    t::until(w,[&]{const auto n=w.salt_spices_meals_state()->mines.front().productive_ticks;return n>80&&n%80>0;},
        "Isolated source-work control never earned one extraction plus actual partial work");
    const auto legal=w.snapshot();check(legal.salt_spices_meals->trips.empty()&&
        legal.salt_spices_meals->mines.front().extracted_ticks.size()==1&&t::supplements(w,mine).amounts[0]==1,
        "Isolated partial-Mine control unexpectedly includes a prior physical dispatch");
    auto bad=legal;auto& history=bad.salt_spices_meals->mines.front();history.extracted_ticks.back()=bad.ticks;history.first_extracted_tick=bad.ticks;
    rejects([&]{(void)f.restore(bad);},"Mine partial productive work borrowed time after its latest real extraction epoch");
    check(w.snapshot()==legal,"Rejected partial-Mine work forgery changed actual earned state");t::valid(w);
}
void two_paid_mines_coincident_arrivals_keep_actual_courier_order() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,false,true);
    const auto near=t::purchase(w,sim::CommandType::PlaceOriginalSaltMine,{115,110});
    const auto far=t::purchase(w,sim::CommandType::PlaceOriginalSaltMine,{115,113});
    t::operate(w,near,false);t::operate(w,far,false);
    for(int y=110;y<=113;++y)t::f::buy(w,{sim::CommandType::PlaceRoad,{114,y}});
    t::until(w,[&]{return w.unemployed_workers()>=34&&w.building_staffed(city.mill);},
        "Two-Mine synchronization never earned enough ordinary shared workforce");
    t::operate(w,near,true);t::operate(w,far,true);
    check(w.building_staffed(near)&&w.building_staffed(far),"Both actual paid Mines are not fully staffed before synchronization");
    const auto route_near=w.find_building_route(near,city.mill),route_far=w.find_building_route(far,city.mill);
    check(route_near&&route_far&&route_far->size()>route_near->size(),"Paid two-Mine routes lack the required distinct real travel lengths");
    const auto delay=5*(route_far->size()-route_near->size());check(delay>0&&delay<80,"Mine route drift exceeds one finite work cycle");
    const auto near_actor=channel(w,near,sim::CourierRole::SaltMineCourier),far_actor=channel(w,far,sim::CourierRole::SaltMineCourier);
    check(near_actor<far_actor,"Paid Mine channels lost monotone construction identity");
    t::until(w,[&]{return w.salt_spices_meals_state()->mines[0].productive_ticks==80-delay;},
        "Near Mine never reached its genuinely earned synchronization work prefix");
    t::operate(w,near,false);
    t::until(w,[&]{return !w.salt_spices_meals_state()->trips.empty();},"Far Mine never earned/dispatched its first physical Salt portion");
    check(w.salt_spices_meals_state()->trips.front().source==far&&w.salt_spices_meals_state()->trips.front().loaded==1,
        "Far Mine did not own the first actual dispatch");
    t::operate(w,near,true);
    t::until(w,[&]{return t::supplements(w,city.mill).received[0]==2;},"Two synchronized physical Mine trips never arrived");
    const auto& trips=w.salt_spices_meals_state()->trips;check(trips.size()==2&&trips[0].arrived_tick&&trips[1].arrived_tick&&
        trips[0].arrived_tick==trips[1].arrived_tick&&trips[0].transfer.courier_id==far_actor&&
        trips[1].transfer.courier_id==near_actor&&t::supplements(w,city.mill).amounts[0]==2&&
        t::supplements(w,city.mill).first_received[0]->transfer.courier_id==near_actor,
        "Coincident Salt arrival chose dispatch-journal order instead of the actual ascending courier move order");
    const auto restored=f.restore(w.snapshot());check(restored.snapshot()==w.snapshot(),"Two-Mine coincident receipt lost exact source-bound restore");t::valid(w);
}
void interrupted_shop_grade5_delivery_returns_the_exact_physical_meals() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,true,false);t::order(w,city.mill);
    const auto actor=channel(w,city.shop,sim::CourierRole::OriginalMealsToHouse);
    t::until(w,[&]{const auto& c=w.courier(actor);if(c.phase!=sim::CourierPhase::ToWarehouse||!c.edge_progress)return false;
        const auto& trip=food_trip(w,actor);return trip.loaded[11]>trip.delivered[11]+trip.returned[11];},
        "Interrupted-Shop control never earned an actual loaded begun Grade5 House trip");
    const auto begun=w.courier(actor);const auto loaded=food_trip(w,actor);const auto received=t::stock(w,loaded.target).received[11];
    t::operate(w,city.shop,false);const auto before=t::stock(w,city.shop);
    check(w.courier(actor).phase==sim::CourierPhase::Returning&&w.courier(actor).edge_progress==begun.edge_progress&&
        food_trip(w,actor).loaded==loaded.loaded&&food_trip(w,actor).delivered[11]==0&&food_trip(w,actor).returned[11]==0&&
        t::stock(w,loaded.target).received[11]==received,"Shop interruption rewound an actual begun edge, discarded cargo or granted a House arrival");
    auto restored=f.restore(w.snapshot());
    for(int n=0;n<31;++n){w.tick();restored.tick();check(w.snapshot()==restored.snapshot(),"Interrupted loaded Grade5 return diverged on exact restore");}
    t::until(w,[&]{return food_trip(w,actor).phase==sim::OriginalGoodsTransferPhase::Returned;},
        "Paused Shop never settled its actual loaded Grade5 return");
    const auto& returned=food_trip(w,actor);check(returned.returned==loaded.loaded&&returned.delivered==sim::ProcessedFoodAmounts{}&&
        t::stock(w,city.shop).amounts[11]==before.amounts[11]+loaded.loaded[11]&&
        t::stock(w,city.shop).returned[11]==before.returned[11]+static_cast<std::uint64_t>(loaded.loaded[11])&&
        t::stock(w,loaded.target).received[11]==received,"Physical Shop return lost its exact grade, reservation or one-time credit");
    const auto terminal=t::stock(w,city.shop).returned[11];t::ticks(w,20);
    check(t::stock(w,city.shop).returned[11]==terminal,"Settled Grade5 return credited a second time");
    t::operate(w,city.shop,true);
    t::until(w,[&]{return t::consumed5(w)>0;},"Actually resumed Shop never restored real Grade5 House consumption");t::valid(w);
}
void raw_food_remains_real_consumable_and_processable_input(std::size_t kind) {
        t::Fixture f;
        if(kind==5) {
            // Independent complete encoded geography; the real Quay/Boat
            // still owns finite work, cargo, physical unload and receipts.
            for(int y=95;y<=103;++y)for(int x=94;x<=108;++x)f.raw[std::size_t(y)*228U+std::size_t(x)]=4U;
            f.rebind_source();
        }
        auto w=f.world();const std::array<std::size_t,1> only{kind};
        const auto city=t::p::build(w,kind<5?std::span<const std::size_t>(only):std::span<const std::size_t>{});
        t::f::buy(w,sim::set_mill_recipe(city.mill,1));t::operate(w,city.shop,false);
        if(kind>=5)t::operate(w,city.farm,false);
        if(kind==5) {
            for(int x=95;x<=100;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,105}});
            for(int y=106;y<109;++y)t::f::buy(w,{sim::CommandType::PlaceRoad,{95,y}});
            t::q::g::quay(w,{100,103});
        }else if(kind==6) {
            for(int y=46;y<109;++y)t::f::buy(w,{sim::CommandType::PlaceRoad,{89,y}});
            for(int x=84;x<89;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,46}});
            t::q::h::tent(w);
        }
        const auto actual_raw_use=[&]{
            std::uint64_t n=0;
            for(const auto& row:w.processed_food_state()->stocks)
                if(sim::original_house_kind(w.building(row.building_id).kind))n+=row.consumed[kind];
            return n;
        };
        t::until(w,[&]{return t::mill(w,city.mill).ingredients_consumed[0][kind]>0&&
            t::mill(w,city.mill).completed_by_grade[0]>0&&actual_raw_use()>0;},
            "Rule40 raw kind="+std::to_string(kind)+" never earned actual origin→Mill input and separate raw House consumption",50000);
        check(t::mill(w,city.mill).grade5.completed==0&&w.salt_spices_meals_state()->orders.empty()&&
            t::mill(w,city.mill).first_completions[0]->batch.supplements==std::array<std::uint8_t,2>{},
            "Existing seven-raw/Grade1 path acquired free supplements or Grade5 authority");t::valid(w);
}
void finite_paid_offer_exhausts_after_eight_actual_orders() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,true,false);
    for(std::size_t order=0;order<sim::supplement_order_limit;++order) {
        t::order(w,city.mill);
        t::until(w,[&]{const auto& state=*w.salt_spices_meals_state();return state.orders.back().completed_tick&&
            t::supplements(w,city.mill).amounts[1]==0;},"Paid finite order failed actual return and genuine recipe consumption",50000);
        check(w.salt_spices_meals_state()->orders.size()==order+1,
            "One paid finite request allocated duplicate order lifetimes");
    }
    check(w.supplement_status(city.mill).external_spices_remaining==0&&
        w.supplement_status(city.mill).import_funds_spent==96&&
        t::supplements(w,city.mill).recipe_consumed[1]==16,
        "Eight real paid orders did not exactly consume the finite authored Spices offer");
    t::refused(w,sim::import_spices(city.mill),"Ninth Spices order replenished finite supply or charged money");
    const auto legal=w.snapshot();auto forged=legal;forged.salt_spices_meals->orders.push_back(forged.salt_spices_meals->orders.back());
    rejects([&]{(void)f.restore(forged);},"Ninth forged paid order exceeded immutable journal/supply bounds");
    check(legal.salt_spices_meals->recipe_commits.size()==16&&legal.salt_spices_meals->orders[1].completed_tick,
        "Future-loan control lacks real later import and exact paid recipe debits");
    auto future_loan=legal;future_loan.salt_spices_meals->recipe_commits[2].tick=*legal.salt_spices_meals->orders[1].completed_tick-1;
    rejects([&]{(void)f.restore(future_loan);},"Third Grade5 debit borrowed a Spices portion from the future second actual return");
    check(w.snapshot()==legal,"Rejected finite-supply restore changed actual paid city");t::valid(w);
}
void loaded_caravan_cut_and_hostile_authority() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,true,false);t::order(w,city.mill);
    t::until(w,[&]{return w.salt_spices_meals_state()->orders.back().boundary_tick.has_value();},"Cut control never loaded real Spices");
    t::refused(w,sim::begin_agriculture_drain(city.mill),"Mill Drain abandoned an actual prepaid/loaded Caravan order");
    t::refused(w,sim::begin_agriculture_drain(city.gateway),"Gateway Drain detached a live paid Caravan commitment");
    t::refused(w,sim::demolish_building(city.mine),"Salt Mine retirement erased its finite lifetime deposit");
    t::f::buy(w,{sim::CommandType::RemoveRoad,{114,50}});t::ticks(w,850);
    check(!w.salt_spices_meals_state()->orders.back().completed_tick&&w.supplement_status(city.mill).physical_cargo==2&&
        t::supplements(w,city.mill).amounts[1]==0,"Road cut discarded, teleported or duplicated loaded Caravan cargo");
    const auto legal=w.snapshot();
    const auto reject=[&](auto mutate,const char* why){auto bad=legal;mutate(bad);rejects([&]{(void)f.restore(bad);},why);check(w.snapshot()==legal,"Hostile restore mutated live authority");};
    reject([](auto& s){s.salt_spices_meals.reset();},"Missing supplement authority accepted");
    reject([](auto& s){s.food_processing.reset();},"Missing processing authority accepted or dereferenced");
    reject([](auto& s){s.processed_food.reset();},"Missing sole Food authority accepted or dereferenced");
    reject([](auto& s){s.original_economy.reset();},"Missing paid Original economy accepted or dereferenced");
    reject([](auto& s){s.original_production.reset();},"Missing production/fire authority accepted or dereferenced");
    reject([](auto& s){s.fishing.reset();},"Missing inherited Fishing authority accepted or dereferenced");
    reject([](auto& s){s.hunting.reset();},"Missing inherited Hunting authority accepted or dereferenced");
    reject([](auto& s){s.physical_food_growers.reset();},"Missing physical crop-origin authority accepted or dereferenced");
    reject([](auto& s){s.salt_spices_meals->orders.push_back(s.salt_spices_meals->orders.back());},"Duplicate paid import accepted");
    reject([](auto& s){s.salt_spices_meals->next_caravan_id=1;},"Caravan highwater reused a paid lifetime");
    reject([](auto& s){s.salt_spices_meals->orders.back().completed_tick=s.ticks;},"Invented paid return receipt accepted");
    reject([](auto& s){s.salt_spices_meals->orders.back().boundary_tick.reset();},"Loaded Caravan accepted without a boundary origin");
    reject([&](auto& s){for(auto& b:s.buildings)if(b.id==city.mill)b.cell={INT32_MIN,INT32_MAX};},
        "Extreme Mill coordinates overflowed physical supplement travel validation");
    reject([&](auto& s){for(auto& b:s.buildings)if(b.id==city.mine)b.cell={INT32_MAX,INT32_MIN};},
        "Extreme Salt Mine coordinates bypassed complete footprint bounds");
    reject([](auto& s){const auto id=s.salt_spices_meals->orders.back().courier_id;for(auto& c:s.couriers)if(c.id==id)c.phase=sim::CourierPhase::IdleAtWorkshop;},
        "Live paid import accepted an idle Caravan channel");
    reject([](auto& s){const auto id=s.salt_spices_meals->orders.back().courier_id;for(auto& c:s.couriers)if(c.id==id)c.path.clear();},
        "Live paid import accepted an empty physical path");
    reject([](auto& s){s.salt_spices_meals->stocks.front().amounts[0]+=1;},"Invented supplement stock accepted");
    reject([](auto& s){s.salt_spices_meals->mines.front().productive_ticks+=80;},"Invented Salt extraction accepted");
    reject([](auto& s){s.treasury+=12;},"Invented import refund/funds accepted");
    const auto delivered=std::find_if(legal.salt_spices_meals->trips.begin(),legal.salt_spices_meals->trips.end(),
        [](const auto& trip){return trip.delivered>0;});
    check(delivered!=legal.salt_spices_meals->trips.end(),"Hostile Salt-trip control lacks an actual delivered physical portion");
    const auto delivered_index=static_cast<std::size_t>(delivered-legal.salt_spices_meals->trips.begin());
    reject([&](auto& s){s.salt_spices_meals->trips[delivered_index].arrived_tick.reset();},
        "Delivered Salt without arrival was dereferenced or accepted");
    reject([&](auto& s){s.salt_spices_meals->trips[delivered_index].loaded=INT32_MAX;},
        "Unbounded Salt quantities reached reconstruction arithmetic");
    reject([&](auto& s){s.salt_spices_meals->trips[delivered_index].delivered=-1;},
        "Negative delivered Salt was converted to unsigned history");
    reject([&](auto& s){s.salt_spices_meals->trips[delivered_index].resource=static_cast<sim::SupplementResource>(255);},
        "Unknown supplement resource indexed a stock array");
    reject([&](auto& s){s.salt_spices_meals->trips.push_back(s.salt_spices_meals->trips[delivered_index]);},
        "Duplicate physical Salt lifetime accepted");
    reject([](auto& s){auto& mine=s.salt_spices_meals->mines.front();
        s.salt_spices_meals->trips.front().dispatched_tick=mine.extracted_ticks.front()-1;},
        "Salt dispatch borrowed an extracted portion from the future first source-work completion");
    t::f::buy(w,{sim::CommandType::PlaceRoad,{114,50}});
    t::until(w,[&]{return w.salt_spices_meals_state()->orders.back().completed_tick.has_value();},"Restored paid road never settled preserved cargo");
    t::valid(w);
}
} // namespace
int main(int argc,char** argv){try {
    struct Scenario {std::string_view name;void (*action)();};
    // Each entry starts a fresh paid World. The seven raw entries preserve
    // every iteration of the former independent seven-kind loop exactly once.
    const std::array<Scenario,20> scenarios{{
        {"paid-model",explicit_paid_model_and_historical_boundary},
        {"recipe-four-bases-spices",[]{grade5_recipe_real_arrivals_and_consumption(false);}},
        {"recipe-three-bases-salt-spices-12k",[]{grade5_recipe_real_arrivals_and_consumption(true);}},
        {"missing-inputs-storage",missing_inputs_full_storage_and_route_are_atomic},
        {"paid-insufficient-funds",genuinely_paid_insufficient_funds_refuse_without_new_order},
        {"closed-endpoints",supplement_endpoint_closure_preserves_paid_lifetimes},
        {"natural-fire-staff",natural_fire_and_real_staff_gate_supplements},
        {"mill-fire",actual_mill_fire_preserves_committed_grade5_inputs},
        {"mine-partial-work",isolated_mine_partial_work_cannot_borrow_after_its_last_extraction},
        {"two-mine-arrivals",two_paid_mines_coincident_arrivals_keep_actual_courier_order},
        {"interrupted-shop",interrupted_shop_grade5_delivery_returns_the_exact_physical_meals},
        {"raw-wheat",[]{raw_food_remains_real_consumable_and_processable_input(0);}},
        {"raw-millet",[]{raw_food_remains_real_consumable_and_processable_input(1);}},
        {"raw-rice",[]{raw_food_remains_real_consumable_and_processable_input(2);}},
        {"raw-cabbage",[]{raw_food_remains_real_consumable_and_processable_input(3);}},
        {"raw-beancurd",[]{raw_food_remains_real_consumable_and_processable_input(4);}},
        {"raw-fish",[]{raw_food_remains_real_consumable_and_processable_input(5);}},
        {"raw-meat",[]{raw_food_remains_real_consumable_and_processable_input(6);}},
        {"finite-eight-orders",finite_paid_offer_exhausts_after_eight_actual_orders},
        {"loaded-caravan-hostile",loaded_caravan_cut_and_hostile_authority}
    }};
    if(argc==2&&std::string_view(argv[1])=="--list") {
        for(const auto& scenario:scenarios)std::cout<<scenario.name<<'\n';return 0;
    }
    std::string_view selected;
    if(argc!=1) {
        if(argc!=3||std::string_view(argv[1])!="--case") {
            std::cerr<<"Usage: "<<argv[0]<<" [--case NAME | --list]\n";return 2;
        }
        selected=argv[2];
        if(std::none_of(scenarios.begin(),scenarios.end(),[&](const auto& s){return s.name==selected;})) {
            std::cerr<<"Unknown Salt/Spices scenario: "<<selected<<'\n';return 2;
        }
    }
    for(const auto& scenario:scenarios) {
        if(!selected.empty()&&scenario.name!=selected)continue;
        const auto start=std::chrono::steady_clock::now();
        std::cout<<"BEGIN "<<scenario.name<<std::endl;
        try{scenario.action();}catch(const std::exception& e) {
            std::cout<<"FAIL "<<scenario.name<<" seconds="<<
                std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;
            throw std::runtime_error(std::string(scenario.name)+": "+e.what());
        }
        std::cout<<"PASS "<<scenario.name<<" seconds="<<
            std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;
    }
    std::cout<<"Selected Salt/Spices paid World scenarios passed"<<std::endl;return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
