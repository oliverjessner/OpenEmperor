#include "AdvancedFoodLogisticsFixture.h"
#include "core/PerformanceDiagnostics.h"
#include "simulation/FoodShopPlacementGeometry.h"
#include <chrono>
#include <iostream>
#include <sstream>
#include <string_view>

namespace {
namespace t=oe_advanced_food_logistics_fixture;
namespace sim=t::sim;
using t::check;
sim::AgriculturePlacementInspection inspect(const sim::World& world,sim::Command command) {
    namespace perf=openemperor::performance;
    const auto before=world.snapshot();const auto routes=world.route_refresh_count();const auto expected=world.validate(command);
    const auto enabled=perf::enabled();perf::set_enabled(true);perf::reset();
    sim::AgriculturePlacementInspection result;
    for(unsigned sample=0;sample<16;++sample) {
        result=world.inspect_agriculture_placement(command);
        const auto& actual=result.validation;
        check(actual.accepted==expected.accepted&&actual.changed==expected.changed&&actual.reason==expected.reason&&
            actual.sequence==expected.sequence&&actual.tick==expected.tick&&actual.diagnostic==expected.diagnostic,
            "Agriculture inspection changed the complete ordinary validation result");
    }
    for(std::size_t n=0;n<static_cast<std::size_t>(perf::Counter::Count);++n)
        check(!perf::counter(static_cast<perf::Counter>(n)),"Agriculture placement inspection performed World/route/resource work");
    perf::set_enabled(enabled);
    check(world.snapshot()==before&&world.route_refresh_count()==routes,
        "Repeated agriculture placement inspection changed authority or refreshed physical routes");
    check(result.work_area_count<=result.work_area.size()&&result.parent_count<=result.parents.size(),
        "Agriculture inspection exceeded its existing bounded geometry/source output");
    for(std::size_t n=0;n<result.work_area_count;++n)check(world.in_bounds(result.work_area[n]),
        "Neutral work-area presentation escaped the actual source grid");
    return result;
}
const sim::AgriculturePlacementParent& parent(const sim::AgriculturePlacementInspection& result,sim::BuildingId id) {
    for(std::size_t n=0;n<result.parent_count;++n)if(result.parents[n].id==id)return result.parents[n];
    throw std::runtime_error("Agriculture inspection lost an existing paid parent identity");
}
bool area_cell(const sim::AgriculturePlacementInspection& result,sim::Cell cell) {
    return std::find(result.work_area.begin(),result.work_area.begin()+static_cast<std::ptrdiff_t>(result.work_area_count),cell)!=
        result.work_area.begin()+static_cast<std::ptrdiff_t>(result.work_area_count);
}
sim::ProcessingPlacementInspection inspect_processing(const sim::World& world,sim::Command command,std::optional<sim::BuildingId> focus={}) {
    namespace perf=openemperor::performance;
    const auto before=world.snapshot();const auto routes=world.route_refresh_count();const auto expected=world.validate(command);
    const auto enabled=perf::enabled();perf::set_enabled(true);perf::reset();sim::ProcessingPlacementInspection result;
    for(unsigned sample=0;sample<16;++sample) {
        result=world.inspect_processing_placement(command,focus);const auto& actual=result.validation;
        check(actual.accepted==expected.accepted&&actual.changed==expected.changed&&actual.reason==expected.reason&&
            actual.sequence==expected.sequence&&actual.tick==expected.tick&&actual.diagnostic==expected.diagnostic,
            "Processing inspection changed complete ordinary World validation");
    }
    for(std::size_t n=0;n<static_cast<std::size_t>(perf::Counter::Count);++n)
        check(!perf::counter(static_cast<perf::Counter>(n)),"Processing inspection performed World/route/resource work");
    perf::set_enabled(enabled);check(world.snapshot()==before&&world.route_refresh_count()==routes,
        "Repeated processing inspection changed paid authority, binding or routes");
    check(result.market_count<=result.markets.size()&&result.adjacent_count<=result.adjacent_positions.size(),
        "Processing inspection exceeded bounded Market/position output");return result;
}
const sim::ProcessingPlacementMarket& processing_market(const sim::ProcessingPlacementInspection& info,sim::BuildingId id) {
    for(std::size_t n=0;n<info.market_count;++n)if(info.markets[n].id==id)return info.markets[n];
    throw std::runtime_error("Processing inspection lost an actual paid Market");
}
bool processing_position(const sim::ProcessingPlacementInspection& info,sim::Cell cell) {
    return std::find(info.adjacent_positions.begin(),info.adjacent_positions.begin()+static_cast<std::ptrdiff_t>(info.adjacent_count),cell)!=
        info.adjacent_positions.begin()+static_cast<std::ptrdiff_t>(info.adjacent_count);
}
template<class Action>void rejects(Action action,const char* why) {
    try{action();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
void prepare_kind(t::Fixture& f,std::size_t kind) {
    if(kind!=5)return;
    for(int y=95;y<=103;++y)for(int x=94;x<=108;++x)f.raw[std::size_t(y)*228U+std::size_t(x)]=4U;
    f.rebind_source();
}
sim::BuildingId raw_source(sim::World& w,const t::Scene& city,std::size_t kind) {
    if(kind<5)return city.farm;
    t::operate(w,city.farm,false);
    if(kind==5) {
        for(int x=95;x<=100;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,105}});
        for(int y=106;y<109;++y)t::f::buy(w,{sim::CommandType::PlaceRoad,{95,y}});
        return t::q::g::quay(w,{100,103});
    }
    for(int y=46;y<109;++y)t::f::buy(w,{sim::CommandType::PlaceRoad,{89,y}});
    for(int x=84;x<89;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,46}});
    return t::q::h::tent(w);
}
t::Scene raw_city(sim::World& w,std::size_t kind) {
    const std::array<std::size_t,1> kinds{kind};auto city=kind<5?t::build(w,kinds):t::build(w);
    t::operate(w,city.mill,false);t::operate(w,city.shop,false);t::operate(w,city.market,false);t::operate(w,city.warehouse2,false);
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);
    return city;
}
void raw_chain(std::size_t kind,bool relay) {
    t::Fixture f;prepare_kind(f,kind);auto w=f.world();const auto city=raw_city(w,kind);const auto producer=raw_source(w,city,kind);
    t::until(w,[&]{return t::stock(w,city.warehouse1).received[kind]>0;},"Real raw origin never reached Warehouse1 kind="+std::to_string(kind));
    check(t::warehouse_history(w,city.warehouse1).first_received[kind]->source==producer,
        "Warehouse1 borrowed raw stock from another route instead of its actual paid producer");
    t::operate(w,producer,false);
    if(relay) {
        t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Markets);t::operate(w,city.warehouse2,true);
        t::until(w,[&]{return t::stock(w,city.warehouse2).received[kind]>0;},"Physical Warehouse relay never arrived");
        const auto& first=*t::warehouse_history(w,city.warehouse2).first_received[kind];
        check(first.source==city.warehouse1&&first.tick>t::warehouse_history(w,city.warehouse1).first_received[kind]->tick,
            "Warehouse2 receipt bypassed its earlier actual Warehouse1 input");
        t::operate(w,city.market,true);
        t::until(w,[&]{return t::house_consumed(w,kind)>0;},"Warehouse2→Market→House raw Food never reached actual consumption");
        const auto& markets=w.food_warehouses_state()->markets;const auto m=std::find_if(markets.begin(),markets.end(),[&](const auto& r){return r.market_id==city.market;});
        check(m!=markets.end()&&m->first_received[kind]&&m->first_received[kind]->source==city.warehouse2,
            "Market raw arrival bypassed the paid Warehouse relay");
        check(t::stock(w,city.warehouse1).received[kind]>=t::stock(w,city.warehouse1).departed[kind]&&
            !t::stock(w,city.warehouse1).received[11],"Raw relay created a meal or extra origin");
    }else {
        t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Houses);
        t::until(w,[&]{return t::house_consumed(w,kind)>0;},"Real Warehouse→House raw arrival never reached consumption");
        bool receipt=false;for(const auto& stock:w.processed_food_state()->stocks)if(sim::original_house_kind(w.building(stock.building_id).kind)&&stock.received[kind]) {
            check(stock.quality_witness.has_value(),"Warehouse-fed House lost its actual quality witness");
            receipt|=w.courier(stock.quality_witness->transfer.courier_id).owner==city.warehouse1;
        }
        check(receipt&&!t::stock(w,city.market).received[kind],"Direct Warehouse House supply borrowed a Market delivery");
    }
    auto restored=f.restore(w.snapshot());check(restored.snapshot()==w.snapshot(),"Paid raw logistics restore changed stock or provenance");t::valid(w);
}
void paid_food_placement_inspection_keeps_full_explicit_and_unbound_selection_exact() {
    t::Fixture f;auto w=f.world();
    const auto first=t::purchase(w,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    const auto second=t::purchase(w,sim::CommandType::PlaceOriginalFoodFarm,{96,110});
    sim::Command field{sim::CommandType::PlaceOriginalWheatField,{94,113}};
    auto info=inspect(w,field);
    check(info.supported&&!info.requested_parent&&info.chosen_parent==first&&info.validation.accepted&&
        info.parent_count==2&&parent(info,first).in_range&&parent(info,second).in_range&&
        info.work_area_count==81&&area_cell(info,{87,107})&&area_cell(info,{95,115})&&area_cell(info,{90,110})&&
        info.cost==w.construction_cost(field.type)&&info.funds==w.treasury()&&
        info.lifetime_bodies==w.buildings().size()&&info.lifetime_channels==t::channels(w)&&
        info.lifetime_channels>w.couriers().size(),
        "Unbound tie, neutral work area, actual price or fixed wildlife channel accounting changed");
    auto occupied=field;occupied.cell={90,110};occupied.building_id=first;const auto blocked=inspect(w,occupied);
    check(!blocked.validation.accepted&&blocked.validation.diagnostic.blocker==sim::BuildBlocker::SandboxOccupied&&
        blocked.chosen_parent==first&&parent(blocked,first).has_capacity&&area_cell(blocked,occupied.cell),
        "Neutral parent geometry was mistaken for full World occupancy admission");
    t::refused(w,occupied,"Occupied neutral work-area cell changed paid authority");
    t::f::buy(w,field);const auto original=*w.building_owner_at(field.cell);
    check(t::q::farm(w,first).farm_id==first&&w.agriculture_fields().front().farm_id==first,
        "Paid unbound tie assigned another Farm than its actual inspected parent");
    for(const sim::Cell cell:std::array<sim::Cell,7>{{{93,110},{93,111},{93,112},{93,113},{93,114},{94,110},{94,111}}})
        (void)t::crop(w,first,0,cell);
    field.cell={94,114};field.building_id=first;info=inspect(w,field);
    check(!info.validation.accepted&&info.validation.reason=="Multi-field Farm permits at most eight paid Fields"&&
        info.requested_parent==first&&info.chosen_parent==first&&parent(info,first).active_children==8&&
        parent(info,first).lifetime_children==8&&parent(info,first).active_limit==8&&!parent(info,first).has_capacity&&
        info.work_area_count==81&&info.explanation.find("8/8")!=std::string::npos,
        "Explicit full Farm lost its identity, eight actual children or precise refusal");
    t::refused(w,field,"Inspected explicit full Farm changed authority");
    field.building_id={};info=inspect(w,field);
    check(info.validation.accepted&&info.chosen_parent==second&&!info.requested_parent&&parent(info,second).has_capacity,
        "Unbound placement silently kept the full closest Farm instead of its existing available candidate");
    t::f::buy(w,field);
    check(w.agriculture_fields().back().farm_id==second,"Paid unbound fallback disagrees with the inspected real Farm");
    for(const sim::Cell cell:std::array<sim::Cell,7>{{{99,110},{99,111},{99,112},{99,113},{99,114},{100,110},{100,111}}})
        (void)t::crop(w,second,0,cell);
    field.cell={94,115};info=inspect(w,field);
    check(!info.validation.accepted&&!info.chosen_parent&&!info.requested_parent&&!info.work_area_count&&
        info.lifetime_children==16&&info.global_children_limit==32&&
        parent(info,first).active_children==8&&parent(info,second).active_children==8&&
        !parent(info,first).has_capacity&&!parent(info,second).has_capacity&&
        info.explanation.find("all in-range paid sources")!=std::string::npos&&
        info.explanation.find("#"+std::to_string(static_cast<unsigned>(first))+" 8/8")!=std::string::npos&&
        info.explanation.find("#"+std::to_string(static_cast<unsigned>(second))+" 8/8")!=std::string::npos,
        "All-full Unbound placement invented a parent or hid both eight-field limits below the global32 bound");
    t::refused(w,field,"All-full Unbound query admitted a new Field");
    t::f::buy(w,sim::demolish_building(original));field.cell=w.building(original).cell;field.building_id=first;
    info=inspect(w,field);
    check(info.validation.accepted&&parent(info,first).active_children==7&&parent(info,first).lifetime_children==8&&
        parent(info,first).has_capacity&&info.lifetime_children==16&&info.lifetime_bodies==w.buildings().size(),
        "Retired Field was erased from lifetime accounting or kept consuming active Farm capacity");
    t::f::buy(w,field);check(*w.building_owner_at(field.cell)>original&&w.agriculture_fields().back().farm_id==first,
        "Paid inspected replacement reused a closed Field identity or changed Farm");
    field.cell={96,115};info=inspect(w,field);
    check(!info.validation.accepted&&info.requested_parent==first&&!info.chosen_parent&&!parent(info,first).in_range&&
        info.explanation.find("outside work area")!=std::string::npos,"Outside Food work area borrowed another Farm");
    field.building_id=original;info=inspect(w,field);
    check(!info.validation.accepted&&info.requested_parent==original&&!info.chosen_parent&&!info.work_area_count&&
        info.explanation.find("not a paid matching Food Farm")!=std::string::npos,
        "A Field identity became a Food parent or lost its wrong-source explanation");
    check(f.restore(w.snapshot()).snapshot()==w.snapshot(),"Inspected paid/retired Field history did not restore exactly");t::valid(w);

    t::Fixture poor;poor.fertility[110U*228U+93U]=99;poor.rebind_source();auto dry=poor.world();
    const auto rice_farm=t::purchase(dry,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    sim::Command rice{sim::CommandType::PlaceOriginalRiceField,{93,110}};rice.building_id=rice_farm;
    info=inspect(dry,rice);check(!info.validation.accepted&&info.source_fertility==99&&info.chosen_parent==rice_farm&&
        info.validation.reason.find("fertility100")!=std::string::npos,"Rice inspection replaced immutable source fertility with a water guess");
    t::refused(dry,rice,"Inspected fertility99 Rice changed authority");
    auto edge=f.world();const auto edge_farm=t::purchase(edge,sim::CommandType::PlaceOriginalFoodFarm,{113,1});
    field={sim::CommandType::PlaceOriginalWheatField,{116,1}};field.building_id=edge_farm;info=inspect(edge,field);
    check(info.work_area_count==63&&area_cell(info,{110,0})&&area_cell(info,{118,6}),
        "Edge Farm work area was not clipped to the actual grid while retaining its neutral in-grid geometry");
    auto global=f.world();
    for(int farm=0;farm<4;++farm) {
        const int x=20+12*farm;const auto id=t::purchase(global,sim::CommandType::PlaceOriginalFoodFarm,{x,25});
        for(int n=0;n<8;++n)(void)t::crop(global,id,0,n<6?sim::Cell{x+3,25+n}:sim::Cell{x+4,25+n-6});
    }
    const auto fifth=t::purchase(global,sim::CommandType::PlaceOriginalFoodFarm,{68,25});
    field={sim::CommandType::PlaceOriginalWheatField,{71,25}};field.building_id=fifth;info=inspect(global,field);
    check(!info.validation.accepted&&info.validation.reason=="Agriculture field limit reached"&&
        info.lifetime_children==32&&info.global_children_limit==32&&parent(info,fifth).active_children==0&&
        !parent(info,fifth).has_capacity&&info.chosen_parent==fifth,
        "Global lifetime32 refusal was confused with an empty Farm's active eight-field capacity");
    t::refused(global,field,"Global32 inspected placement changed authority");t::valid(global);
}

void real_current_and_begun_grower_cells_keep_full_placement_refusals() {
    t::Fixture f;auto w=f.world();constexpr std::array<std::size_t,1> crops{0};const auto city=t::q::build(w,crops);
    (void)t::crop(w,city.farm,0,{95,115});
    const auto channel=t::q::farm(w,city.farm).courier_id;
    t::until(w,[&]{const auto& actor=w.courier(channel);return t::q::active(w,city.farm)&&
        t::q::worker(w,city.farm).phase==sim::PhysicalFoodGrowerPhase::Outward&&actor.edge_progress>0&&
        actor.path_vertex+1<actor.path.size()&&w.object_at(actor.path[actor.path_vertex+1])==sim::Object::Empty;},
        "Placement inspection control lacks a real begun Grower edge into an empty cell");
    auto actor=w.courier(channel);sim::Command field{sim::CommandType::PlaceOriginalMilletField,actor.path[actor.path_vertex+1]};
    field.building_id=city.farm;auto info=inspect(w,field);
    check(!info.validation.accepted&&info.validation.reason.find("Food Grower")!=std::string::npos&&
        info.chosen_parent==city.farm&&parent(info,city.farm).has_capacity&&parent(info,city.farm).in_range,
        "A real begun Grower cell was admitted by a partial field-only inspection");
    t::refused(w,field,"Inspected begun Grower footprint changed actor, work, funds or identities");
    t::until(w,[&]{const auto& live=w.courier(channel);return t::q::active(w,city.farm)&&
        t::q::worker(w,city.farm).phase==sim::PhysicalFoodGrowerPhase::Outward&&!live.edge_progress&&
        !live.path.empty()&&w.object_at(live.path[live.path_vertex])==sim::Object::Empty;},
        "Placement inspection control lacks a real current Grower cell between paid source and field");
    actor=w.courier(channel);field.cell=actor.path[actor.path_vertex];info=inspect(w,field);
    check(!info.validation.accepted&&info.validation.reason.find("Food Grower")!=std::string::npos,
        "A real current Grower cell lost its complete ordinary placement refusal");
    t::refused(w,field,"Inspected current Grower footprint changed actor, work, funds or identities");
    check(f.restore(w.snapshot()).snapshot()==w.snapshot(),"Queried begun/current Grower did not retain exact source-bound restore");t::valid(w);
}

void paid_hemp_plant_inspection_keeps_explicit_kind_ambiguity_and_closed_counts() {
    t::Fixture f;auto w=f.world();const auto hemp=t::purchase(w,sim::CommandType::PlaceOriginalHempFarm,{90,110});
    sim::Command command{sim::CommandType::PlaceOriginalHempField,{92,110}};
    auto info=inspect(w,command);check(info.supported&&!info.validation.accepted&&!info.requested_parent&&!info.chosen_parent&&
        info.parent_count==1&&!info.work_area_count,"Unbound Hemp silently acquired a Farm or invented a work area");
    command.building_id=hemp;info=inspect(w,command);
    check(info.validation.accepted&&info.chosen_parent==hemp&&info.work_area_count==8&&area_cell(info,{89,110})&&
        area_cell(info,{92,111})&&!area_cell(info,{89,109})&&!area_cell(info,{90,110})&&parent(info,hemp).has_capacity,
        "Hemp inspection replaced exact cardinal2x2 adjacency with a Food/plant square");
    t::f::buy(w,command);command.cell={92,111};info=inspect(w,command);
    check(!info.validation.accepted&&info.validation.reason=="Hemp Farm already owns its paid Field"&&
        info.chosen_parent==hemp&&parent(info,hemp).active_children==1&&parent(info,hemp).lifetime_children==1&&
        !parent(info,hemp).has_capacity&&info.lifetime_children==1&&info.global_children_limit==2,
        "Hemp lifetime binding was treated as another free current Field slot");
    const auto tea=t::purchase(w,sim::CommandType::PlaceOriginalTeaCuringShed,{100,110});
    const auto peer=t::purchase(w,sim::CommandType::PlaceOriginalTeaCuringShed,{106,110});
    command={sim::CommandType::PlaceOriginalTeaBush,{103,113}};info=inspect(w,command);
    check(!info.validation.accepted&&!info.chosen_parent&&info.parent_count==2&&parent(info,tea).in_range&&parent(info,peer).in_range&&
        info.explanation.find("multiple matching paid plantation sources")!=std::string::npos,
        "Ambiguous Tea sources acquired a default parent or became a Food distance tie");
    command.building_id=tea;info=inspect(w,command);
    check(info.validation.accepted&&info.chosen_parent==tea&&info.work_area_count==64&&
        area_cell(info,{97,107})&&area_cell(info,{104,114})&&!area_cell(info,{105,114}),
        "Plantation inspection changed the exact range3 source footprint");
    t::f::buy(w,command);check(w.plantations_state()->plants.back().source_id==tea,
        "Paid plant binding disagrees with the actual inspection");
    command.cell={98,113};command.building_id={};info=inspect(w,command);
    check(!info.validation.accepted&&info.chosen_parent==tea&&!info.requested_parent,
        "Plant inspection normalized the unchanged unbound command instead of preserving ordinary explicit-parent validation");
    command.building_id=hemp;info=inspect(w,command);
    check(!info.validation.accepted&&info.requested_parent==hemp&&!info.chosen_parent&&!info.work_area_count&&
        info.explanation.find("not a paid matching plantation source")!=std::string::npos,
        "Wrong-kind Hemp owner became a Tea parent or lost its requested identity");
    command={sim::CommandType::PlaceOriginalHempField,{92,111}};command.building_id=tea;info=inspect(w,command);
    check(!info.validation.accepted&&info.requested_parent==tea&&!info.chosen_parent&&
        info.explanation.find("not a paid matching Hemp Farm")!=std::string::npos,"Tea source became an explicit Hemp Farm");
    command={sim::CommandType::PlaceRoad,{80,110}};info=inspect(w,command);check(!info.supported&&!info.parent_count&&!info.work_area_count,
        "Non-agriculture command acquired field-placement interpretation");
    t::valid(w);

    auto closed=f.world();const auto owner=t::purchase(closed,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    t::f::buy(closed,sim::begin_agriculture_drain(owner));t::f::buy(closed,sim::demolish_building(owner));
    command={sim::CommandType::PlaceOriginalWheatField,{93,110}};command.building_id=owner;info=inspect(closed,command);
    check(!info.validation.accepted&&!info.chosen_parent&&!parent(info,owner).active&&info.lifetime_bodies==1&&
        info.lifetime_channels==t::channels(closed)&&info.lifetime_channels==closed.couriers().size()+12,
        "Closed Farm erased its paid body or retained physical channels from the shared lifetime accounting");
    check(f.restore(closed.snapshot()).snapshot()==closed.snapshot(),"Closed inspected source lost exact restore authority");t::valid(closed);
    t::Fixture aquatic;prepare_kind(aquatic,5);auto accounted=aquatic.world();const auto city=t::build(accounted);
    (void)raw_source(accounted,city,5);t::operate(accounted,city.farm,true);(void)raw_source(accounted,city,6);
    command={sim::CommandType::PlaceOriginalWheatField,{94,113}};command.building_id=city.farm;info=inspect(accounted,command);
    check(accounted.fishing_state()->quays.size()==1&&accounted.hunting_state()->tents.size()==1&&
        info.lifetime_channels==t::channels(accounted)&&info.lifetime_channels==accounted.couriers().size()+14,
        "Placement accounting omitted a real reserved Boat/Hunter channel or the fixed wildlife channels");t::valid(accounted);
}
void processing_placement_preserves_cardinal_binding_occupancy_and_lifetime_quotas() {
    t::Fixture f;constexpr sim::Cell market_cell{100,110};
    constexpr std::array<sim::Cell,8> positions{{{98,109},{98,110},{99,108},{100,108},{101,109},{101,110},{99,111},{100,111}}};
    check(sim::food_shop_adjacent_origins(market_cell)==positions,"Shop2x2/Market1x1 geometry lost one of its exact eight origins");
    for(int y=-4;y<=4;++y)for(int x=-4;x<=4;++x) {
        const sim::Cell shop{market_cell.x+x,market_cell.y+y};
        check(sim::food_shop_cardinal_adjacent(shop,market_cell)==(sim::footprint_distance(shop,{2,2},market_cell,{1,1})==1),
            "Shared Shop helper changed historical cardinal adjacency or admitted corner contact/overlap");
    }
    for(const auto position:positions) {
        auto w=f.world();const auto market=t::purchase(w,sim::CommandType::PlaceMarket,market_cell);
        const auto other=t::purchase(w,sim::CommandType::PlaceMarket,{115,110});
        sim::Command command{sim::CommandType::PlaceOriginalFoodShop,position};command.building_id=other;
        const auto info=inspect_processing(w,command,other);
        check(info.supported&&info.validation.accepted&&info.chosen_parent==market&&info.focused_market==other&&
            info.adjacent_count==8&&processing_position(info,{113,109})&&
            processing_market(info,market).adjacent&&!processing_market(info,market).bound&&
            !processing_market(info,other).adjacent&&!processing_market(info,other).bound&&
            info.cost==19&&info.funds==w.treasury()&&info.lifetime_purchases==0&&info.purchase_limit==2&&
            info.lifetime_channels==t::channels(w)&&info.lifetime_bodies==w.buildings().size(),
            "Neutral focus/ignored operand selected a different parent or hid exact paid construction facts");
        t::f::buy(w,command);check(w.food_processing_state()->shops.back().market_id==market,
            "Paid Shop assigned a different parent than its complete inspected command");
        check(f.restore(w.snapshot()).snapshot()==w.snapshot(),"Shared cardinal Shop binding changed exact restore");t::valid(w);
    }
    auto occupied=f.world();const auto occupied_market=t::purchase(occupied,sim::CommandType::PlaceMarket,market_cell);
    (void)t::purchase(occupied,sim::CommandType::PlaceOriginalHempFarm,{101,110});
    sim::Command command{sim::CommandType::PlaceOriginalFoodShop,{101,110}};auto info=inspect_processing(occupied,command,occupied_market);
    check(!info.validation.accepted&&info.validation.diagnostic.blocker==sim::BuildBlocker::SandboxOccupied&&
        info.chosen_parent==occupied_market&&processing_position(info,command.cell),
        "Neutral adjacent position bypassed complete paid-body occupancy validation");
    t::refused(occupied,command,"Occupied inspected Shop changed Funds, IDs or binding");

    auto w=f.world();const auto first=t::purchase(w,sim::CommandType::PlaceMarket,market_cell);
    const auto second=t::purchase(w,sim::CommandType::PlaceMarket,{103,110});
    command={sim::CommandType::PlaceOriginalFoodShop,{101,110}};info=inspect_processing(w,command,first);
    check(!info.validation.accepted&&!info.chosen_parent&&info.adjacent_count==8&&
        info.explanation.find("multiple unbound")!=std::string::npos,
        "Ambiguous adjacent Markets silently acquired a Shop parent");
    t::refused(w,command,"Ambiguous Shop changed paid binding authority");
    const auto shop=t::purchase(w,sim::CommandType::PlaceOriginalFoodShop,{98,109});
    auto bound=command;bound.cell={100,111};info=inspect_processing(w,bound,first);
    check(!info.validation.accepted&&!info.chosen_parent&&info.focused_market==first&&info.adjacent_count==8&&
        processing_market(info,first).bound&&info.explanation.find("already bound")!=std::string::npos,
        "Bound Market lost its precise refusal or neutral geometry became a new binding");
    t::refused(w,bound,"Bound parent was reassigned by inspection");
    info=inspect_processing(w,command,first);check(info.validation.accepted&&info.chosen_parent==second,
        "Existing bound-parent exclusion stopped selecting the sole actual unbound Market");
    t::f::buy(w,command);check(w.food_processing_state()->shops.back().market_id==second,
        "Paid sole-unbound Shop binding differs from its inspection");
    // Historical Rule41 restore distinguishes this closure from the second
    // Shop's placement by tick; it has no saved purchase sequence for that body.
    t::ticks(w,1);
    t::f::buy(w,sim::begin_agriculture_drain(shop));t::f::buy(w,sim::demolish_building(shop));
    info=inspect_processing(w,bound,first);check(!info.validation.accepted&&info.lifetime_purchases==2&&
        info.explanation.find("FoodShop lifetime purchase quota reached (2/2)")==0&&
        !processing_market(info,first).bound,"Closed Shop erased its lifetime purchase or kept a live parent binding");
    t::refused(w,bound,"Closed Shop lifetime purchase was reused");
    const auto mill=t::purchase(w,sim::CommandType::PlaceOriginalMill,{110,110});
    (void)t::purchase(w,sim::CommandType::PlaceOriginalMill,{120,110});
    t::f::buy(w,sim::begin_agriculture_drain(mill));t::f::buy(w,sim::demolish_building(mill));
    command={sim::CommandType::PlaceOriginalMill,{110,110}};info=inspect_processing(w,command);
    check(!info.validation.accepted&&info.lifetime_purchases==2&&info.purchase_limit==2&&
        info.explanation.find("Mill lifetime purchase quota reached (2/2)")==0,
        "Closed Mill reset its paid lifetime purchase quota");
    t::refused(w,command,"Closed Mill lifetime purchase was reused");
    check(f.restore(w.snapshot()).snapshot()==w.snapshot(),"Inspected closed Mill/Shop lifetime binding changed exact restore");t::valid(w);
    auto old=sim::World::create_original_irrigation(f.policy,f.model,f.terrain);
    info=inspect_processing(old,command);check(!info.supported&&!info.market_count&&!info.adjacent_count&&!info.purchase_limit,
        "Historical Rule26 gained processing construction facts");
    command={sim::CommandType::PlaceRoad,{100,100}};info=inspect_processing(old,command);
    check(!info.supported&&!info.market_count&&!info.adjacent_count,"Unrelated command acquired processing placement authority");
}

void salt_placement_keeps_quota_deposit_body_channels_and_funds_distinct() {
    t::Fixture f;sim::Command mine{sim::CommandType::PlaceOriginalSaltMine,{100,110}};auto w=f.world();
    auto info=inspect_processing(w,mine);check(info.supported&&info.validation.accepted&&info.lifetime_purchases==0&&
        info.purchase_limit==2&&info.salt_deposit==16&&info.cost==73&&info.lifetime_channels==t::channels(w),
        "Fresh Salt inspection confused the two-Mine lifetime quota, sixteen-portion deposit or source price");
    (void)t::purchase(w,mine.type,mine.cell);(void)t::purchase(w,mine.type,{104,110});mine.cell={108,110};
    info=inspect_processing(w,mine);check(!info.validation.accepted&&info.lifetime_purchases==2&&info.purchase_limit==2&&
        info.salt_deposit==16&&info.funds>info.cost&&info.lifetime_bodies<82&&info.lifetime_channels<58&&
        info.explanation.find("Salt Mine lifetime purchase quota reached (2/2)")==0,
        "Third Mine with adequate money and channels hid its actual two-purchase quota behind the deposit or Funds");
    t::refused(w,mine,"Third inspected Salt Mine changed paid authority");

    constexpr std::array sources{sim::CommandType::PlaceOriginalTeaCuringShed,sim::CommandType::PlaceOriginalTeaCuringShed,
        sim::CommandType::PlaceOriginalLacquerRefinery,sim::CommandType::PlaceOriginalLacquerRefinery,
        sim::CommandType::PlaceOriginalSilkwormShed,sim::CommandType::PlaceOriginalSilkwormShed};
    constexpr std::array plants{sim::CommandType::PlaceOriginalTeaBush,sim::CommandType::PlaceOriginalTeaBush,
        sim::CommandType::PlaceOriginalLacquerTree,sim::CommandType::PlaceOriginalLacquerTree,
        sim::CommandType::PlaceOriginalMulberryTree,sim::CommandType::PlaceOriginalMulberryTree};
    auto bodies=f.world();
    for(int n=0;n<5;++n) {
        const int x=40+12*n;const auto farm=t::purchase(bodies,sim::CommandType::PlaceOriginalFoodFarm,{x,70});
        if(n<4)for(int leaf=0;leaf<8;++leaf)(void)t::crop(bodies,farm,0,leaf<6?sim::Cell{x+3,70+leaf}:sim::Cell{x+4,70+leaf-6});
    }
    for(std::size_t n=0;n<sources.size();++n) {
        const int x=40+12*static_cast<int>(n);const auto source=t::purchase(bodies,sources[n],{x,90});
        for(int leaf=0;leaf<(n<2?6:5);++leaf)
            (void)t::q::p::plant(bodies,plants[n],source,leaf<4?sim::Cell{x+2,90+leaf}:sim::Cell{x+3,90+leaf-4});
    }
    for(int n=0;n<7;++n)(void)t::purchase(bodies,sim::CommandType::PlaceHousehold,{40+3*n,100});
    mine.cell={110,110};info=inspect_processing(bodies,mine);
    check(!info.validation.accepted&&info.lifetime_bodies==82&&info.lifetime_channels<58&&info.lifetime_purchases==0&&
        info.funds>info.cost&&info.explanation.find("Salt Mine paid body capacity reached (82/82)")==0,
        "Real eighty-two paid bodies were confused with Mine quota, finite Salt or channel capacity");
    t::refused(bodies,mine,"Body-limited Salt query changed authority");t::valid(bodies);

    auto channels=f.world();
    for(int n=0;n<5;++n)(void)t::purchase(channels,sim::CommandType::PlaceOriginalFoodFarm,{40+10*n,70});
    for(std::size_t n=0;n<sources.size();++n)(void)t::purchase(channels,sources[n],{40+10*static_cast<int>(n),85});
    for(int n=0;n<4;++n)(void)t::purchase(channels,sim::CommandType::PlaceMarket,{40+10*n,100});
    for(int n=0;n<2;++n) {
        (void)t::purchase(channels,sim::CommandType::PlaceWarehouse,{40+10*n,110});
        (void)t::purchase(channels,sim::CommandType::PlaceOriginalMill,{70+10*n,110});
        (void)t::purchase(channels,sim::CommandType::PlaceOriginalHempFarm,{40+10*n,120});
        (void)t::purchase(channels,sim::CommandType::PlaceOriginalWaterWell,{70+10*n,120});
        (void)t::purchase(channels,sim::CommandType::PlaceOriginalAncestorShrine,{100+10*n,120});
    }
    mine.cell={100,110};info=inspect_processing(channels,mine);
    check(!info.validation.accepted&&info.lifetime_channels==58&&info.lifetime_channels==t::channels(channels)&&
        info.lifetime_bodies<82&&info.lifetime_purchases==0&&info.funds>info.cost&&
        info.explanation.find("Salt Mine movement channel capacity reached (58/58)")==0,
        "Real counted channels were confused with body quota or a finite Salt deposit");
    t::refused(channels,mine,"Channel-limited Salt query changed authority");t::valid(channels);

    auto poor=f.world();const auto unit=poor.construction_cost(sim::CommandType::PlaceRoad),cost=poor.construction_cost(mine.type);
    check(unit>0&&poor.treasury()>=cost,"Paid Mine Funds control lacks a genuine positive road budget");
    const auto needed=static_cast<std::size_t>((poor.treasury()-cost)/unit+1);
    // At the actual source prices this wider strip finishes at y67, before
    // the initial side habitat at y94; northern animals are east of x90.
    check(needed<=90U*200U,"Paid Mine Funds control exceeds its bounded ordinary road region");std::vector<sim::Cell> roads;
    for(int y=1;y<=200&&roads.size()<needed;++y)for(int n=0;n<90&&roads.size()<needed;++n) {
        const sim::Cell cell{y%2?1+n:90-n,y};const auto legal=poor.validate({sim::CommandType::PlaceRoad,cell});
        check(legal.accepted&&legal.changed,"Paid Mine Funds road candidate "+std::to_string(cell.x)+","+std::to_string(cell.y)+
            " refused by actual World validation: "+legal.reason);
        roads.push_back(cell);
    }
    for(std::size_t start=0;start<roads.size();start+=256) {
        const auto batch=std::span<const sim::Cell>(roads).subspan(start,std::min<std::size_t>(256,roads.size()-start));
        const auto before=poor.snapshot();const auto paid=poor.execute_road_batch(batch);
        check(paid.accepted&&paid.changed&&poor.treasury()==before.treasury-static_cast<std::int64_t>(batch.size())*unit&&
            poor.command_sequence()==before.command_sequence+batch.size()&&!poor.ticks(),
            "Ordinary paid road batch "+std::to_string(start)+".."+std::to_string(start+batch.size()-1)+
            " ("+std::to_string(batch.front().x)+","+std::to_string(batch.front().y)+" to "+
            std::to_string(batch.back().x)+","+std::to_string(batch.back().y)+") failed to establish genuine Mine Funds shortage: "+paid.reason);
    }
    info=inspect_processing(poor,mine);check(!info.validation.accepted&&info.funds>=0&&info.funds<info.cost&&
        info.lifetime_purchases==0&&info.lifetime_bodies==0&&info.lifetime_channels<58&&
        info.explanation.find("Insufficient Funds for paid Salt Mine")==0,
        "Actual paid Funds shortage was mislabeled as Mine quota, finite deposit or physical capacity");
    t::refused(poor,mine,"Unfunded Salt query changed money or identity");t::valid(poor);
}

void policy_boundaries_and_historical_exactness() {
    paid_food_placement_inspection_keeps_full_explicit_and_unbound_selection_exact();
    real_current_and_begun_grower_cells_keep_full_placement_refusals();
    paid_hemp_plant_inspection_keeps_explicit_kind_ambiguity_and_closed_counts();
    processing_placement_preserves_cardinal_binding_occupancy_and_lifetime_quotas();
    salt_placement_keeps_quota_deposit_body_channels_and_funds_distinct();
    t::Fixture f;auto w=f.world();const auto city=t::build(w);const auto channels=t::channels(w),bodies=w.buildings().size();
    check(w.rule_version()==41&&sim::rule_version_supported(w.profile(),41)&&sim::rule_version_supported(w.profile(),42)&&!sim::rule_version_supported(w.profile(),43)&&
        sim::current_rule_version(w.profile())==4,"Advanced logistics lost explicit41 or historical defaults");
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);
    t::refused(w,sim::set_warehouse_food_route(city.warehouse2,sim::WarehouseFoodRouteMode::Relay,city.warehouse1),"Cyclic Warehouse relay policy was admitted");
    t::refused(w,sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse1),"Warehouse relayed into itself");
    t::refused(w,sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.market),"Relay admitted a non-Warehouse target");
    t::refused(w,sim::set_warehouse_food_route(city.warehouse1,static_cast<sim::WarehouseFoodRouteMode>(255)),"Unknown Warehouse policy indexed or changed authority");
    t::refused(w,sim::set_shop_meal_route(city.shop,static_cast<sim::ShopMealRouteMode>(255)),"Unknown Shop policy changed authority");
    t::shop_route(w,city.shop,sim::ShopMealRouteMode::ParentMarket);
    check(t::channels(w)==channels&&w.buildings().size()==bodies&&!w.total_population()&&!w.ticks(),"Routing manufactured an actor, building, stock, people or time");
    auto old=sim::World::create_salt_spices_meals(f.policy,f.model,f.terrain,f.boundary);const auto historical=t::p::build(old);
    t::refused(old,sim::set_shop_meal_route(historical.shop,sim::ShopMealRouteMode::ParentMarket),"Rule40 gained Shop→Market selection");
    rejects([&]{(void)f.restore(old.snapshot());},"Rule40 silently migrated to41");
    rejects([&]{(void)sim::World::restore_salt_spices_meals(w.snapshot(),f.policy,f.model,f.terrain,f.boundary);},"Historical40 restore accepted41");
    t::valid(w);
}
void meal_chain(std::uint8_t grade,bool direct=false,bool long_run=false) {
    t::Fixture f;auto w=f.world();const auto city=grade==5?t::build_with_supplements(w,false):t::build(w);
    if(t::mill(w,city.mill).requested_grade!=grade)t::f::buy(w,sim::set_mill_recipe(city.mill,grade));t::operate(w,city.warehouse1,false);
    if(grade==5) {
        t::order(w,city.mill);t::until(w,[&]{return w.salt_spices_meals_state()->orders.back().completed_tick.has_value();},"Actual Grade5 Spices import never returned");
        t::operate(w,city.warehouse2,false);
    }else t::operate(w,city.warehouse2,false);
    t::shop_route(w,city.shop,direct?sim::ShopMealRouteMode::DirectHouse:sim::ShopMealRouteMode::ParentMarket);
    const auto slot=std::size_t(6+grade);
    t::until(w,[&]{const auto& m=t::mill(w,city.mill);return m.active&&m.active->grade==grade;},
        "Actual distinct ingredients never committed their selected Mill recipe grade="+std::to_string(grade));
    const auto committed=*t::mill(w,city.mill).active;const auto required=sim::food_processing_work_per_ingredient*grade;
    check(committed.sequence==1&&committed.work==1&&t::mill(w,city.mill).started==1&&
        !t::mill(w,city.mill).completed&&t::mill(w,city.mill).productive_ticks==1&&!t::stock(w,city.mill).amounts[slot],
        "First actual recipe did not debit before output or started with invented work/completion");
    unsigned ingredients=0;
    for(std::size_t kind=0;kind<7;++kind) {
        ingredients+=committed.ingredients[kind];
        check(committed.ingredients[kind]<=1&&t::stock(w,city.mill).consumed[kind]==committed.ingredients[kind],
            "Actual recipe commitment duplicated or omitted a selected sole-ledger raw debit");
        if(committed.ingredients[kind])check(t::mill(w,city.mill).first_ingredients[kind]&&
            t::mill(w,city.mill).first_ingredients[kind]->tick<=committed.started_tick,
            "Committed raw ingredient preceded its actual physical Mill receipt");
    }
    check(ingredients+(grade==5?2U:0U)==grade&&
        committed.supplements==(grade==5?std::array<std::uint8_t,2>{1,1}:std::array<std::uint8_t,2>{}),
        "Recipe grade did not match its distinct actual raw and supplement ingredients");
    if(grade==5)check(t::supplements(w,city.mill).recipe_consumed==sim::SupplementCounters{1,1},
        "First Grade5 commit did not debit exactly one physically received Salt and Spices portion");
    t::operate(w,city.mill,false);t::ticks(w,3);
    check(t::mill(w,city.mill).active==committed&&t::mill(w,city.mill).productive_ticks==1&&
        !t::mill(w,city.mill).completed&&!t::stock(w,city.mill).amounts[slot],
        "Paused committed Mill advanced real recipe work or produced a meal");
    t::operate(w,city.mill,true);
    t::until(w,[&]{return sim::food_processing_completed_grade(t::mill(w,city.mill),grade)>0;},
        "Actual committed recipe never completed staffed work grade="+std::to_string(grade));
    const auto* completed=sim::food_processing_first_completed_grade(t::mill(w,city.mill),grade);
    auto expected_batch=committed;expected_batch.work=required;
    check(completed&&completed->batch==expected_batch&&completed->completed_tick>=committed.started_tick+required+2&&
        t::mill(w,city.mill).completed==1&&t::mill(w,city.mill).productive_ticks==required&&
        t::stock(w,city.mill).amounts[slot]+static_cast<std::int64_t>(t::stock(w,city.mill).departed[slot])==grade,
        "Actual first completion changed its debit identity, skipped productive work or credited the wrong meal quantity");
    if(grade==5) {
        const auto& commits=w.salt_spices_meals_state()->recipe_commits;
        const auto witness=std::find_if(commits.begin(),commits.end(),[&](const auto& c){return c.mill_id==city.mill&&c.sequence==committed.sequence;});
        check(witness!=commits.end()&&witness->tick==committed.started_tick&&witness->amounts==sim::SupplementAmounts{1,1}&&
            witness->completed_tick==completed->completed_tick,"Grade5 completion lost its actual one-time supplement commit witness");
    }
    std::optional<sim::ProcessedFoodTrip> house_trip;
    const auto distributor=direct?city.shop:city.market;
    t::until(w,[&]{
        for(const auto& trip:w.processed_food_state()->trips) {
            if(trip.source==distributor&&trip.phase==sim::OriginalGoodsTransferPhase::Completed&&trip.delivered[slot]>0&&
                sim::original_house_kind(w.building(trip.target).kind)){house_trip=trip;return true;}
        }
        return false;
    },
        "Graded meal never completed an actual distributor-to-House trip grade="+std::to_string(grade));
    const auto recipient=house_trip->target;const auto delivered=static_cast<std::uint64_t>(house_trip->delivered[slot]);
    const auto& arrival_stock=t::stock(w,recipient);
    const auto& houses=w.food_processing_state()->houses;
    const auto house=std::find_if(houses.begin(),houses.end(),[&](const auto& h){return h.house_id==recipient;});
    check(house!=houses.end(),"Pinned actual meal recipient lost its immutable House history");
    const auto& arrival=grade==5?house->first_grade5:house->first_by_grade[grade-1];
    check(arrival_stock.received[slot]>=delivered&&arrival_stock.quality_witness&&arrival&&
        arrival->transfer==house_trip->transfer&&arrival->source==distributor&&arrival->amount==house_trip->delivered[slot]&&
        w.courier(house_trip->transfer.courier_id).owner==distributor,
        "Pinned meal recipient lost its completed physical trip and actual accepted-arrival witness");
    const auto prior_received=arrival_stock.received[slot]-delivered,arrival_tick=arrival->tick;
    t::until(w,[&]{return w.ticks()>arrival_tick&&t::stock(w,recipient).consumed[slot]>prior_received;},
        "Pinned actual House never consumed this meal grade after its physical receipt grade="+std::to_string(grade));
    check(sim::food_processing_completed_grade(t::mill(w,city.mill),grade)>0,"Meal chain omitted actual staffed Mill completion");
    const auto& shop=w.food_processing_state()->shops.front();const auto& received=grade==5?shop.first_grade5:shop.first_meals[grade-1];
    check(received&&received->source==city.mill,"Shop meal input bypassed the actual paid Mill");
    if(direct)check(!t::market_history(w,city.market).first_meals[grade-1],"Existing direct Shop path was silently routed through Market");
    else {
        const auto& first=t::market_history(w,city.market).first_meals[grade-1];
        check(first&&first->source==city.shop&&first->tick>received->tick,"Market invented meals or skipped real Shop input and outward travel");
    }
    check(sim::food_batch::volume(t::stock(w,recipient).amounts)<=8,
        "Pinned actual meal destination exceeded House capacity8");
    if(grade==5)check(t::mill(w,city.mill).grade5.first_completions[1]&&t::supplements(w,city.mill).recipe_consumed[0]>0&&
        t::supplements(w,city.mill).recipe_consumed[1]>0,"Salty Grade5 chain skipped real Salt or Spices debits");
    if(long_run) {
        auto restored=f.restore(w.snapshot());const auto maturity=w.ticks();
        for(int n=0;n<20400;++n){w.tick();restored.tick();if(n%503==0){t::valid(w);check(w.snapshot()==restored.snapshot(),"20400-tick paid logistics continuation diverged");restored=f.restore(restored.snapshot());}}
        check(w.ticks()==maturity+20400&&w.snapshot()==restored.snapshot(),"Post-maturity continuation shortened ticks or lost exact state");
    }
    t::valid(w);
}
struct LoadedRelay {t::Scene city;sim::CourierId courier{};sim::BuildingId producer{};};
LoadedRelay earn_loaded_relay(sim::World& w) {
    auto city=raw_city(w,0);const auto producer=city.farm;
    t::until(w,[&]{return t::stock(w,city.warehouse1).received[0]>0;},"Loaded relay control never earned its actual Farm input");
    t::operate(w,producer,false);t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Markets);t::operate(w,city.warehouse2,true);
    const auto courier=t::channel(w,city.warehouse1);
    t::until(w,[&]{const auto& c=w.courier(courier);return c.phase==sim::CourierPhase::ToWarehouse&&c.edge_progress&&t::trip(w,courier).target==city.warehouse2;},
        "Paid relay never began a physical loaded edge");return {city,courier,producer};
}
void loaded_relay_route_cut_and_future_policy() {
    t::Fixture f;auto w=f.world();const auto loaded=earn_loaded_relay(w);const auto c=w.courier(loaded.courier);const auto history=t::trip(w,c.id);
    t::warehouse_route(w,loaded.city.warehouse1,sim::WarehouseFoodRouteMode::Houses);
    const auto& after=w.courier(c.id);check(after.path==c.path&&after.path_vertex==c.path_vertex&&after.edge_progress==c.edge_progress&&
        after.phase==c.phase&&after.target==c.target&&after.cargo==c.cargo&&t::trip(w,c.id)==history,
        "Future Warehouse policy rewrote an already loaded route, target, cargo or begun edge");
    std::optional<sim::Cell> cut;
    for(std::size_t i=c.path_vertex+2;i+1<c.path.size();++i)if(w.validate({sim::CommandType::RemoveRoad,c.path[i]}).accepted){cut=c.path[i];break;}
    check(cut.has_value(),"Loaded relay control lacks a genuinely removable future road");t::f::buy(w,{sim::CommandType::RemoveRoad,*cut});
    const auto old_received=t::stock(w,loaded.city.warehouse2).received[0];t::ticks(w,70);
    check(w.courier(c.id).route_pending&&t::cargo(t::trip(w,c.id))==t::cargo(history)&&t::stock(w,loaded.city.warehouse2).received[0]==old_received,
        "Cut relay teleported cargo, discarded reservations or granted a destination receipt");
    auto restored=f.restore(w.snapshot());t::f::buy(w,{sim::CommandType::PlaceRoad,*cut});t::f::buy(restored,{sim::CommandType::PlaceRoad,*cut});
    for(int n=0;n<300&&t::trip(w,c.id).phase!=sim::OriginalGoodsTransferPhase::Completed;++n){w.tick();restored.tick();check(w.snapshot()==restored.snapshot(),"Repaired loaded relay diverged after exact restore");}
    check(t::trip(w,c.id).phase==sim::OriginalGoodsTransferPhase::Completed&&t::stock(w,loaded.city.warehouse2).received[0]>old_received,
        "Real repaired relay did not complete its original committed destination");t::valid(w);
}
void paused_loaded_source_returns_once() {
    t::Fixture f;auto w=f.world();const auto loaded=earn_loaded_relay(w);const auto actor=w.courier(loaded.courier);const auto original=t::trip(w,actor.id);
    const auto before=t::stock(w,loaded.city.warehouse1);t::operate(w,loaded.city.warehouse1,false);
    check(w.courier(actor.id).phase==sim::CourierPhase::Returning&&w.courier(actor.id).edge_progress==actor.edge_progress&&
        t::trip(w,actor.id).loaded==original.loaded,"Paused loaded Warehouse reset cargo or its actual begun edge");
    auto restored=f.restore(w.snapshot());
    for(int n=0;n<300&&t::trip(w,actor.id).phase!=sim::OriginalGoodsTransferPhase::Returned;++n){w.tick();restored.tick();check(w.snapshot()==restored.snapshot(),"Loaded return diverged on exact restore");}
    const auto& returned=t::trip(w,actor.id);check(returned.returned==original.loaded&&returned.delivered==sim::ProcessedFoodAmounts{}&&
        t::stock(w,loaded.city.warehouse1).amounts[0]==before.amounts[0]+original.loaded[0],"Loaded Warehouse return lost exact one-time source credit");
    const auto settled=t::stock(w,loaded.city.warehouse1).returned;t::ticks(w,30);check(t::stock(w,loaded.city.warehouse1).returned==settled,"Settled return credited twice");t::valid(w);
}
void qualified_shortage_queries_do_not_grant_or_mutate() {
    t::Fixture f(28,70);auto w=f.world();const auto city=raw_city(w,0);
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Houses);
    t::until(w,[&]{return t::stock(w,city.warehouse1).amounts[0]>0&&w.building_staffed(city.warehouse1)&&w.total_population()>0;},"Quality-shortage control lacks real stocked staffed Warehouse and residents");
    const auto actor=t::channel(w,city.warehouse1);const auto before=w.snapshot();
    for(int n=0;n<100;++n){const auto status=w.advanced_food_logistics_status(city.warehouse1);check(status.amounts==t::stock(w,city.warehouse1).amounts,"Inspection fabricated Food inventory");}
    const auto decision=w.courier_dispatch_status(actor);check(decision.status==sim::CourierDispatchStatus::NoQualifiedFood&&w.snapshot()==before,
        "Low-quality Warehouse shortage bypassed current-row need or query mutated gameplay");
    for(const auto home:city.homes)check(t::stock(w,home).received[0]==0,"Unqualified Wheat reached House before real quality admission");t::valid(w);
}
void full_market_warehouse_headroom_and_closed_target() {
    t::Fixture f(28,70);auto w=f.world();const std::array<std::size_t,1> wheat{0};const auto city=t::build(w,wheat);
    t::operate(w,city.mill,false);t::operate(w,city.shop,false);t::operate(w,city.warehouse1,false);t::operate(w,city.warehouse2,false);
    t::until(w,[&]{return t::stock(w,city.market).amounts[0]==16;},"Actual unqualified raw Food never filled shared Market16");
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);t::operate(w,city.warehouse1,true);
    t::until(w,[&]{return t::stock(w,city.warehouse1).amounts[0]==4;},"Actual Warehouse did not reach unchanged per-kind4 intake cap");
    check(w.advanced_food_logistics_status(city.warehouse1).amounts[0]==4&&t::stock(w,city.market).amounts[0]==16,
        "Full physical target capacity was changed by inspection");t::valid(w);
    auto empty=f.world();const auto other=t::build(empty);t::f::buy(empty,sim::begin_agriculture_drain(other.warehouse2));t::f::buy(empty,sim::demolish_building(other.warehouse2));
    t::refused(empty,sim::set_warehouse_food_route(other.warehouse1,sim::WarehouseFoodRouteMode::Relay,other.warehouse2),"Closed retained Warehouse became a new relay destination");
}
void actual_fire_and_staff_gates() {
    t::Fixture f;auto w=f.world();const auto city=raw_city(w,0);const auto before=w.snapshot();
    check(!w.building_staffed(city.warehouse1),"Fresh city unexpectedly started with staff");
    for(const auto watch:city.watches)t::operate(w,watch,false);
    t::until(w,[&]{return w.building_on_fire(city.warehouse1);},"Paid Warehouse never reached an actual unprotected fire",10000);
    const auto actor=t::channel(w,city.warehouse1);check(w.courier_dispatch_status(actor).status==sim::CourierDispatchStatus::OnFire,
        "Actually burning Warehouse lost its physical dispatch gate");
    const auto decision=w.courier_dispatch_status(actor);check(!decision.selected_target,"Actually burning Warehouse selected a new destination");
    check(before.ticks==0&&!before.buildings.empty(),"Fire test lost its paid initial control");t::valid(w);
}
void meal_warehouse_relay_to_house(std::uint8_t grade) {
    t::Fixture f;auto w=f.world();const auto city=grade==5?t::build_with_supplements(w,false):t::build(w);
    if(t::mill(w,city.mill).requested_grade!=grade)t::f::buy(w,sim::set_mill_recipe(city.mill,grade));
    t::operate(w,city.shop,false);t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);
    if(grade==5) {
        t::operate(w,city.warehouse1,false);t::order(w,city.mill);
        t::until(w,[&]{return w.salt_spices_meals_state()->orders.back().completed_tick.has_value();},"Graded Warehouse control lacks actual Spices return");
        t::operate(w,city.warehouse2,false);t::operate(w,city.warehouse1,true);
    }else t::operate(w,city.warehouse2,false);
    const auto slot=std::size_t(6+grade);
    t::until(w,[&]{return t::stock(w,city.warehouse1).received[slot]>0;},"Actual Mill meal output never physically reached Warehouse1 grade="+std::to_string(grade));
    const auto input=*t::warehouse_history(w,city.warehouse1).first_received[slot];
    check(input.source==city.mill&&sim::food_processing_completed_grade(t::mill(w,city.mill),grade)>0,
        "Warehouse1 invented a graded meal or bypassed real staffed Mill completion");
    t::operate(w,city.mill,false);t::operate(w,city.farm,false);
    t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Houses);t::operate(w,city.warehouse2,true);
    const auto courier=t::channel(w,city.warehouse1);
    t::until(w,[&]{const auto& c=w.courier(courier);return c.phase==sim::CourierPhase::ToWarehouse&&
        t::trip(w,courier).loaded[slot]>t::trip(w,courier).delivered[slot]+t::trip(w,courier).returned[slot];},
        "Actual graded Warehouse relay never loaded its unchanged Dinners identity");
    const auto loaded=t::trip(w,courier);check(loaded.target==city.warehouse2&&loaded.loaded[slot]>0,
        "Meal relay courier skipped the configured paid Warehouse target");
    auto restored=f.restore(w.snapshot());for(int n=0;n<17;++n){w.tick();restored.tick();check(w.snapshot()==restored.snapshot(),"Loaded graded Warehouse relay lost exact restore");}
    t::until(w,[&]{return t::stock(w,city.warehouse2).received[slot]>0&&t::house_consumed(w,slot)>0;},
        "Mill→Warehouse1→Warehouse2→House failed actual grade-specific consumption");
    const auto& relayed=*t::warehouse_history(w,city.warehouse2).first_received[slot];
    check(relayed.source==city.warehouse1&&relayed.tick>input.tick&&!t::stock(w,city.shop).received[slot]&&!t::stock(w,city.market).received[slot],
        "Graded Warehouse House route bypassed its real relay or borrowed Shop/Market meals");
    bool receipt=false;for(const auto& row:w.processed_food_state()->stocks)if(sim::original_house_kind(w.building(row.building_id).kind)&&row.received[slot])
        receipt|=row.quality_witness&&w.courier(row.quality_witness->transfer.courier_id).owner==city.warehouse2;
    check(receipt,"Warehouse-delivered meal lost its actual House quality/arrival provenance");
    if(grade==5)check(t::mill(w,city.mill).grade5.first_completions[1]&&t::supplements(w,city.mill).recipe_consumed[0]>0&&
        t::supplements(w,city.mill).recipe_consumed[1]>0,"Graded Warehouse compatibility bypassed Salt or Spices");t::valid(w);
}
sim::BuildingId single_crop_farm(sim::World& w,std::size_t kind,sim::Cell origin) {
    const auto road=[&](sim::Cell cell){if(w.object_at(cell)!=sim::Object::Road)t::f::buy(w,{sim::CommandType::PlaceRoad,cell});};
    for(int y=110;y<=124;++y)road({89,y});for(int x=89;x<=origin.x+3;++x)road({x,124});
    const auto farm=t::purchase(w,sim::CommandType::PlaceOriginalFoodFarm,origin);t::crop(w,farm,kind,{origin.x+3,origin.y});return farm;
}
void full_shared_warehouse_keeps_real_relay_return_room() {
    t::Fixture f;auto w=f.world();const std::array<std::size_t,1> wheat{0};const auto city=t::build(w,wheat);
    const std::array extras{single_crop_farm(w,1,{94,125}),single_crop_farm(w,2,{104,125}),
        single_crop_farm(w,3,{114,125}),single_crop_farm(w,4,{124,125})};
    t::operate(w,city.market,false);t::operate(w,city.shop,false);t::operate(w,city.warehouse2,false);
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);
    std::uint8_t grade=1;t::f::buy(w,sim::set_mill_recipe(city.mill,grade));
    for(int tick=0;tick<50000&&sim::food_batch::volume(t::stock(w,city.warehouse1).amounts)<32;++tick) {
        if(grade<4&&t::stock(w,city.warehouse1).amounts[6+grade]==4)t::f::buy(w,sim::set_mill_recipe(city.mill,++grade));w.tick();
    }
    t::operate(w,city.mill,false);
    const auto& amounts=t::stock(w,city.warehouse1).amounts;
    if(sim::food_batch::volume(amounts)!=32) {
        std::string counts;for(const auto amount:amounts)counts+=(counts.empty()?"":",")+std::to_string(amount);
        throw std::runtime_error("Five real Farm buffers and actual meal work never filled Warehouse32: tick="+std::to_string(w.ticks())+
            " grade="+std::to_string(t::mill(w,city.mill).requested_grade)+" amounts=["+counts+"] staff="+
            std::to_string(w.workforce_used())+"/"+std::to_string(w.workforce_supply()));
    }
    const auto full=t::stock(w,city.warehouse1);check(w.agriculture_farms().size()==5&&!full.quality_witness&&!full.missed_demands,
        "Full Warehouse control lost its five paid sources or acquired House-only authority");
    t::f::buy(w,sim::begin_agriculture_drain(city.warehouse1));
    check(t::stock(w,city.warehouse1)==full,"Accepted stock-owner Drain discarded retained Warehouse Food");
    t::refused(w,sim::demolish_building(city.warehouse1),"Full Warehouse demolition erased real stock");
    t::ticks(w,100);check(t::stock(w,city.warehouse1)==full,"Full Warehouse overflowed, consumed or duplicated received Food");
    t::operate(w,city.farm,false);for(const auto id:extras)t::operate(w,id,false);
    t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Houses);t::operate(w,city.warehouse2,true);
    const auto courier=t::channel(w,city.warehouse1);
    t::until(w,[&]{return w.courier(courier).phase==sim::CourierPhase::ToWarehouse&&t::cargo(t::trip(w,courier))>0;},"Full Warehouse never physically loaded its opened relay outlet");
    const auto amount=t::cargo(t::trip(w,courier));const auto status=w.food_warehouse_status(city.warehouse1),target=w.food_warehouse_status(city.warehouse2);
    check(amount>0&&status.return_reserved==amount&&target.incoming>=amount&&
        sim::food_batch::volume(status.amounts)+status.incoming+status.return_reserved<=32,
        "Full-source relay lost its physical incoming/return reservations or exceeded unchanged32");
    auto restored=f.restore(w.snapshot());for(int n=0;n<31;++n){w.tick();restored.tick();check(w.snapshot()==restored.snapshot(),"Loaded full-source relay changed on exact restore");}
    t::until(w,[&]{for(const auto& arrival:t::warehouse_history(w,city.warehouse1).first_delivered)
        if(arrival&&arrival->target==city.warehouse2)return true;return false;},"Draining full Warehouse never settled its ordinary outbound relay");
    t::until(w,[&]{for(std::size_t kind=0;kind<12;++kind)if(t::house_consumed(w,kind)>0)return true;return false;},
        "Opened full Warehouse relay never recovered actual House consumption");t::valid(w);(void)extras;
}
void real_staff_loss_then_recovered_warehouse_house_delivery() {
    t::Fixture f(28,20);auto w=f.world();for(int x=89;x<=132;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,109}});
    const auto home=t::purchase(w,sim::CommandType::PlaceHousehold,{90,107});
    const auto farm=t::purchase(w,sim::CommandType::PlaceOriginalFoodFarm,{90,110});t::crop(w,farm,0,{93,110});
    const auto market=t::purchase(w,sim::CommandType::PlaceMarket,{97,110});
    const auto well=t::purchase(w,sim::CommandType::PlaceOriginalWaterWell,{101,110});
    const auto ancestor=t::purchase(w,sim::CommandType::PlaceOriginalAncestorShrine,{105,110});
    const auto watch=t::purchase(w,sim::CommandType::PlaceFireWatch,{109,110}),other=t::purchase(w,sim::CommandType::PlaceFireWatch,{112,110});
    const auto warehouse=t::purchase(w,sim::CommandType::PlaceWarehouse,{128,110});
    const auto second=t::purchase(w,sim::CommandType::PlaceWarehouse,{128,113});t::operate(w,second,false);
    const auto mill=t::purchase(w,sim::CommandType::PlaceOriginalMill,{119,110});t::operate(w,mill,false);
    for(int y=110;y<=115;++y)t::f::buy(w,{sim::CommandType::PlaceRoad,{132,y}});
    for(int x=128;x<132;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,115}});
    t::warehouse_route(w,warehouse,sim::WarehouseFoodRouteMode::Relay,second);
    t::f::buy(w,sim::set_building_workforce_priority(farm,sim::WorkforcePriority::High));
    t::f::buy(w,sim::set_building_workforce_priority(warehouse,sim::WorkforcePriority::High));
    t::until(w,[&]{return t::stock(w,warehouse).amounts[0]>0&&w.workers_assigned(warehouse)==2;},"Scarce-worker Warehouse lacks an actual staffed raw arrival");
    t::operate(w,market,false);t::operate(w,warehouse,false);
    t::until(w,[&]{return w.household_population(home)>0&&w.advanced_food_logistics_status(home).quality_required>0&&
        sim::food_batch::volume(t::stock(w,home).amounts)==0;},"Actual direct-House staff control never acquired an empty occupied recipient with positive current Food demand");
    t::warehouse_route(w,warehouse,sim::WarehouseFoodRouteMode::Houses);t::operate(w,warehouse,true);
    const auto actor=t::channel(w,warehouse);
    check(w.workers_assigned(warehouse)==2&&w.courier_dispatch_status(actor).status==sim::CourierDispatchStatus::Ready,
        "Staff-loss control lacks genuinely dispatchable qualified Warehouse Food before losing staff");
    t::f::buy(w,sim::set_building_workforce_priority(mill,sim::WorkforcePriority::High));t::operate(w,mill,true);
    t::f::buy(w,sim::set_building_workforce_priority(warehouse,sim::WorkforcePriority::Low));
    check(w.workers_assigned(warehouse)==0&&w.courier_dispatch_status(actor).status==sim::CourierDispatchStatus::Unstaffed,
        "Real paid staffing competition did not remove Warehouse labor");
    const auto departures=t::stock(w,warehouse).departed;t::ticks(w,40);check(t::stock(w,warehouse).departed==departures,"Unstaffed Warehouse loaded a new House trip");
    auto restored=f.restore(w.snapshot());check(restored.snapshot()==w.snapshot(),"Earned zero-staff stock/policy did not restore exactly");
    w=std::move(restored);
    t::operate(w,farm,false);t::operate(w,mill,false);t::f::buy(w,sim::set_building_workforce_priority(warehouse,sim::WorkforcePriority::High));
    const auto before=t::stock(w,home).consumed[0];
    t::until(w,[&]{return t::stock(w,home).consumed[0]>before;},"Actually recovered Warehouse staff never delivered to the occupied House");
    check(w.workers_assigned(warehouse)==2&&t::stock(w,home).quality_witness&&
        w.courier(t::stock(w,home).quality_witness->transfer.courier_id).owner==warehouse,
        "Recovered House Food used invented staff or bypassed the real Warehouse arrival");t::valid(w);
    (void)well;(void)ancestor;(void)watch;(void)other;
}
t::Scene single_house_logistics_city(sim::World& w,std::span<const std::size_t> crops) {
    t::Scene city;
    for(int x=89;x<=132;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,109}});
    city.homes.push_back(t::purchase(w,sim::CommandType::PlaceHousehold,{90,107}));
    city.farm=t::purchase(w,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    for(std::size_t i=0;i<crops.size();++i)city.fields.push_back(t::crop(w,city.farm,crops[i],{93,110+static_cast<int>(i)}));
    city.market=t::purchase(w,sim::CommandType::PlaceMarket,{97,110});
    city.water=t::purchase(w,sim::CommandType::PlaceOriginalWaterWell,{101,110});
    city.ancestor=t::purchase(w,sim::CommandType::PlaceOriginalAncestorShrine,{105,110});
    city.watches.push_back(t::purchase(w,sim::CommandType::PlaceFireWatch,{109,110}));
    city.watches.push_back(t::purchase(w,sim::CommandType::PlaceFireWatch,{112,110}));
    city.mill=t::purchase(w,sim::CommandType::PlaceOriginalMill,{119,110});
    city.shop=t::purchase(w,sim::CommandType::PlaceOriginalFoodShop,{98,110});
    // One left-hand road connection gives the Warehouses distinct real access
    // branches. Cutting Warehouse1's future branch never invents Warehouse2's route.
    for(int y=110;y<=118;++y)t::f::buy(w,{sim::CommandType::PlaceRoad,{124,y}});
    for(int x=125;x<=132;++x)t::f::buy(w,{sim::CommandType::PlaceRoad,{x,118}});
    city.warehouse1=t::purchase(w,sim::CommandType::PlaceWarehouse,{128,116});
    city.warehouse2=t::purchase(w,sim::CommandType::PlaceWarehouse,{125,116});
    check(!w.ticks()&&!w.total_population(),"Single-House paid layout manufactured time or people");
    return city;
}
void actual_full_house_eight_blocks_stocked_shop_until_consumption() {
    t::Fixture f(64);auto w=f.world();constexpr std::array<std::size_t,1> crops{0};const auto city=single_house_logistics_city(w,crops);
    const auto home=city.homes.front();
    for(const auto id:{city.market,city.shop,city.warehouse1,city.warehouse2})t::operate(w,id,false);
    t::f::buy(w,sim::set_mill_recipe(city.mill,1));
    t::until(w,[&]{return t::stock(w,city.mill).amounts[7]>=12&&w.household_population(home)>0;},
        "Full-House control never earned twelve real Grade1 meals and an occupied recipient");
    t::shop_route(w,city.shop,sim::ShopMealRouteMode::DirectHouse);t::operate(w,city.shop,true);
    const auto actor=t::channel(w,city.shop,sim::CourierRole::OriginalMealsToHouse);
    const auto quiet_window=[&]{const auto phase=w.ticks()%816;const auto first=phase<40?40-phase:856-phase;
        const auto second=phase<397?397-phase:1213-phase;return std::min(first,second)>25;};
    t::until(w,[&]{return sim::food_batch::volume(t::stock(w,home).amounts)==8&&
        w.courier(actor).phase==sim::CourierPhase::IdleAtWorkshop&&t::stock(w,city.shop).amounts[7]>0&&quiet_window();},
        "Two real bounded Shop arrivals never filled physical House8 with a staffed stocked idle source");
    const auto full=t::stock(w,home);const auto source=t::stock(w,city.shop).departed;
    const auto status=w.advanced_food_logistics_status(home);
    check(full.amounts[7]==8&&status.capacity==8&&!status.incoming&&w.building_staffed(city.shop)&&
        w.courier_dispatch_status(actor).status==sim::CourierDispatchStatus::TargetFull,
        "Physical House8 failed to block a genuinely staffed stocked direct-Shop departure");
    const auto before=w.snapshot();
    for(int n=0;n<20;++n)check(w.courier_dispatch_status(actor).status==sim::CourierDispatchStatus::TargetFull,
        "Full-House read-only dispatch query granted a ninth meal");
    check(w.snapshot()==before,"Full-House capacity inspection mutated actual Food or its incoming commitments");
    t::ticks(w,20);
    check(t::stock(w,home)==full&&t::stock(w,city.shop).departed==source,
        "Full House accepted unearned Food, lost stock or loaded a ninth portion before sole consumption");
    t::until(w,[&]{return t::stock(w,home).consumed[7]>full.consumed[7];},
        "Actual sole House event never consumed its real full Grade1 stock");
    check(sim::food_batch::volume(t::stock(w,home).amounts)<8,"Full House reopened without actual consumption");t::valid(w);
}
void competing_warehouses_reserve_two_actual_incoming_house_deliveries() {
    t::Fixture f(64,20);auto w=f.world();constexpr std::array<std::size_t,1> crops{0};const auto city=single_house_logistics_city(w,crops);
    const auto home=city.homes.front();
    for(const auto id:{city.market,city.mill,city.shop,city.warehouse2})t::operate(w,id,false);
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);
    t::until(w,[&]{return t::stock(w,city.warehouse1).received[0]>0;},"First competing Warehouse never earned its real Wheat arrival");
    t::operate(w,city.farm,false);t::operate(w,city.warehouse1,false);
    check(t::stock(w,city.warehouse1).amounts[0]==1,"First competing Warehouse needs its genuine first one-portion Farm arrival");
    t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Markets);t::operate(w,city.warehouse2,true);t::operate(w,city.farm,true);
    t::until(w,[&]{return t::stock(w,city.warehouse2).amounts[0]>=3;},"Second competing Warehouse never earned at least three physical Wheat portions");
    t::operate(w,city.farm,false);t::operate(w,city.warehouse2,false);
    check(t::stock(w,city.warehouse1).amounts[0]==1&&t::stock(w,city.warehouse2).amounts[0]>=3&&
        !sim::food_batch::volume(t::stock(w,home).amounts)&&w.household_population(home)>0,
        "Competing control lacks both paid physical stocks and the same empty occupied House");
    t::warehouse_route(w,city.warehouse1,sim::WarehouseFoodRouteMode::Houses);
    t::warehouse_route(w,city.warehouse2,sim::WarehouseFoodRouteMode::Houses);t::operate(w,city.warehouse1,true);
    const auto first=t::channel(w,city.warehouse1),second=t::channel(w,city.warehouse2);
    t::until(w,[&]{const auto& c=w.courier(first);return c.phase==sim::CourierPhase::ToWarehouse&&c.edge_progress>0&&
        c.path_vertex+2<c.path.size()&&w.object_at(c.path[c.path_vertex+1])==sim::Object::Road;},
        "First competing physical House courier never began its real access-road edge");
    const auto begun=w.courier(first);const auto first_load=t::trip(w,first);
    check(first_load.target==home&&first_load.loaded[0]==1,"First competing courier changed its actual target or one physical portion");
    t::refused(w,{sim::CommandType::RemoveRoad,begun.path[begun.path_vertex+1]},
        "Paid removal erased the next Road cell of an actual begun loaded Food edge");
    const auto other_route=w.find_building_route(city.warehouse2,home);check(other_route.has_value(),"Second Warehouse lacks its independent paid House route");
    std::optional<sim::Cell> cut;
    for(std::size_t i=begun.path_vertex+2;i+1<begun.path.size();++i) {
        const auto cell=begun.path[i];
        if(std::find(other_route->begin(),other_route->end(),cell)!=other_route->end()||!w.validate({sim::CommandType::RemoveRoad,cell}).accepted)continue;
        auto probe=w;
        if(probe.execute({sim::CommandType::RemoveRoad,cell}).accepted&&!probe.find_building_route(city.warehouse1,home)&&
            probe.find_building_route(city.warehouse2,home)){cut=cell;break;}
    }
    check(cut.has_value(),"Competing paid routes lack an exclusively removable future first-Warehouse road");
    t::f::buy(w,{sim::CommandType::RemoveRoad,*cut});
    t::until(w,[&]{return w.courier(first).route_pending&&!w.courier(first).edge_progress;},
        "First incoming Food never reached its actual disconnected route boundary");
    const auto current=w.courier(first).path.at(w.courier(first).path_vertex);
    check(w.object_at(current)==sim::Object::Road&&t::cargo(t::trip(w,first))==1,"Blocked incoming Food lost its current paid Road or actual cargo");
    t::refused(w,{sim::CommandType::RemoveRoad,current},"Paid removal erased an actual loaded courier's current Road cell");
    t::operate(w,city.warehouse2,true);
    t::until(w,[&]{return w.courier(second).phase==sim::CourierPhase::ToWarehouse&&t::trip(w,second).target==home&&t::cargo(t::trip(w,second))>0;},
        "Second staffed Warehouse never reserved its remaining raw House room alongside the blocked real incoming portion");
    const auto second_load=t::trip(w,second);const auto received=t::stock(w,home).received[0];
    int live=0,incoming=0;
    for(const auto& trip:w.processed_food_state()->trips)if(trip.target==home&&trip.phase==sim::OriginalGoodsTransferPhase::Loaded&&t::cargo(trip)>0){++live;incoming+=t::cargo(trip);}
    const auto status=w.advanced_food_logistics_status(home);
    check(live>=2&&first_load.source!=second_load.source&&second_load.loaded[0]==3&&incoming==4&&status.incoming==4&&
        sim::food_batch::volume(status.amounts)+status.incoming<=8&&status.amounts[0]+status.incoming_amounts[0]==4,
        "Competing actual Warehouse commitments duplicated raw room or failed the shared House8/raw4 reservation bounds");
    auto restored=f.restore(w.snapshot());t::f::buy(w,{sim::CommandType::PlaceRoad,*cut});t::f::buy(restored,{sim::CommandType::PlaceRoad,*cut});
    for(int n=0;n<1000&&(t::trip(w,first).delivered[0]!=1||t::trip(w,second).delivered[0]!=3);++n) {
        w.tick();restored.tick();check(w.snapshot()==restored.snapshot(),"Two real incoming deliveries diverged after saved repair");
        const auto room=w.advanced_food_logistics_status(home);
        check(room.amounts[0]+room.incoming_amounts[0]<=4&&sim::food_batch::volume(room.amounts)+room.incoming<=8,
            "Concurrent physical arrivals overbooked actual raw or whole House capacity");
    }
    check(t::trip(w,first).delivered==first_load.loaded&&t::trip(w,second).delivered==second_load.loaded&&
        t::stock(w,home).received[0]==received+4,"Repaired competing arrivals failed exact one-time independent debit/credit");
    t::operate(w,city.warehouse1,false);t::operate(w,city.warehouse2,false);const auto consumed=t::stock(w,home).consumed[0];
    t::until(w,[&]{return t::stock(w,home).consumed[0]>consumed;},"Actually accepted competing Warehouse Food never reached sole House consumption");t::valid(w);
}
void rejected_begun_shop_market_meals_return_once_then_reach_consumption() {
    t::Fixture f(64);auto w=f.world();constexpr std::array<std::size_t,1> crops{0};const auto city=single_house_logistics_city(w,crops);
    for(const auto id:{city.market,city.shop,city.warehouse1,city.warehouse2})t::operate(w,id,false);
    t::f::buy(w,sim::set_mill_recipe(city.mill,1));t::shop_route(w,city.shop,sim::ShopMealRouteMode::ParentMarket);
    try {
        t::until(w,[&]{return t::stock(w,city.mill).amounts[7]>=6;},"Rejected new meal-route control lacks actual completed Grade1 buffers");
    } catch(const std::exception& error) {
        std::ostringstream details;const auto& recipe=t::mill(w,city.mill);const auto status=w.food_processing_status(city.mill);
        details<<error.what()<<" requested="<<unsigned(recipe.requested_grade)<<" started="<<recipe.started<<" completed="<<recipe.completed
            <<" work="<<recipe.productive_ticks<<" active="<<bool(recipe.active)<<" active_work="<<(recipe.active?recipe.active->work:0)
            <<" blocker="<<status.blocker;
        for(const auto id:{city.farm,city.mill}) {
            details<<" owner="<<static_cast<unsigned>(id)<<" staff="<<w.workers_assigned(id)<<" stock=[";
            for(const auto amount:t::stock(w,id).amounts)details<<amount<<',';
            details<<"]";
        }
        for(const auto& field:w.processed_food_state()->fields)details<<" field="<<static_cast<unsigned>(field.field_id)
            <<" crop="<<unsigned(field.crop)<<" harvested="<<field.harvested;
        for(const auto& field:w.multi_field_agriculture_state()->fields)details<<" field_work="<<static_cast<unsigned>(field.field_id)<<':'<<field.productive_ticks;
        for(const auto& field:w.physical_food_growers_state()->fields)details<<" field_returned="<<static_cast<unsigned>(field.field_id)<<':'<<field.returned;
        throw std::runtime_error(details.str());
    }
    t::operate(w,city.farm,false);t::operate(w,city.market,true);t::operate(w,city.shop,true);
    const auto actor=t::channel(w,city.shop,sim::CourierRole::OriginalMealsToHouse);
    t::until(w,[&]{const auto& c=w.courier(actor);return c.phase==sim::CourierPhase::ToWarehouse&&c.edge_progress>0&&
        t::trip(w,actor).target==city.market&&t::trip(w,actor).loaded[7]>0;},"Real graded Shop→boundMarket cargo never began its actual edge");
    t::operate(w,city.mill,false);const auto begun=w.courier(actor);const auto load=t::trip(w,actor);
    const auto source=t::stock(w,city.shop),target=t::stock(w,city.market);
    t::operate(w,city.market,false);
    check(w.courier(actor).phase==sim::CourierPhase::ToWarehouse&&w.courier(actor).path==begun.path&&
        w.courier(actor).edge_progress==begun.edge_progress&&t::trip(w,actor)==load,
        "Paused loaded destination rewound, redirected or instantly settled a genuine new graded meal edge");
    auto restored=f.restore(w.snapshot());
    for(int n=0;n<1000&&t::trip(w,actor).phase!=sim::OriginalGoodsTransferPhase::Returned;++n) {
        w.tick();restored.tick();check(w.snapshot()==restored.snapshot(),"Actually rejected graded Shop→Market return diverged on exact restore");
    }
    const auto returned=t::trip(w,actor);
    check(returned.phase==sim::OriginalGoodsTransferPhase::Returned&&returned.returned==load.loaded&&
        returned.delivered==sim::ProcessedFoodAmounts{}&&t::stock(w,city.market).received==target.received&&
        t::stock(w,city.shop).amounts[7]==source.amounts[7]+load.loaded[7]&&
        t::stock(w,city.shop).returned[7]==source.returned[7]+static_cast<std::uint64_t>(load.loaded[7]),
        "Rejected Market cargo lost its actual grade, credited the paused target or failed exact one-time source return");
    const auto settled=t::stock(w,city.shop);t::ticks(w,20);
    check(t::stock(w,city.shop)==settled&&t::stock(w,city.market).received==target.received,
        "Settled rejected meal cargo credited twice or escaped through its paused destination");
    t::operate(w,city.market,true);
    t::until(w,[&]{return t::house_consumed(w,7)>0;},"Actually reopened Market never delivered its retained returned Grade1 meals to sole House consumption");
    check(t::market_history(w,city.market).first_meals[0]&&t::market_history(w,city.market).first_meals[0]->source==city.shop&&
        t::stock(w,city.homes.front()).quality_witness&&
        w.courier(t::stock(w,city.homes.front()).quality_witness->transfer.courier_id).owner==city.market,
        "Recovered graded consumption bypassed its real Shop→Market→House provenance");t::valid(w);
}
} // namespace
int main(int argc,char** argv){try {
    struct Scenario{std::string_view name;void(*action)();};
    const std::array<Scenario,41> scenarios{{
        {"policy-boundaries",policy_boundaries_and_historical_exactness},
        {"raw-relay-wheat",[]{raw_chain(0,true);}},{"raw-relay-millet",[]{raw_chain(1,true);}},{"raw-relay-rice",[]{raw_chain(2,true);}},
        {"raw-relay-cabbage",[]{raw_chain(3,true);}},{"raw-relay-beancurd",[]{raw_chain(4,true);}},{"raw-relay-fish",[]{raw_chain(5,true);}},{"raw-relay-meat",[]{raw_chain(6,true);}},
        {"raw-direct-wheat",[]{raw_chain(0,false);}},{"raw-direct-millet",[]{raw_chain(1,false);}},{"raw-direct-rice",[]{raw_chain(2,false);}},
        {"raw-direct-cabbage",[]{raw_chain(3,false);}},{"raw-direct-beancurd",[]{raw_chain(4,false);}},{"raw-direct-fish",[]{raw_chain(5,false);}},{"raw-direct-meat",[]{raw_chain(6,false);}},
        {"meal-market-grade1",[]{meal_chain(1);}},{"meal-market-grade2",[]{meal_chain(2);}},{"meal-market-grade3",[]{meal_chain(3);}},
        {"meal-market-grade4",[]{meal_chain(4);}},{"meal-market-grade5",[]{meal_chain(5);}},
        {"direct-shop-preserved",[]{meal_chain(3,true);}},
        {"direct-shop-grade1",[]{meal_chain(1,true);}}, {"direct-shop-grade2",[]{meal_chain(2,true);}},
        {"direct-shop-grade4",[]{meal_chain(4,true);}}, {"direct-shop-grade5",[]{meal_chain(5,true);}},
        {"loaded-relay-policy-cut",loaded_relay_route_cut_and_future_policy},
        {"loaded-return",paused_loaded_source_returns_once},{"qualified-shortage",qualified_shortage_queries_do_not_grant_or_mutate},
        {"full-capacity-closed-target",full_market_warehouse_headroom_and_closed_target},{"natural-fire-staff",actual_fire_and_staff_gates},
        {"paired-20400",[]{meal_chain(5,false,true);}},
        {"meal-warehouse-grade1",[]{meal_warehouse_relay_to_house(1);}},{"meal-warehouse-grade2",[]{meal_warehouse_relay_to_house(2);}},
        {"meal-warehouse-grade3",[]{meal_warehouse_relay_to_house(3);}},{"meal-warehouse-grade4",[]{meal_warehouse_relay_to_house(4);}},
        {"meal-warehouse-grade5",[]{meal_warehouse_relay_to_house(5);}},
        {"full-warehouse32-relay",full_shared_warehouse_keeps_real_relay_return_room},
        {"staff-loss-warehouse-house",real_staff_loss_then_recovered_warehouse_house_delivery},
        {"full-house8",actual_full_house_eight_blocks_stocked_shop_until_consumption},
        {"simultaneous-warehouse-house",competing_warehouses_reserve_two_actual_incoming_house_deliveries},
        {"rejected-shop-market-meals",rejected_begun_shop_market_meals_return_once_then_reach_consumption}
    }};
    if(argc==2&&std::string_view(argv[1])=="--list"){for(const auto& s:scenarios)std::cout<<s.name<<'\n';return 0;}
    std::string_view selected;
    if(argc!=1){if(argc!=3||std::string_view(argv[1])!="--case"){std::cerr<<"Usage: "<<argv[0]<<" [--case NAME|--list]\n";return 2;}
        selected=argv[2];if(std::none_of(scenarios.begin(),scenarios.end(),[&](const auto& s){return s.name==selected;})){std::cerr<<"Unknown Advanced Food scenario: "<<selected<<'\n';return 2;}}
    for(const auto& s:scenarios){if(!selected.empty()&&s.name!=selected)continue;const auto start=std::chrono::steady_clock::now();std::cout<<"BEGIN "<<s.name<<std::endl;
        try{s.action();}catch(const std::exception& e){std::cout<<"FAIL "<<s.name<<" seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;throw std::runtime_error(std::string(s.name)+": "+e.what());}
        std::cout<<"PASS "<<s.name<<" seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;}
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
