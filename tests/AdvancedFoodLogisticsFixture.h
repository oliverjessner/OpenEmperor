#pragma once

// Independent encoded map/model inputs. Only paid World commands, ordinary
// immigration, physical work and accepted arrivals create gameplay state.
#include "SaltSpicesMealsFixture.h"
#include "simulation/AdvancedFoodLogisticsState.h"

namespace oe_advanced_food_logistics_fixture {
namespace s=oe_salt_spices_meals_fixture;
namespace p=s::p;
namespace q=s::q;
namespace f=s::f;
namespace sim=s::sim;
namespace save=s::save;
using s::check;using s::stock;using s::mill;using s::supplements;using s::purchase;using s::crop;using s::operate;
using s::channels;using s::consumed5;using s::consumption_witness5;
struct Fixture:s::Fixture {
    const std::filesystem::path map_relative=f::map_relative;
    explicit Fixture(int capacity=28,int common_food_need=0):s::Fixture(capacity) {
        if(common_food_need) {
            auto text=f::read_text(root.data/"Model/EmperorBuildingModels.txt");
            for(std::size_t row=0;row<8;++row)oe_production_fixture::set_house_field(text,row,8,common_food_need);
            f::write_text(root.data/"Model/EmperorBuildingModels.txt",text);
        }
        model=save::prepare_advanced_food_logistics_rules_model(root.data);
    }
    sim::World world()const{return sim::World::create_advanced_food_logistics(policy,model,terrain,boundary);}
    sim::World restore(const sim::WorldSnapshot& snapshot)const {
        return sim::World::restore_advanced_food_logistics(snapshot,policy,model,terrain,boundary);
    }
    sim::World restore(const save::SaveDocument& document)const {
        return save::restore_advanced_food_logistics(document,root.data,mask(),policy,model,terrain,boundary);
    }
};
inline sim::CourierId channel(const sim::World& w,sim::BuildingId owner,sim::CourierRole role=sim::CourierRole::OriginalWarehouseFood) {
    for(const auto& c:w.couriers())if(c.owner==owner&&c.role==role)return c.id;
    throw std::runtime_error("Paid Food source lacks its counted physical courier");
}
inline const sim::ProcessedFoodTrip& trip(const sim::World& w,sim::CourierId id) {
    for(const auto& row:w.processed_food_state()->trips)if(row.transfer.courier_id==id)return row;
    throw std::runtime_error("Actual Food courier lost its sole typed transfer");
}
inline int cargo(const sim::ProcessedFoodTrip& row) {
    int n=0;for(std::size_t g=0;g<12;++g)n+=row.loaded[g]-row.delivered[g]-row.returned[g];return n;
}
inline const sim::FoodWarehouseHistory& warehouse_history(const sim::World& w,sim::BuildingId id) {
    for(const auto& row:w.food_warehouses_state()->warehouses)if(row.warehouse_id==id)return row;
    throw std::runtime_error("Paid Warehouse lost its immutable physical arrival history");
}
inline const sim::MarketMealHistory& market_history(const sim::World& w,sim::BuildingId id) {
    for(const auto& row:w.advanced_food_logistics_state()->markets)if(row.market_id==id)return row;
    throw std::runtime_error("Paid Market lost its exact meal provenance row");
}
inline std::uint64_t house_consumed(const sim::World& w,std::size_t kind) {
    std::uint64_t n=0;
    for(const auto& row:w.processed_food_state()->stocks) {
        if(sim::original_house_kind(w.building(row.building_id).kind))n+=row.consumed[kind];
    }
    return n;
}
inline void conservation(const sim::World& w) {
    const auto& food=*w.processed_food_state();sim::ProcessedFoodCounters origin{},held{},carried{},used{},out{},in{},back{},recipes{},house_use{};
    for(const auto& row:w.physical_food_growers_state()->fields) {
        const auto field=std::find_if(food.fields.begin(),food.fields.end(),[&](const auto& f){return f.field_id==row.field_id;});
        check(field!=food.fields.end(),"Real crop return lost its sole typed field");origin[static_cast<std::size_t>(field->crop)]+=row.returned;
    }
    for(const auto& row:w.fishing_state()->quays)origin[5]+=row.unloaded;
    for(const auto& row:w.hunting_state()->tents)origin[6]+=row.unloaded;
    for(const auto& row:w.food_processing_state()->mills) {
        for(std::uint8_t grade=1;grade<=5;++grade)origin[6+grade]+=sim::food_processing_completed_grade(row,grade)*grade;
        for(std::size_t kind=0;kind<7;++kind) {
            for(const auto& grade:row.ingredients_consumed)recipes[kind]+=grade[kind];
            recipes[kind]+=row.grade5.ingredients_consumed[kind];
        }
    }
    for(const auto& row:food.stocks)for(std::size_t kind=0;kind<12;++kind) {
        check(row.amounts[kind]>=0,"Negative sole Food inventory");held[kind]+=static_cast<std::uint64_t>(row.amounts[kind]);
        used[kind]+=row.consumed[kind];out[kind]+=row.departed[kind];in[kind]+=row.received[kind];back[kind]+=row.returned[kind];
        const auto owner=w.building(row.building_id).kind;
        if(sim::original_house_kind(owner))house_use[kind]+=row.consumed[kind];
        else if(owner!=sim::Object::OriginalMill53||kind>=7)check(!row.consumed[kind],"Warehouse, Market or Shop acquired a Food consumption sink");
    }
    for(const auto& row:food.trips)for(std::size_t kind=0;kind<12;++kind) {
        const auto amount=row.loaded[kind]-row.delivered[kind]-row.returned[kind];
        check(amount>=0,"Physical Food transfer overcredited arrival/return");carried[kind]+=static_cast<std::uint64_t>(amount);
    }
    for(std::size_t kind=0;kind<12;++kind) {
        check(origin[kind]==held[kind]+carried[kind]+used[kind],"Food origin differs from held+cargo+actual sinks kind="+std::to_string(kind));
        check(out[kind]==in[kind]+back[kind]+carried[kind],"Physical Food departure/arrival/return equation failed");
        check(used[kind]==recipes[kind]+house_use[kind],"Food processor and actual House sinks overlap or omit a debit");
    }
    sim::SupplementCounters generated{},supp_held{},supp_used{},supp_cargo{};const auto& supplements=*w.salt_spices_meals_state();
    for(const auto& mine:supplements.mines)generated[0]+=mine.productive_ticks/sim::salt_mine_work_per_portion;
    for(const auto& order:supplements.orders)if(order.boundary_tick)generated[1]+=sim::supplement_import_portion;
    for(const auto& row:supplements.stocks)for(std::size_t k=0;k<2;++k) {
        check(row.amounts[k]>=0,"Negative separate supplement stock");supp_held[k]+=static_cast<std::uint64_t>(row.amounts[k]);supp_used[k]+=row.recipe_consumed[k];
    }
    for(const auto& row:supplements.trips)supp_cargo[static_cast<std::size_t>(row.resource)]+=static_cast<std::uint64_t>(row.loaded-row.delivered-row.returned);
    for(const auto& order:supplements.orders)if(order.boundary_tick&&!order.completed_tick)supp_cargo[1]+=sim::supplement_import_portion;
    for(std::size_t k=0;k<2;++k)check(generated[k]==supp_held[k]+supp_used[k]+supp_cargo[k],"Salt/Spices origin differs from actual held+cargo+recipe debits");
}
inline void valid(const sim::World& w) {
    check(w.rule_version()==41&&w.advanced_food_logistics_enabled()&&w.advanced_food_logistics_state()&&
        w.processed_food_state()&&w.food_processing_state()&&w.food_warehouses_state()&&w.salt_spices_meals_state()&&
        !w.hunting_food_state()&&!w.fishing_food_state()&&!w.original_agriculture_state()&&
        w.original_production_state()->food==sim::OriginalFoodState{},"Rule41 lost or duplicated its sole Food/supplement authority");
    const bool pop=w.population_valid(),city=w.city_economy_valid(),production=w.production_balance_valid(),nav=w.navigation_valid(),fire=w.fire_state_valid();
    if(!production)sim::World::validate_original_production_snapshot(w.snapshot());
    check(pop&&city&&production&&nav&&fire,"Rule41 invariant tick="+std::to_string(w.ticks())+" population="+std::to_string(pop)+
        " finance="+std::to_string(city)+" production="+std::to_string(production)+" navigation="+std::to_string(nav)+" fire="+std::to_string(fire));
    check(w.buildings().size()<=82&&s::channels(w)<=58&&w.agriculture_reconfiguration_state()->entries.size()<=8,"Rule41 expanded lifetime budgets");
    conservation(w);sim::World::validate_advanced_food_logistics_snapshot(w.snapshot());
    sim::World::validate_food_processing_snapshot(w.snapshot());sim::World::validate_food_warehouses_snapshot(w.snapshot());
    sim::World::validate_salt_spices_meals_snapshot(w.snapshot());
}
template<class Predicate>void until(sim::World& w,Predicate done,const std::string& why,int limit=50000) {
    for(int n=0;n<limit&&!done();++n)try{w.tick();}catch(const std::exception& e){throw std::runtime_error(why+" tick="+std::to_string(w.ticks())+": "+e.what());}
    if(!done()) {
        throw std::runtime_error(why+" tick="+std::to_string(w.ticks())+" population="+std::to_string(w.total_population())+
            " staff="+std::to_string(w.workforce_used())+"/"+std::to_string(w.workforce_supply()));
    }
    valid(w);
}
inline void ticks(sim::World& w,int count){for(int n=0;n<count;++n)w.tick();valid(w);}
inline void refused(sim::World& w,sim::Command command,const char* why) {
    const auto before=w.snapshot();const auto result=w.execute(command);check(!result.accepted&&!result.changed&&w.snapshot()==before,why);
}
inline void warehouse_route(sim::World& w,sim::BuildingId id,sim::WarehouseFoodRouteMode mode,sim::BuildingId target={}) {
    const auto funds=w.treasury();const auto tick=w.ticks();const auto result=w.configure_warehouse_food_route(id,mode,target);
    check(result.accepted&&w.treasury()==funds&&w.ticks()==tick,"World refused a real future-trip Warehouse policy or charged/granted time");
}
inline void shop_route(sim::World& w,sim::BuildingId id,sim::ShopMealRouteMode mode) {
    const auto funds=w.treasury();const auto tick=w.ticks();const auto result=w.configure_shop_meal_route(id,mode);
    check(result.accepted&&w.treasury()==funds&&w.ticks()==tick,"World refused a real future-trip Shop policy or charged/granted time");
}
struct Scene:p::Scene {sim::BuildingId warehouse1{},warehouse2{},gateway{},mine{};};
inline Scene build(sim::World& w,std::span<const std::size_t> kinds={},bool salt=false) {
    constexpr std::array<std::size_t,4> default_kinds{0,1,2,3};Scene result;
    static_cast<p::Scene&>(result)=p::build(w,kinds.empty()?std::span<const std::size_t>(default_kinds):kinds);
    for(int y=110;y<=118;++y)f::buy(w,{sim::CommandType::PlaceRoad,{132,y}});
    for(int x=125;x<132;++x)f::buy(w,{sim::CommandType::PlaceRoad,{x,118}});
    result.warehouse1=purchase(w,sim::CommandType::PlaceWarehouse,{128,116});
    result.warehouse2=purchase(w,sim::CommandType::PlaceWarehouse,{125,116});
    if(salt)result.mine=purchase(w,sim::CommandType::PlaceOriginalSaltMine,{115,110});
    check(!w.total_population()&&w.ticks()==0,"Paid Rule41 fixture injected people or work");return result;
}
inline Scene build_with_supplements(sim::World& w,bool four_bases=false) {
    const auto base=s::build(w,true,four_bases);Scene result;static_cast<p::Scene&>(result)=base;
    result.mine=base.mine;result.gateway=base.gateway;result.warehouse2=base.gateway;
    for(int y=110;y<=118;++y)f::buy(w,{sim::CommandType::PlaceRoad,{132,y}});
    for(int x=125;x<132;++x)f::buy(w,{sim::CommandType::PlaceRoad,{x,118}});
    result.warehouse1=purchase(w,sim::CommandType::PlaceWarehouse,{128,116});
    return result;
}
inline void order(sim::World& w,sim::BuildingId mill_id) {
    until(w,[&]{return w.validate(sim::import_spices(mill_id)).accepted;},"Real paid endpoints never admitted their finite Spices order");
    const auto before=w.treasury();const auto count=w.salt_spices_meals_state()->orders.size();f::buy(w,sim::import_spices(mill_id));
    check(w.treasury()==before-12&&w.salt_spices_meals_state()->orders.size()==count+1,
        "Actual Spices order lost its exact one-time payment or lifetime identity");
}
inline Scene earn_grade5(sim::World& w,sim::ShopMealRouteMode route=sim::ShopMealRouteMode::ParentMarket) {
    const auto city=build_with_supplements(w,false);operate(w,city.warehouse1,false);
    shop_route(w,city.shop,route);order(w,city.mill);
    until(w,[&]{return w.salt_spices_meals_state()->orders.back().completed_tick.has_value();},"Actual Grade5 Spices caravan never completed its real return");
    operate(w,city.warehouse2,false);
    until(w,[&]{return mill(w,city.mill).grade5.completed>0;},"Three actual raw Foods plus Salt/Spices never completed staffed Grade5");
    check(mill(w,city.mill).grade5.first_completions[1]&&supplements(w,city.mill).recipe_consumed[0]>0&&
        supplements(w,city.mill).recipe_consumed[1]>0,"Earned Grade5 helper omitted actual Salt/Spices debits");return city;
}
inline sim::World roundtrip(const Fixture& fixture,const sim::World& w,const char* name) {
    const auto path=fixture.root.path/name;save::write_save(path,fixture.document(w),fixture.root.data,fixture.mask());
    const auto bytes=f::read_text(path);const auto document=save::read_save(path);check(document.source_schema_version==57&&document.world==w.snapshot(),"Schema57 changed actual earned state");
    auto restored=fixture.restore(document);check(restored.snapshot()==w.snapshot(),"Exact57 restore changed authority");
    save::write_save(path,fixture.document(restored),fixture.root.data,fixture.mask());check(f::read_text(path)==bytes,"Canonical57 roundtrip changed bytes");valid(restored);return restored;
}
} // namespace oe_advanced_food_logistics_fixture
