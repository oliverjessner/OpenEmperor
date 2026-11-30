#pragma once

// Independent authored map/model inputs. Paid World commands, ordinary
// immigration, staffed work and real arrivals earn every positive quantity.
#include "FoodProcessingFixture.h"
#include "simulation/SaltSpicesMealsState.h"
#include <numeric>
#include <sstream>

namespace oe_salt_spices_meals_fixture {
namespace p=oe_food_processing_fixture;
namespace q=oe_physical_food_growers_fixture;
namespace f=oe_influence_fixture;
namespace sim=openemperor::simulation;
namespace save=openemperor::persistence;
using p::check;using p::stock;using p::mill;using p::purchase;using p::crop;
struct Fixture:p::Fixture {
    std::shared_ptr<const sim::LandTradeBoundaryFacts> boundary;
    explicit Fixture(int capacity=28):p::Fixture(capacity) {
        auto text=f::read_text(root.data/"Model/EmperorBuildingModels.txt");
        const auto at=text.find("HOUSE MODS\n");check(at!=std::string::npos,"Supplement fixture model section missing");
        // Independent source price proves this is prepared model authority.
        text.insert(at,"37,Salt Mine,{,73,0,0,0,0,17,0,0,0,0,0,0,0,},,,\n");
        f::write_text(root.data/"Model/EmperorBuildingModels.txt",text);
        model=save::prepare_salt_spices_meals_rules_model(root.data);
        boundary=save::prepare_land_trade_boundary_facts(root.data,f::map_relative);
    }
    void rebind_source() {
        q::h::Fixture::rebind();
        boundary=save::prepare_land_trade_boundary_facts(root.data,f::map_relative);
    }
    sim::World world()const{return sim::World::create_salt_spices_meals(policy,model,terrain,boundary);}
    sim::World restore(const sim::WorldSnapshot& s)const{return sim::World::restore_salt_spices_meals(s,policy,model,terrain,boundary);}
    sim::World restore(const save::SaveDocument& d)const{return save::restore_salt_spices_meals(d,root.data,mask(),policy,model,terrain,boundary);}
};
inline const sim::SupplementStock& supplements(const sim::World& w,sim::BuildingId id) {
    for(const auto& row:w.salt_spices_meals_state()->stocks)if(row.building_id==id)return row;
    throw std::runtime_error("Paid supplement owner lacks its sole stock row");
}
inline void operate(sim::World& w,sim::BuildingId id,bool enabled){f::buy(w,sim::set_building_operation(id,enabled));}
inline std::size_t channels(const sim::World& w) {
    return w.couriers().size()+w.grower_navigation_tracks().size()+w.fishing_state()->quays.size()+
        w.hunting_state()->tents.size()+3*w.hunting_state()->habitats.size();
}
inline std::uint64_t consumed5(const sim::World& w) {
    std::uint64_t n=0;for(const auto& row:w.processed_food_state()->stocks)n+=row.consumed[11];return n;
}
inline bool consumption_witness5(const sim::World& w) {
    return std::any_of(w.food_processing_state()->houses.begin(),w.food_processing_state()->houses.end(),
        [](const auto& h){return h.first_grade5&&h.first_grade5_consumption;});
}
inline void valid(const sim::World& w) {
    check(w.rule_version()==40&&w.salt_spices_meals_enabled()&&w.salt_spices_meals_state()&&w.processed_food_state()&&
        w.food_processing_state()&&!w.hunting_food_state()&&!w.fishing_food_state()&&!w.original_agriculture_state()&&
        w.original_production_state()->food==sim::OriginalFoodState{},"Grade5 duplicated or lost sole Food/supplement authority");
    const bool population=w.population_valid(),city=w.city_economy_valid(),production=w.production_balance_valid(),
        navigation=w.navigation_valid(),fire=w.fire_state_valid();
    if(!production)sim::World::validate_original_production_snapshot(w.snapshot());
    check(population&&city&&production&&navigation&&fire,"Grade5 shared invariant failure tick="+std::to_string(w.ticks())+
        " population="+std::to_string(population)+" city="+std::to_string(city)+" production="+std::to_string(production)+
        " navigation="+std::to_string(navigation)+" fire="+std::to_string(fire));
    check(w.buildings().size()<=82&&channels(w)<=58&&w.agriculture_reconfiguration_state()->entries.size()<=8,
        "Grade5 expanded inherited lifetime body/channel/retirement bounds");
    sim::ProcessedFoodCounters origin{},held{},cargo{},used{},departed{},received{},returned{};
    for(const auto& row:w.physical_food_growers_state()->fields) {
        const auto field=std::find_if(w.agriculture_fields().begin(),w.agriculture_fields().end(),[&](const auto& f){return f.field_id==row.field_id;});
        check(field!=w.agriculture_fields().end(),"Crop receipt lost its paid field");origin[static_cast<std::size_t>(field->crop)]+=row.returned;
    }
    for(const auto& row:w.fishing_state()->quays)origin[5]+=row.unloaded;
    for(const auto& row:w.hunting_state()->tents)origin[6]+=row.unloaded;
    for(const auto& row:w.food_processing_state()->mills)for(std::uint8_t g=1;g<=5;++g)
        origin[6+g]+=sim::food_processing_completed_grade(row,g)*g;
    for(const auto& row:w.processed_food_state()->stocks)for(std::size_t g=0;g<12;++g) {
        check(row.amounts[g]>=0,"Negative sole Food stock");held[g]+=static_cast<unsigned>(row.amounts[g]);
        used[g]+=row.consumed[g];departed[g]+=row.departed[g];received[g]+=row.received[g];returned[g]+=row.returned[g];
    }
    for(const auto& trip:w.processed_food_state()->trips)for(std::size_t g=0;g<12;++g)
        cargo[g]+=static_cast<std::uint64_t>(trip.loaded[g]-trip.delivered[g]-trip.returned[g]);
    for(std::size_t g=0;g<12;++g) {
        check(origin[g]==held[g]+cargo[g]+used[g],"Earned Food origin differs from held+cargo+consumption column="+std::to_string(g));
        check(departed[g]==received[g]+returned[g]+cargo[g],"Food departure/arrival/return was duplicated");
    }
    sim::SupplementCounters generated{},supp_held{},supp_used{},supp_cargo{};
    const auto& s=*w.salt_spices_meals_state();
    for(const auto& mine:s.mines)generated[0]+=mine.productive_ticks/sim::salt_mine_work_per_portion;
    for(const auto& order:s.orders)if(order.boundary_tick)generated[1]+=sim::supplement_import_portion;
    for(const auto& row:s.stocks)for(std::size_t k=0;k<2;++k) {
        check(row.amounts[k]>=0,"Negative supplement stock");supp_held[k]+=static_cast<unsigned>(row.amounts[k]);supp_used[k]+=row.recipe_consumed[k];
    }
    for(const auto& trip:s.trips)supp_cargo[static_cast<std::size_t>(trip.resource)]+=static_cast<std::uint64_t>(trip.loaded-trip.delivered-trip.returned);
    for(const auto& order:s.orders)if(order.boundary_tick&&!order.completed_tick)supp_cargo[1]+=sim::supplement_import_portion;
    for(std::size_t k=0;k<2;++k)check(generated[k]==supp_held[k]+supp_cargo[k]+supp_used[k],
        "Supplement origin differs from held+physical cargo+atomic recipe debit");
    sim::World::validate_food_processing_snapshot(w.snapshot());
    sim::World::validate_salt_spices_meals_snapshot(w.snapshot());
}
template<class Predicate>void until(sim::World& w,Predicate done,const std::string& why,int limit=30000) {
    for(int n=0;n<limit&&!done();++n)try{w.tick();}catch(const std::exception& e) {
        throw std::runtime_error(why+" during World tick="+std::to_string(w.ticks())+": "+e.what());
    }
    if(!done()) {
        std::ostringstream details;details<<why<<" tick="<<w.ticks()<<" pop="<<w.total_population()<<" workforce="<<w.workforce_used()<<'/'<<w.workforce_supply();
        for(const auto& m:w.food_processing_state()->mills) {details<<" mill="<<static_cast<unsigned>(m.mill_id)<<" staff="<<w.workers_assigned(m.mill_id)
            <<" requested="<<unsigned(m.requested_grade)<<" completed5="<<m.grade5.completed<<" food=";
            for(auto n:stock(w,m.mill_id).amounts)details<<n<<',';
            for(auto n:supplements(w,m.mill_id).amounts)details<<" supplement="<<n;
        }throw std::runtime_error(details.str());
    }valid(w);
}
inline void ticks(sim::World& w,int n){for(int i=0;i<n;++i)w.tick();valid(w);}
inline void refused(sim::World& w,sim::Command c,const char* why) {
    const auto before=w.snapshot();const auto result=w.execute(c);
    check(!result.accepted&&!result.changed&&w.snapshot()==before,why);
}
struct Scene:p::Scene {sim::BuildingId mine{},gateway{};};
inline Scene build(sim::World& w,bool salt,bool four_bases=true) {
    constexpr std::array<std::size_t,4> four{0,1,2,3};constexpr std::array<std::size_t,3> three{0,1,3};
    Scene s;static_cast<p::Scene&>(s)=p::build(w,four_bases?std::span<const std::size_t>(four):std::span<const std::size_t>(three));
    f::buy(w,sim::set_mill_recipe(s.mill,5));
    if(salt)s.mine=purchase(w,sim::CommandType::PlaceOriginalSaltMine,{115,110});
    s.gateway=purchase(w,sim::CommandType::PlaceWarehouse,{113,1});
    for(int y=3;y<=105;++y)f::buy(w,{sim::CommandType::PlaceRoad,{114,y}});
    for(int x=95;x<114;++x)f::buy(w,{sim::CommandType::PlaceRoad,{x,105}});
    for(int y=106;y<109;++y)f::buy(w,{sim::CommandType::PlaceRoad,{95,y}});
    check(w.find_building_route(s.mill,s.gateway).has_value(),"Paid boundary gateway is not physically connected to the Mill");
    const auto funds=w.treasury();f::buy(w,sim::configure_supplement_import(s.mill,s.gateway));
    check(w.treasury()==funds-sim::supplement_license_cost&&!w.total_population()&&w.ticks()==0,
        "Paid supplement license skipped debit or granted inhabitants/time");
    return s;
}
inline void order(sim::World& w,sim::BuildingId mill_id) {
    const auto gateway=w.supplement_status(mill_id).gateway;check(gateway.has_value(),"Paid Spices order lacks its source-bound gateway");
    until(w,[&]{return w.building_staffed(mill_id)&&w.building_staffed(*gateway)&&
        !w.building_on_fire(mill_id)&&!w.building_on_fire(*gateway);},"Ordinary immigration never staffed usable import endpoints");
    const auto funds=w.treasury();const auto tick=w.ticks();const auto before=w.salt_spices_meals_state()->orders.size();
    f::buy(w,sim::import_spices(mill_id));
    check(w.treasury()==funds-sim::supplement_import_portion*sim::supplement_spices_unit_price&&w.ticks()==tick&&
        w.salt_spices_meals_state()->orders.size()==before+1,"Spices order lacks its actual one-time prepayment/lifetime identity");
}
inline sim::World roundtrip(const Fixture& fixture,const sim::World& w,const char* name) {
    const auto path=fixture.root.path/name;save::write_save(path,fixture.document(w),fixture.root.data,fixture.mask());
    const auto bytes=f::read_text(path);const auto document=save::read_save(path);check(document.source_schema_version==56&&document.world==w.snapshot(),"Schema56 changed actual earned authority");
    auto restored=fixture.restore(document);check(restored.snapshot()==w.snapshot(),"Exact56 source-bound restore changed state");
    save::write_save(path,fixture.document(restored),fixture.root.data,fixture.mask());
    check(f::read_text(path)==bytes,"Canonical56 roundtrip changed bytes");valid(restored);return restored;
}
} // namespace oe_salt_spices_meals_fixture
