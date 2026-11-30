// Supplied-source paid QA. The planner emits ordinary player commands;
// World alone owns admission, funds, immigration, navigation and inventories.
#include "../tests/LuxuryProgressionFixture.h"
#include "../tests/OriginalLongplayFixture.h"
#include "../tests/CheckpointRecoveryProof.h"
#include "../tests/SaltSpicesMealsFixture.h"
#include "FoodNativePlaytest.h"
#include <deque>
#include <map>
#include <set>

namespace l=oe_luxury_progression;
namespace p=oe_food_playtest;
namespace t=oe_salt_spices_meals_fixture;
namespace {
using Id=sim::BuildingId;using C=sim::CommandType;
constexpr const char* usage="openemperor-salt-spices-meals-acceptance --data ABS --output FRESH_.local/agri-mac16/SUBDIR [--map Cities/Chengdu.map] [--replay PRIOR_RUN_DIR]";
struct Input {
    fs::path path;std::string bytes;fs::perms mode;fs::file_time_type modified;
    explicit Input(fs::path value):path(std::move(value)) {
        l::no_symlinks(path);l::check(fs::is_regular_file(path)&&fs::file_size(path)<=64U*1024U*1024U,"Require bounded regular supplied input");
        bytes=l::q::f::read_text(path);mode=fs::status(path).permissions();modified=fs::last_write_time(path);
    }
    void unchanged()const {l::check(l::q::f::read_text(path)==bytes&&fs::status(path).permissions()==mode&&fs::last_write_time(path)==modified,"Read-only source/replay input changed");}
};
struct Options {fs::path data,output,map="Cities/Chengdu.map",replay;};
Options options(int argc,char** argv) {
    std::map<std::string,std::string> values;
    for(int n=1;n<argc;n+=2){l::check(n+1<argc,usage);const std::string key=argv[n];
        l::check(key=="--data"||key=="--output"||key=="--map"||key=="--replay",usage);l::check(values.emplace(key,argv[n+1]).second,"Duplicate argument");}
    l::check(values.contains("--data")&&values.contains("--output"),usage);Options o;l::no_symlinks(values.at("--data"));o.data=fs::canonical(values.at("--data"));
    if(values.contains("--map"))o.map=values.at("--map");
    l::check(!o.map.is_absolute()&&o.map==o.map.lexically_normal()&&o.map.parent_path()=="Cities"&&o.map.extension()==".map","Require supplied relative Cities/name.map");
    if(values.contains("--replay")){l::no_symlinks(values.at("--replay"));o.replay=fs::canonical(values.at("--replay"));}
    o.output=p::output_root(values.at("--output"),o.data,".local/agri-mac16");return o;
}
struct Context {
    l::q::Context map;std::shared_ptr<const orig::OriginalRulesModel> model;
    std::shared_ptr<const sim::OriginalTerrainFacts> terrain;std::shared_ptr<const sim::LandTradeBoundaryFacts> boundary;
    Context(const fs::path& data,const fs::path& selected):map(oe_longplay_fixture::real_map_context(data,selected)),
        model(l::save::prepare_salt_spices_meals_rules_model(data)),terrain(l::save::prepare_playable_hunting_terrain_facts(data,selected)),
        boundary(l::save::prepare_land_trade_boundary_facts(data,selected)) {}
    sim::World create()const{return sim::World::create_salt_spices_meals(map.policy,model,terrain,boundary);}
    auto document(const sim::World& w)const{return l::save::make_document(map.data,map.map_relative,map.mask,w);}
    sim::World restore(const l::save::SaveDocument& d)const {
        l::check(d.source_schema_version==56&&d.world.rule_version==40,"Require exact Rule40/schema56");
        return l::save::restore_salt_spices_meals(d,map.data,map.mask,map.policy,model,terrain,boundary);
    }
};
Json encode(const sim::Command& c) {return {{"type",static_cast<unsigned>(c.type)},{"cell",{c.cell.x,c.cell.y}},
    {"owner",static_cast<unsigned>(c.building_id)},{"gateway",static_cast<unsigned>(c.trade_gateway)},
    {"grade",c.recipe_grade},{"operating",c.operating_enabled}};}
sim::Command decode(const Json& j) {
    sim::Command c{static_cast<C>(j.at("type").get<unsigned>()),{j.at("cell")[0].get<int>(),j.at("cell")[1].get<int>()}};
    c.building_id=static_cast<Id>(j.at("owner").get<unsigned>());c.trade_gateway=static_cast<Id>(j.at("gateway").get<unsigned>());
    c.recipe_grade=j.at("grade").get<std::uint8_t>();c.operating_enabled=j.at("operating").get<bool>();return c;
}
void execute(sim::World& w,sim::Command c,Json& commands,const char* why) {
    const auto funds=w.treasury();const auto sequence=w.command_sequence();const auto result=w.execute(c);
    l::check(result.accepted&&result.changed,std::string(why)+": "+result.reason);
    commands.push_back({{"tick",w.ticks()},{"command",encode(c)},{"funds_before",funds},{"funds_after",w.treasury()},
        {"sequence_before",sequence},{"sequence_after",w.command_sequence()},{"reason",why}});
}
bool road(const sim::World& w,sim::Cell c){return w.in_bounds(c)&&l::base::initial_road(w,c);}
bool fields_reachable(const sim::World& w) {
    for(const auto& farm:w.physical_food_growers_state()->farms) {
        const auto& courier=w.courier(farm.courier_id);
        for(const auto& field:w.agriculture_fields())if(field.farm_id==farm.farm_id) {
            const auto route=std::find_if(courier.dynamic_target_routes.begin(),courier.dynamic_target_routes.end(),
                [&](const auto& r){return r.first==field.field_id;});
            if(route==courier.dynamic_target_routes.end()||!route->second||route->second->size()<2)return false;
        }
    }return true;
}
// QA construction search only. It never supplies a route to a live actor;
// every selected tile is paid and World subsequently computes the real route.
bool connect(sim::World& w,p::Plan& paid,Id owner) {
    if(w.find_building_route(owner,paid.market))return true;
    const auto index=[&](sim::Cell c){return std::size_t(c.y)*std::size_t(w.width())+std::size_t(c.x);};
    std::vector<int> previous(std::size_t(w.width()*w.height()),-2);std::deque<sim::Cell> queue;
    for(const auto c:paid.roads)if(road(w,c)&&previous[index(c)]==-2){previous[index(c)]=-1;queue.push_back(c);}
    std::set<std::pair<int,int>> goals;
    for(const auto c:w.building_cells(owner))for(const auto d:std::array<sim::Cell,4>{{{1,0},{0,1},{-1,0},{0,-1}}}) {
        const sim::Cell n{c.x+d.x,c.y+d.y};if(w.in_bounds(n)&&(road(w,n)||w.validate({C::PlaceRoad,n}).accepted))goals.emplace(n.x,n.y);
    }
    std::optional<sim::Cell> found;
    while(!queue.empty()&&!found) {
        const auto c=queue.front();queue.pop_front();if(goals.contains({c.x,c.y})){found=c;break;}
        for(const auto d:std::array<sim::Cell,4>{{{1,0},{0,1},{-1,0},{0,-1}}}) {
            const sim::Cell n{c.x+d.x,c.y+d.y};if(!w.in_bounds(n)||previous[index(n)]!=-2)continue;
            if(!road(w,n)&&!w.validate({C::PlaceRoad,n}).accepted)continue;
            if(w.transport_edge_blocker(c,n)!=sim::BuildBlocker::None)continue;
            previous[index(n)]=static_cast<int>(index(c));queue.push_back(n);
        }
    }
    if(!found)return false;std::vector<sim::Cell> path;auto c=*found;
    while(previous[index(c)]!=-1) {path.push_back(c);const auto parent=previous[index(c)];c={parent%w.width(),parent/w.width()};}
    if(path.size()>300)return false;std::reverse(path.begin(),path.end());
    auto candidate=w;auto next=paid;for(const auto cell:path)if(!road(candidate,cell)&&!p::buy(candidate,next,{C::PlaceRoad,cell}))return false;
    if(!candidate.find_building_route(owner,next.market)||!fields_reachable(candidate))return false;w=std::move(candidate);paid=std::move(next);return true;
}
bool outside_fields(const sim::World& w,const p::Plan& paid,sim::Object kind,sim::Cell c) {
    const auto farm=w.building(paid.farm).cell;
    for(const auto at:sim::building_footprint_cells(w.profile(),w.rule_version(),kind,c))
        if(at.x>=farm.x-3&&at.x<=farm.x+5&&at.y>=farm.y-3&&at.y<=farm.y+5)return false;
    return true;
}
Id body(sim::World& w,p::Plan& paid,C type) {
    const auto kind=*sim::placed_object(type);std::vector<sim::Cell> cells;
    for(const auto r:paid.roads)for(int y=-7;y<=7;++y)for(int x=-7;x<=7;++x)if(w.in_bounds({r.x+x,r.y+y}))cells.push_back({r.x+x,r.y+y});
    std::sort(cells.begin(),cells.end(),[](auto a,auto b){return a.y!=b.y?a.y<b.y:a.x<b.x;});cells.erase(std::unique(cells.begin(),cells.end()),cells.end());
    const auto distance=[&](sim::Cell c){int best=10000;for(const auto r:paid.roads)best=std::min(best,p::distance(c,r));return best;};
    std::stable_sort(cells.begin(),cells.end(),[&](auto a,auto b){return distance(a)<distance(b);});unsigned attempts=0;
    for(const auto c:cells)if(outside_fields(w,paid,kind,c)&&w.validate({type,c}).accepted) {
        if(++attempts>80)break;auto candidate=w;auto next=paid;if(!p::buy(candidate,next,{type,c}))continue;const auto id=*candidate.building_owner_at(c);
        if(connect(candidate,next,id)){w=std::move(candidate);paid=std::move(next);return id;}
    }
    throw std::runtime_error("Finite source-bound paid body search failed command="+std::to_string(static_cast<unsigned>(type)));
}
struct Scene {p::Plan paid;Id mill{},shop{},mine{},gateway{},fourth_field{};};
Scene plan(const Context& context,const sim::World& base) {
    auto layout=p::city_blueprints().front();std::vector<sim::Cell> origins;
    std::string last_refusal="No complete initial paid blueprint";
    if(context.map.map_relative=="Cities/Chengdu.map")origins.push_back({107,134});else origins=p::clear_origins(base,layout);
    if(origins.size()>48)origins.resize(48);
    for(const auto origin:origins) {
        auto w=base;Scene s;if(!p::city(w,s.paid,layout,origin))continue;
        try {
            const auto farm=w.building(s.paid.farm).cell;
            for(const auto type:{C::PlaceOriginalWheatField,C::PlaceOriginalRiceField,C::PlaceOriginalCabbageField}) {
                bool placed=false;for(int y=farm.y-3;y<=farm.y+5&&!placed;++y)for(int x=farm.x-3;x<=farm.x+5&&!placed;++x) {
                    sim::Command c{type,{x,y}};c.building_id=s.paid.farm;if(!w.validate(c).accepted)continue;
                    if(p::buy(w,s.paid,c)){placed=true;if(type==C::PlaceOriginalCabbageField)s.fourth_field=*w.building_owner_at(c.cell);}
                }
                l::check(placed,"Paid distinct raw field not admitted");
            }
            s.shop=body(w,s.paid,C::PlaceOriginalFoodShop);s.mill=body(w,s.paid,C::PlaceOriginalMill);s.mine=body(w,s.paid,C::PlaceOriginalSaltMine);
            while(s.paid.homes.size()<12){const auto home=body(w,s.paid,C::PlaceHousehold);s.paid.homes.push_back(home);}
            std::vector<sim::Cell> gateways;
            for(int y=0;y<w.height();++y)for(int x=0;x<w.width();++x)if(context.boundary->boundary_footprint({x,y},2,2)&&w.validate({C::PlaceWarehouse,{x,y}}).accepted)gateways.push_back({x,y});
            std::stable_sort(gateways.begin(),gateways.end(),[&](auto a,auto b){return p::distance(a,w.building(s.mill).cell)<p::distance(b,w.building(s.mill).cell);});
            bool bound=false;unsigned attempts=0;
            for(const auto c:gateways) {
                if(++attempts>64)break;auto candidate=w;auto next=s.paid;if(!p::buy(candidate,next,{C::PlaceWarehouse,c}))continue;
                const auto gateway=*candidate.building_owner_at(c);if(!connect(candidate,next,gateway))continue;
                if(!p::buy(candidate,next,sim::configure_supplement_import(s.mill,gateway)))continue;
                w=std::move(candidate);s.paid=std::move(next);s.gateway=gateway;bound=true;break;
            }
            l::check(bound,"No complete source-bound paid boundary gateway with a real road route");
            l::check(p::buy(w,s.paid,sim::set_mill_recipe(s.mill,5)),"Paid Grade5 selection refused");
            l::check(p::buy(w,s.paid,sim::set_building_operation(s.mine,false)),"Initial paid Mine pause refused");
            l::check(fields_reachable(w),"Paid Fields lack actual prepared physical Grower routes");t::valid(w);return s;
        }catch(const std::exception& e){last_refusal=e.what();continue;}
    }throw std::runtime_error("Sparse source-bound paid Grade5 city planner found no complete admitted city: "+last_refusal);
}
Json encode(const Scene& s) {
    Json commands=Json::array();for(const auto& c:s.paid.commands)commands.push_back(encode(c));
    return {{"format","openemperor-salt-spices-paid-plan-v1"},{"commands",commands},{"mill",static_cast<unsigned>(s.mill)},
        {"shop",static_cast<unsigned>(s.shop)},{"mine",static_cast<unsigned>(s.mine)},{"gateway",static_cast<unsigned>(s.gateway)},
        {"fourth_field",static_cast<unsigned>(s.fourth_field)}};
}
Scene decode_scene(const Json& j) {
    l::check(j.at("format")=="openemperor-salt-spices-paid-plan-v1"&&j.at("commands").size()<=2048,"Invalid bounded paid replay plan");Scene s;
    for(const auto& c:j.at("commands"))s.paid.commands.push_back(decode(c));
    s.mill=static_cast<Id>(j.at("mill").get<unsigned>());s.shop=static_cast<Id>(j.at("shop").get<unsigned>());
    s.mine=static_cast<Id>(j.at("mine").get<unsigned>());s.gateway=static_cast<Id>(j.at("gateway").get<unsigned>());s.fourth_field=static_cast<Id>(j.at("fourth_field").get<unsigned>());return s;
}
} // namespace
int main(int argc,char** argv) {
    fs::path output;
    try {
        if(argc==2&&std::string_view(argv[1])=="--help"){std::cout<<usage<<'\n';return 0;}
        const auto o=options(argc,argv);output=o.output;Input model(o.data/"Model/EmperorBuildingModels.txt"),source(o.data/o.map);Context context(o.data,o.map);
        auto w=context.create();Scene city;std::optional<Input> prior;
        if(o.replay.empty())city=plan(context,w);else {prior.emplace(o.replay/"plan.json");city=decode_scene(Json::parse(prior->bytes));}
        l::write(output/"plan.json",encode(city));Json commands=Json::array(),checkpoints=Json::array();
        for(const auto& c:city.paid.commands)execute(w,c,commands,"paid-city-setup");
        l::check(w.total_population()==0&&w.ticks()==0&&t::channels(w)<58&&w.buildings().size()<82,"Sparse city granted initial residents/work or consumed full lifetime limits");
        oe_checkpoint_recovery::Proof recovery(output,context.map.data);
        const auto capture=[&](const char* label) {
            t::valid(w);const auto manual=output/(std::string(label)+".save.json");l::save::write_save(manual,context.document(w),context.map.data,context.map.mask);
            const auto document=l::save::read_save(manual);auto restored=context.restore(document);l::check(restored.snapshot()==w.snapshot(),"Source-bound schema56 checkpoint restore differs");
            const auto roundtrip=output/(std::string(label)+".roundtrip.json");l::save::write_save(roundtrip,context.document(restored),context.map.data,context.map.mask);
            l::check(l::q::f::read_text(manual)==l::q::f::read_text(roundtrip),"Canonical schema56 checkpoint bytes differ");
            recovery.capture(label,document,context.map.mask,w,manual,[&](const auto& d){return context.restore(d);});
            if(!o.replay.empty()){Input previous(o.replay/manual.filename());l::check(previous.bytes==l::q::f::read_text(manual),"Independent process canonical checkpoint differs");previous.unchanged();}
            checkpoints.push_back({{"label",label},{"tick",w.ticks()},{"file",manual.filename().string()},{"canonical_roundtrip_exact",true},
                {"recovery_exact",true},{"separate_process_exact",!o.replay.empty()}});
        };
        capture("paid-empty");std::set<std::string> events;bool switched=false,a_consumed_before_b=false,b_consumed=false;
        std::optional<std::uint64_t> accepted_tick;
        std::optional<sim::World> paired;
        for(unsigned elapsed=0;elapsed<50000;++elapsed) {
            const auto& s=*w.salt_spices_meals_state();const bool idle=s.orders.empty()||s.orders.back().completed_tick.has_value();
            if(!accepted_tick&&idle&&s.orders.size()<sim::supplement_order_limit&&t::supplements(w,city.mill).amounts[1]==0&&w.validate(sim::import_spices(city.mill)).accepted) {
                execute(w,sim::import_spices(city.mill),commands,"paid-finite-Spices-order");if(events.insert("prepaid-outbound").second)capture("prepaid-outbound");
            }
            w.tick();if(paired){paired->tick();l::check(paired->snapshot()==w.snapshot(),"12k exact restored paid city continuation diverged");}
            const auto m=t::mill(w,city.mill);const auto& state=*w.salt_spices_meals_state();
            const auto event=[&](const char* name,bool condition){if(condition&&events.insert(name).second)capture(name);};
            event("loaded-caravan",!state.orders.empty()&&state.orders.back().boundary_tick&&!state.orders.back().completed_tick);
            event("active-grade5",m.active&&m.active->grade==5);
            event("four-bases-Spices",m.grade5.first_completions[0].has_value());
            if(m.grade5.first_completions[0]&&!m.grade5.first_completions[1]&&t::consumed5(w)>0&&!switched) {
                a_consumed_before_b=true;
                execute(w,sim::set_building_operation(city.fourth_field,false),commands,"pause-fourth-crop-to-earn-three-base-alternative");switched=true;
                execute(w,sim::set_building_operation(city.mine,true),commands,"resume-paid-Salt-Mine-for-second-alternative");
            }
            event("three-bases-Salt-Spices",m.grade5.first_completions[1].has_value());
            const auto& supplement=t::supplements(w,city.mill);
            const auto active_b=m.active&&m.active->grade==5&&m.active->supplements[0];
            const auto completed_b=supplement.recipe_consumed[0]-static_cast<std::uint64_t>(active_b);
            const auto completed_a=m.grade5.completed-completed_b;
            // All A output is a conservative upper bound. Consumption beyond
            // it proves at least one B meal reached the actual sole House sink.
            b_consumed|=m.grade5.first_completions[1]&&t::consumed5(w)>5*completed_a;
            bool mill_cargo=false,shop_cargo=false;for(const auto& trip:w.processed_food_state()->trips)if(trip.loaded[11]>trip.delivered[11]+trip.returned[11]) {
                mill_cargo|=trip.source==city.mill;shop_cargo|=trip.source==city.shop;
            }
            event("loaded-mill-shop",mill_cargo);event("loaded-shop-house",shop_cargo);
            event("actual-consumption",t::consumed5(w)>0&&t::consumption_witness5(w));
            if(!accepted_tick&&a_consumed_before_b&&b_consumed&&events.contains("three-bases-Salt-Spices")&&events.contains("four-bases-Spices")&&events.contains("actual-consumption")&&
                events.contains("loaded-mill-shop")&&events.contains("loaded-shop-house")) {
                accepted_tick=w.ticks();capture("both-recipes-consumed");
                paired=context.restore(l::save::read_save(output/"both-recipes-consumed.save.json"));
            }
            if(accepted_tick&&w.ticks()>=*accepted_tick+12000){capture("continued-12000");break;}
            if(w.ticks()%503==0){t::valid(w);if(paired)*paired=sim::World::restore_salt_spices_meals(
                paired->snapshot(),context.map.policy,context.model,context.terrain,context.boundary);}
        }
        l::check(accepted_tick&&w.ticks()>=*accepted_tick+12000,"Paid actual-source city failed both recipes, consumption or12k continuation");
        const auto& mill=t::mill(w,city.mill);l::check(mill.grade5.first_completions[0]&&mill.grade5.first_completions[1]&&t::consumed5(w)>0,"Positive actual evidence incomplete");
        t::valid(w);model.unchanged();source.unchanged();if(prior)prior->unchanged();
        l::write(output/"commands.json",commands);
        l::write(output/"report.json",{{"format","openemperor-salt-spices-meals-acceptance-v1"},{"status","PASS"},{"rule",40},{"policy",3},{"schema",56},
            {"contract",sim::salt_spices_meals_contract},{"contract_revision",1},{"map",o.map.generic_string()},
            {"both_grade5_alternatives",true},{"actual_grade5_house_consumption",t::consumed5(w)},
            {"four_base_meal_consumed_before_first_salted_completion",a_consumed_before_b},
            {"salted_meal_consumed_beyond_all_four_base_output",b_consumed},
            {"continuation_ticks",12000},{"final_tick",w.ticks()},{"paid_initial_commands",city.paid.commands.size()},
            {"retained_bodies",w.buildings().size()},{"retained_channels",t::channels(w)},
            {"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_funds_or_population_injection",false},
            {"checkpoints",checkpoints},{"recovery",recovery.report()},
            {"claim_scope","Sparse supplied-source paid city; both Grade5 alternatives, physical imports/transports, actual House consumption and12k exact restored continuation."},
            {"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"}});
        std::cout<<"PASS: actual-source paid Salt/Spices, both Grade5 recipes, House consumption and12k exact continuation\n";return 0;
    }catch(const std::exception& e){if(!output.empty())try{l::write(output/"report.json",{{"status","FAIL"},{"reason",e.what()}});}catch(...){}
        std::cerr<<"Salt/Spices acceptance FAIL: "<<e.what()<<'\n';return 1;}
}
