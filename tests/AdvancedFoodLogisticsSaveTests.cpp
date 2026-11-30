#include "AdvancedFoodLogisticsFixture.h"
#include "persistence/RecoveryStore.h"
#include <chrono>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>
#include <string_view>

namespace {
namespace t=oe_advanced_food_logistics_fixture;
namespace sim=t::sim;
namespace save=t::save;
namespace fs=std::filesystem;
using Json=nlohmann::json;
using t::check;
template<class Action>void rejects(Action action,const char* why){
    try{action();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
std::map<fs::path,std::string> inventory(const fs::path& root){
    std::map<fs::path,std::string> result;
    for(const auto& entry:fs::recursive_directory_iterator(root))if(entry.is_regular_file())
        result.emplace(fs::relative(entry.path(),root),t::f::read_text(entry.path()));
    return result;
}
bool loaded(const sim::World& w,sim::BuildingId source,sim::BuildingId target={},std::size_t slot=12){
    for(const auto& trip:w.processed_food_state()->trips)if(trip.source==source&&
        (target==sim::BuildingId{}||trip.target==target)&&trip.phase==sim::OriginalGoodsTransferPhase::Loaded&&
        (slot==12?t::cargo(trip)>0:trip.loaded[slot]>trip.delivered[slot]+trip.returned[slot]))return true;
    return false;
}
const sim::FoodRoutingDispatchWitness& dispatch(const sim::World& w,sim::CourierId actor){
    for(const auto& row:w.advanced_food_logistics_state()->dispatches)if(row.transfer.courier_id==actor)return row;
    throw std::runtime_error("Actual routed Food courier lost its latest policy witness");
}
template<class EditJson>
void chronology_refusal(const t::Fixture& f,const sim::World& control,const sim::WorldSnapshot& bad,
        const char* label,EditJson edit_json,const char* reason){
    const auto source_map=t::f::read_text(f.root.data/f.map_relative),source_model=t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt");
    const auto filename=std::string(label)+".json";const auto target=f.root.path/filename;
    (void)t::roundtrip(f,control,filename.c_str());const auto canonical=t::f::read_text(target);auto json=Json::parse(canonical);edit_json(json);
    const auto supplied=json.dump();const auto unchanged=control.snapshot();auto forged=f.document(control);forged.world=bad;
    save::RecoveryStore bank(f.root.path/(std::string(label)+"-recovery"),f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto id=bank.create_history(f.document(control),f.mask());const auto published=inventory(bank.root());
    const auto exact_refusal=[&](auto action){try{action();}catch(const std::exception& e){
        if(std::string_view(e.what())!=reason)throw std::runtime_error(std::string("Chronology forgery hit an unrelated rejection: ")+e.what()+"; expected: "+reason);
        return;}throw std::runtime_error("Forged paid/movement chronology was published");};
    exact_refusal([&]{(void)f.restore(bad);});t::f::write_text(target,supplied);
    exact_refusal([&]{(void)f.restore(save::read_save(target));});check(t::f::read_text(target)==supplied,"Rejected chronology reader rewrote supplied bytes");
    t::f::write_text(target,canonical);exact_refusal([&]{save::write_save(target,forged,f.root.data,f.mask());});
    exact_refusal([&]{(void)bank.write_checkpoint(id,forged,f.mask());});
    check(control.snapshot()==unchanged&&t::f::read_text(target)==canonical&&inventory(bank.root())==published&&
        t::f::read_text(f.root.data/f.map_relative)==source_map&&t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt")==source_model,
        "Rejected chronology changed actual World, canonical save, Recovery or source bytes");
}
struct Checkpoints {
    const t::Fixture& fixture;
    save::RecoveryStore recovery;
    std::string history;
    unsigned count=0;
    Checkpoints(const t::Fixture& f,const sim::World& w,const char* name):fixture(f),
        recovery(f.root.path/name,f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction),
        history(recovery.create_history(f.document(w),f.mask())){}
    void save(const sim::World& w,const char* label){
        const auto name=std::to_string(count++)+"-"+label+".json";
        auto restored=t::roundtrip(fixture,w,name.c_str());auto expected=w;
        const auto bytes=t::f::read_text(fixture.root.path/name);const auto json=Json::parse(bytes);
        check(json.at("schema_version")==57&&json.at("rules").at("version")==41&&
            json.at("rules").at("advanced_food_logistics")==sim::advanced_food_logistics_contract&&
            json.at("rules").at("advanced_food_logistics_revision")==1&&json.at("rules").contains("salt_spices_meals")&&
            json.at("world").at("advanced_food_logistics").at("revision")==1&&
            json.at("world").at("processed_food").at("stocks")[0].at("amounts").size()==12,
            "Exact57 lost inherited contracts or changed sole Food width");
        for(int tick=0;tick<64;++tick){expected.tick();restored.tick();check(expected.snapshot()==restored.snapshot(),"Exact57 loaded continuation diverged");}
        const auto entry=recovery.write_checkpoint(history,fixture.document(w),fixture.mask());
        check(entry.loadable()&&entry.schema==57&&entry.rule_version==41&&entry.tick==w.ticks()&&
            t::f::read_text(entry.path)==bytes&&fixture.restore(save::read_save(entry.path)).snapshot()==w.snapshot(),
            "Recovery changed actual Food cargo, policy, receipt or consumption authority");
    }
};
t::Scene earn_warehouse_input(sim::World& w){
    const std::array<std::size_t,1> wheat{0};const auto city=t::build(w,wheat);
    for(auto id:{city.market,city.mill,city.shop,city.warehouse2})t::operate(w,id,false);
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);
    t::until(w,[&]{return t::stock(w,city.warehouse1).received[0]>0;},"Save control never earned real Farm→Warehouse input");
    t::operate(w,city.farm,false);return city;
}
void relay(){
    t::Fixture f;auto w=f.world();const auto city=earn_warehouse_input(w);
    Checkpoints checkpoints(f,w,"relay57-recovery");checkpoints.save(w,"earned-warehouse-input");
    t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Markets);t::operate(w,city.warehouse2,true);
    t::until(w,[&]{return loaded(w,city.warehouse1,city.warehouse2);},"Save control never loaded actual Warehouse relay");
    const auto actor=t::channel(w,city.warehouse1);const auto before_couriers=w.snapshot().couriers;const auto before_trip=t::trip(w,actor);
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Houses);
    const auto& witness=dispatch(w,actor);
    check(w.snapshot().couriers==before_couriers&&t::trip(w,actor)==before_trip&&witness.transfer==before_trip.transfer&&
        witness.route==static_cast<std::uint8_t>(sim::WarehouseFoodRouteMode::Relay)&&witness.relay_target==city.warehouse2&&
        !witness.accepted_tick&&!witness.returned_tick,
        "Future routing command rewrote an actual loaded relay or its old-policy evidence");
    checkpoints.save(w,"loaded-relay-new-future-policy");
    auto early_future=w.snapshot();const auto warehouse_policy=std::find_if(early_future.advanced_food_logistics->warehouses.begin(),
        early_future.advanced_food_logistics->warehouses.end(),[&](const auto& row){return row.warehouse_id==city.warehouse1;});
    check(warehouse_policy!=early_future.advanced_food_logistics->warehouses.end()&&warehouse_policy->command_sequence>witness.command_sequence&&
        warehouse_policy->configured_tick>=witness.dispatch_tick&&witness.dispatch_tick>w.building(city.warehouse1).placed_tick+1,
        "Future Warehouse policy hostile lacks its later real command and otherwise legal paid epoch");
    warehouse_policy->configured_tick=witness.dispatch_tick-1;
    chronology_refusal(f,w,early_future,"warehouse-future-policy-before-dispatch",[&](auto& j){for(auto& row:j["world"]["advanced_food_logistics"]["warehouses"])
        if(row["warehouse_id"]==static_cast<std::uint32_t>(city.warehouse1))row["configured_tick"]=witness.dispatch_tick-1;},
        "Warehouse dispatch cannot borrow a future or different route configuration");
    t::until(w,[&]{return t::stock(w,city.warehouse2).received[0]>0;},"Restorable physical relay never accepted at Warehouse2");
    check(t::warehouse_history(w,city.warehouse2).first_received[0]->source==city.warehouse1,
        "Saved relay borrowed another source's Warehouse receipt");checkpoints.save(w,"accepted-relay");
    t::operate(w,city.market,true);
    t::until(w,[&]{return t::house_consumed(w,0)>0;},"Saved relay never reached ordinary actual House consumption");
    checkpoints.save(w,"relay-house-consumed");t::valid(w);
}
void house(){
    t::Fixture f;auto w=f.world();const auto city=earn_warehouse_input(w);
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Houses);
    t::until(w,[&]{return loaded(w,city.warehouse1);},"Direct Warehouse→House control never loaded physical Food");
    const auto actor=t::channel(w,city.warehouse1);const auto recipient=t::trip(w,actor).target;
    check(sim::original_house_kind(w.building(recipient).kind),"Direct loaded save selected a non-House");
    Checkpoints checkpoints(f,w,"house57-recovery");checkpoints.save(w,"loaded-warehouse-house");
    t::until(w,[&]{return t::house_consumed(w,0)>0;},"Direct Warehouse cargo never reached actual House consumption");
    check(t::stock(w,city.market).received[0]==0&&t::warehouse_history(w,city.warehouse1).first_delivered[0],
        "Direct House save borrowed Market input or omitted its real Warehouse acceptance");
    checkpoints.save(w,"direct-house-consumed");t::valid(w);
}
void grade5_market(){
    t::Fixture f;auto w=f.world();const auto city=t::earn_grade5(w);
    Checkpoints checkpoints(f,w,"market-grade5-57-recovery");checkpoints.save(w,"earned-grade5");
    t::until(w,[&]{return loaded(w,city.shop,city.market,11);},"Grade5 save never loaded actual Shop→parentMarket cargo");
    checkpoints.save(w,"loaded-grade5-shop-market");
    const auto shop_actor=t::channel(w,city.shop,sim::CourierRole::OriginalMealsToHouse);
    const auto shop_dispatch=dispatch(w,shop_actor);const auto shop_trip=t::trip(w,shop_actor);const auto shop_couriers=w.snapshot().couriers;
    t::shop_route(w,city.shop,sim::ShopMealRouteMode::DirectHouse);
    auto early_shop_policy=w.snapshot();const auto current_shop=std::find_if(early_shop_policy.advanced_food_logistics->shops.begin(),
        early_shop_policy.advanced_food_logistics->shops.end(),[&](const auto& row){return row.shop_id==city.shop;});
    check(w.snapshot().couriers==shop_couriers&&t::trip(w,shop_actor)==shop_trip&&dispatch(w,shop_actor)==shop_dispatch&&
        current_shop!=early_shop_policy.advanced_food_logistics->shops.end()&&current_shop->command_sequence>shop_dispatch.command_sequence&&
        current_shop->configured_tick>=shop_dispatch.dispatch_tick&&shop_dispatch.dispatch_tick>w.building(city.shop).placed_tick+1&&
        shop_dispatch.route==static_cast<std::uint8_t>(sim::ShopMealRouteMode::ParentMarket),
        "Future Shop policy hostile lacks a real later command preserving actual loaded parent-Market cargo");
    current_shop->configured_tick=shop_dispatch.dispatch_tick-1;
    chronology_refusal(f,w,early_shop_policy,"shop-future-policy-before-dispatch",[&](auto& j){for(auto& row:j["world"]["advanced_food_logistics"]["shops"])
        if(row["shop_id"]==static_cast<std::uint32_t>(city.shop))row["configured_tick"]=shop_dispatch.dispatch_tick-1;},
        "Shop dispatch cannot borrow a future or different route configuration");
    t::shop_route(w,city.shop,sim::ShopMealRouteMode::ParentMarket);
    t::until(w,[&]{return t::market_history(w,city.market).first_meals[4].has_value();},"Market never received its real Grade5 first meal");
    checkpoints.save(w,"market-grade5-first-receipt");
    t::until(w,[&]{return loaded(w,city.market,{},11);},"Grade5 save never loaded actual Market→House cargo");
    checkpoints.save(w,"loaded-grade5-market-house");
    const auto market_actor=t::channel(w,city.market,sim::CourierRole::OriginalFoodToHouse);
    const auto& actual_market=w.courier(market_actor);const auto& first_input=*t::market_history(w,city.market).first_meals[4];
    check(actual_market.phase==sim::CourierPhase::ToWarehouse&&!actual_market.route_pending&&actual_market.path.size()>=3&&
        t::stock(w,actual_market.target).received[11]==0&&first_input.tick<w.ticks(),
        "Market input-age hostile lacks a genuine first loaded Grade5 trip before any House Grade5 arrival");
    auto premature=w.snapshot();auto market_position=std::find_if(premature.couriers.begin(),premature.couriers.end(),
        [&](const auto& c){return c.id==market_actor;});
    check(market_position!=premature.couriers.end(),"Market input-age hostile lost its actual counted courier");
    market_position->path_vertex=market_position->path.size()-2;market_position->edge_progress=4;
    const auto required_work=std::uint64_t(sim::footprint_distance(w.building(city.market).cell,{1,1},
        market_position->path[market_position->path_vertex],{1,1}))*5+4;
    check(required_work>w.ticks()-first_input.tick&&market_position->path_vertex>=actual_market.path_vertex,
        "Market input-age control has enough real elapsed work for the forged advanced path position");
    chronology_refusal(f,w,premature,"market-grade5-before-input-work",[&](auto& j){for(auto& row:j["world"]["couriers"])
        if(row["id"]==static_cast<std::uint32_t>(market_actor)){row["path_vertex"]=market_position->path_vertex;row["edge_progress"]=4;}},
        "Market Food position predates its actual typed input work");
    t::until(w,[&]{return t::consumption_witness5(w)&&t::consumed5(w)>0;},"Market Grade5 never reached the sole ordinary House sink");
    check(t::market_history(w,city.market).first_meals[4]->source==city.shop&&
        t::mill(w,city.mill).grade5.completed&&t::supplements(w,city.mill).recipe_consumed[1],
        "Saved Market Grade5 lacks actual Shop, recipe or finite Spices origin");
    checkpoints.save(w,"actual-market-grade5-consumption");t::valid(w);
}
void hostile(){
    t::Fixture f;auto w=f.world();const auto city=earn_warehouse_input(w);
    t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Markets);t::operate(w,city.warehouse2,true);
    t::until(w,[&]{return loaded(w,city.warehouse1,city.warehouse2);},"Hostile57 control lacks a real paid loaded relay");
    const auto path=f.root.path/"hostile57.json";(void)t::roundtrip(f,w,"hostile57.json");
    const auto bytes=t::f::read_text(path);const auto original=Json::parse(bytes);const auto legal=w.snapshot();
    check(original["world"]["advanced_food_logistics"]["dispatches"].size()>0&&
        original["world"]["advanced_food_logistics"]["dispatches"][0].contains("accepted_tick")&&
        original["world"]["advanced_food_logistics"]["dispatches"][0].contains("returned_tick"),
        "Hostile57 control lacks exact latest routing chronology fields");
    const auto reject=[&](auto edit,const char* why){auto json=original;edit(json);const auto supplied=json.dump();t::f::write_text(path,supplied);
        rejects([&]{(void)f.restore(save::read_save(path));},why);check(w.snapshot()==legal&&t::f::read_text(path)==supplied,
            "Rejected57 changed actual live authority or supplied hostile bytes");t::f::write_text(path,bytes);};
    reject([](auto& j){j["rules"].erase("advanced_food_logistics");},"Missing57 marker accepted");
    reject([](auto& j){j["rules"]["advanced_food_logistics"]="other";},"Wrong57 marker accepted");
    reject([](auto& j){j["rules"]["advanced_food_logistics_revision"]=2;},"Wrong57 revision accepted");
    reject([](auto& j){j["rules"].erase("salt_spices_meals");},"Missing inherited56 marker accepted");
    reject([](auto& j){j["world"].erase("advanced_food_logistics");},"Missing57 routing authority accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["amounts"]={4,4};},"Second Food inventory mirror accepted");
    reject([](auto& j){auto& r=j["world"]["advanced_food_logistics"]["warehouses"];r.push_back(r[0]);},"Third/duplicate Warehouse routing owner accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["warehouses"][0]["route"]=4;},"Unknown Warehouse route accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["shops"][0]["route"]=2;},"Unknown Shop route accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["markets"][0]["first_meals"].push_back(nullptr);},"Market acquired a sixth meal grade");
    reject([](auto& j){auto& r=j["world"]["advanced_food_logistics"]["dispatches"];r.push_back(r[0]);},"Duplicate physical routing witness accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["dispatches"][0]["transfer"]["sequence"]=UINT32_MAX;},"Routing witness reused a nonactual Food sequence");
    reject([](auto& j){auto& r=j["world"]["advanced_food_logistics"]["dispatches"][0];r["target"]=r["source"];},"Self-targeted physical Food route accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["dispatches"][0]["dispatch_tick"]=UINT64_MAX;},"Future dispatch epoch accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["dispatches"][0]["configured_tick"]=UINT64_MAX;},"Future routing command accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["dispatches"][0].erase("accepted_tick");},"Missing physical acceptance field accepted");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["dispatches"][0]["accepted_tick"]=j["world"]["ticks"];},"Loaded cargo gained a forged acceptance");
    reject([](auto& j){j["world"]["advanced_food_logistics"]["dispatches"][0]["returned_tick"]=j["world"]["ticks"];},"Loaded cargo gained a forged source return");
    reject([](auto& j){j["world"]["processed_food"]["trips"][0]["loaded"].push_back(1);},"Food cargo expanded beyond twelve columns");
    auto duplicate=bytes;const std::string key="\"advanced_food_logistics_revision\": 1";const auto at=duplicate.find(key);
    check(at!=std::string::npos,"Duplicate57 control lacks canonical marker");duplicate.replace(at,key.size(),key+",\n    "+key);
    t::f::write_text(path,duplicate);rejects([&]{(void)save::read_save(path);},"Duplicate57 JSON key accepted");t::f::write_text(path,bytes);
    save::RecoveryStore recovery(f.root.path/"hostile57-recovery",f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto document=f.document(w);const auto history=recovery.create_history(document,f.mask());const auto retained=inventory(recovery.root());
    auto forged=document;forged.world.advanced_food_logistics->dispatches.front().dispatch_tick=UINT64_MAX;
    rejects([&]{save::write_save(path,forged,f.root.data,f.mask());},"Writer published a forged dispatch epoch");
    rejects([&]{(void)recovery.write_checkpoint(history,forged,f.mask());},"Recovery published a forged dispatch epoch");
    check(t::f::read_text(path)==bytes&&inventory(recovery.root())==retained&&w.snapshot()==legal,"Rejected57 publication changed retained history");
    rejects([&]{save::write_save(path,document,f.root.data,f.mask(),save::WriteFault::BeforeRename);},"Schema57 atomic fault ignored");
    check(t::f::read_text(path)==bytes,"Failed57 atomic publication replaced its canonical predecessor");

    // Earn a real occupied-House raw receipt through the already paid relay.
    // Only the rejected copy below gains a forged fifth raw slot.
    const auto source_map=t::f::read_text(f.root.data/f.map_relative),source_model=t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt");
    t::operate(w,city.market,true);
    t::until(w,[&]{return std::any_of(w.processed_food_state()->stocks.begin(),w.processed_food_state()->stocks.end(),[&](const auto& row){
        return sim::original_house_kind(w.building(row.building_id).kind)&&row.received[0]>0;});},
        "Raw quota hostile control never earned an actual occupied-House arrival");
    const auto house=std::find_if(w.processed_food_state()->stocks.begin(),w.processed_food_state()->stocks.end(),[&](const auto& row){
        return sim::original_house_kind(w.building(row.building_id).kind)&&row.received[0]>0;});
    check(house!=w.processed_food_state()->stocks.end()&&house->quality_witness&&w.household_population(house->building_id)>0,
        "Raw quota control lacks its paid occupied House and actual quality receipt");
    int raw=0;for(std::size_t slot=0;slot<7;++slot)raw+=house->amounts[slot];check(raw<=4,"Legal raw control already violates its quota");
    const auto actual=w.snapshot();const auto quota_path=f.root.path/"raw-quota57.json";(void)t::roundtrip(f,w,"raw-quota57.json");
    const auto quota_bytes=t::f::read_text(quota_path);auto malicious=Json::parse(quota_bytes);
    auto bad_document=f.document(w);
    const auto mutable_house=std::find_if(bad_document.world.processed_food->stocks.begin(),bad_document.world.processed_food->stocks.end(),
        [&](const auto& row){return row.building_id==house->building_id;});
    check(mutable_house!=bad_document.world.processed_food->stocks.end(),"Raw quota writer control lost its exact paid owner");
    mutable_house->amounts[0]+=5-raw;
    bool edited=false;for(auto& row:malicious["world"]["processed_food"]["stocks"])
        if(row["building_id"]==static_cast<std::uint32_t>(house->building_id)){row["amounts"][0]=row["amounts"][0].template get<int>()+5-raw;edited=true;}
    check(edited,"Raw quota JSON control lost its exact owner");const auto malicious_bytes=malicious.dump();t::f::write_text(quota_path,malicious_bytes);
    const auto quota_refusal=[&](auto action){try{action();}catch(const std::exception& e){
        check(std::string_view(e.what())=="Raw Food displaced reserved House meal capacity",
            "Fifth raw portion was refused by a generic balance check instead of the existing four-slot quota");return;}
        throw std::runtime_error("Fifth raw House portion passed pre-publication validation");};
    quota_refusal([&]{(void)f.restore(save::read_save(quota_path));});
    check(t::f::read_text(quota_path)==malicious_bytes&&w.snapshot()==actual,"Rejected raw quota restore changed live World or supplied bytes");
    t::f::write_text(quota_path,quota_bytes);
    quota_refusal([&]{save::write_save(quota_path,bad_document,f.root.data,f.mask());});
    quota_refusal([&]{(void)recovery.write_checkpoint(history,bad_document,f.mask());});
    check(t::f::read_text(quota_path)==quota_bytes&&inventory(recovery.root())==retained&&w.snapshot()==actual&&
        t::f::read_text(f.root.data/f.map_relative)==source_map&&t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt")==source_model,
        "Rejected fifth raw slot changed physical authority, published Recovery or immutable source bytes");t::valid(w);

    auto input_control=f.restore(legal);auto early_input=input_control.snapshot();const auto input_actor=t::channel(input_control,city.warehouse1);
    const auto input_tick=t::warehouse_history(input_control,city.warehouse1).first_received[0]->tick;
    const auto& input_dispatch=dispatch(input_control,input_actor);
    check(input_dispatch.dispatch_tick>input_tick&&input_dispatch.configured_tick<=input_tick&&
        input_tick>input_control.building(city.warehouse1).placed_tick&&input_tick>input_control.building(city.warehouse2).placed_tick,
        "Typed-input hostile lacks an otherwise legal paid/configured Warehouse dispatch epoch");
    for(auto& row:early_input.advanced_food_logistics->dispatches)if(row.transfer.courier_id==input_actor)row.dispatch_tick=input_tick;
    chronology_refusal(f,input_control,early_input,"warehouse-dispatch-at-input",[&](auto& j){for(auto& row:j["world"]["advanced_food_logistics"]["dispatches"])
        if(row["transfer"]["courier_id"]==static_cast<std::uint32_t>(input_actor))row["dispatch_tick"]=input_tick;},
        "Food dispatch predates its actual typed source input");
    // Target ownership is genuinely acquired after the first Warehouse has
    // physically earned input; no paid-placement timestamp is edited here.
    auto late=f.world();const std::array<std::size_t,1> wheat{0};const auto late_city=t::p::build(late,wheat);
    for(int y=110;y<=118;++y)t::f::buy(late,{sim::CommandType::PlaceRoad,{132,y}});
    for(int x=125;x<132;++x)t::f::buy(late,{sim::CommandType::PlaceRoad,{x,118}});
    const auto first=t::purchase(late,sim::CommandType::PlaceWarehouse,{128,116});
    for(auto id:{late_city.market,late_city.mill,late_city.shop})t::operate(late,id,false);
    t::warehouse_route(late,first,sim::WarehouseFoodRouteMode::Markets);
    t::until(late,[&]{return t::stock(late,first).received[0]>0;},"Late-target control never earned its older Warehouse input");
    t::operate(late,late_city.farm,false);t::ticks(late,1);const auto second=t::purchase(late,sim::CommandType::PlaceWarehouse,{125,116});
    const auto paid_tick=late.building(second).placed_tick;
    check(paid_tick>late.building(first).placed_tick&&paid_tick==late.ticks(),"Late-target control did not actually pay for its target later");
    t::warehouse_route(late,first,sim::WarehouseFoodRouteMode::Relay,second);
    t::until(late,[&]{return loaded(late,first,second);},"Late-paid target never received a genuine loaded relay commitment");
    const auto late_actor=t::channel(late,first);const auto actual_dispatch=dispatch(late,late_actor);
    check(actual_dispatch.dispatch_tick>paid_tick&&actual_dispatch.configured_tick==paid_tick,
        "Late-target control lacks a valid same-tick paid configuration and later actual dispatch");
    auto before_target=late.snapshot();for(auto& row:before_target.advanced_food_logistics->dispatches)if(row.transfer.courier_id==late_actor)row.dispatch_tick=paid_tick;
    chronology_refusal(f,late,before_target,"dispatch-before-paid-target",[&](auto& j){for(auto& row:j["world"]["advanced_food_logistics"]["dispatches"])
        if(row["transfer"]["courier_id"]==static_cast<std::uint32_t>(late_actor))row["dispatch_tick"]=paid_tick;},
        "Food dispatch predates its paid target or follows target Drain");
    auto before_configuration=late.snapshot();for(auto& row:before_configuration.advanced_food_logistics->warehouses)if(row.warehouse_id==first)row.configured_tick=paid_tick-1;
    for(auto& row:before_configuration.advanced_food_logistics->dispatches)if(row.transfer.courier_id==late_actor)row.configured_tick=paid_tick-1;
    chronology_refusal(f,late,before_configuration,"relay-config-before-paid-target",[&](auto& j){
        for(auto& row:j["world"]["advanced_food_logistics"]["warehouses"])if(row["warehouse_id"]==static_cast<std::uint32_t>(first))row["configured_tick"]=paid_tick-1;
        for(auto& row:j["world"]["advanced_food_logistics"]["dispatches"])if(row["transfer"]["courier_id"]==static_cast<std::uint32_t>(late_actor))row["configured_tick"]=paid_tick-1;},
        "Food route configuration lost its paid pre-Drain command epoch");

    // Restore the earlier genuinely loaded relay, then perform two real ticks.
    // Only its rejected copy claims dispatch happened after the begun work.
    auto begun=f.restore(legal);t::ticks(begun,2);const auto begun_actor=t::channel(begun,city.warehouse1);
    check(begun.courier(begun_actor).phase==sim::CourierPhase::ToWarehouse&&begun.courier(begun_actor).edge_progress>=3,
        "Begun-edge chronology control lacks its actual two additional movement ticks");
    auto too_late=begun.snapshot();for(auto& row:too_late.advanced_food_logistics->dispatches)if(row.transfer.courier_id==begun_actor)row.dispatch_tick=begun.ticks();
    chronology_refusal(f,begun,too_late,"dispatch-after-begun-work",[&](auto& j){for(auto& row:j["world"]["advanced_food_logistics"]["dispatches"])
        if(row["transfer"]["courier_id"]==static_cast<std::uint32_t>(begun_actor))row["dispatch_tick"]=begun.ticks();},
        "Food current/begun position predates actual dispatch work");
}
void historical(){
    t::Fixture f;auto current=f.world();auto old=sim::World::create_salt_spices_meals(f.policy,f.model,f.terrain,f.boundary);
    const auto path57=f.root.path/"current57.json",path56=f.root.path/"historical56.json";
    (void)t::roundtrip(f,current,"current57.json");save::write_save(path56,f.document(old),f.root.data,f.mask());
    const auto bytes57=t::f::read_text(path57),bytes56=t::f::read_text(path56);const auto json56=Json::parse(bytes56);
    const auto doc56=save::read_save(path56),doc57=save::read_save(path57);
    check(doc56.source_schema_version==56&&doc56.world.rule_version==40&&!json56["rules"].contains("advanced_food_logistics")&&
        !json56["world"].contains("advanced_food_logistics")&&!doc56.world.advanced_food_logistics&&
        save::restore_salt_spices_meals(doc56,f.root.data,f.mask(),f.policy,f.model,f.terrain,f.boundary).snapshot()==old.snapshot(),
        "Historical40/56 changed exact restore or gained routing authority");
    rejects([&]{(void)f.restore(doc56);},"Historical56 automatically migrated to57");
    rejects([&]{(void)save::restore_salt_spices_meals(doc57,f.root.data,f.mask(),f.policy,f.model,f.terrain,f.boundary);},"Rule40 restore API accepted57");
    rejects([&]{save::write_save(path56,f.document(current),f.root.data,f.mask());},"Rule41 overwrote56");
    rejects([&]{save::write_save(path57,f.document(old),f.root.data,f.mask());},"Rule40 overwrote57");
    check(t::f::read_text(path56)==bytes56&&t::f::read_text(path57)==bytes57,"Cross-generation refusal changed supplied bytes");
    auto restored=save::restore_salt_spices_meals(doc56,f.root.data,f.mask(),f.policy,f.model,f.terrain,f.boundary);
    save::write_save(path56,f.document(restored),f.root.data,f.mask());check(t::f::read_text(path56)==bytes56,"Historical56 canonical rewrite changed bytes");
    for(const std::string schema:{"57","\"57\""}){
        const auto damaged="{\"schema_version\":"+schema+",\"damaged\":";const auto path=f.root.path/"damaged57.json";
        t::f::write_text(path,damaged);rejects([&]{save::write_save(path,f.document(old),f.root.data,f.mask());},"Historical writer replaced damaged protected57");
        check(t::f::read_text(path)==damaged,"Protected damaged57 refusal changed supplied bytes");
    }
}
} // namespace
int main(int argc,char** argv){try{
    struct Scenario{std::string_view name;void(*action)();};
    const std::array<Scenario,5> scenarios{{{"relay",relay},{"house",house},{"grade5-market",grade5_market},{"hostile",hostile},{"historical",historical}}};
    if(argc==2&&std::string_view(argv[1])=="--list"){for(const auto& row:scenarios)std::cout<<row.name<<'\n';return 0;}
    std::string_view selected;if(argc!=1){if(argc!=3||std::string_view(argv[1])!="--case")throw std::runtime_error("Usage: --case NAME or --list");selected=argv[2];
        if(std::none_of(scenarios.begin(),scenarios.end(),[&](const auto& row){return row.name==selected;}))throw std::runtime_error("Unknown Save scenario");}
    for(const auto& row:scenarios){if(!selected.empty()&&row.name!=selected)continue;const auto start=std::chrono::steady_clock::now();
        std::cout<<"BEGIN "<<row.name<<std::endl;row.action();std::cout<<"PASS "<<row.name<<" seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;}
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
