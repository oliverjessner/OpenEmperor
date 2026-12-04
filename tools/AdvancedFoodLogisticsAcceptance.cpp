// Supplied-source paid QA. The planner emits ordinary player commands;
// World alone owns admission, funds, immigration, navigation and inventories.
#include "../tests/LuxuryProgressionFixture.h"
#include "../tests/OriginalLongplayFixture.h"
#include "../tests/CheckpointRecoveryProof.h"
#include "../tests/AdvancedFoodLogisticsFixture.h"
#include "../tests/HempReconfigurationFixture.h"
#include "FoodNativePlaytest.h"
#include "simulation/original/IrrigationRules.h"
#include "simulation/OriginalEconomyStarter.h"
#include "simulation/CityStartGuidance.h"
#include <deque>
#include <map>
#include <set>
#include <openssl/evp.h>

namespace l=oe_luxury_progression;
namespace p=oe_food_playtest;
// Private QA generation selection. Existing41 helpers and their validations
// remain exact; only the separately selected fresh42 plan uses its own guard.
namespace oe_mixed_food_qa {
using namespace oe_advanced_food_logistics_fixture;
inline void valid(const openemperor::simulation::World& world) {
    if(world.hemp_reconfiguration_enabled())oe_hemp_reconfiguration_fixture::valid(world);
    else oe_advanced_food_logistics_fixture::valid(world);
}
}
namespace t=oe_mixed_food_qa;
namespace {
using Id=sim::BuildingId;using C=sim::CommandType;
constexpr const char* usage="openemperor-advanced-food-logistics-acceptance --data ABS --output FRESH_.local/agri-mac17/SUBDIR [--map Cities/Chengdu.map] [--replay PRIOR_RUN_DIR] [--shore-proof | --actor-proof ABS_EXACT41_57_INPUT_SAVE | --hemp-proof | --bootstrap-proof | --mixed42-proof]";
struct Input {
    fs::path path;std::string bytes;fs::perms mode;fs::file_time_type modified;
    explicit Input(fs::path value):path(std::move(value)) {
        l::no_symlinks(path);l::check(fs::is_regular_file(path)&&fs::file_size(path)<=64U*1024U*1024U,"Require bounded regular supplied input");
        bytes=l::q::f::read_text(path);mode=fs::status(path).permissions();modified=fs::last_write_time(path);
    }
    void unchanged()const {l::check(l::q::f::read_text(path)==bytes&&fs::status(path).permissions()==mode&&fs::last_write_time(path)==modified,"Read-only source/replay input changed");}
};
struct Options {fs::path data,output,map="Cities/Chengdu.map",replay;bool shore_proof=false;fs::path actor_proof;bool hemp_proof=false,bootstrap_proof=false,mixed42_proof=false;};
Options options(int argc,char** argv) {
    std::map<std::string,std::string> values;bool shore=false,hemp=false,bootstrap=false,mixed=false;
    for(int n=1;n<argc;++n){const std::string key=argv[n];
        if(key=="--shore-proof"){l::check(!shore,"Duplicate shore-proof flag");shore=true;continue;}
        if(key=="--hemp-proof"){l::check(!hemp,"Duplicate hemp-proof flag");hemp=true;continue;}
        if(key=="--bootstrap-proof"){l::check(!bootstrap,"Duplicate bootstrap-proof flag");bootstrap=true;continue;}
        if(key=="--mixed42-proof"){l::check(!mixed,"Duplicate mixed42-proof flag");mixed=true;continue;}
        l::check(n+1<argc&&(key=="--data"||key=="--output"||key=="--map"||key=="--replay"||key=="--actor-proof"),usage);
        l::check(values.emplace(key,argv[++n]).second,"Duplicate argument");}
    l::check(values.contains("--data")&&values.contains("--output"),usage);Options o;l::no_symlinks(values.at("--data"));o.data=fs::canonical(values.at("--data"));
    if(values.contains("--map"))o.map=values.at("--map");
    l::check(!o.map.is_absolute()&&o.map==o.map.lexically_normal()&&o.map.parent_path()=="Cities"&&o.map.extension()==".map","Require supplied relative Cities/name.map");
    if(values.contains("--replay")){l::no_symlinks(values.at("--replay"));o.replay=fs::canonical(values.at("--replay"));}
    if(values.contains("--actor-proof")) {
        l::check(!shore&&fs::path(values.at("--actor-proof")).is_absolute(),"Actor proof requires one explicit absolute save and excludes shore proof");
        l::no_symlinks(values.at("--actor-proof"));o.actor_proof=fs::canonical(values.at("--actor-proof"));
        l::check(!p::below(o.actor_proof,o.data)&&!p::below(o.data,o.actor_proof),"Actor proof input must be outside Original data");
    }
    l::check(!(hemp&&(shore||!o.actor_proof.empty())),"Hemp proof excludes shore/actor proof");
    l::check(!(bootstrap&&(hemp||shore||!o.actor_proof.empty())),"Bootstrap proof excludes Hemp/shore/actor proof");
    l::check(!(mixed&&(bootstrap||hemp||shore||!o.actor_proof.empty())),"Mixed42 proof excludes bootstrap/Hemp/shore/actor proof");
    o.output=p::output_root(values.at("--output"),o.data,".local/agri-mac17");o.shore_proof=shore;o.hemp_proof=hemp;o.bootstrap_proof=bootstrap;o.mixed42_proof=mixed;return o;
}
struct Context {
    l::q::Context map;std::shared_ptr<const orig::OriginalRulesModel> model;
    std::shared_ptr<const sim::OriginalTerrainFacts> terrain;std::shared_ptr<const sim::LandTradeBoundaryFacts> boundary;
    bool successor42=false;
    Context(const fs::path& data,const fs::path& selected,bool successor=false):map(oe_longplay_fixture::real_map_context(data,selected)),
        model(l::save::prepare_advanced_food_logistics_rules_model(data)),terrain(l::save::prepare_playable_hunting_terrain_facts(data,selected)),
        boundary(l::save::prepare_land_trade_boundary_facts(data,selected)),successor42(successor) {}
    sim::World create()const{return successor42?sim::World::create_hemp_reconfiguration(map.policy,model,terrain,boundary):
        sim::World::create_advanced_food_logistics(map.policy,model,terrain,boundary);}
    auto document(const sim::World& w)const{return l::save::make_document(map.data,map.map_relative,map.mask,w);}
    sim::World restore(const l::save::SaveDocument& d)const {
        if(successor42){l::check(d.source_schema_version==58&&d.world.rule_version==42,"Require exact explicit mixed42/schema58");
            return l::save::restore_hemp_reconfiguration(d,map.data,map.mask,map.policy,model,terrain,boundary);}
        l::check(d.source_schema_version==57&&d.world.rule_version==41,"Require exact Rule41/schema57");
        return l::save::restore_advanced_food_logistics(d,map.data,map.mask,map.policy,model,terrain,boundary);
    }
};
Json encode(const sim::Command& c) {return {{"type",static_cast<unsigned>(c.type)},{"cell",{c.cell.x,c.cell.y}},
    {"owner",static_cast<unsigned>(c.building_id)},{"gateway",static_cast<unsigned>(c.trade_gateway)},
    {"orientation",c.orientation},{"grade",c.recipe_grade},{"operating",c.operating_enabled},{"route",c.food_route_mode},{"route_target",static_cast<unsigned>(c.food_route_target)},{"priority",static_cast<unsigned>(c.workforce_priority)}};}
sim::Command decode(const Json& j) {
    sim::Command c{static_cast<C>(j.at("type").get<unsigned>()),{j.at("cell")[0].get<int>(),j.at("cell")[1].get<int>()}};
    c.building_id=static_cast<Id>(j.at("owner").get<unsigned>());c.trade_gateway=static_cast<Id>(j.at("gateway").get<unsigned>());
    c.orientation=j.at("orientation").get<std::uint8_t>();c.recipe_grade=j.at("grade").get<std::uint8_t>();c.operating_enabled=j.at("operating").get<bool>();c.food_route_mode=j.at("route").get<std::uint8_t>();c.food_route_target=static_cast<Id>(j.at("route_target").get<unsigned>());c.workforce_priority=static_cast<sim::WorkforcePriority>(j.at("priority").get<unsigned>());return c;
}
void execute(sim::World& w,sim::Command c,Json& commands,const char* why) {
    const auto funds=w.treasury();const auto sequence=w.command_sequence();const auto result=w.execute(c);
    l::check(result.accepted,std::string(why)+": "+result.reason);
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
struct Scene {p::Plan paid;Id mill{},shop{},mine{},gateway{},fourth_field{},warehouse1{},soy_farm{},third_farm{},quay{},tent{},hemp{},hemp_field{},pump{};std::vector<Id> fields,material_sources,material_plants,food_sources;};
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
Id leaf(sim::World& w,p::Plan& paid,C type,Id owner) {
    const auto origin=w.building(owner).cell;
    for(int y=origin.y-3;y<=origin.y+5;++y)for(int x=origin.x-3;x<=origin.x+5;++x) {
        sim::Command c{type,{x,y}};c.building_id=owner;
        if(!w.validate(c).accepted)continue;auto candidate=w;auto next=paid;
        if(!p::buy(candidate,next,c)||!fields_reachable(candidate))continue;
        const auto id=*candidate.building_owner_at(c.cell);w=std::move(candidate);paid=std::move(next);return id;
    }
    throw std::runtime_error("Paid source has no complete physically reachable child placement");
}
Id oriented_body(sim::World& w,p::Plan& paid,C type) {
    std::vector<sim::Command> candidates;
    for(int y=0;y<w.height();++y)for(int x=0;x<w.width();++x)for(std::uint8_t direction=0;direction<4;++direction) {
        sim::Command c{type,{x,y}};c.orientation=direction;if(w.validate(c).accepted)candidates.push_back(c);
    }
    std::stable_sort(candidates.begin(),candidates.end(),[&](const auto& a,const auto& b){return p::distance(a.cell,w.building(paid.farm).cell)<p::distance(b.cell,w.building(paid.farm).cell);});
    if(candidates.size()>80)candidates.resize(80);
    for(const auto c:candidates) {
        auto candidate=w;auto next=paid;
        if(!p::buy(candidate,next,c))continue;const auto id=*candidate.building_owner_at(c.cell);
        if(connect(candidate,next,id)){w=std::move(candidate);paid=std::move(next);return id;}
    }
    throw std::runtime_error("No bounded source-qualified oriented producer can join the paid road network");
}
void extend_plan(const Context& context,Scene& city) {
    auto w=context.create();for(const auto& c:city.paid.commands)l::check(w.execute(c).accepted,"Initial accepted paid recipe no longer replays");
    city.warehouse1=body(w,city.paid,C::PlaceWarehouse);
    city.soy_farm=body(w,city.paid,C::PlaceOriginalFoodFarm);city.fields.push_back(leaf(w,city.paid,C::PlaceOriginalSoybeanField,city.soy_farm));
    city.third_farm=body(w,city.paid,C::PlaceOriginalFoodFarm);
    city.fields.push_back(leaf(w,city.paid,C::PlaceOriginalMilletField,city.third_farm));city.fields.push_back(leaf(w,city.paid,C::PlaceOriginalRiceField,city.third_farm));
    city.quay=oriented_body(w,city.paid,C::PlaceOriginalFishingQuay);city.tent=body(w,city.paid,C::PlaceOriginalHuntersTent);
    city.hemp=body(w,city.paid,C::PlaceOriginalHempFarm);city.hemp_field=leaf(w,city.paid,C::PlaceOriginalHempField,city.hemp);
    for(const auto [source_kind,plant_kind]:std::array<std::pair<C,C>,3>{{
        {C::PlaceOriginalTeaCuringShed,C::PlaceOriginalTeaBush},{C::PlaceOriginalLacquerRefinery,C::PlaceOriginalLacquerTree},
        {C::PlaceOriginalSilkwormShed,C::PlaceOriginalMulberryTree}}}) {
        const auto id=body(w,city.paid,source_kind);city.material_sources.push_back(id);city.material_plants.push_back(leaf(w,city.paid,plant_kind,id));
    }
    city.pump=oriented_body(w,city.paid,C::PlaceIrrigationPump);
    city.food_sources={city.paid.farm,city.soy_farm,city.third_farm,city.quay,city.tent};
    for(const auto& row:w.agriculture_fields())if(std::find(city.fields.begin(),city.fields.end(),row.field_id)==city.fields.end())city.fields.push_back(row.field_id);
    const auto initial=[&](sim::Command c){l::check(p::buy(w,city.paid,c),"Ordinary paid initial logistics policy was refused");};
    initial(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.gateway));
    initial(sim::set_warehouse_food_route(city.gateway,sim::WarehouseFoodRouteMode::Markets));
    initial(sim::set_shop_meal_route(city.shop,sim::ShopMealRouteMode::ParentMarket));
    initial(sim::set_mill_recipe(city.mill,1));
    for(const auto id:{city.paid.market,city.mill,city.shop,city.gateway,city.soy_farm,city.third_farm,city.quay,city.tent,city.hemp,city.pump})initial(sim::set_building_operation(id,false));
    for(const auto id:city.material_sources)initial(sim::set_building_operation(id,false));
    initial(sim::set_building_operation(city.fourth_field,false));
    l::check(w.ticks()==0&&!w.total_population()&&w.buildings().size()<=82&&t::channels(w)<=58,"Paid mixed plan exceeded actual budget or granted work/people");t::valid(w);
}
Json ids(const std::vector<Id>& input){Json result=Json::array();for(const auto id:input)result.push_back(static_cast<unsigned>(id));return result;}
std::vector<Id> decode_ids(const Json& input){l::check(input.is_array()&&input.size()<=82,"Invalid bounded paid ID list");std::vector<Id> result;for(const auto& id:input)result.push_back(static_cast<Id>(id.get<unsigned>()));return result;}
Json encode(const Scene& s) {
    Json commands=Json::array();for(const auto& c:s.paid.commands)commands.push_back(encode(c));
    return {{"format","openemperor-advanced-food-paid-plan-v1"},{"commands",commands},
        {"mill",static_cast<unsigned>(s.mill)},{"shop",static_cast<unsigned>(s.shop)},{"mine",static_cast<unsigned>(s.mine)},
        {"gateway",static_cast<unsigned>(s.gateway)},{"warehouse1",static_cast<unsigned>(s.warehouse1)},
        {"farm",static_cast<unsigned>(s.paid.farm)},{"market",static_cast<unsigned>(s.paid.market)},
        {"soy_farm",static_cast<unsigned>(s.soy_farm)},{"third_farm",static_cast<unsigned>(s.third_farm)},
        {"quay",static_cast<unsigned>(s.quay)},{"tent",static_cast<unsigned>(s.tent)},
        {"hemp",static_cast<unsigned>(s.hemp)},{"hemp_field",static_cast<unsigned>(s.hemp_field)},{"pump",static_cast<unsigned>(s.pump)},
        {"fourth_field",static_cast<unsigned>(s.fourth_field)},{"homes",ids(s.paid.homes)},
        {"fields",ids(s.fields)},{"material_sources",ids(s.material_sources)},{"material_plants",ids(s.material_plants)},{"food_sources",ids(s.food_sources)}};
}
Scene decode_scene(const Json& j) {
    l::check(j.at("format")=="openemperor-advanced-food-paid-plan-v1"&&j.at("commands").size()<=2048,"Invalid bounded paid Rule41 replay plan");Scene s;
    for(const auto& c:j.at("commands"))s.paid.commands.push_back(decode(c));
    const auto get=[&](const char* name){return static_cast<Id>(j.at(name).get<unsigned>());};
    s.mill=get("mill");s.shop=get("shop");s.mine=get("mine");s.gateway=get("gateway");s.warehouse1=get("warehouse1");s.fourth_field=get("fourth_field");
    s.paid.farm=get("farm");s.paid.market=get("market");s.soy_farm=get("soy_farm");s.third_farm=get("third_farm");s.quay=get("quay");s.tent=get("tent");s.hemp=get("hemp");s.hemp_field=get("hemp_field");s.pump=get("pump");
    s.paid.homes=decode_ids(j.at("homes"));s.fields=decode_ids(j.at("fields"));s.material_sources=decode_ids(j.at("material_sources"));s.material_plants=decode_ids(j.at("material_plants"));s.food_sources=decode_ids(j.at("food_sources"));return s;
}
bool all_origins(const sim::World& w) {
    std::array<bool,9> positive{};
    for(const auto& row:w.physical_food_growers_state()->fields)if(row.returned)for(const auto& field:w.agriculture_fields())if(field.field_id==row.field_id)positive[static_cast<std::size_t>(field.crop)]=true;
    for(const auto& row:w.seasonal_agriculture_state()->hemp_farms)if(row.last_receipt)positive[5]=true;
    for(const auto& row:w.plantations_state()->plants)if(row.returned){const auto kind=w.building(row.plant_id).kind;positive[kind==sim::Object::OriginalTeaBush26?6:kind==sim::Object::OriginalLacquerTree27?7:8]=true;}
    return std::all_of(positive.begin(),positive.end(),[](bool v){return v;})&&
        std::any_of(w.fishing_state()->quays.begin(),w.fishing_state()->quays.end(),[](const auto& row){return row.unloaded>0;})&&
        std::any_of(w.hunting_state()->tents.begin(),w.hunting_state()->tents.end(),[](const auto& row){return row.unloaded>0;});
}
std::uint64_t used_all(const sim::World& w,Id id){const auto& row=t::stock(w,id);return std::accumulate(row.consumed.begin(),row.consumed.end(),std::uint64_t{0});}
std::uint64_t received_all(const sim::World& w,Id id){const auto& row=t::stock(w,id);return std::accumulate(row.received.begin(),row.received.end(),std::uint64_t{0});}
std::string sha256(std::string_view bytes) {
    std::array<unsigned char,EVP_MAX_MD_SIZE> digest{};unsigned length=0;l::check(EVP_Digest(bytes.data(),bytes.size(),digest.data(),&length,EVP_sha256(),nullptr)==1&&length==32,"QA publication SHA256 failed");
    constexpr char hex[]="0123456789abcdef";std::string out;for(unsigned n=0;n<length;++n){out.push_back(hex[digest[n]>>4U]);out.push_back(hex[digest[n]&15U]);}return out;
}
Json shore_inventory(const sim::World& w) {
    const auto before=w.snapshot();Json rows=Json::array();
    for(const auto type:{C::PlaceIrrigationPump,C::PlaceOriginalFishingQuay})for(std::uint8_t orientation=0;orientation<4;++orientation){
        std::size_t accepted=0;Json first=nullptr,refused=nullptr;
        for(int y=0;y<w.height();++y)for(int x=0;x<w.width();++x){
            sim::Command c{type,{x,y}};c.orientation=orientation;const auto result=w.validate(c);
            if(result.accepted){++accepted;if(first.is_null())first=Json::array({x,y});}
            else if(refused.is_null())refused={{"cell",{x,y}},{"reason",result.reason}};
        }
        rows.push_back({{"type",type==C::PlaceIrrigationPump?"Pump":"Quay"},{"orientation",orientation},
            {"tested",w.width()*w.height()},{"accepted",accepted},{"first_accepted",first},{"first_refused",refused}});
    }
    l::check(w.snapshot()==before,"Read-only four-orientation source inventory mutated World");return rows;
}
std::vector<sim::Cell> shore_network(const sim::World& w,Id pump,Id field,sim::Cell& cut) {
    std::uint8_t orientation=0;for(const auto& row:w.irrigation_state()->pumps)if(row.building_id==pump)orientation=row.orientation;
    const auto shape=orig::pump_geometry(w.building(pump).cell,orientation);const auto crop=w.building(field).cell;
    const auto admitted=[&](const std::vector<sim::Cell>& cells,sim::Cell seed){
        if(cells.size()<21||cells.size()>sim::irrigation_gesture_limit)return false;
        std::set<std::pair<int,int>> unique;
        for(const auto cell:cells)if(!unique.emplace(cell.x,cell.y).second||
            (cell!=seed&&std::find(shape.seeds.begin(),shape.seeds.end(),cell)!=shape.seeds.end()))return false;
        if(!w.validate_irrigation_batch(cells).accepted)return false;
        // Discarded QA construction candidate only. World computes all paid
        // claims and actual Field routes; no planned path is given to an actor.
        auto candidate=w;return candidate.execute_irrigation_batch(cells).accepted&&fields_reachable(candidate);
    };
    for(const auto seed:shape.seeds){
        if(!w.validate({C::PlaceIrrigationDitch,seed}).accepted)continue;
        std::vector<sim::Cell> goals;
        for(int dy=-5;dy<=5;++dy)for(int dx=-5;dx<=5;++dx){const sim::Cell cell{crop.x+dx,crop.y+dy};
            if(orig::field_in_irrigation_range(crop,cell)&&w.validate({C::PlaceIrrigationDitch,cell}).accepted)goals.push_back(cell);}
        std::stable_sort(goals.begin(),goals.end(),[&](auto a,auto b){return p::distance(seed,a)<p::distance(seed,b);});
        if(goals.size()>24)goals.resize(24);
        for(const auto goal:goals)for(const auto& first:p::road_options(seed,goal)){
            if(admitted(first,seed)){cut=seed;return first;}
            for(const sim::Cell delta:std::array<sim::Cell,4>{{{0,1},{0,-1},{1,0},{-1,0}}}){
                const sim::Cell end{goal.x+24*delta.x,goal.y+24*delta.y};if(!w.in_bounds(end))continue;
                for(const auto& tail:p::road_options(goal,end)){
                    if(first.empty()||tail.empty()||first.size()+tail.size()>sim::irrigation_gesture_limit+1)continue;
                    auto cells=first;cells.insert(cells.end(),tail.begin()+1,tail.end());
                    if(admitted(cells,seed)){cut=seed;return cells;}
                }
            }
        }
    }
    return {};
}
Id shore_pump(sim::World& w,p::Plan& paid,Id field,std::vector<sim::Cell>& network,sim::Cell& cut) {
    std::vector<sim::Command> candidates;
    for(int y=0;y<w.height();++y)for(int x=0;x<w.width();++x)for(std::uint8_t direction=0;direction<4;++direction){
        sim::Command c{C::PlaceIrrigationPump,{x,y}};c.orientation=direction;
        if(outside_fields(w,paid,sim::Object::OriginalIrrigationPump,c.cell)&&w.validate(c).accepted)candidates.push_back(c);}
    std::stable_sort(candidates.begin(),candidates.end(),[&](const auto& a,const auto& b){return p::distance(a.cell,w.building(field).cell)<p::distance(b.cell,w.building(field).cell);});
    if(candidates.size()>80)candidates.resize(80);
    for(const auto c:candidates){auto candidate=w;auto plan=paid;if(!p::buy(candidate,plan,c))continue;
        const auto id=*candidate.building_owner_at(c.cell);if(!connect(candidate,plan,id))continue;
        auto cells=shore_network(candidate,id,field,cut);if(cells.empty())continue;
        w=std::move(candidate);paid=std::move(plan);network=std::move(cells);return id;}
    throw std::runtime_error("Bounded paid Pump candidates found no legal21-cell crop network with real Field access");
}
int shore_proof(const Options& o) {
    Input model(o.data/"Model/EmperorBuildingModels.txt"),source(o.data/o.map);Context context(o.data,o.map);
    auto w=context.create();const auto inventory=shore_inventory(w);Json commands=Json::array(),checkpoints=Json::array();
    l::write(o.output/"orientation-inventory.json",inventory);
    p::Plan paid;Id pump{},quay{},field{};std::vector<sim::Cell> network;sim::Cell cut{};std::optional<Input> prior;std::vector<Input> replay_inputs;
    const auto point=[](sim::Cell c){return Json::array({c.x,c.y});};
    const auto cells_json=[&](const auto& cells){Json j=Json::array();for(const auto cell:cells)j.push_back(point(cell));return j;};
    const auto command=[&](sim::Command c,const char* why){execute(w,c,commands,why);};
    const auto ditch_batch=[&](const std::vector<sim::Cell>& cells,const char* why){
        const auto before=w.snapshot();const auto result=w.execute_irrigation_batch(cells);
        l::check(result.accepted,std::string(why)+": "+result.reason);
        commands.push_back({{"tick",w.ticks()},{"kind","ditch_batch"},{"cells",cells_json(cells)},
            {"funds_before",before.treasury},{"funds_after",w.treasury()},
            {"sequence_before",before.command_sequence},{"sequence_after",w.command_sequence()},{"reason",why}});
    };
    if(o.replay.empty()){
        l::check(p::city(w,paid,p::city_blueprints().front(),{107,134}),"Fresh ordinary Chengdu shore city was refused");
        sim::Command wheat{C::PlaceOriginalWheatField,{107,142}};wheat.building_id=paid.farm;
        l::check(p::buy(w,paid,wheat),"Fresh paid Wheat field was refused");field=*w.building_owner_at(wheat.cell);
        quay=oriented_body(w,paid,C::PlaceOriginalFishingQuay);pump=shore_pump(w,paid,field,network,cut);
    }else{
        prior.emplace(o.replay/"shore-plan.json");const auto plan=Json::parse(prior->bytes);
        l::check(plan.at("format")=="openemperor-paid-shore-plan-v1"&&plan.at("commands").size()<=512,"Require bounded explicit shore replay plan");
        paid.farm=static_cast<Id>(plan.at("farm").get<unsigned>());paid.market=static_cast<Id>(plan.at("market").get<unsigned>());
        pump=static_cast<Id>(plan.at("pump").get<unsigned>());quay=static_cast<Id>(plan.at("quay").get<unsigned>());field=static_cast<Id>(plan.at("field").get<unsigned>());
        for(const auto& row:plan.at("commands")){const auto c=decode(row);l::check(p::buy(w,paid,c),"Independent shore paid-plan replay refused");}
    }
    l::check(paid.commands.size()<=512,"Fresh shore paid plan exceeds its bounded replay inventory");
    // The existing paid construction planner above is QA only. Replay its
    // ordinary commands into the fresh measured World before any work exists.
    auto measured=context.create();for(const auto& c:paid.commands)execute(measured,c,commands,"paid-shore-construction");
    l::check(measured.snapshot()==w.snapshot(),"Fresh shore construction replay differs");w=std::move(measured);
    std::uint8_t orientation=0;for(const auto& row:w.irrigation_state()->pumps)if(row.building_id==pump)orientation=row.orientation;
    const auto shape=orig::pump_geometry(w.building(pump).cell,orientation);
    const auto one_seed=[&](const std::vector<sim::Cell>& path,sim::Cell seed){
        return std::none_of(path.begin(),path.end(),[&](auto cell){return cell!=seed&&std::find(shape.seeds.begin(),shape.seeds.end(),cell)!=shape.seeds.end();});};
    bool installed=false;
    if(prior){const auto plan=Json::parse(prior->bytes);for(const auto& cell:plan.at("network"))network.push_back({cell[0].get<int>(),cell[1].get<int>()});
        l::check(!network.empty()&&network.size()<=sim::irrigation_gesture_limit,"Bounded shore ditch replay required");
        cut={plan.at("cut")[0].get<int>(),plan.at("cut")[1].get<int>()};
        l::check(one_seed(network,cut)&&std::find(shape.seeds.begin(),shape.seeds.end(),cut)!=shape.seeds.end(),"Replay network lost its sole actual Pump seed");
        ditch_batch(network,"paid-shore-network");installed=true;
    }else {l::check(one_seed(network,cut),"Planned ditch network touched another Pump seed");ditch_batch(network,"paid-shore-network");installed=true;}
    l::check(installed&&fields_reachable(w),"No ordinary paid single-seed21-cell network preserves actual Field access");
    Json encoded=Json::array();for(const auto& c:paid.commands)encoded.push_back(encode(c));
    const Json plan={{"format","openemperor-paid-shore-plan-v1"},{"commands",encoded},{"farm",static_cast<unsigned>(paid.farm)},
        {"market",static_cast<unsigned>(paid.market)},{"pump",static_cast<unsigned>(pump)},{"quay",static_cast<unsigned>(quay)},
        {"field",static_cast<unsigned>(field)},{"network",cells_json(network)},{"cut",point(cut)}};
    l::write(o.output/"shore-plan.json",plan);
    oe_checkpoint_recovery::Proof recovery(o.output,context.map.data,sha256);std::optional<sim::World> paired;
    const auto capture=[&](const std::string& label){
        t::valid(w);const auto manual=o.output/(label+".save.json");l::save::write_save(manual,context.document(w),context.map.data,context.map.mask);
        const auto doc=l::save::read_save(manual);auto restored=context.restore(doc);l::check(restored.snapshot()==w.snapshot(),"Shore checkpoint restore differs");
        const auto canonical=o.output/(label+".roundtrip.json");l::save::write_save(canonical,context.document(restored),context.map.data,context.map.mask);
        l::check(l::q::f::read_text(manual)==l::q::f::read_text(canonical),"Shore canonical checkpoint bytes differ");
        recovery.capture(label,doc,context.map.mask,w,manual,[&](const auto& d){return context.restore(d);});
        if(!o.replay.empty()){replay_inputs.emplace_back(o.replay/manual.filename());l::check(replay_inputs.back().bytes==l::q::f::read_text(manual),"Independent shore process checkpoint differs");}
        checkpoints.push_back({{"label",label},{"tick",w.ticks()},{"file",manual.filename().string()},
            {"canonical_roundtrip_exact",true},{"recovery_exact",true},{"separate_process_exact",!o.replay.empty()}});paired=std::move(restored);
    };
    const auto act=[&](sim::Command c,const char* why){command(c,why);if(paired){l::check(paired->execute(c).accepted&&paired->snapshot()==w.snapshot(),"Paired shore command differs");}};
    const auto wet=[&]{std::size_t n=0;for(const auto& row:w.irrigation_state()->ditches)n+=w.irrigation_ditch_wet(row.cell);return n;};
    l::check(!w.ticks()&&!w.total_population(),"Shore construction granted time or residents");capture("paid-empty");
    unsigned water_stage=0;std::uint64_t paused_tick=0,retained_wet=0,boat_id=0;int boat_load=0;
    bool outward=false,catch_work=false,loaded=false,dock=false,unloaded=false,cart_saved=false,house_saved=false;
    Id house{};int house_amount=0;Json events=Json::array();std::set<std::string> seen;
    const auto observe=[&](const char* label){if(seen.insert(label).second){events.push_back({{"event",label},{"tick",w.ticks()},{"wet_ditches",wet()}});capture(label);}};
    for(unsigned n=0;n<24000;++n){
        w.tick();if(paired){paired->tick();l::check(paired->snapshot()==w.snapshot(),"Actual shore restored continuation differs");}
        const auto work_row=std::find_if(w.irrigation_productivity_state()->work.begin(),w.irrigation_productivity_state()->work.end(),[&](const auto& row){return row.building_id==field;});
        l::check(work_row!=w.irrigation_productivity_state()->work.end(),"Paid shore Field lost its actual work row");const auto work=*work_row;
        if(water_stage==0&&wet()>=21){observe("supplied-network");water_stage=1;}
        if(water_stage==1&&work.wet_work_ticks>=4&&work.bonus_work>0){
            observe("actual-wet-crop-work");act({C::RemoveIrrigationDitch,cut},"cut-sole-paid-seed");
            l::check(!w.irrigation_field_status(w.building(field).cell).water_available,"Paid seed cut did not really dry the crop");observe("network-cut-dry");
            act({C::PlaceIrrigationDitch,cut},"repair-paid-seed");l::check(!w.irrigation_field_status(w.building(field).cell).water_available,"Repair skipped actual refill phase");observe("repaired-before-phase");water_stage=2;
        }else if(water_stage==2&&wet()>=21){
            observe("refilled-network");act(sim::set_building_operation(pump,false),"pause-paid-pump");l::check(!wet(),"Paused Pump retained wet supply");
            paused_tick=w.ticks();retained_wet=work.wet_work_ticks;observe("pump-paused-dry");water_stage=3;
        }else if(water_stage==3&&w.ticks()>=paused_tick+13){
            l::check(work.wet_work_ticks==retained_wet,"Paused sole Pump granted wet crop work");act(sim::set_building_operation(pump,true),"resume-paid-pump");
            l::check(!wet(),"Pump restart skipped actual refill phase");observe("restarted-before-phase");water_stage=4;
        }else if(water_stage==4&&wet()>=21){observe("restarted-wet");water_stage=5;}
        for(const auto& boat:w.fishing_state()->boats)if(boat.quay_id==quay){
            if(!boat_id)boat_id=boat.id.value;if(boat.id.value!=boat_id)continue;
            if(boat.phase==sim::FishingBoatPhase::Outbound&&boat.edge_progress){outward=true;observe("boat-outward");}
            if(boat.phase==sim::FishingBoatPhase::Fishing&&boat.work_progress){catch_work=true;observe("boat-working");}
            boat_load=std::max(boat_load,boat.cargo);
            if(boat.phase==sim::FishingBoatPhase::Returning&&boat.cargo&&boat.edge_progress){loaded=true;observe("loaded-boat-return");}
            if(boat.phase==sim::FishingBoatPhase::Unloading&&boat.cargo){dock=true;observe("loaded-dock");}
        }
        const auto quay_entry=std::find_if(w.fishing_state()->quays.begin(),w.fishing_state()->quays.end(),[&](const auto& row){return row.quay_id==quay;});
        l::check(quay_entry!=w.fishing_state()->quays.end(),"Paid shore Quay lost its actual owner row");const auto& quay_row=*quay_entry;
        if(!unloaded&&quay_row.unloaded){l::check(outward&&catch_work&&loaded&&dock&&quay_row.unloaded==static_cast<unsigned>(boat_load),"First Boat unload skipped actual phases or credited twice");unloaded=true;observe("quay-unloaded");}
        for(const auto& trip:w.processed_food_state()->trips){
            if(!cart_saved&&trip.source==quay&&trip.loaded[5]>trip.delivered[5]+trip.returned[5]){cart_saved=true;observe("loaded-fish-courier");}
            if(trip.source==paid.market&&trip.phase==sim::OriginalGoodsTransferPhase::Completed&&trip.delivered[5]>0&&house==Id{}){house=trip.target;house_amount=trip.delivered[5];observe("fish-house-arrival");}
        }
        if(t::stock(w,paid.market).received[5])observe("fish-market-arrival");
        if(house!=Id{}&&t::stock(w,house).consumed[5]>t::stock(w,house).received[5]-static_cast<std::uint64_t>(house_amount)){house_saved=true;observe("fish-house-consumed");}
        if(water_stage==5&&unloaded&&cart_saved&&house_saved&&t::q::receipt_field(w,field).returned>0){observe("shore-complete");break;}
    }
    l::check(water_stage==5&&outward&&catch_work&&loaded&&dock&&unloaded&&cart_saved&&house_saved&&t::q::receipt_field(w,field).returned>0,
        "Bounded actual shore chain did not complete water/work/real crop return and Fish consumption");
    model.unchanged();source.unchanged();if(prior)prior->unchanged();for(const auto& input:replay_inputs)input.unchanged();
    l::write(o.output/"commands.json",commands);
    l::write(o.output/"report.json",{{"format","openemperor-paid-shore-proof-v1"},{"status","PASS"},{"rule",41},{"policy",3},{"schema",57},
        {"map",o.map.generic_string()},{"map_sha256",context.terrain->source_map_sha256()},{"model_sha256",context.model->provenance().sha256},
        {"orientation_inventory",inventory},{"events",events},{"checkpoints",checkpoints},{"recovery",recovery.report()},
        {"pump",static_cast<unsigned>(pump)},{"quay",static_cast<unsigned>(quay)},{"field",static_cast<unsigned>(field)},
        {"selected_boat",boat_id},{"boat_unloaded",boat_load},{"house",static_cast<unsigned>(house)},{"final_tick",w.ticks()},
        {"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_or_population_injection",false},{"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"}});
    std::cout<<"PASS actual paid41 shore work, physical crop return, Boat/Fish chain and Recovery; native/human NOT_RUN\n";return 0;
}
int actor_proof(const Options& o) {
    Input model(o.data/"Model/EmperorBuildingModels.txt"),source(o.data/o.map),input(o.actor_proof);
    Context context(o.data,o.map);const auto supplied=l::save::read_save(o.actor_proof);
    l::check(supplied.map_relative==o.map&&supplied.source_schema_version==57&&supplied.world.rule_version==41,
        "Actor proof requires the explicitly supplied exact41/57 selected-map checkpoint");
    auto w=context.restore(supplied);t::valid(w);
    constexpr Id old_mine=static_cast<Id>(21),mill=static_cast<Id>(20);
    l::check(w.ticks()>0&&w.buildings().size()==43&&t::channels(w)==46&&
        w.building(old_mine).kind==sim::Object::OriginalSaltMine37&&w.building(old_mine).operating_enabled&&
        w.building(mill).kind==sim::Object::OriginalMill53,"Actor proof requires the actual earned43-body/46-channel paid source with active Mine21/Mill20");
    const auto initial_tick=w.ticks();const auto initial_received=t::supplements(w,mill).received[0];
    Json commands=Json::array(),initial_commands=Json::array(),checkpoints=Json::array(),placement_refusals=Json::array();
    std::vector<Input> replay_inputs;std::vector<fs::path> replay_paths;Json prior;
    const auto replay_inventory=[&] {
        std::vector<fs::path> paths;std::uintmax_t bytes=0;
        for(const auto& item:fs::recursive_directory_iterator(o.replay)) {
            l::no_symlinks(item.path());if(item.is_directory())continue;
            l::check(item.is_regular_file()&&paths.size()<128,"Require bounded regular Actor replay evidence");
            bytes+=item.file_size();l::check(bytes<=128U*1024U*1024U,"Actor replay evidence exceeds128 MiB");paths.push_back(item.path());
        }
        std::sort(paths.begin(),paths.end());return paths;
    };
    if(!o.replay.empty()) {
        l::check(fs::is_directory(o.replay)&&!p::below(o.output,o.replay)&&!p::below(o.replay,o.output)&&
            !p::below(o.replay,o.data)&&!p::below(o.data,o.replay),"Actor replay, fresh output and Original data must be disjoint");
        replay_paths=replay_inventory();for(const auto& path:replay_paths)replay_inputs.emplace_back(path);
        const auto plan=std::find_if(replay_inputs.begin(),replay_inputs.end(),[&](const auto& row){return row.path==o.replay/"actor-plan.json";});
        l::check(plan!=replay_inputs.end(),"Actor replay lacks its actual paid plan");prior=Json::parse(plan->bytes);
        l::check(prior.at("format")=="openemperor-paid-salt-actor-plan-v1"&&prior.at("source_sha256")==sha256(input.bytes)&&
            prior.at("source_path")==o.actor_proof.generic_string()&&prior.at("initial_tick")==initial_tick&&
            prior.at("map_sha256")==context.terrain->source_map_sha256()&&prior.at("model_sha256")==context.model->provenance().sha256&&
            prior.at("initial_commands").size()==3&&prior.at("commands").size()==4&&prior.at("checkpoints").size()==3,
            "Actor replay differs from its exact source, identity or bounded command/checkpoint plan");
    }
    Id mine{};sim::CourierId courier{};std::uint64_t transfer=0;unsigned stage=0;
    std::int64_t minimum_funds=w.treasury();std::optional<sim::World> paired;
    oe_checkpoint_recovery::Proof recovery(o.output,context.map.data,sha256);
    const auto act=[&](sim::Command command,const char* why) {
        const auto checked=w.validate(command);l::check(checked.accepted&&checked.changed,std::string(why)+": "+checked.reason+
            " funds="+std::to_string(w.treasury())+" tick="+std::to_string(w.ticks()));
        execute(w,command,commands,why);minimum_funds=std::min(minimum_funds,w.treasury());
        if(paired) {const auto result=paired->execute(command);l::check(result.accepted&&result.changed&&paired->snapshot()==w.snapshot(),"Restored Actor command continuation differs");}
    };
    const auto selected_trip=[&]() -> const sim::SupplementTrip* {
        for(const auto& trip:w.salt_spices_meals_state()->trips)
            if(trip.source==mine&&trip.transfer.courier_id==courier&&(!transfer||trip.transfer.sequence==transfer))return &trip;
        return nullptr;
    };
    const auto capture=[&](const std::string& label) {
        t::valid(w);const auto* trip=selected_trip();l::check(trip&&trip->loaded==1&&trip->target==mill,"Actor checkpoint lost its actual one-portion Salt transfer");
        const auto manual=o.output/(label+".save.json");l::save::write_save(manual,context.document(w),context.map.data,context.map.mask);
        const auto doc=l::save::read_save(manual);auto restored=context.restore(doc);l::check(restored.snapshot()==w.snapshot(),"Actor checkpoint restore differs");
        const auto canonical=o.output/(label+".roundtrip.json");l::save::write_save(canonical,context.document(restored),context.map.data,context.map.mask);
        const auto bytes=l::q::f::read_text(manual);l::check(bytes==l::q::f::read_text(canonical),"Actor canonical checkpoint bytes differ");
        recovery.capture(label,doc,context.map.mask,w,manual,[&](const auto& d){return context.restore(d);});
        const auto& channel=w.courier(courier);const auto position=w.courier_position(courier);
        l::check(position.has_value()||channel.phase==sim::CourierPhase::IdleAtWorkshop,"Moving Actor checkpoint lost actual courier position");
        Json checkpoint={{"label",label},{"tick",w.ticks()},{"sequence",w.command_sequence()},{"file",manual.filename().string()},{"sha256",sha256(bytes)},
            {"mine",static_cast<unsigned>(mine)},{"courier",static_cast<unsigned>(courier)},{"transfer",transfer},{"cargo",channel.cargo},
            {"phase",static_cast<unsigned>(channel.phase)},{"position",position?Json::array({position->x,position->y}):Json(nullptr)},{"path_vertex",channel.path_vertex},{"edge_progress",channel.edge_progress},
            {"delivered",trip->delivered},{"returned",trip->returned},{"settled_tick",trip->settled_tick?Json(*trip->settled_tick):Json(nullptr)},
            {"mill_salt_received",t::supplements(w,mill).received[0]},{"canonical_roundtrip_exact",true},{"recovery_exact",true}};
        if(!o.replay.empty()) {
            const auto prior_file=std::find_if(replay_inputs.begin(),replay_inputs.end(),[&](const auto& row){return row.path==o.replay/manual.filename();});
            l::check(prior_file!=replay_inputs.end()&&prior_file->bytes==bytes&&prior.at("checkpoints").at(checkpoints.size())==checkpoint,
                "Separate-process Actor checkpoint bytes, earned tick or physical facts differ");
        }
        checkpoints.push_back(std::move(checkpoint));paired=std::move(restored);
    };
    try {
        sim::Cell chosen{};bool found=false;
        for(const auto cell:std::array<sim::Cell,3>{{{117,145},{119,145},{121,145}}}) {
            const sim::Command road_command{C::PlaceRoad,{cell.x,144}},mine_command{C::PlaceOriginalSaltMine,cell};
            const auto road_result=w.validate(road_command),mine_result=w.validate(mine_command);
            if(w.object_at({cell.x,143})==sim::Object::Road&&road_result.accepted&&road_result.changed&&mine_result.accepted&&mine_result.changed&&
                w.treasury()>=w.construction_cost(C::PlaceRoad)+w.construction_cost(C::PlaceOriginalSaltMine)){chosen=cell;found=true;break;}
            placement_refusals.push_back({{"cell",{cell.x,cell.y}},{"road_reason",road_result.reason},{"mine_reason",mine_result.reason},{"funds",w.treasury()}});
        }
        l::check(found,"No bounded legal paid south-street Mine candidate; funds="+std::to_string(w.treasury())+" candidates="+placement_refusals.dump());
        initial_commands={encode(sim::set_building_operation(old_mine,false)),encode(sim::Command{C::PlaceRoad,{chosen.x,144}}),encode(sim::Command{C::PlaceOriginalSaltMine,chosen})};
        if(!o.replay.empty())l::check(initial_commands==prior.at("initial_commands"),"Actor paid candidate plan differs from Creator");
        const std::array<const char*,3> reasons{{"pause-existing-Mine21-preserving-real-trips","pay-south-street-Road","pay-second-Salt-Mine"}};
        for(std::size_t n=0;n<initial_commands.size();++n)act(decode(initial_commands[n]),reasons[n]);
        mine=*w.building_owner_at(chosen);courier=t::channel(w,mine,sim::CourierRole::SaltMineCourier);
        l::check(w.buildings().size()==44&&t::channels(w)==47,"Actual second Mine exceeded the expected44-body/47-channel paid plan");
        for(unsigned tick=0;tick<6000&&stage<3;++tick) {
            w.tick();minimum_funds=std::min(minimum_funds,w.treasury());
            if(paired){paired->tick();l::check(paired->snapshot()==w.snapshot(),"Restored Actor tick continuation differs");}
            const auto* trip=selected_trip();if(!trip)continue;const auto& channel=w.courier(courier);
            if(stage==0&&trip->loaded==1&&!trip->delivered&&!trip->returned&&channel.phase==sim::CourierPhase::ToWarehouse&&channel.cargo==1&&
                channel.edge_progress>0&&channel.path_vertex>=3&&channel.path_vertex<channel.path.size()) {
                const auto cell=channel.path[channel.path_vertex];int distance=1000;
                for(const auto own:w.building_cells(mine))distance=std::min(distance,p::distance(cell,own));
                if(cell.y==143&&cell.x>=chosen.x+2&&distance>=3&&w.object_at(cell)==sim::Object::Road) {
                    transfer=trip->transfer.sequence;capture("salt-loaded-front-street");
                    act(sim::set_building_operation(mine,false),"pause-new-Mine-preserving-loaded-trip");stage=1;
                }
            }else if(stage==1&&trip->phase==sim::OriginalGoodsTransferPhase::Completed&&trip->delivered==1&&trip->arrived_tick&&
                channel.phase==sim::CourierPhase::Returning&&!channel.cargo&&t::supplements(w,mill).received[0]>initial_received) {
                capture("salt-mill-arrival-empty-return");stage=2;
            }else if(stage==2&&trip->settled_tick&&channel.phase==sim::CourierPhase::IdleAtWorkshop&&!channel.cargo&&!channel.reserved) {
                capture("salt-source-settled");stage=3;
            }
        }
        const auto status=w.supplement_status(mine);
        l::check(stage==3&&checkpoints.size()==3,"Bounded actual Salt path did not earn clear loaded street/arrival/settlement; stage="+std::to_string(stage)+
            " tick="+std::to_string(w.ticks())+" Mine="+status.blocker+" Mill="+w.supplement_status(mill).blocker+
            " funds="+std::to_string(w.treasury())+" staff="+std::to_string(w.workforce_used())+"/"+std::to_string(w.workforce_supply()));
        model.unchanged();source.unchanged();input.unchanged();for(const auto& row:replay_inputs)row.unchanged();
        if(!o.replay.empty())l::check(replay_inventory()==replay_paths&&commands==prior.at("commands")&&w.ticks()==prior.at("final_tick"),"Actor Creator tree or actual command/tick replay differs");
        const Json plan={{"format","openemperor-paid-salt-actor-plan-v1"},{"source_path",o.actor_proof.generic_string()},{"source_sha256",sha256(input.bytes)},
            {"map_sha256",context.terrain->source_map_sha256()},{"model_sha256",context.model->provenance().sha256},{"initial_tick",initial_tick},
            {"initial_commands",initial_commands},{"commands",commands},{"checkpoints",checkpoints},{"final_tick",w.ticks()}};
        l::write(o.output/"actor-plan.json",plan);l::write(o.output/"commands.json",commands);
        l::write(o.output/"report.json",{{"format","openemperor-paid-salt-actor-proof-v1"},{"status","PASS"},{"rule",41},{"policy",3},{"schema",57},
            {"source_path",o.actor_proof.generic_string()},{"source_sha256",sha256(input.bytes)},{"map",o.map.generic_string()},
            {"map_sha256",context.terrain->source_map_sha256()},{"model_sha256",context.model->provenance().sha256},
            {"checkpoints",checkpoints},{"recovery",recovery.report()},{"separate_process_exact",!o.replay.empty()},
            {"new_mine",static_cast<unsigned>(mine)},{"new_courier",static_cast<unsigned>(courier)},{"selected_transfer",transfer},
            {"retained_bodies",w.buildings().size()},{"retained_channels",t::channels(w)},{"initial_funds",supplied.world.treasury},{"minimum_funds",minimum_funds},{"final_funds",w.treasury()},
            {"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_funds_or_population_injection",false},{"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"},
            {"claim_scope","Actual paid south-street Salt movement, physical Mill credit and settled source return; art/pixel/native acceptance requires separate captures; no Meal5 or economic-stability claim"}});
        std::cout<<"PASS actual paid Salt actor street/arrival/settlement and Recovery; separate visual/native/human qualification required\n";return 0;
    }catch(const std::exception& e) {
        model.unchanged();source.unchanged();input.unchanged();for(const auto& row:replay_inputs)row.unchanged();
        if(!fs::exists(o.output/"commands.json"))l::write(o.output/"commands.json",commands);
        if(!fs::exists(o.output/"report.json"))l::write(o.output/"report.json",{{"format","openemperor-paid-salt-actor-proof-v1"},{"status","FAIL"},
            {"reason",e.what()},{"stage",stage},{"tick",w.ticks()},{"funds",w.treasury()},{"placement_refusals",placement_refusals},{"checkpoints",checkpoints},
            {"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_funds_or_population_injection",false}});
        throw;
    }
}
// Separate Rule42 QA branch. Candidate copies are construction planning only;
// the measured World starts empty and replays every ordinary paid command.
struct HempContext:Context {
    using Context::Context;
    sim::World create()const{return sim::World::create_hemp_reconfiguration(map.policy,model,terrain,boundary);}
    sim::World restore(const l::save::SaveDocument& d)const {
        l::check(d.source_schema_version==58&&d.world.rule_version==42,"Require exact Rule42/schema58");
        return l::save::restore_hemp_reconfiguration(d,map.data,map.mask,map.policy,model,terrain,boundary);
    }
};
struct HempScene {p::Plan paid;Id farm{},field{},warehouse{};};
HempScene hemp_plan(const HempContext& context) {
    const auto base=context.create();const auto layout=p::city_blueprints().front();
    auto origins=context.map.map_relative=="Cities/Chengdu.map"?std::vector<sim::Cell>{{107,134}}:p::clear_origins(base,layout);
    if(origins.size()>48)origins.resize(48);std::string refusal="No complete paid Hemp city";
    for(const auto origin:origins) {
        auto w=base;HempScene scene;if(!p::city(w,scene.paid,layout,origin))continue;
        try {
            while(scene.paid.homes.size()<12)scene.paid.homes.push_back(body(w,scene.paid,C::PlaceHousehold));
            scene.warehouse=body(w,scene.paid,C::PlaceWarehouse);
            std::vector<sim::Cell> candidates;
            for(const auto r:scene.paid.roads)for(int y=-7;y<=7;++y)for(int x=-7;x<=7;++x)
                if(w.in_bounds({r.x+x,r.y+y}))candidates.push_back({r.x+x,r.y+y});
            std::sort(candidates.begin(),candidates.end(),[](auto a,auto b){return a.y!=b.y?a.y<b.y:a.x<b.x;});
            candidates.erase(std::unique(candidates.begin(),candidates.end()),candidates.end());
            unsigned attempts=0;
            for(const auto cell:candidates)if(outside_fields(w,scene.paid,sim::Object::OriginalHempFarm,cell)&&w.validate({C::PlaceOriginalHempFarm,cell}).accepted) {
                if(++attempts>80)break;auto farm=w;auto paid=scene.paid;
                if(!p::buy(farm,paid,{C::PlaceOriginalHempFarm,cell}))continue;
                const auto owner=*farm.building_owner_at(cell);if(!connect(farm,paid,owner))continue;
                const auto channel=t::channel(farm,owner,sim::CourierRole::OriginalSeasonalHempGrower);
                // This bounded enumeration proposes positions only. The shared
                // full validator and actual prepared route decide admission.
                for(int y=cell.y-3;y<=cell.y+5;++y)for(int x=cell.x-3;x<=cell.x+5;++x) {
                    sim::Command command{C::PlaceOriginalHempField,{x,y}};command.building_id=owner;
                    if(!farm.validate(command).accepted)continue;auto candidate=farm;auto next=paid;
                    if(!p::buy(candidate,next,command))continue;const auto field=*candidate.building_owner_at(command.cell);
                    const auto& routes=candidate.courier(channel).dynamic_target_routes;
                    const auto route=std::find_if(routes.begin(),routes.end(),[&](const auto& r){return r.first==field;});
                    if(route==routes.end()||!route->second||route->second->size()<2||!fields_reachable(candidate))continue;
                    oe_hemp_reconfiguration_fixture::valid(candidate);
                    l::check(!candidate.ticks()&&!candidate.total_population(),"Paid Hemp planner granted time or people");
                    scene.paid=std::move(next);scene.farm=owner;scene.field=field;return scene;
                }
            }
            throw std::runtime_error("No bounded paid Hemp Farm/Field pair with actual prepared Grower route");
        }catch(const std::exception& e){refusal=e.what();}
    }
    throw std::runtime_error("Source-bound Hemp paid planner refused: "+refusal);
}
int hemp_proof(const Options& o) {
    namespace h=oe_hemp_reconfiguration_fixture;
    Input model(o.data/"Model/EmperorBuildingModels.txt"),source(o.data/o.map);HempContext context(o.data,o.map);
    std::vector<Input> replay_inputs;std::vector<fs::path> replay_paths;Json prior;
    const auto inventory=[&] {
        std::vector<fs::path> paths;std::uintmax_t bytes=0;
        for(const auto& item:fs::recursive_directory_iterator(o.replay)) {
            l::no_symlinks(item.path());if(item.is_directory())continue;
            l::check(item.is_regular_file()&&paths.size()<128,"Require bounded regular Hemp replay evidence");
            bytes+=item.file_size();l::check(bytes<=128U*1024U*1024U,"Hemp replay evidence exceeds128 MiB");paths.push_back(item.path());
        }
        std::sort(paths.begin(),paths.end());return paths;
    };
    HempScene scene;
    if(o.replay.empty())scene=hemp_plan(context);
    else {
        l::check(fs::is_directory(o.replay)&&!p::below(o.output,o.replay)&&!p::below(o.replay,o.output)&&
            !p::below(o.replay,o.data)&&!p::below(o.data,o.replay),"Hemp replay/output/Original data must be disjoint");
        replay_paths=inventory();for(const auto& path:replay_paths)replay_inputs.emplace_back(path);
        const auto row=std::find_if(replay_inputs.begin(),replay_inputs.end(),[&](const auto& r){return r.path==o.replay/"hemp-plan.json";});
        l::check(row!=replay_inputs.end(),"Hemp replay lacks its actual paid plan");prior=Json::parse(row->bytes);
        l::check(prior.at("format")=="openemperor-paid-hemp-plan-v1"&&prior.at("map")==o.map.generic_string()&&
            prior.at("map_sha256")==context.terrain->source_map_sha256()&&prior.at("model_sha256")==context.model->provenance().sha256&&
            prior.at("initial_commands").size()<=512&&prior.at("commands").size()<=544&&prior.at("checkpoints").size()<=32,
            "Hemp replay identity or finite paid plan differs");
        for(const auto& c:prior.at("initial_commands"))scene.paid.commands.push_back(decode(c));
        scene.farm=static_cast<Id>(prior.at("farm").get<unsigned>());scene.field=static_cast<Id>(prior.at("field1").get<unsigned>());
        scene.warehouse=static_cast<Id>(prior.at("warehouse").get<unsigned>());
    }
    auto w=context.create();std::optional<sim::World> paired;Json commands=Json::array(),checkpoints=Json::array(),initial=Json::array(),refusals=Json::array();
    std::int64_t minimum_funds=w.treasury();const auto initial_funds=minimum_funds;
    Id field2{},farm2{};unsigned stage=0;std::optional<sim::HempFieldEpoch> first_closed;
    oe_checkpoint_recovery::Proof recovery(o.output,context.map.data,sha256);
    const auto act=[&](sim::Command command,const char* why) {
        const auto result=w.validate(command);l::check(result.accepted&&result.changed,std::string(why)+": "+result.reason);
        execute(w,command,commands,why);minimum_funds=std::min(minimum_funds,w.treasury());
        if(paired){const auto r=paired->execute(command);l::check(r.accepted&&r.changed&&paired->snapshot()==w.snapshot(),"Restored Hemp command diverged");}
    };
    const auto step=[&] {
        l::check(w.ticks()<40000,"Actual Hemp proof exceeded its finite40000-tick horizon");w.tick();minimum_funds=std::min(minimum_funds,w.treasury());
        if(paired){paired->tick();l::check(paired->snapshot()==w.snapshot(),"Restored Hemp paid tick continuation diverged");}
    };
    const auto wait=[&](auto done,const char* why) {
        while(w.ticks()<40000&&!done())step();
        l::check(done(),std::string(why)+" tick="+std::to_string(w.ticks())+" funds="+std::to_string(w.treasury())+
            " Farm="+w.demolition_status(scene.farm).reason+" staff="+std::to_string(w.workforce_used())+"/"+std::to_string(w.workforce_supply()));h::valid(w);
    };
    const auto capture=[&](const std::string& label) {
        h::valid(w);const auto manual=o.output/(label+".save.json");l::save::write_save(manual,context.document(w),context.map.data,context.map.mask);
        const auto doc=l::save::read_save(manual);auto restored=context.restore(doc);l::check(restored.snapshot()==w.snapshot(),"Hemp checkpoint changed exact World authority");
        const auto bytes=l::q::f::read_text(manual);const auto roundtrip=o.output/(label+".roundtrip.json");
        l::save::write_save(roundtrip,context.document(restored),context.map.data,context.map.mask);
        l::check(bytes==l::q::f::read_text(roundtrip),"Whole canonical58 Hemp roundtrip bytes differ");
        recovery.capture(label,doc,context.map.mask,w,manual,[&](const auto& value){return context.restore(value);});
        const auto grower=t::channel(w,scene.farm,sim::CourierRole::OriginalSeasonalHempGrower);
        const auto& channel=w.courier(grower);
        Json cp={{"label",label},{"file",manual.filename().string()},{"tick",w.ticks()},{"sequence",w.command_sequence()},{"sha256",sha256(bytes)},
            {"progress",w.building(scene.farm).progress},{"harvested",h::origin(w,scene.farm).harvested},{"grower",static_cast<unsigned>(grower)},
            {"cargo",w.seasonal_hemp_grower_cargo(grower)},{"grower_phase",static_cast<unsigned>(channel.phase)},
            {"edge_progress",channel.edge_progress},{"epoch_count",w.hemp_reconfiguration_state()->epochs.size()},
            {"canonical_roundtrip_exact",true},{"recovery_exact",true}};
        if(!o.replay.empty()) {
            const auto prior_file=std::find_if(replay_inputs.begin(),replay_inputs.end(),[&](const auto& r){return r.path==o.replay/manual.filename();});
            l::check(prior_file!=replay_inputs.end()&&prior_file->bytes==bytes&&prior.at("checkpoints").at(checkpoints.size())==cp,
                "Separate-process Hemp complete canonical bytes or actual physical facts differ");
        }
        checkpoints.push_back(std::move(cp));paired=std::move(restored);
        std::cout<<"Hemp checkpoint "<<label<<" tick="<<w.ticks()<<" funds="<<w.treasury()<<std::endl;
    };
    const auto remove=[&](Id id,const char* why) {
        l::check(w.demolition_status(id).allowed,"Removal lacks real settled obligations");const auto before=w.snapshot();
        act(sim::demolish_building(id),why);
        l::check(w.treasury()==before.treasury&&!w.building(id).placed&&w.next_building_id()==before.next_building_id&&
            w.buildings().size()==before.buildings.size()&&w.couriers().size()==before.couriers.size(),"Hemp removal refunded/reset a lifetime identity");
    };
    try {
        l::check(scene.paid.commands.size()<=512,"Initial paid Hemp plan exceeds512 ordinary commands");
        for(const auto& command:scene.paid.commands){initial.push_back(encode(command));act(command,"initial-paid-Hemp-city");}
        l::check(!w.ticks()&&!w.total_population()&&w.building(scene.farm).kind==sim::Object::OriginalHempFarm&&
            w.building(scene.field).kind==sim::Object::OriginalHempField&&h::origin(w,scene.farm).field_id==scene.field,"Measured Hemp plan lost actual paid IDs or injected work");
        capture("paid-empty");stage=1;
        wait([&]{return w.building(scene.farm).progress>0&&w.building(scene.farm).progress<80;},"Hemp never earned actual partial work");capture("hemp-partial");
        act(sim::begin_agriculture_drain(scene.field),"Drain-actual-partial-Hemp-Field1");capture("hemp-draining-partial");stage=2;
        wait([&]{const auto& f=h::hemp(w,scene.farm);return f.latest_trip&&f.latest_trip->field_id==scene.field&&f.latest_trip->picked_tick&&
            !f.latest_trip->returned_tick&&w.seasonal_hemp_grower_cargo(f.courier_id)==1&&w.courier(f.courier_id).edge_progress>0;},"Draining Hemp never earned loaded begun return");
        capture("hemp-draining-loaded-return");stage=3;
        wait([&]{return w.demolition_status(scene.field).allowed;},"Hemp Field1 Drain never physically settled");capture("hemp-drained-settled");
        l::check(h::origin(w,scene.farm).harvested>0&&h::hemp(w,scene.farm).last_receipt,"Hemp first return lacks actual Goods receipt");
        const auto field_cell=w.building(scene.field).cell;remove(scene.field,"remove-settled-Hemp-Field1");first_closed=w.hemp_reconfiguration_state()->epochs.front();
        sim::Command replacement{C::PlaceOriginalHempField,field_cell};replacement.building_id=scene.farm;const auto paid_before=w.treasury();
        act(replacement,"pay-new-Hemp-Field2-full-price");field2=*w.building_owner_at(field_cell);
        l::check(first_closed->end&&field2>scene.field&&w.treasury()==paid_before-w.construction_cost(replacement.type)&&
            w.hemp_reconfiguration_state()->epochs.back().start==*first_closed->end,"Replacement field lost exact closed/open epoch boundary or price");
        capture("hemp-rebuilt-empty");stage=4;
        wait([&]{return w.building(scene.farm).progress>0&&w.building(scene.farm).progress<80;},"Replacement Hemp did not earn new partial work");
        l::check(h::hemp(w,scene.farm).latest_trip->field_id==scene.field&&h::hemp(w,scene.farm).last_receipt->field_id==scene.field,
            "Replacement rewrote completed old Field1 trip/receipt");capture("hemp-rebuilt-partial-old-receipt");
        wait([&]{const auto& f=h::hemp(w,scene.farm);return f.latest_trip&&f.latest_trip->field_id==field2&&f.latest_trip->picked_tick&&!f.latest_trip->returned_tick&&
            w.seasonal_hemp_grower_cargo(f.courier_id)==1&&w.courier(f.courier_id).edge_progress>0;},"New Field2 never earned actual loaded return");
        l::check(h::hemp(w,scene.farm).last_receipt->field_id==scene.field,"New trip replaced old receipt before actual source return");
        capture("hemp-replacement-loaded-return-old-receipt");
        act(sim::begin_agriculture_drain(field2),"Drain-loaded-Hemp-Field2-preserving-return");
        act(sim::begin_agriculture_drain(scene.farm),"Drain-Hemp-Farm1-after-explicit-child-Drain");stage=5;
        wait([&]{const auto& f=h::hemp(w,scene.farm);return f.latest_trip->returned_tick&&f.last_receipt->field_id==field2;},"Field2 loaded cargo never earned Farm receipt");
        capture("hemp-replacement-source-return");wait([&]{return w.demolition_status(field2).allowed;},"Hemp Field2 obligations never settled");
        remove(field2,"remove-settled-Hemp-Field2");
        wait([&]{return w.demolition_status(scene.farm).allowed;},"Hemp Farm1 did not physically evacuate Goods/actors/Inspector obligations");
        capture("hemp-farm-drained-settled");const auto closed_epochs=*w.hemp_reconfiguration_state();const auto totals=h::hemp(w,scene.farm);
        const auto farm_cell=w.building(scene.farm).cell;remove(scene.farm,"remove-drained-empty-Hemp-Farm1");capture("hemp-farm-closed");stage=6;
        const auto before_purchase=w.treasury();act({C::PlaceOriginalHempFarm,farm_cell},"pay-second-Hemp-Farm-full-price");farm2=*w.building_owner_at(farm_cell);
        l::check(farm2>field2&&w.treasury()==before_purchase-w.construction_cost(C::PlaceOriginalHempFarm)&&!h::origin(w,farm2).field_id,
            "Second paid Farm reused identity, stock/binding or price");capture("hemp-new-farm-empty");
        sim::Command third{C::PlaceOriginalHempField,field_cell};third.building_id=farm2;
        l::check(w.treasury()>=w.construction_cost(third.type),"Third-Field quota control lacks ordinary purchase funds");
        const auto before_refusal=w.snapshot();const auto checked=w.validate(third),refused=w.execute(third);
        l::check(!checked.accepted&&!refused.accepted&&!refused.changed&&checked.reason==refused.reason&&
            checked.reason.find("Two lifetime Hemp Field purchases")!=std::string::npos&&w.snapshot()==before_refusal,"Field3 lifetime quota refusal mutated paid authority or used another blocker");
        if(paired){const auto r=paired->execute(third);l::check(!r.accepted&&paired->snapshot()==w.snapshot(),"Restored Field3 quota refusal differs");}
        refusals.push_back({{"command",encode(third)},{"tick",w.ticks()},{"sequence",w.command_sequence()},{"funds",w.treasury()},{"reason",refused.reason},{"snapshot_unchanged",true}});
        act(sim::begin_agriculture_drain(farm2),"Drain-empty-second-Hemp-Farm");
        wait([&]{return w.demolition_status(farm2).allowed;},"Empty paid second Farm did not settle genuine obligations");
        remove(farm2,"remove-drained-empty-second-Hemp-Farm");capture("hemp-two-farms-closed");stage=7;
        for(unsigned n=0;n<256;++n)step();
        l::check(*w.hemp_reconfiguration_state()==closed_epochs&&h::hemp(w,scene.farm)==totals&&h::origin(w,farm2).harvested==0,
            "Closed epochs/source history changed after real post-removal ticks");capture("hemp-continued-256");stage=8;
        model.unchanged();source.unchanged();for(const auto& row:replay_inputs)row.unchanged();
        if(!o.replay.empty())l::check(inventory()==replay_paths&&commands==prior.at("commands")&&refusals==prior.at("refusals")&&
            w.ticks()==prior.at("final_tick"),"Hemp Creator tree, paid command/refusal log or actual clock differs");
        const Json plan={{"format","openemperor-paid-hemp-plan-v1"},{"map",o.map.generic_string()},{"map_sha256",context.terrain->source_map_sha256()},
            {"model_sha256",context.model->provenance().sha256},{"initial_commands",initial},{"commands",commands},{"refusals",refusals},{"checkpoints",checkpoints},
            {"farm",static_cast<unsigned>(scene.farm)},{"field1",static_cast<unsigned>(scene.field)},{"field2",static_cast<unsigned>(field2)},
            {"farm2",static_cast<unsigned>(farm2)},{"warehouse",static_cast<unsigned>(scene.warehouse)},{"final_tick",w.ticks()}};
        l::write(o.output/"hemp-plan.json",plan);l::write(o.output/"commands.json",commands);
        l::write(o.output/"report.json",{{"format","openemperor-paid-hemp-proof-v1"},{"status","PASS"},{"rule",42},{"policy",3},{"schema",58},
            {"contract",sim::hemp_reconfiguration_contract},{"contract_revision",1},{"map",o.map.generic_string()},
            {"map_sha256",context.terrain->source_map_sha256()},{"model_sha256",context.model->provenance().sha256},
            {"checkpoints",checkpoints},{"recovery",recovery.report()},{"separate_process_exact",!o.replay.empty()},{"final_tick",w.ticks()},
            {"continuation_ticks",256},{"initial_funds",initial_funds},{"minimum_funds",minimum_funds},{"final_funds",w.treasury()},
            {"retained_bodies",w.buildings().size()},{"retained_channels",t::channels(w)},{"journal_entries",w.agriculture_reconfiguration_state()->entries.size()},
            {"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_funds_or_population_injection",false},{"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"},
            {"claim_scope","Actual paid Hemp partial Drain, loaded physical returns, retained old receipt/new binding, full-price replacement, two settled Farm retirements and finite quota; no general economic-stability or native acceptance claim"}});
        std::cout<<"PASS actual paid Hemp42/58 epochs, physical returns and closed finance continuation\n";return 0;
    }catch(const std::exception& e) {
        model.unchanged();source.unchanged();for(const auto& row:replay_inputs)row.unchanged();
        if(!fs::exists(o.output/"commands.json"))l::write(o.output/"commands.json",commands);
        if(!fs::exists(o.output/"report.json"))l::write(o.output/"report.json",{{"format","openemperor-paid-hemp-proof-v1"},{"status","FAIL"},
            {"reason",e.what()},{"stage",stage},{"tick",w.ticks()},{"funds",w.treasury()},{"checkpoints",checkpoints},
            {"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_funds_or_population_injection",false}});
        throw;
    }
}
struct BootstrapScene {
    std::vector<Id> homes,watches,core;Id well{},ancestor{},market{},farm{},wheat{};
};
Json bootstrap_criteria() {
    return {{"format","openemperor-fire-bootstrap-criteria-v1"},{"rule",42},{"policy",3},{"schema",58},
        {"difficulty","Normal"},{"maximum_ticks",12000},{"minimum_observation_after_first_deadlines",600},
        {"core","four paid Houses, primary Well/Ancestor/Market/Farm, two paid Watches"},
        {"first_core_arrival_by_unvisited_deadline",true},{"no_core_fire_through_first_deadlines",true},
        {"every_first_core_visit_physically_returns",true},{"same_occupied_house_wheat_consumption",true},
        {"minimum_funds",0},{"no_watch_must_warn_before_and_ignite_at",2000},
        {"injection",false},{"universal_city_stability","NOT_ESTABLISHED"}};
}
BootstrapScene bootstrap_setup(sim::World& w,const std::string& variant,Json& commands,Json& starter) {
    BootstrapScene s;const bool paid=variant=="paid",watches=variant!="no-watch";
    l::check(w.ticks()==0&&w.command_sequence()==0&&w.buildings().empty()&&w.treasury()==12000,"Bootstrap requires an actual fresh empty42 World");
    const auto act=[&](sim::Command c,const char* why){const auto r=w.validate(c);l::check(r.accepted&&r.changed,std::string(why)+
        " command="+std::to_string(static_cast<unsigned>(c.type))+" at="+std::to_string(c.cell.x)+","+std::to_string(c.cell.y)+": "+r.reason);execute(w,c,commands,why);};
    const auto buy=[&](C type,sim::Cell at){act({type,at},"predeclared-paid-bootstrap-construction");return *w.building_owner_at(at);};
    if(paid) {
        const auto before=w.treasury();const auto receipt=sim::place_original_economy_starter(w);
        starter={{"function","simulation::place_original_economy_starter"},{"origin",{receipt.origin.x,receipt.origin.y}},
            {"commands_executed",receipt.commands_executed},{"construction_spent",receipt.construction_spent},
            {"funds_before",before},{"funds_after",w.treasury()},{"sequence_after",w.command_sequence()}};
        l::check(receipt.origin==sim::Cell{98,92}&&receipt.commands_executed==87&&receipt.construction_spent==1404&&
            w.buildings().size()==19&&w.treasury()==10596,"Actual supplied Normal paid starter differs from the predeclared candidate");
        s.homes.assign(receipt.house_ids.begin(),receipt.house_ids.end());s.well=static_cast<Id>(5);s.ancestor=static_cast<Id>(6);
        s.market=static_cast<Id>(7);s.farm=static_cast<Id>(8);
        for(int y=97;y<=100;++y)buy(C::PlaceRoad,{101,y});
        for(const auto at:std::array<sim::Cell,2>{{{100,97},{111,95}}})s.watches.push_back(buy(C::PlaceFireWatch,at));
        for(unsigned id:{10U,11U,12U,13U,15U,16U,17U,18U,19U})act(sim::set_building_operation(static_cast<Id>(id),false),"pause-optional-installed-job-no-upkeep-or-fire-exemption");
    }else {
        starter={{"function","World::create_hemp_reconfiguration"},{"empty",true},{"initial_bodies",0},{"initial_population",0}};
        for(int x=98;x<=108;++x)buy(C::PlaceRoad,{x,96});
        for(int x=98;x<=101;++x)buy(C::PlaceRoad,{x,101});
        for(int y=97;y<=100;++y)buy(C::PlaceRoad,{101,y});
        for(int x:{98,101,104,107})s.homes.push_back(buy(C::PlaceHousehold,{x,94}));
        s.well=buy(C::PlaceOriginalWaterWell,{102,97});s.ancestor=buy(C::PlaceOriginalAncestorShrine,{104,97});
        s.market=buy(C::PlaceMarket,{107,97});s.farm=buy(C::PlaceOriginalFoodFarm,{98,102});
        if(watches)for(const auto at:std::array<sim::Cell,2>{{{100,97},{108,97}}})s.watches.push_back(buy(C::PlaceFireWatch,at));
    }
    sim::Command wheat{C::PlaceOriginalWheatField,{101,103}};wheat.building_id=s.farm;act(wheat,"pay-actual-Wheat-Field-bound-to-primary-Farm");
    s.wheat=*w.building_owner_at(wheat.cell);
    for(const auto id:s.watches)act(sim::set_building_workforce_priority(id,sim::WorkforcePriority::High),"prioritize-real-Watch-jobs");
    act(sim::set_building_workforce_priority(s.well,sim::WorkforcePriority::High),"prioritize-primary-real-Water-jobs");
    s.core=s.homes;for(const auto id:{s.well,s.ancestor,s.market,s.farm})s.core.push_back(id);
    s.core.insert(s.core.end(),s.watches.begin(),s.watches.end());
    l::check(w.building(s.well).kind==sim::Object::OriginalWaterWell72&&w.building(s.ancestor).kind==sim::Object::OriginalAncestorShrine214&&
        w.building(s.market).kind==sim::Object::Market&&w.building(s.farm).kind==sim::Object::OriginalFoodFarm&&
        w.workforce_required()==(paid?99:watches?38:34)&&w.active_workforce_required()==(watches?38:34)&&
        w.construction_spent_total()==static_cast<std::uint64_t>(paid?1577:watches?778:618),
        "Actual model staffing/capital differs from the predeclared bootstrap candidate: installed="+std::to_string(w.workforce_required())+
            " active="+std::to_string(w.active_workforce_required())+" capital="+std::to_string(w.construction_spent_total()));
    l::check(w.ticks()==0&&!w.total_population()&&s.homes.size()==4&&s.core.size()==(watches?10U:8U),"Bootstrap setup changed time/people or its declared core");
    return s;
}
Json bootstrap_variant(const Options& o,const HempContext& context,const std::string& variant,const Json* prior,std::vector<Input>& replay_inputs) {
    namespace h=oe_hemp_reconfiguration_fixture;
    const auto directory=o.output/variant;l::check(!fs::exists(directory),"Bootstrap variant output must be fresh");fs::create_directory(directory);
    auto w=context.create();Json commands=Json::array(),starter,checkpoints=Json::array(),samples=Json::array(),fires=Json::array(),core_rows=Json::array();
    const auto criteria=bootstrap_criteria();l::write(directory/"criteria-before-ticks.json",criteria);
    std::optional<sim::World> paired;std::int64_t minimum_funds=w.treasury();BootstrapScene scene;
    std::map<Id,Json> visits;std::set<std::pair<Id,std::uint64_t>> incidents;
    Id house{};std::uint64_t source_return_tick=0,market_arrival_tick=0,house_arrival_tick=0,consumption_tick=0,full_staff_tick=0;
    std::map<Id,std::uint64_t> consumed_before;
    std::uint64_t horizon=0,first_return=0;bool inflight=false,food_capture=false,return_capture=false,warning=false,active_fire=false;
    oe_checkpoint_recovery::Proof recovery(directory,context.map.data,sha256);
    const auto sample=[&] {
        const auto projection=w.maintenance_projection();Json watched=Json::array();
        for(const auto id:scene.watches){const auto courier=t::channel(w,id,sim::CourierRole::FireInspector);const auto& c=w.courier(courier);
            watched.push_back({{"id",static_cast<unsigned>(id)},{"assigned",w.workers_assigned(id)},{"required",w.workforce_required(id)},
                {"operating",w.building(id).operating_enabled},{"burning",w.building_on_fire(id)},{"courier",static_cast<unsigned>(courier)},
                {"phase",static_cast<unsigned>(c.phase)},{"target",static_cast<unsigned>(c.target)},{"route_pending",c.route_pending}});}
        return Json{{"tick",w.ticks()},{"funds",w.treasury()},{"construction",w.construction_spent_total()},
            {"taxes",w.taxes_collected_total()},{"maintenance",w.maintenance_spent_total()},
            {"installed_rate",projection.installed_rate},{"upkeep_interval",w.original_worker_upkeep_interval()},
            {"projection_horizon_ticks",projection.horizon_ticks},{"next_bill_tick",projection.next_bill_tick?Json(*projection.next_bill_tick):Json(nullptr)},
            {"projected_interval_cost",projection.interval_cost?Json(*projection.interval_cost):Json(nullptr)},
            {"population",w.total_population()},{"workers_supply",w.workforce_supply()},
            {"workers_used",w.workforce_used()},{"workers_active",w.active_workforce_required()},{"workers_installed",w.workforce_required()},
            {"protected",w.protected_buildings()},{"burning",w.burning_buildings()},{"watches",watched}};
    };
    const auto capture=[&](const std::string& label) {
        h::valid(w);const auto manual=directory/(label+".save.json");l::save::write_save(manual,context.document(w),context.map.data,context.map.mask);
        const auto doc=l::save::read_save(manual);auto restored=context.restore(doc);l::check(restored.snapshot()==w.snapshot(),"Bootstrap canonical58 restore changed authority");
        const auto roundtrip=directory/(label+".roundtrip.json");l::save::write_save(roundtrip,context.document(restored),context.map.data,context.map.mask);
        const auto bytes=l::q::f::read_text(manual);l::check(l::q::f::read_text(roundtrip)==bytes,"Bootstrap full canonical58 bytes differ");
        recovery.capture(label,doc,context.map.mask,w,manual,[&](const auto& value){return context.restore(value);});
        Json cp={{"label",label},{"file",variant+"/"+manual.filename().string()},{"tick",w.ticks()},{"sequence",w.command_sequence()},
            {"sha256",sha256(bytes)},{"canonical_roundtrip_exact",true},{"recovery_exact",true},{"facts",sample()}};
        if(prior) {
            const auto old=std::find_if(replay_inputs.begin(),replay_inputs.end(),[&](const auto& r){return r.path==o.replay/variant/manual.filename();});
            l::check(old!=replay_inputs.end()&&old->bytes==bytes&&prior->at("checkpoints").at(checkpoints.size())==cp,"Independent bootstrap process differs in full canonical58 bytes/facts");
        }
        checkpoints.push_back(std::move(cp));paired=std::move(restored);
        std::cout<<"Bootstrap "<<variant<<" "<<label<<" tick="<<w.ticks()<<" funds="<<w.treasury()<<std::endl;
    };
    try {
        scene=bootstrap_setup(w,variant,commands,starter);minimum_funds=std::min(minimum_funds,w.treasury());
        for(const auto id:scene.core){const auto deadline=w.building(id).placed_tick+sim::Rules::fire_risk_step_ticks*sim::Rules::fire_risk_threshold;
            core_rows.push_back({{"id",static_cast<unsigned>(id)},{"kind",static_cast<unsigned>(w.building(id).kind)},{"placed_tick",w.building(id).placed_tick},{"first_deadline",deadline}});
            horizon=std::max(horizon,deadline+600);}
        l::write(directory/"core-before-ticks.json",core_rows);l::write(directory/"commands.json",commands);samples.push_back(sample());capture("paid-zero");
        for(const auto id:scene.homes)consumed_before.emplace(id,t::stock(w,id).consumed[0]);
        while(w.ticks()<12000) {
            w.tick();minimum_funds=std::min(minimum_funds,w.treasury());if(paired){paired->tick();l::check(paired->snapshot()==w.snapshot(),"Bootstrap restored ordinary continuation diverged");}
            for(const auto& b:w.buildings())if(w.building_on_fire(b.id)&&incidents.emplace(b.id,b.fire_until_tick).second)
                fires.push_back({{"id",static_cast<unsigned>(b.id)},{"tick",w.ticks()},{"until",b.fire_until_tick},
                    {"core",std::find(scene.core.begin(),scene.core.end(),b.id)!=scene.core.end()},{"operating",b.operating_enabled}});
            for(const auto& a:w.original_production_state()->fire_protection->arrivals)
                if(std::find(scene.core.begin(),scene.core.end(),a.trip.target)!=scene.core.end()&&!visits.contains(a.trip.target))
                    visits.emplace(a.trip.target,Json{{"id",static_cast<unsigned>(a.trip.target)},{"arrival_tick",a.tick},{"dispatch_tick",a.trip.dispatched_tick},
                        {"courier",static_cast<unsigned>(a.trip.courier_id)},{"owner",static_cast<unsigned>(a.trip.owner)},{"extinguished",a.extinguished},{"return_tick",nullptr}});
            for(auto& [id,row]:visits)if(row["return_tick"].is_null()) {
                const auto& c=w.courier(static_cast<sim::CourierId>(row["courier"].get<unsigned>()));
                if(c.phase==sim::CourierPhase::IdleAtWorkshop&&c.target==id&&w.ticks()>row["arrival_tick"].get<std::uint64_t>()) {
                    row["return_tick"]=w.ticks();if(!first_return)first_return=w.ticks();
                }
            }
            if(!inflight)for(const auto watch:scene.watches){const auto& c=w.courier(t::channel(w,watch,sim::CourierRole::FireInspector));
                if(c.phase==sim::CourierPhase::ToWarehouse&&c.edge_progress){capture("inspector-inflight");inflight=true;break;}}
            if(first_return&&!return_capture){capture("inspector-complete-return");return_capture=true;}
            if(!full_staff_tick&&w.total_population()>0&&std::all_of(scene.core.begin(),scene.core.end(),[&](Id id){
                return w.building(id).operating_enabled&&!w.building_on_fire(id)&&w.workers_assigned(id)==w.workforce_required(id);}))full_staff_tick=w.ticks();
            if(!source_return_tick)for(const auto& field:w.physical_food_growers_state()->fields)if(field.field_id==scene.wheat&&field.returned)source_return_tick=w.ticks();
            if(source_return_tick&&!market_arrival_tick&&t::stock(w,scene.market).received[0])market_arrival_tick=w.ticks();
            if(market_arrival_tick&&house==Id{})for(const auto id:scene.homes)if(t::stock(w,id).received[0]){house=id;house_arrival_tick=w.ticks();break;}
            if(house!=Id{}&&!consumption_tick&&t::stock(w,house).consumed[0]>consumed_before.at(house)&&w.ticks()>=house_arrival_tick&&
                std::any_of(w.original_economy_state()->houses.begin(),w.original_economy_state()->houses.end(),[&](const auto& x){return x.building_id==house&&x.house.occupants>0;}))consumption_tick=w.ticks();
            for(const auto id:scene.homes)consumed_before.at(id)=t::stock(w,id).consumed[0];
            if(consumption_tick&&!food_capture){capture("same-house-wheat-consumed");food_capture=true;}
            if(variant=="no-watch"&&w.ticks()==1900){const auto before=w.snapshot();const auto guide=sim::inspect_city_start(w);
                warning=guide.original_bootstrap&&!guide.fire_warning.empty()&&guide.fire_watches.empty()&&w.snapshot()==before;capture("warning-before-fire");}
            if(variant=="no-watch"&&w.ticks()==2000){active_fire=w.building_on_fire(scene.homes.front());capture("active-natural-fire");}
            if(w.ticks()%51==0)samples.push_back(sample());
            bool returned=visits.size()==scene.core.size();for(const auto& [id,row]:visits){(void)id;returned&=!row["return_tick"].is_null();}
            if(w.ticks()>=horizon&&(variant=="no-watch"||(returned&&consumption_tick)))break;
        }
        capture("final-horizon");Json first_visits=Json::array();bool timely=visits.size()==scene.core.size(),returned=timely;
        for(const auto& core:core_rows){const auto id=static_cast<Id>(core.at("id").get<unsigned>());const auto at=visits.find(id);
            if(at==visits.end()){timely=false;returned=false;continue;}first_visits.push_back(at->second);
            timely&=at->second.at("arrival_tick").get<std::uint64_t>()<=core.at("first_deadline").get<std::uint64_t>();returned&=!at->second.at("return_tick").is_null();}
        bool first_core_fire=false;for(const auto& fire:fires)if(fire.at("core").get<bool>()) {
            const auto id=fire.at("id");const auto at=std::find_if(core_rows.begin(),core_rows.end(),[&](const auto& c){return c.at("id")==id;});
            if(at!=core_rows.end()&&fire.at("tick").get<std::uint64_t>()<=at->at("first_deadline").get<std::uint64_t>())first_core_fire=true;
        }
        const bool control=variant=="no-watch";
        const bool passed=minimum_funds>=0&&w.ticks()>=horizon&&(control?
            warning&&active_fire&&w.original_production_state()->fire_protection->arrivals.empty()&&!w.building_on_fire(scene.homes.front())&&!w.building_fire_protected(scene.homes.front()):
            timely&&returned&&!first_core_fire&&inflight&&first_return&&full_staff_tick&&source_return_tick&&market_arrival_tick>source_return_tick&&
                house_arrival_tick>market_arrival_tick&&consumption_tick>=house_arrival_tick);
        Json result={{"variant",variant},{"status",passed?"PASS":"FAIL"},{"acceptance",control?"EXPECTED_UNPROTECTED_FIRE_CONTROL":"PROTECTED_CORE_BOOTSTRAP"},
            {"criteria",criteria},{"starter",starter},{"commands",commands},
            {"core_before_ticks",core_rows},{"first_core_visits",first_visits},{"first_core_visits_timely",timely},{"all_first_core_visits_returned",returned},
            {"core_fire_through_first_deadlines",first_core_fire},{"fires",fires},{"minimum_funds",minimum_funds},{"final",sample()},
            {"required_minimum_horizon",horizon},{"first_complete_return_tick",first_return},{"full_active_staffing_tick",full_staff_tick},{"final_tick",w.ticks()},
            {"food",{{"field",static_cast<unsigned>(scene.wheat)},{"farm",static_cast<unsigned>(scene.farm)},{"market",static_cast<unsigned>(scene.market)},
                {"house",static_cast<unsigned>(house)},{"source_return_tick",source_return_tick},{"market_arrival_tick",market_arrival_tick},
                {"house_arrival_tick",house_arrival_tick},{"same_house_consumption_tick",consumption_tick}}},
            {"no_watch_warning_before_fire",warning},{"actual_no_watch_ignition",active_fire},{"checkpoints",checkpoints},{"recovery",recovery.report()},
            {"separate_process_exact",prior!=nullptr},{"snapshot_stock_funds_population_or_timer_injection",false}};
        l::write(directory/"samples.json",samples);l::write(directory/"report.json",result);
        if(prior)l::check(commands==prior->at("commands")&&core_rows==prior->at("core_before_ticks")&&fires==prior->at("fires")&&
            first_visits==prior->at("first_core_visits")&&result.at("food")==prior->at("food")&&w.ticks()==prior->at("final_tick"),"Independent bootstrap command/core/fire/physical-sink chronology differs");
        return result;
    }catch(const std::exception& e){
        if(!fs::exists(directory/"commands.json"))l::write(directory/"commands.json",commands);
        if(!fs::exists(directory/"report.json")){l::write(directory/"report.json",{{"variant",variant},{"status","FAIL"},{"reason",e.what()},
            {"tick",w.ticks()},{"funds",w.treasury()},{"actual",sample()},{"criteria",criteria},{"commands",commands},{"checkpoints",checkpoints},{"fires",fires}});}
        throw;
    }
}
int bootstrap_proof(const Options& o) {
    Input model(o.data/"Model/EmperorBuildingModels.txt"),source(o.data/o.map);HempContext context(o.data,o.map);
    l::check(o.map=="Cities/Chengdu.map"&&context.terrain->source_map_sha256()=="cd80cd69f881fbc87782d121f9d79f926d6c42b8df56d2419364165448aa965e"&&
        context.model->difficulty()==orig::Difficulty::Normal,"Bootstrap proof requires the predeclared actual Normal Chengdu source");
    Json variants=Json::array(),prior;std::vector<Input> replay_inputs;std::vector<fs::path> replay_paths;
    const auto inventory=[&] {std::vector<fs::path> paths;std::uintmax_t bytes=0;
        for(const auto& item:fs::recursive_directory_iterator(o.replay)){l::no_symlinks(item.path());if(item.is_directory())continue;
            l::check(item.is_regular_file()&&paths.size()<256,"Bootstrap replay tree must be bounded ordinary evidence");
            bytes+=item.file_size();l::check(bytes<=256U*1024U*1024U,"Bootstrap replay tree exceeds256 MiB");paths.push_back(item.path());}
        std::sort(paths.begin(),paths.end());return paths;};
    if(!o.replay.empty()) {
        l::check(fs::is_directory(o.replay)&&!p::below(o.output,o.replay)&&!p::below(o.replay,o.output)&&
            !p::below(o.data,o.replay)&&!p::below(o.replay,o.data),"Bootstrap Creator/Replay/Original roots must be disjoint");
        replay_paths=inventory();for(const auto& path:replay_paths)replay_inputs.emplace_back(path);
        const auto report=std::find_if(replay_inputs.begin(),replay_inputs.end(),[&](const auto& r){return r.path==o.replay/"report.json";});
        l::check(report!=replay_inputs.end(),"Bootstrap replay lacks Creator report");prior=Json::parse(report->bytes);
        l::check(prior.at("format")=="openemperor-paid-fire-bootstrap-proof-v1"&&prior.at("status")=="PASS"&&
            prior.at("criteria")==bootstrap_criteria()&&prior.at("map_sha256")==context.terrain->source_map_sha256()&&
            prior.at("model_sha256")==context.model->provenance().sha256&&prior.at("variants").size()==3,"Bootstrap replay contract/input/finite inventory differs");
    }
    bool passed=true;try {
        for(const auto name:{"paid","empty","no-watch"}) {
            const Json* previous=nullptr;if(!prior.is_null())for(const auto& row:prior.at("variants"))if(row.at("variant")==name)previous=&row;
            l::check(o.replay.empty()||previous,"Independent bootstrap lacks one declared variant");
            auto row=bootstrap_variant(o,context,name,previous,replay_inputs);passed&=row.at("status")=="PASS";variants.push_back(std::move(row));
        }
        model.unchanged();source.unchanged();for(const auto& row:replay_inputs)row.unchanged();if(!o.replay.empty())l::check(inventory()==replay_paths,"Creator tree changed during bootstrap Replay");
        l::write(o.output/"report.json",{{"format","openemperor-paid-fire-bootstrap-proof-v1"},{"status",passed?"PASS":"FAIL"},
            {"rule",42},{"policy",3},{"schema",58},{"map",o.map.generic_string()},{"map_sha256",context.terrain->source_map_sha256()},
            {"model_sha256",context.model->provenance().sha256},{"criteria",bootstrap_criteria()},{"variants",variants},
            {"source_bytes_mode_mtime_unchanged",true},{"separate_process_exact",!o.replay.empty()},
            {"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"},{"economic_stability","NOT_ESTABLISHED"}});
        l::check(passed,"Actual paid/empty bootstrap failed predeclared criteria; full measurements retained");return 0;
    }catch(const std::exception& e) {
        model.unchanged();source.unchanged();for(const auto& row:replay_inputs)row.unchanged();
        if(!fs::exists(o.output/"report.json")){l::write(o.output/"report.json",{{"format","openemperor-paid-fire-bootstrap-proof-v1"},{"status","FAIL"},
            {"reason",e.what()},{"criteria",bootstrap_criteria()},{"variants",variants},{"source_bytes_mode_mtime_unchanged",true}});}
        throw;
    }
}
struct MixedScene {
    Scene city;
    Id elite{},extra_home{},tea_house{};
    std::vector<Id> services,processors,neutral,core;
};
Json mixed_criteria() {
    return {{"format","openemperor-agriculture42-mixed-criteria-v1"},{"rule",42},{"policy",3},{"schema",58},
        {"difficulty","Normal"},{"raw7_house",1},{"maturity_ceiling",50000},{"continuation_ticks",20400},{"maximum_tick",70400},
        {"food_farms",2},{"food_fields",5},{"shrines_per_type",2},{"neutral_limit",4},
        {"body_hypothesis",60},{"channel_limit",58},{"installed_jobs_hypothesis",288},
        {"luxury_current_rows",{{"Tea_Common",10},{"Silk_Elite",14},{"Lacquerware_Elite",15}}},
        {"core_before_ticks",true},{"maturity_requires_operating_fully_staffed_unburning_core",true},
        {"supplement_early_booking_tick",640},{"finance","Signed observation; debt is retained, no universal sustainability claim"},
        {"authority","Fresh42 paid commands only; no old save promotion, stock, resident, timer or history injection"}};
}
MixedScene mixed_plan(const Context& context) {
    // Propose the established A-E recipe in a private, genuinely fresh42 World.
    // Rebuild the final command list on ANOTHER fresh World, omitting the third
    // Farm before it is ever purchased and remapping only command operands.
    auto prototype=plan(context,context.create());const auto initial_count=prototype.paid.commands.size();extend_plan(context,prototype);
    auto original=context.create();for(const auto& c:prototype.paid.commands)l::check(original.execute(c).accepted,"Mixed prototype ordinary command refused");
    std::set<Id> omitted{prototype.third_farm};for(const auto& field:original.agriculture_fields())if(field.farm_id==prototype.third_farm)omitted.insert(field.field_id);
    l::check(omitted.size()==3,"Mixed fresh two-Farm proposal must omit exactly one unused Farm and its two duplicate Fields");
    MixedScene result;auto w=context.create();p::Plan paid;paid.origin=prototype.paid.origin;paid.layout="fresh42-two-farm-five-fields-six-shrines-v1";
    std::map<Id,Id> remap;
    const auto mapped=[&](Id id){if(id==Id{})return id;const auto at=remap.find(id);l::check(at!=remap.end(),"Mixed command lost its actual paid parent mapping");return at->second;};
    const auto buy=[&](C type,sim::Cell at){sim::Command command{type,at};const auto checked=w.validate(command);
        l::check(checked.accepted,"Mixed fresh construction command="+std::to_string(static_cast<unsigned>(type))+" at="+
            std::to_string(at.x)+","+std::to_string(at.y)+": "+checked.reason);
        l::check(p::buy(w,paid,command),"Mixed actual paid construction refused");return *w.building_owner_at(at);};
    const auto pause=[&](Id id){l::check(p::buy(w,paid,sim::set_building_operation(id,false)),"Mixed optional installed job pause refused");};
    const auto insert_cluster=[&] {
        paid.farm=mapped(prototype.paid.farm);paid.market=mapped(prototype.paid.market);
        result.elite=buy(C::PlaceOriginalElitePlot,{120,132});result.extra_home=buy(C::PlaceHousehold,{130,144});
        for(const auto [type,at]:std::array<std::pair<C,sim::Cell>,8>{{
            {C::PlaceOriginalAncestorShrine,{118,134}},{C::PlaceOriginalDaoistShrine,{124,132}},
            {C::PlaceOriginalDaoistShrine,{127,134}},{C::PlaceOriginalBuddhistShrine,{121,136}},
            {C::PlaceOriginalBuddhistShrine,{123,136}},{C::PlaceOriginalMusicSchool,{127,136}},
            {C::PlaceOriginalAcrobatSchool,{126,131}},{C::PlaceServicePost,{119,139}}}}) {
            const auto id=buy(type,at);result.services.push_back(id);pause(id);
        }
        for(const auto at:std::array<sim::Cell,4>{{{122,130},{125,136},{124,134},{124,139}}})result.neutral.push_back(buy(C::PlaceOriginalInfluenceSource,at));
        result.services.push_back(buy(C::PlaceHealthPost,{113,132}));pause(result.services.back());
        for(const auto [type,at]:std::array<std::pair<C,sim::Cell>,5>{{
            {C::PlaceOriginalLoggingShed,{141,138}},{C::PlaceOriginalWeaver,{138,135}},
            {C::PlaceOriginalLacquerwareMaker,{140,135}},{C::PlaceClaySource,{142,135}},{C::PlacePottery,{144,135}}}}) {
            result.processors.push_back(buy(type,at));pause(result.processors.back());
        }
    };
    for(std::size_t n=0;n<prototype.paid.commands.size();++n) {
        if(n==initial_count){insert_cluster();}
        auto c=prototype.paid.commands[n];
        const auto old_owner=sim::placed_object(c.type)?original.building_owner_at(c.cell):std::optional<Id>{};
        if((old_owner&&omitted.contains(*old_owner))||((c.type==C::SetBuildingOperation||c.type==C::SetBuildingWorkforcePriority)&&omitted.contains(c.building_id)))continue;
        if(c.type==C::PlaceHousehold) {
            // Fresh paid proposal v3 swaps only the identities of these two
            // already proposed House sites. No resident or inventory is moved.
            if(c.cell==sim::Cell{113,136})c.cell={119,136};else if(c.cell==sim::Cell{119,136})c.cell={113,136};
            else if(c.cell==sim::Cell{122,136})c.cell={124,141};else if(c.cell==sim::Cell{125,136})c.cell={126,141};else if(c.cell==sim::Cell{128,136})c.cell={128,141};
            else if(c.cell==sim::Cell{120,139})c.cell={122,144};else if(c.cell==sim::Cell{124,139})c.cell={124,144};
            else if(c.cell==sim::Cell{126,139})c.cell={126,144};else if(c.cell==sim::Cell{128,139})c.cell={128,144};
        }else if(c.type==C::PlaceOriginalWaterWell&&c.cell==sim::Cell{107,139})c.cell={126,139};
        else if(c.type==C::PlaceOriginalAncestorShrine&&c.cell==sim::Cell{110,139})c.cell={118,132};
        else if(c.type==C::PlaceFireWatch&&c.cell==sim::Cell{119,139})c.cell={118,139};
        if(remap.contains(c.building_id))c.building_id=mapped(c.building_id);
        if(c.trade_gateway!=Id{})c.trade_gateway=mapped(c.trade_gateway);
        if(c.food_route_target!=Id{})c.food_route_target=mapped(c.food_route_target);
        const auto checked=w.validate(c);l::check(checked.accepted,"Mixed fresh recipe command at="+std::to_string(c.cell.x)+","+std::to_string(c.cell.y)+": "+checked.reason);
        l::check(p::buy(w,paid,c),"Mixed translated actual paid recipe refused");
        if(old_owner)remap.emplace(*old_owner,*w.building_owner_at(c.cell));
    }
    result.city=prototype;auto& city=result.city;
    const auto translate=[&](Id& id){id=omitted.contains(id)?Id{}:mapped(id);};
    for(auto* id:{&city.mill,&city.shop,&city.mine,&city.gateway,&city.warehouse1,&city.fourth_field,&city.soy_farm,&city.third_farm,
        &city.quay,&city.tent,&city.hemp,&city.hemp_field,&city.pump})translate(*id);
    const auto translate_list=[&](std::vector<Id>& rows){std::erase_if(rows,[&](Id id){return omitted.contains(id);});for(auto& id:rows)translate(id);};
    for(auto* rows:{&city.fields,&city.material_sources,&city.material_plants,&city.food_sources})translate_list(*rows);
    paid.farm=mapped(prototype.paid.farm);paid.market=mapped(prototype.paid.market);for(const auto id:prototype.paid.homes)paid.homes.push_back(mapped(id));paid.homes.push_back(result.extra_home);
    city.paid=std::move(paid);result.tea_house=mapped(static_cast<Id>(3));
    const auto road_buy=[&](sim::Cell cell){if(!road(w,cell)){const auto check=w.validate({C::PlaceRoad,cell});
        l::check(check.accepted,"Mixed protected-cluster connector at="+std::to_string(cell.x)+","+std::to_string(cell.y)+": "+check.reason);
        l::check(p::buy(w,city.paid,{C::PlaceRoad,cell}),"Mixed cluster paid connector refused");}};
    // Explicit ordinary roads approach the pending Elite from ABOVE its future
    // 4x4 body. Never use the currently empty expansion cells as a shortcut.
    for(int y=129;y<=137;++y){road_buy({115,y});}
    for(int x=116;x<=130;++x){road_buy({x,129});}
    for(const int x:{120,124})for(int y=130;y<=131;++y){road_buy({x,y});}
    road_buy({126,130});
    for(int y=130;y<=137;++y){road_buy({129,y});}
    for(const int y:{132,134})for(int x=116;x<=117;++x){road_buy({x,y});}
    // All requested bodies now occupy their actual sites; road proposals cannot
    // silently consume a later provider footprint or a reserved Elite plot.
    for(const auto id:result.services)l::check(connect(w,city.paid,id),"Mixed service cluster has no actual paid road connection");
    for(const auto id:result.processors)l::check(connect(w,city.paid,id),"Mixed processing source has no actual paid road connection");
    l::check(connect(w,city.paid,mapped(static_cast<Id>(10)))&&connect(w,city.paid,result.elite),"Mixed primary Ancestor/Elite lacks a real road connection");
    for(const auto& b:w.buildings())if(b.placed&&!sim::original_house_kind(b.kind)&&b.kind!=sim::Object::OriginalInfluenceSource&&
        b.kind!=sim::Object::OriginalHempField&&!sim::original_industry_plant(b.kind)&&
        b.kind!=sim::Object::OriginalWheatField&&b.kind!=sim::Object::OriginalMilletField&&b.kind!=sim::Object::OriginalRiceField&&
        b.kind!=sim::Object::OriginalCabbageField&&b.kind!=sim::Object::OriginalSoybeanField)result.core.push_back(b.id);
    l::check(w.ticks()==0&&!w.total_population()&&city.paid.homes.front()==static_cast<Id>(1)&&w.agriculture_farms().size()==2&&w.agriculture_fields().size()==5&&
        w.buildings().size()==60&&t::channels(w)==58&&w.workforce_required()==288&&w.treasury()>0,
        "Mixed fresh resource hypotheses differed: bodies="+std::to_string(w.buildings().size())+" channels="+std::to_string(t::channels(w))+" jobs="+std::to_string(w.workforce_required()));
    l::check(fields_reachable(w),"Mixed final layout blocked a real Food Grower route");t::valid(w);return result;
}

Json encode_mixed(const MixedScene& s) {
    return {{"format","openemperor-agriculture42-mixed-plan-v1"},{"rule",42},{"schema",58},
        {"scene",encode(s.city)},{"elite",static_cast<unsigned>(s.elite)},{"extra_home",static_cast<unsigned>(s.extra_home)},
        {"tea_house",static_cast<unsigned>(s.tea_house)},{"services",ids(s.services)},{"processors",ids(s.processors)},
        {"neutral",ids(s.neutral)},{"core",ids(s.core)}};
}
MixedScene decode_mixed(const Json& j) {
    l::check(j.at("format")=="openemperor-agriculture42-mixed-plan-v1"&&j.at("rule")==42&&j.at("schema")==58,"Exact fresh42 command recipe required");
    MixedScene s;s.city=decode_scene(j.at("scene"));s.elite=static_cast<Id>(j.at("elite").get<unsigned>());
    s.extra_home=static_cast<Id>(j.at("extra_home").get<unsigned>());s.tea_house=static_cast<Id>(j.at("tea_house").get<unsigned>());
    s.services=decode_ids(j.at("services"));s.processors=decode_ids(j.at("processors"));s.neutral=decode_ids(j.at("neutral"));s.core=decode_ids(j.at("core"));return s;
}
Json mixed_core(const sim::World& w,const MixedScene& scene,bool before=false) {
    Json rows=Json::array();for(const auto id:scene.core) {
        const auto& b=w.building(id);Json row={{"id",static_cast<unsigned>(id)},{"kind",static_cast<unsigned>(b.kind)},
            {"cell",{b.cell.x,b.cell.y}},{"required",w.workforce_required(id)}};
        if(!before){row["operating"]=b.operating_enabled;row["staffed"]=w.building_staffed(id);row["burning"]=w.building_on_fire(id);row["assigned"]=w.workers_assigned(id);}
        rows.push_back(std::move(row));
    }return rows;
}
Json mixed_sample(const sim::World& w,const MixedScene& scene) {
    Json houses=Json::array();for(const auto& h:w.original_economy_state()->houses) {
        const auto& f=t::stock(w,h.building_id);std::array<std::uint64_t,orig::goods_count> goods{};
        for(const auto& c:w.original_production_state()->house_consumption)if(c.building_id==h.building_id)goods=c.consumed;
        houses.push_back({{"house",static_cast<unsigned>(h.building_id)},{"type",static_cast<unsigned>(h.house.type)},
            {"population",h.house.occupants},{"amounts",f.amounts},{"received",f.received},{"consumed",f.consumed},
            {"missed_demands",f.missed_demands},{"goods_consumed",goods},{"burning",w.building_on_fire(h.building_id)},
            {"goods_stock",l::matrix::state(h.house)},{"desirability",w.original_house_influence_value(h.building_id)}});
    }
    Json food=Json::array();for(const auto& f:w.processed_food_state()->stocks)food.push_back({{"owner",static_cast<unsigned>(f.building_id)},
        {"held",f.amounts},{"received",f.received},{"departed",f.departed},{"returned",f.returned},{"consumed",f.consumed}});
    Json cargo=Json::array();for(const auto& trip:w.processed_food_state()->trips)if(t::cargo(trip)>0)cargo.push_back({
        {"courier",static_cast<unsigned>(trip.transfer.courier_id)},{"sequence",trip.transfer.sequence},{"source",static_cast<unsigned>(trip.source)},
        {"target",static_cast<unsigned>(trip.target)},{"loaded",trip.loaded},{"delivered",trip.delivered},{"returned",trip.returned}});
    Json balances=Json::array();for(unsigned g=0;g<orig::goods_count;++g) {
        const auto b=w.original_goods_balance(static_cast<orig::Goods>(g));l::check(b.conserved,"Mixed Goods conservation failed");
        balances.push_back({{"good",g},{"produced",b.totals.produced},{"consumed",b.totals.consumed},{"held",b.stock},{"cargo",b.cargo},
            {"incoming",b.incoming_reserved},{"source_reserved",b.source_reserved}});
    }
    Json aux=Json::array();for(unsigned g=0;g<sim::original_aux_material_count;++g){const auto b=w.original_auxiliary_balance(static_cast<sim::OriginalAuxMaterial>(g));
        l::check(b.conserved,"Mixed auxiliary conservation failed");aux.push_back({{"material",g},{"produced",b.produced},{"held",b.stock},{"cargo",b.cargo},
            {"consumed",b.consumed},{"incoming",b.incoming_reserved},{"source_reserved",b.source_reserved}});}
    return {{"tick",w.ticks()},{"funds",w.treasury()},{"taxes",w.taxes_collected_total()},{"upkeep",w.maintenance_spent_total()},
        {"construction",w.construction_spent_total()},{"required",w.workforce_required()},{"active_required",w.active_workforce_required()},
        {"used",w.workforce_used()},{"supply",w.workforce_supply()},{"core",mixed_core(w,scene)},{"houses",houses},
        {"food_held",food},{"food_cargo",cargo},{"goods",balances},{"auxiliary",aux},
        {"supplements",{{"mill",t::supplements(w,scene.city.mill).amounts},{"mine",t::supplements(w,scene.city.mine).amounts},
            {"recipe_consumed",t::supplements(w,scene.city.mill).recipe_consumed},{"orders",w.salt_spices_meals_state()->orders.size()}}}};
}
int mixed_proof(const Options& o) {
    Input model(o.data/"Model/EmperorBuildingModels.txt"),source(o.data/o.map);Context context(o.data,o.map,true);
    l::check(o.map=="Cities/Chengdu.map"&&sha256(source.bytes)=="cd80cd69f881fbc87782d121f9d79f926d6c42b8df56d2419364165448aa965e"&&
        sha256(model.bytes)=="7e51df8cd49ab39fea7397b7c1a9e7edefdc98a8f09b5e2139987346b4b972e6","Require predeclared Normal Chengdu/model bytes");
    std::vector<Input> prior_inputs;
    if(!o.replay.empty()) {
        std::uintmax_t total=0;
        for(const auto& entry:fs::recursive_directory_iterator(o.replay)) {
            l::check(!entry.is_symlink()&&(entry.is_directory()||entry.is_regular_file()),"Mixed Creator must contain ordinary files/directories only");
            if(entry.is_regular_file()){total+=entry.file_size();l::check(prior_inputs.size()<512&&total<=512U*1024U*1024U,"Mixed Creator exceeds finite evidence bound");prior_inputs.emplace_back(entry.path());}
        }
        l::check(!prior_inputs.empty(),"Mixed Replay requires a complete Creator tree");
    }
    MixedScene scene=o.replay.empty()?mixed_plan(context):decode_mixed(Json::parse(l::q::f::read_text(o.replay/"plan.json")));
    auto& city=scene.city;auto w=context.create();Json commands=Json::array(),checkpoints=Json::array(),samples=Json::array();
    const auto criteria=mixed_criteria();l::write(o.output/"criteria-before-ticks.json",criteria);l::write(o.output/"plan.json",encode_mixed(scene));
    // Separately declared ordinary-player controller hypothesis for the fresh
    // rerun. Both earlier failed50000 cities are immutable evidence, never save seeds.
    l::write(o.output/"controller-before-ticks.json",{{"format","mixed42-paid-controller-v3"},{"tea_house",3},
        {"fresh_house_sites",{{"House3",{119,136}},{"House5",{113,136}}}},
        {"layout_hypothesis","Swap only two paid House identities before purchase; actual original site set, bodies, channels and required jobs remain unchanged"},
        {"activation","After actual A-E and all five meal-grade House witnesses; Raw7 remains a complete maturity requirement"},
        {"warehouse1_future_route","Houses"},{"gateway_future_route","Houses"},{"shop_future_route","ParentMarket"},
        {"post_witness_requested_meal_grade",4},{"active_trips_and_batches","Existing commitments remain unchanged by ordinary commands"},
        {"maturity_ceiling",50000},{"maximum_tick",70400},{"supplement_reserves","Finite original orders/deposits remain unchanged"},
        {"scope","Unexecuted ordinary controller hypothesis; no stock, population, work, timer, paid ID or need grant"}});
    for(const auto& c:city.paid.commands)execute(w,c,commands,"fresh42-upfront-paid-plan");
    l::check(w.ticks()==0&&!w.total_population()&&w.buildings().size()==60&&t::channels(w)==58&&w.workforce_required()==288&&
        w.agriculture_farms().size()==2&&w.agriculture_fields().size()==5,"Mixed paid-zero actual resource/identity bound differs");
    const auto core_before=mixed_core(w,scene,true);l::write(o.output/"core-before-ticks.json",core_before);
    const auto initial_funds=w.treasury();std::int64_t minimum_funds=initial_funds;std::optional<sim::World> paired;
    oe_checkpoint_recovery::Proof recovery(o.output,context.map.data,sha256);std::set<std::string> captured;
    const auto capture=[&](const std::string& label) {
        l::check(captured.insert(label).second,"Duplicate selected mixed event");t::valid(w);
        const auto path=o.output/(label+".save.json");l::save::write_save(path,context.document(w),context.map.data,context.map.mask);
        const auto document=l::save::read_save(path);auto fresh=context.restore(document);l::check(fresh.snapshot()==w.snapshot(),"Mixed canonical58 fresh restore differs");
        const auto roundtrip=o.output/(label+".roundtrip.json");l::save::write_save(roundtrip,context.document(fresh),context.map.data,context.map.mask);
        const auto bytes=l::q::f::read_text(path);l::check(bytes==l::q::f::read_text(roundtrip),"Mixed canonical58 roundtrip bytes differ");
        recovery.capture(label,document,context.map.mask,w,path,[&](const auto& d){return context.restore(d);});
        if(!o.replay.empty())l::check(Input(o.replay/path.filename()).bytes==bytes,"Mixed independent process canonical58 payload differs");
        checkpoints.push_back({{"label",label},{"tick",w.ticks()},{"sequence",w.command_sequence()},{"file",path.filename().string()},
            {"sha256",sha256(bytes)},{"canonical_roundtrip_exact",true},{"recovery_exact",true}});
        std::cout<<"mixed42 checkpoint "<<label<<" tick="<<w.ticks()<<std::endl;
    };
    const auto act=[&](sim::Command c,const char* why){execute(w,c,commands,why);minimum_funds=std::min(minimum_funds,w.treasury());
        if(paired){l::check(paired->execute(c).accepted,"Mixed paired command refused");l::check(paired->snapshot()==w.snapshot(),"Mixed paired command diverged");}};
    const auto operate=[&](Id id,bool enabled){if(w.building(id).operating_enabled!=enabled)act(sim::set_building_operation(id,enabled),enabled?"resume-paid-source":"pause-paid-source");};
    const auto latest=[&](Id owner)->std::optional<sim::ProcessedFoodTrip>{for(const auto& trip:w.processed_food_state()->trips)if(trip.source==owner)return trip;return {};};
    const auto first_market_raw=[&](std::size_t g,Id expected){for(const auto& row:w.food_warehouses_state()->markets)if(row.market_id==city.paid.market)return row.first_received[g]&&row.first_received[g]->source==expected;return false;};
    const auto first_market_meal=[&](std::size_t g){const auto& row=t::market_history(w,city.paid.market);return row.first_meals[g]&&row.first_meals[g]->source==city.shop;};
    Json raw=Json::array(),meals=Json::array(),luxuries=Json::array();for(unsigned n=0;n<7;++n)raw.push_back(nullptr);for(unsigned n=0;n<5;++n)meals.push_back(nullptr);for(unsigned n=0;n<3;++n)luxuries.push_back(nullptr);
    Json controls={{"full_receiver",nullptr},{"future_policy",nullptr},{"road_cut",nullptr},{"loaded_return",nullptr}};
    l::Observation luxury;std::size_t prior_lux_consumption=0;std::optional<std::uint64_t> maturity;
    unsigned phase=0;std::uint8_t grade=1;std::array<bool,5> stages{};bool luxury_enabled=false,booked=false;
    Id direct_house{},direct_shop_house{};sim::ProcessedFoodAmounts direct_amounts{},direct_shop_amounts{};
    std::optional<sim::ProcessedFoodTrip> return_load,relay_load;std::optional<sim::Cell> cut;std::uint64_t cut_tick=0;
    bool cut_repaired=false,return_control_done=false;Json core_at_maturity=nullptr;
    struct HoldHouse {
        std::uint64_t ticks=0,devolutions=0,burning_ticks=0,evaluations=0,current_unmet=0,next_unmet=0;
        int minimum_population=0;unsigned initial_type=0;std::array<std::uint64_t,16> type_ticks{};
        sim::ProcessedFoodCounters received{},consumed{};std::array<std::uint64_t,orig::goods_count> goods{};
        std::uint64_t missed=0;
    };
    struct HoldCore {std::uint64_t paused_ticks=0,understaffed_ticks=0,burning_ticks=0;};
    std::map<Id,HoldHouse> held_houses;std::map<Id,HoldCore> held_core;
    const auto hold_report=[&] {
        Json houses=Json::array(),core=Json::array();
        for(const auto& [id,held]:held_houses) {
            const auto& stock=t::stock(w,id);auto received=stock.received,consumed=stock.consumed;
            for(std::size_t n=0;n<12;++n){received[n]-=held.received[n];consumed[n]-=held.consumed[n];}
            auto goods=held.goods;for(const auto& row:w.original_production_state()->house_consumption)if(row.building_id==id)
                for(std::size_t n=0;n<goods.size();++n){goods[n]=row.consumed[n]-held.goods[n];}
            houses.push_back({{"house",static_cast<unsigned>(id)},{"ticks",held.ticks},{"initial_type",held.initial_type},
                {"final_type",static_cast<unsigned>(w.original_housing_diagnosis(id).actual.type)},
                {"minimum_population",held.minimum_population},{"type_ticks_2_to_17",held.type_ticks},{"devolutions",held.devolutions},
                {"burning_ticks",held.burning_ticks},{"evaluations",held.evaluations},{"current_unmet_evaluations",held.current_unmet},
                {"next_unmet_evaluations",held.next_unmet},{"received_delta",received},{"consumed_delta",consumed},
                {"goods_consumed_delta",goods},{"missed_demands_delta",stock.missed_demands-held.missed}});
        }
        for(const auto& [id,held]:held_core)core.push_back({{"id",static_cast<unsigned>(id)},{"paused_ticks",held.paused_ticks},
            {"understaffed_ticks",held.understaffed_ticks},{"burning_ticks",held.burning_ticks}});
        return Json{{"houses",houses},{"core",core}};
    };
    const auto complete=[&](const Json& rows){return std::all_of(rows.begin(),rows.end(),[](const auto& r){return !r.is_null()&&r.contains("consumption_tick");});};
    const auto sample=[&]{if(samples.empty()||samples.back().at("tick")!=w.ticks())samples.push_back(mixed_sample(w,scene));};
    const auto write_progress=[&] {
        if(!fs::exists(o.output/"commands.json")){l::write(o.output/"commands.json",commands);}
        if(!fs::exists(o.output/"samples.json")){l::write(o.output/"samples.json",samples);}
        if(!fs::exists(o.output/"events.json")){l::write(o.output/"events.json",{{"raw_receipts",raw},{"meal_witnesses",meals},{"luxury_witnesses",luxuries},
            {"transitions",luxury.transitions},{"luxury_deliveries",luxury.deliveries},{"luxury_consumption",luxury.consumption},
            {"upstream",luxury.upstream},{"route_controls",controls}});}
    };
    capture("paid-zero");sample();
    try {
        while(w.ticks()<70400) {
            if(!booked&&w.ticks()==640) {
                // A normal eligible prepaid order. Restore the original logistics
                // pauses BEFORE the next tick; physical prepaid cargo still returns.
                const bool mill_enabled=w.building(city.mill).operating_enabled,gateway_enabled=w.building(city.gateway).operating_enabled;
                operate(city.mill,true);operate(city.gateway,true);
                const auto decision=w.validate(sim::import_spices(city.mill));
                l::check(decision.accepted,"Predeclared640 paid Spices prerequisite refused: "+decision.reason);
                act(sim::import_spices(city.mill),"early-actual-paid-finite-Spices");booked=true;capture("prepaid-spices");
                operate(city.mill,mill_enabled);operate(city.gateway,gateway_enabled);
            }
            std::map<Id,sim::ProcessedFoodStock> before_food;for(const auto& stock:w.processed_food_state()->stocks)before_food.emplace(stock.building_id,stock);
            std::map<std::pair<unsigned,std::uint64_t>,sim::ProcessedFoodAmounts> prior_delivered;
            for(const auto& trip:w.processed_food_state()->trips)prior_delivered[{static_cast<unsigned>(trip.transfer.courier_id),trip.transfer.sequence}]=trip.delivered;
            std::map<Id,orig::HouseState> before_houses;
            for(const auto& row:w.original_economy_state()->houses){before_houses.emplace(row.building_id,row.house);}
            luxury.before(w);w.tick();luxury.after(w);minimum_funds=std::min(minimum_funds,w.treasury());
            if(maturity) {
                for(const auto& row:w.original_economy_state()->houses) {
                    auto& held=held_houses.at(row.building_id);++held.ticks;
                    ++held.type_ticks.at(static_cast<unsigned>(row.house.type)-2);
                    held.devolutions+=row.house.type<before_houses.at(row.building_id).type;
                    held.burning_ticks+=w.building_on_fire(row.building_id);held.minimum_population=std::min(held.minimum_population,int(row.house.occupants));
                    for(const auto& history:w.original_production_state()->housing.houses)if(history.building_id==row.building_id&&
                        history.last_evaluation&&history.last_evaluation->tick==w.ticks()) {
                        ++held.evaluations;const auto& input=history.last_evaluation->input;const auto& rules=w.original_rules_model()->house_rules();
                        held.current_unmet+=!orig::needs_met(rules,orig::house_row(input.type),input);
                        if(const auto next=orig::evolve_target(input.type);next&&orig::is_elite(*next)==orig::is_elite(input.type))
                            held.next_unmet+=!orig::needs_met(rules,orig::house_row(*next),input);
                    }
                }
                for(const auto id:scene.core){auto& held=held_core.at(id);held.paused_ticks+=!w.building(id).operating_enabled;
                    held.understaffed_ticks+=!w.building_staffed(id);held.burning_ticks+=w.building_on_fire(id);}
            }
            if(paired){paired->tick();l::check(paired->snapshot()==w.snapshot(),"Mixed full20400 paired continuation diverged");}
            // Every receipt comes from an actual newly delivered typed trip.
            // Arrival occurs before the sole House consumption within a World tick.
            for(const auto& trip:w.processed_food_state()->trips)if(sim::original_house_kind(w.building(trip.target).kind)) {
                const auto old=prior_delivered.find({static_cast<unsigned>(trip.transfer.courier_id),trip.transfer.sequence});
                const sim::ProcessedFoodAmounts prior=old==prior_delivered.end()?sim::ProcessedFoodAmounts{}:old->second;
                const auto previous=before_food.find(trip.target);l::check(previous!=before_food.end(),"Real Food arrival lacks its prior sole stock account");
                const auto& stock=t::stock(w,trip.target);
                for(std::size_t g=0;g<12;++g)if(trip.delivered[g]>prior[g]&&((g<7&&trip.target==static_cast<Id>(1)&&raw[g].is_null())||(g>=7&&meals[g-7].is_null()))) {
                    Json row={{"slot",g},{"house",static_cast<unsigned>(trip.target)},{"arrival_tick",w.ticks()},
                        {"received_before",previous->second.received[g]},{"received_after",stock.received[g]},
                        {"consumed_before",previous->second.consumed[g]},{"courier",static_cast<unsigned>(trip.transfer.courier_id)},
                        {"source",static_cast<unsigned>(trip.source)},{"sequence",trip.transfer.sequence},{"arrival_population",w.household_population(trip.target)}};
                    l::check(w.household_population(trip.target)>0,"Typed receipt reached an unoccupied House");
                    if(g<7)raw[g]=std::move(row);else {row["grade"]=g-6;meals[g-7]=std::move(row);}
                }
            }
            for(auto* rows:{&raw,&meals})for(auto& row:*rows)if(!row.is_null()&&!row.contains("consumption_tick")) {
                const auto& stock=t::stock(w,static_cast<Id>(row.at("house").get<unsigned>()));const auto g=row.at("slot").get<std::size_t>();
                if(stock.consumed[g]>row.at("consumed_before").get<std::uint64_t>()){row["consumption_tick"]=w.ticks();row["consumed_after"]=stock.consumed[g];row["consumption_population"]=w.household_population(static_cast<Id>(row.at("house").get<unsigned>()));}
            }
            for(;prior_lux_consumption<luxury.consumption.size();++prior_lux_consumption) {
                const auto& event=luxury.consumption[prior_lux_consumption];
                for(std::size_t n=0;n<3;++n)if(luxuries[n].is_null()&&event.at("good")==static_cast<unsigned>(l::luxury_goods[n])&&
                    event.at("house")==static_cast<unsigned>(n==0?scene.tea_house:scene.elite)&&event.at("type")==std::array<unsigned,3>{10,14,15}[n]) {
                    for(const auto& arrival:luxury.deliveries)if(arrival.at("good")==event.at("good")&&arrival.at("target")==event.at("house")&&arrival.at("tick")<=event.at("tick")) {
                        luxuries[n]={{"good",event.at("good")},{"house",event.at("house")},{"type",event.at("type")},
                            {"arrival_tick",arrival.at("tick")},{"consumption_tick",event.at("tick")},{"amount",event.at("amount")},
                            {"house_cumulative",event.at("house_cumulative")}};
                        capture(std::array<std::string,3>{"luxury-tea-common10","luxury-silk-elite14","luxury-lacquerware-elite15"}[n]);break;
                    }
                }
            }
            if(!captured.contains("loaded-spices-caravan"))for(const auto& order:w.salt_spices_meals_state()->orders)if(order.boundary_tick&&!order.completed_tick){capture("loaded-spices-caravan");break;}
            if(!captured.contains("loaded-salt-courier"))for(const auto& trip:w.salt_spices_meals_state()->trips)if(trip.resource==sim::SupplementResource::Salt&&trip.loaded>trip.delivered+trip.returned&&
                w.courier(trip.transfer.courier_id).phase==sim::CourierPhase::ToWarehouse){capture("loaded-salt-courier");break;}
            const auto wh1=latest(city.warehouse1),shop=latest(city.shop);
            if(phase==0&&t::stock(w,city.warehouse1).amounts[0]==4) {
                const auto& stock=t::stock(w,city.warehouse1);
                controls["full_receiver"]={{"tick",w.ticks()},{"receiver",static_cast<unsigned>(city.warehouse1)},
                    {"slot",0},{"held",stock.amounts[0]},{"limit",4},{"received",stock.received[0]},
                    {"whole_held",sim::food_batch::volume(stock.amounts)},{"scope","Actual Warehouse per-kind4 receiver headroom; stock is physical Farm arrivals"}};
                capture("full-warehouse-receiver");for(const auto id:city.food_sources){operate(id,false);}operate(city.gateway,true);phase=1;
            }
            if(phase==1&&wh1&&wh1->target==city.gateway&&t::cargo(*wh1)>0&&!return_load&&!return_control_done&&
                w.courier(wh1->transfer.courier_id).phase==sim::CourierPhase::ToWarehouse&&w.courier(wh1->transfer.courier_id).edge_progress>0) {
                const auto actor=w.courier(wh1->transfer.courier_id);return_load=*wh1;
                act(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Houses),"loaded-future-policy-only");
                l::check(t::trip(w,actor.id)==*return_load&&w.courier(actor.id).path==actor.path&&w.courier(actor.id).edge_progress==actor.edge_progress&&
                    w.courier(actor.id).path_vertex==actor.path_vertex&&w.courier(actor.id).target==actor.target,"Future policy rewrote committed relay cargo/target/begun path");
                controls["future_policy"]={{"tick",w.ticks()},{"owner",static_cast<unsigned>(city.warehouse1)},{"courier",static_cast<unsigned>(actor.id)},
                    {"sequence",wh1->transfer.sequence},{"committed_target",static_cast<unsigned>(wh1->target)},{"loaded",wh1->loaded},{"unchanged_trip_path_edge",true}};
                operate(city.warehouse1,false);capture("loaded-source-return");
            }
            if(return_load&&!return_control_done) {
                const auto& trip=t::trip(w,return_load->transfer.courier_id);
                if(trip.phase==sim::OriginalGoodsTransferPhase::Returned&&trip.transfer==return_load->transfer) {
                    l::check(trip.returned==return_load->loaded&&trip.delivered==sim::ProcessedFoodAmounts{},"Paused actual source failed exact loaded return");
                    controls["loaded_return"]={{"tick",w.ticks()},{"owner",static_cast<unsigned>(trip.source)},
                        {"courier",static_cast<unsigned>(trip.transfer.courier_id)},{"sequence",trip.transfer.sequence},{"loaded",trip.loaded},{"returned",trip.returned},{"delivered",trip.delivered}};
                    capture("source-return-settled");act(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.gateway),"reopen-actual-acyclic-relay");operate(city.warehouse1,true);return_control_done=true;
                }
            }
            if(phase==1&&return_control_done&&wh1&&wh1->target==city.gateway&&t::cargo(*wh1)>0&&!relay_load) {
                const auto actor=w.courier(wh1->transfer.courier_id);
                if(actor.edge_progress>0) {
                    for(std::size_t n=actor.path_vertex+2;n+1<actor.path.size();++n)if(w.validate({C::RemoveRoad,actor.path[n]}).accepted) {
                        auto proposed=w;
                        if(proposed.execute({C::RemoveRoad,actor.path[n]}).accepted&&!proposed.find_building_route(city.warehouse1,city.gateway)){cut=actor.path[n];break;}
                    }
                    l::check(cut.has_value(),"Actual loaded Chengdu relay has no removable disconnecting future Road");
                    relay_load=*wh1;cut_tick=w.ticks();act({C::RemoveRoad,*cut},"remove-real-future-relay-Road");capture("loaded-relay-road-cut");
                }
            }
            if(cut&&!cut_repaired&&w.ticks()>=cut_tick+70) {
                const auto& actor=w.courier(relay_load->transfer.courier_id);const auto& trip=t::trip(w,actor.id);
                l::check(actor.route_pending&&t::cargo(trip)==t::cargo(*relay_load)&&trip.transfer==relay_load->transfer&&trip.delivered==relay_load->delivered,
                    "Actual cut relay lost its physical cargo/reservation or silently arrived");
                controls["road_cut"]={{"tick",w.ticks()},{"cut_tick",cut_tick},{"cell",{cut->x,cut->y}},
                    {"courier",static_cast<unsigned>(actor.id)},{"sequence",trip.transfer.sequence},{"cargo",t::cargo(trip)},
                    {"route_pending",actor.route_pending},{"delivered",trip.delivered},{"incoming",w.advanced_food_logistics_status(city.gateway).incoming}};
                capture("blocked-relay-cargo");act({C::PlaceRoad,*cut},"pay-real-relay-road-repair");cut_repaired=true;
            }
            if(phase==1&&cut_repaired&&t::stock(w,city.gateway).received[0]>0) {
                l::check(t::warehouse_history(w,city.gateway).first_received[0]->source==city.warehouse1,"Actual relay bypassed first Warehouse");
                capture("relay-arrival");operate(city.paid.market,true);phase=2;
            }else if(phase==2&&t::house_consumed(w,0)>0&&first_market_raw(0,city.gateway)) {
                stages[0]=true;capture("relay-market-house-consumed");operate(city.paid.market,false);operate(city.gateway,false);
                act(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Houses),"direct-Warehouse-House-policy");operate(city.paid.farm,true);phase=3;
            }else if(phase==3) {
                if(direct_house==Id{}&&wh1&&wh1->phase==sim::OriginalGoodsTransferPhase::Completed&&sim::original_house_kind(w.building(wh1->target).kind)) {
                    direct_house=wh1->target;direct_amounts=wh1->delivered;capture("direct-warehouse-arrival");
                }
                bool consumed=false;if(direct_house!=Id{}){const auto& h=t::stock(w,direct_house);for(std::size_t g=0;g<7;++g)consumed|=direct_amounts[g]>0&&h.consumed[g]>h.received[g]-static_cast<std::uint64_t>(direct_amounts[g]);}
                if(consumed){stages[1]=true;capture("direct-warehouse-consumed");operate(city.warehouse1,false);operate(city.paid.market,true);operate(city.mill,true);operate(city.shop,true);phase=4;}
            }else if(phase==4&&!meals[grade-1].is_null()&&meals[grade-1].contains("consumption_tick")&&first_market_meal(grade-1)) {
                const auto receipt=sim::food_processing_first_completed_grade(t::mill(w,city.mill),grade);
                l::check(receipt&&receipt->batch.grade==grade&&receipt->batch.work==20U*grade,"Actual graded sink lacks its completed real-work recipe");
                capture("market-grade"+std::to_string(grade)+"-consumed");
                if(grade<4){++grade;if(grade==4){operate(city.soy_farm,true);}act(sim::set_mill_recipe(city.mill,grade),"next-real-meal-grade");}
                else {stages[2]=true;operate(city.soy_farm,false);operate(city.mine,true);operate(city.gateway,true);phase=5;}
            }else if(phase==5) {
                const auto& orders=w.salt_spices_meals_state()->orders;const bool settled=!orders.empty()&&orders.front().completed_tick.has_value();
                if(settled){operate(city.gateway,false);}
                const auto m=t::mill(w,city.mill);const auto raw_stock=t::stock(w,city.mill).amounts;unsigned distinct=0;for(std::size_t g=0;g<7;++g)distinct+=raw_stock[g]>0;
                if(settled&&m.requested_grade!=5&&!m.active&&raw_stock[4]==0&&distinct==3)act(sim::set_mill_recipe(city.mill,5),"three-base-Salt-Spices-Grade5");
                if(m.grade5.first_completions[1]&&!meals[4].is_null()&&meals[4].contains("consumption_tick")&&first_market_meal(4)) {
                    stages[3]=true;capture("grade5-market-consumed");act(sim::set_shop_meal_route(city.shop,sim::ShopMealRouteMode::DirectHouse),"real-direct-Shop-House-path");phase=6;
                }
            }else if(phase==6) {
                if(direct_shop_house==Id{}&&shop&&shop->phase==sim::OriginalGoodsTransferPhase::Completed&&shop->delivered[11]>0&&sim::original_house_kind(w.building(shop->target).kind)) {
                    direct_shop_house=shop->target;direct_shop_amounts=shop->delivered;capture("direct-shop-arrival");operate(city.paid.market,false);
                }
                if(direct_shop_house!=Id{}){const auto& h=t::stock(w,direct_shop_house);if(h.consumed[11]>h.received[11]-static_cast<std::uint64_t>(direct_shop_amounts[11])) {
                    stages[4]=true;capture("direct-shop-consumed");for(const auto id:city.food_sources){operate(id,true);}operate(city.fourth_field,true);
                    operate(city.hemp,true);operate(city.pump,true);for(const auto id:city.material_sources){operate(id,true);}
                    operate(city.gateway,true);operate(city.warehouse1,true);operate(city.paid.market,true);
                    act(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Houses),"post-relay-witness-near-Warehouse-Houses");
                    act(sim::set_warehouse_food_route(city.gateway,sim::WarehouseFoodRouteMode::Houses),"post-relay-witness-gateway-Houses");
                    act(sim::set_shop_meal_route(city.shop,sim::ShopMealRouteMode::ParentMarket),"mixed-Shop-parent-Market");phase=7;
                }}
            }
            if(phase==7&&!luxury_enabled) {
                // All A-E/grade witnesses precede this ordinary resumption.
                // Missing raw kinds still have to reach and be consumed by
                // House1 before joint maturity; no higher-row need is bypassed.
                for(const auto id:scene.core){operate(id,true);}luxury_enabled=true;capture("a-e-complete-luxury-start");
            }
            if(phase==7) {
                if(!maturity&&luxury_enabled&&complete(raw)&&complete(meals)&&complete(luxuries)&&all_origins(w)&&
                    std::all_of(scene.core.begin(),scene.core.end(),[&](Id id){return w.building(id).operating_enabled&&w.building_staffed(id)&&!w.building_on_fire(id);})) {
                    const auto tea=w.original_housing_diagnosis(scene.tea_house),elite=w.original_housing_diagnosis(scene.elite);
                    if(tea.actual.occupants>0&&static_cast<unsigned>(tea.actual.type)==10&&elite.actual.occupants>0&&
                        static_cast<unsigned>(elite.actual.type)==15&&elite.actual_footprint_side==4) {
                        maturity=w.ticks();core_at_maturity=mixed_core(w,scene);
                        for(const auto& row:w.original_economy_state()->houses) {
                            HoldHouse held;held.initial_type=static_cast<unsigned>(row.house.type);held.minimum_population=row.house.occupants;
                            const auto& stock=t::stock(w,row.building_id);held.received=stock.received;held.consumed=stock.consumed;held.missed=stock.missed_demands;
                            for(const auto& goods:w.original_production_state()->house_consumption)if(goods.building_id==row.building_id){held.goods=goods.consumed;}
                            held_houses.emplace(row.building_id,held);
                        }
                        for(const auto id:scene.core){held_core.emplace(id,HoldCore{});}
                        capture("mixed-maturity");sample();
                        paired=context.restore(l::save::read_save(o.output/"mixed-maturity.save.json"));
                    }
                }
                // Grades1-5 have already reached actual House consumption.
                // A normal fixed Grade4 request avoids repeatedly converting
                // high-quality raw Food into newly requested Grade1 meals.
                if(t::mill(w,city.mill).requested_grade!=4)act(sim::set_mill_recipe(city.mill,4),"post-witness-steady-Grade4");
            }
            if(w.ticks()%816==0){sample();}
            if(w.ticks()%503==0){t::valid(w);}
            if(maturity&&w.ticks()==*maturity+20400){capture("continued-20400");sample();break;}
            if(!maturity&&w.ticks()>=50000) {
                sample();capture("maturity-failed-50000");throw std::runtime_error("Predeclared50000 maturity ceiling missed phase="+std::to_string(phase)+
                    " raw7="+raw.dump()+" meals="+meals.dump()+" luxuries="+luxuries.dump()+" workers="+std::to_string(w.workforce_used())+"/"+std::to_string(w.active_workforce_required()));
            }
        }
        l::check(maturity&&w.ticks()==*maturity+20400&&std::all_of(stages.begin(),stages.end(),[](bool p){return p;})&&
            std::all_of(controls.begin(),controls.end(),[](const auto& r){return !r.is_null();})&&
            captured.contains("loaded-salt-courier")&&captured.contains("loaded-spices-caravan"),"Mixed proof missed actual route/supplement/sink/horizon obligations");
        sample();write_progress();t::valid(w);model.unchanged();source.unchanged();for(const auto& input:prior_inputs){input.unchanged();}
        if(!o.replay.empty())for(const auto* name:{"plan.json","criteria-before-ticks.json","controller-before-ticks.json","core-before-ticks.json","commands.json","events.json","samples.json"})
            l::check(Input(o.replay/name).bytes==l::q::f::read_text(o.output/name),"Mixed independent process command/event/telemetry differs");
        Json raw_received=Json::array(),raw_consumed=Json::array();const auto mature=context.restore(l::save::read_save(o.output/"mixed-maturity.save.json"));
        for(unsigned n=0;n<7;++n){raw_received.push_back(t::stock(mature,static_cast<Id>(1)).received[n]);raw_consumed.push_back(t::stock(mature,static_cast<Id>(1)).consumed[n]);}
        l::write(o.output/"report.json",{{"format","openemperor-agriculture42-mixed-proof-v1"},{"status","PASS"},{"rule",42},{"policy",3},{"schema",58},
            {"map",o.map.generic_string()},{"map_sha256",sha256(source.bytes)},{"model_sha256",sha256(model.bytes)},{"criteria",criteria},
            {"core_before_ticks",core_before},{"core_at_maturity",core_at_maturity},{"raw_house",1},{"raw_received",raw_received},{"raw_consumed",raw_consumed},
            {"raw_receipts",raw},{"meal_witnesses",meals},{"luxury_witnesses",luxuries},{"elite_house",static_cast<unsigned>(scene.elite)},
            {"tea_house",static_cast<unsigned>(scene.tea_house)},{"route_controls",controls},{"all_origins",all_origins(w)},{"house_continuation",hold_report()},
            {"maturity_tick",*maturity},{"final_tick",w.ticks()},{"continuation_ticks",20400},{"upfront_paid_commands",city.paid.commands.size()},
            {"retained_bodies",w.buildings().size()},{"retained_channels",t::channels(w)},{"jobs",w.workforce_required()},{"minimum_funds",minimum_funds},
            {"finance",{{"original_capital",12000},{"initial",initial_funds},{"final",w.treasury()},{"taxes",w.taxes_collected_total()},
                {"upkeep",w.maintenance_spent_total()},{"construction",w.construction_spent_total()},{"imports",w.supplement_status(city.mill).import_funds_spent}}},
            {"checkpoints",checkpoints},{"recovery",recovery.report()},{"source_bytes_mode_mtime_unchanged",true},{"separate_process_exact",!o.replay.empty()},
            {"snapshot_stock_funds_population_or_timer_injection",false},{"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"},{"economic_stability","NOT_ESTABLISHED"},
            {"claim_scope","One fresh supplied-source42 paid mixed city, concrete raw7/grades1-5/luxury sinks and exact20400 continuation. Signed debt, future shortages, fire and devolution are observations; no universal retention or Original parity."}});
        return 0;
    } catch(...) {
        sample();write_progress();model.unchanged();source.unchanged();for(const auto& input:prior_inputs){input.unchanged();}throw;
    }
}
} // namespace
int main(int argc,char** argv) {
    fs::path output;
    try {
        if(argc==2&&std::string_view(argv[1])=="--help"){std::cout<<usage<<'\n';return 0;}
        const auto o=options(argc,argv);output=o.output;if(o.mixed42_proof)return mixed_proof(o);if(o.bootstrap_proof)return bootstrap_proof(o);if(o.hemp_proof)return hemp_proof(o);if(o.shore_proof)return shore_proof(o);if(!o.actor_proof.empty())return actor_proof(o);
        Input model(o.data/"Model/EmperorBuildingModels.txt"),source(o.data/o.map);Context context(o.data,o.map);
        auto w=context.create();Scene city;std::optional<Input> prior;
        if(o.replay.empty()){city=plan(context,w);extend_plan(context,city);}else {prior.emplace(o.replay/"plan.json");city=decode_scene(Json::parse(prior->bytes));}
        l::write(output/"plan.json",encode(city));Json commands=Json::array(),checkpoints=Json::array();
        for(const auto& c:city.paid.commands)execute(w,c,commands,"paid-initial-plan");
        l::check(!w.ticks()&&!w.total_population()&&w.buildings().size()<=82&&t::channels(w)<=58,"Paid initial city granted work/people or exceeded unchanged bounds");
        oe_checkpoint_recovery::Proof recovery(output,context.map.data,sha256);
        const auto capture=[&](const std::string& label) {
            t::valid(w);const auto manual=output/(label+".save.json");l::save::write_save(manual,context.document(w),context.map.data,context.map.mask);
            const auto document=l::save::read_save(manual);auto restored=context.restore(document);l::check(restored.snapshot()==w.snapshot(),"Exact57 source-bound checkpoint changed World");
            const auto canonical=output/(label+".roundtrip.json");l::save::write_save(canonical,context.document(restored),context.map.data,context.map.mask);
            l::check(l::q::f::read_text(manual)==l::q::f::read_text(canonical),"Canonical57 checkpoint bytes differ");
            recovery.capture(label,document,context.map.mask,w,manual,[&](const auto& d){return context.restore(d);});
            if(!o.replay.empty()){Input previous(o.replay/manual.filename());l::check(previous.bytes==l::q::f::read_text(manual),"Independent Rule41 process checkpoint differs");previous.unchanged();}
            checkpoints.push_back({{"label",label},{"tick",w.ticks()},{"file",manual.filename().string()},{"canonical_roundtrip_exact",true},{"recovery_exact",true},{"separate_process_exact",!o.replay.empty()}});
            std::cout<<"checkpoint "<<label<<" tick="<<w.ticks()<<" bodies="<<w.buildings().size()<<" channels="<<t::channels(w)<<std::endl;
        };
        std::optional<sim::World> paired;std::set<std::string> events;unsigned phase=0;std::uint8_t grade=1;std::optional<std::uint64_t> maturity;
        Id direct_house{},direct_shop_house{};sim::ProcessedFoodAmounts direct_amounts{},direct_shop_amounts{};
        std::map<Id,std::pair<std::uint64_t,std::uint64_t>> fairness;std::array<bool,5> stages{};bool import_settled=false;
        std::int64_t minimum_funds=w.treasury();std::optional<std::int64_t> post_maturity_minimum;
        int maximum_workers_used=0,maximum_workforce_supply=0;Json shortage=nullptr;std::map<Id,std::uint64_t> previous_missed;
        const auto observe_budget=[&]{minimum_funds=std::min(minimum_funds,w.treasury());if(maturity)post_maturity_minimum=std::min(post_maturity_minimum.value_or(w.treasury()),w.treasury());
            maximum_workers_used=std::max(maximum_workers_used,w.workforce_used());maximum_workforce_supply=std::max(maximum_workforce_supply,w.workforce_supply());};
        const auto observe_shortage=[&]{for(const auto home:city.paid.homes){const auto& stock=t::stock(w,home);const auto missed=previous_missed[home];
            if(shortage.is_null()&&w.household_population(home)>0&&stock.missed_demands>missed)shortage={{"observed",true},{"house",static_cast<unsigned>(home)},
                {"shortage_tick",w.ticks()},{"phase_at_shortage",phase},{"missed_before",missed},{"missed_after",stock.missed_demands},
                {"received_before",received_all(w,home)},{"consumed_before",used_all(w,home)},{"amounts_at_shortage",stock.amounts},{"population_at_shortage",w.household_population(home)}};
            previous_missed[home]=stock.missed_demands;
            if(!shortage.is_null()&&!shortage.contains("recovery_tick")&&shortage.at("house")==static_cast<unsigned>(home)&&w.ticks()>shortage.at("shortage_tick").get<std::uint64_t>()&&
                stock.quality_witness&&stock.quality_witness->tick>shortage.at("shortage_tick").get<std::uint64_t>()&&
                received_all(w,home)>shortage.at("received_before").get<std::uint64_t>()&&used_all(w,home)>shortage.at("consumed_before").get<std::uint64_t>()) {
                const auto& arrival=*stock.quality_witness;shortage["recovery_tick"]=w.ticks();shortage["arrival_tick"]=arrival.tick;
                shortage["arrival_transfer"]={{"courier_id",static_cast<unsigned>(arrival.transfer.courier_id)},{"sequence",arrival.transfer.sequence}};
                shortage["arrival_source"]=static_cast<unsigned>(w.courier(arrival.transfer.courier_id).owner);shortage["received_after"]=received_all(w,home);shortage["consumed_after"]=used_all(w,home);
                shortage["scope"]="A real occupied-House missed-demand increment, then a later actual Food arrival and sole consumption event. Includes the staged Market pause; no universal steady-state claim.";
            }}};
        const auto act=[&](sim::Command c,const char* why){execute(w,c,commands,why);observe_budget();if(paired){const auto result=paired->execute(c);l::check(result.accepted,"Paired actual control refused");l::check(paired->snapshot()==w.snapshot(),"Paired control diverged");}};
        const auto operate=[&](Id id,bool enabled){if(w.building(id).operating_enabled!=enabled)act(sim::set_building_operation(id,enabled),enabled?"resume-paid-source":"pause-paid-source");};
        const auto event=[&](const char* name,bool condition){if(condition&&events.insert(name).second)capture(name);};
        const auto first_market_raw=[&](std::size_t g,Id expected){for(const auto& row:w.food_warehouses_state()->markets)if(row.market_id==city.paid.market)return row.first_received[g]&&row.first_received[g]->source==expected;return false;};
        const auto first_market_meal=[&](std::size_t g){const auto& row=t::market_history(w,city.paid.market);return row.first_meals[g]&&row.first_meals[g]->source==city.shop;};
        const auto latest=[&](Id owner)->std::optional<sim::ProcessedFoodTrip> {for(const auto& row:w.processed_food_state()->trips)if(row.source==owner)return row;return {};};
        capture("paid-empty");
        for(unsigned elapsed=0;elapsed<120000;++elapsed) {
            if((phase==5||phase==7)&&w.salt_spices_meals_state()->orders.size()<8&&t::supplements(w,city.mill).amounts[1]==0&&w.validate(sim::import_spices(city.mill)).accepted) {
                act(sim::import_spices(city.mill),"paid-finite-Spices-order");event("prepaid-spices",true);
            }
            w.tick();if(paired){paired->tick();l::check(paired->snapshot()==w.snapshot(),"Post-maturity20400 restored World diverged");}
            observe_budget();observe_shortage();
            const auto wh1=latest(city.warehouse1),wh2=latest(city.gateway),shop=latest(city.shop);
            event("loaded-warehouse-relay",phase==1&&wh1&&wh1->target==city.gateway&&t::cargo(*wh1)>0);
            event("loaded-warehouse-house",phase==3&&wh1&&sim::original_house_kind(w.building(wh1->target).kind)&&t::cargo(*wh1)>0);
            event("loaded-shop-market",phase>=4&&shop&&shop->target==city.paid.market&&t::cargo(*shop)>0);
            if(!w.salt_spices_meals_state()->orders.empty())event("loaded-spices-caravan",w.salt_spices_meals_state()->orders.back().boundary_tick&&!w.salt_spices_meals_state()->orders.back().completed_tick);
            event("loaded-grade5-market-house",phase>=5&&std::any_of(w.processed_food_state()->trips.begin(),w.processed_food_state()->trips.end(),[&](const auto& row){return row.source==city.paid.market&&row.loaded[11]>row.delivered[11]+row.returned[11];}));
            if(phase==0&&t::stock(w,city.warehouse1).received[0]>0) {
                l::check(t::warehouse_history(w,city.warehouse1).first_received[0]->source==city.paid.farm,"Relay origin bypassed real paid Farm");capture("warehouse1-input");
                for(const auto id:city.food_sources)operate(id,false);operate(city.gateway,true);phase=1;
            }else if(phase==1&&t::stock(w,city.gateway).received[0]>0) {
                l::check(t::warehouse_history(w,city.gateway).first_received[0]->source==city.warehouse1,"Warehouse relay bypassed actual input");capture("relay-arrival");operate(city.paid.market,true);phase=2;
            }else if(phase==2&&t::house_consumed(w,0)>0&&first_market_raw(0,city.gateway)) {
                stages[0]=true;capture("relay-market-house-consumed");operate(city.paid.market,false);operate(city.gateway,false);
                act(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Houses),"direct-Warehouse-House-policy");operate(city.paid.farm,true);phase=3;
            }else if(phase==3) {
                if(direct_house==Id{}&&wh1&&wh1->phase==sim::OriginalGoodsTransferPhase::Completed&&sim::original_house_kind(w.building(wh1->target).kind)) {
                    direct_house=wh1->target;direct_amounts=wh1->delivered;capture("direct-warehouse-arrival");
                }
                bool consumed=false;if(direct_house!=Id{}){const auto& h=t::stock(w,direct_house);for(std::size_t g=0;g<7;++g)consumed|=direct_amounts[g]>0&&h.consumed[g]>h.received[g]-static_cast<std::uint64_t>(direct_amounts[g]);}
                if(consumed){stages[1]=true;capture("direct-warehouse-consumed");operate(city.warehouse1,false);operate(city.paid.market,true);operate(city.mill,true);operate(city.shop,true);phase=4;}
            }else if(phase==4&&t::house_consumed(w,6+grade)>0&&first_market_meal(grade-1)) {
                capture("market-grade"+std::to_string(grade)+"-consumed");
                if(grade<4){++grade;if(grade==4)operate(city.soy_farm,true);act(sim::set_mill_recipe(city.mill,grade),"next-real-meal-grade");}
                else {stages[2]=true;operate(city.soy_farm,false);operate(city.mine,true);operate(city.gateway,true);phase=5;}
            }else if(phase==5) {
                const auto& orders=w.salt_spices_meals_state()->orders;if(!orders.empty()&&orders.back().completed_tick&&!import_settled){import_settled=true;operate(city.gateway,false);}
                const auto& m=t::mill(w,city.mill);const auto& raw=t::stock(w,city.mill).amounts;unsigned distinct=0;for(std::size_t g=0;g<7;++g)distinct+=raw[g]>0;
                if(import_settled&&m.requested_grade!=5&&!m.active&&raw[4]==0&&distinct==3)act(sim::set_mill_recipe(city.mill,5),"three-base-Salt-Spices-Grade5");
                event("active-grade5",m.active&&m.active->grade==5);
                if(m.grade5.first_completions[1]&&t::house_consumed(w,11)>0&&first_market_meal(4)) {
                    stages[3]=true;capture("grade5-market-consumed");act(sim::set_shop_meal_route(city.shop,sim::ShopMealRouteMode::DirectHouse),"retain-existing-direct-Shop-House-path");phase=6;
                }
            }else if(phase==6) {
                event("loaded-direct-shop-house",shop&&shop->loaded[11]>shop->delivered[11]+shop->returned[11]&&sim::original_house_kind(w.building(shop->target).kind));
                if(direct_shop_house==Id{}&&shop&&shop->phase==sim::OriginalGoodsTransferPhase::Completed&&shop->delivered[11]>0&&sim::original_house_kind(w.building(shop->target).kind)) {
                    direct_shop_house=shop->target;direct_shop_amounts=shop->delivered;capture("direct-shop-arrival");operate(city.paid.market,false);
                }
                if(direct_shop_house!=Id{}){const auto& h=t::stock(w,direct_shop_house);if(h.consumed[11]>h.received[11]-static_cast<std::uint64_t>(direct_shop_amounts[11])) {
                    stages[4]=true;capture("direct-shop-consumed");for(const auto id:city.food_sources)operate(id,true);operate(city.fourth_field,true);operate(city.hemp,true);operate(city.pump,true);for(const auto id:city.material_sources)operate(id,true);
                    operate(city.gateway,true);operate(city.warehouse1,true);operate(city.paid.market,true);
                    act(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.gateway),"acyclic-mixed-city-relay");
                    act(sim::set_shop_meal_route(city.shop,sim::ShopMealRouteMode::ParentMarket),"mixed-city-Shop-Market-policy");phase=7;
                }}
            }
            if(phase==7) {
                if(!maturity&&all_origins(w)&&std::all_of(city.paid.homes.begin(),city.paid.homes.end(),[&](Id id){return used_all(w,id)>0;})) {
                    maturity=w.ticks();observe_budget();capture("mixed-maturity");paired=context.restore(l::save::read_save(output/"mixed-maturity.save.json"));
                    for(const auto home:city.paid.homes)fairness[home]={used_all(w,home),received_all(w,home)};
                }
                const auto next=static_cast<std::uint8_t>(1+(w.ticks()/816)%5);if(t::mill(w,city.mill).requested_grade!=next)act(sim::set_mill_recipe(city.mill,next),"bounded-mixed-meal-grade-cycle");
                if(maturity&&w.ticks()>=*maturity+20400){capture("continued-20400");break;}
            }
            if(wh2)l::check(wh2->target!=city.warehouse1,"Automatic Warehouse ping-pong appeared despite directed acyclic policy");
            if(w.ticks()%503==0){t::valid(w);if(paired)*paired=sim::World::restore_advanced_food_logistics(paired->snapshot(),context.map.policy,context.model,context.terrain,context.boundary);}
        }
        l::check(std::all_of(stages.begin(),stages.end(),[](bool p){return p;})&&maturity&&w.ticks()==*maturity+20400,"Paid actual city failed A–E or full20400 post-maturity continuation");
        l::check(post_maturity_minimum&& !shortage.is_null()&&shortage.contains("recovery_tick"),"Actual scenario did not earn a real occupied-House shortage followed by later arrival and consumption");
        Json house_rows=Json::array();for(const auto home:city.paid.homes){const auto used=used_all(w,home)-fairness.at(home).first,received=received_all(w,home)-fairness.at(home).second;
            l::check(used>0&&received>0,"An occupied paid House permanently starved during the bounded continuation");house_rows.push_back({{"house",static_cast<unsigned>(home)},{"consumed_delta",used},{"received_delta",received},{"missed_demands",t::stock(w,home).missed_demands}});}
        t::valid(w);model.unchanged();source.unchanged();if(prior)prior->unchanged();
        l::write(output/"commands.json",commands);l::write(output/"report.json",{{"format","openemperor-advanced-food-logistics-acceptance-v1"},{"status","PASS"},{"rule",41},{"policy",3},{"schema",57},
            {"contract",sim::advanced_food_logistics_contract},{"contract_revision",1},{"map",o.map.generic_string()},{"A_warehouse_relay",stages[0]},{"B_warehouse_house",stages[1]},
            {"C_shop_market_house",stages[2]},{"D_grade5_market_house",stages[3]},{"E_direct_shop_house",stages[4]},
            {"all_supported_nine_plant_origins",all_origins(w)},{"requested_plant_kind_count",11},{"supported_plant_kind_count",9},{"production_origin_count_including_fishing_hunting",11},
            {"plant_wording_scope","Current lineage supports nine actual plant kinds; Fish and Meat make eleven production origins. No extra plant kind is invented."},
            {"maturity_tick",*maturity},{"continuation_ticks",20400},{"final_tick",w.ticks()},{"paid_initial_commands",city.paid.commands.size()},
            {"retained_bodies",w.buildings().size()},{"retained_channels",t::channels(w)},{"house_continuation",house_rows},{"actual_grade5_house_consumption",t::consumed5(w)},
            {"funds",{{"minimum",minimum_funds},{"minimum_after_maturity",*post_maturity_minimum},{"final",w.treasury()}}},
            {"workforce",{{"final_used",w.workforce_used()},{"final_supply",w.workforce_supply()},{"final_required",w.workforce_required()},{"final_active_required",w.active_workforce_required()},
                {"maximum_used",maximum_workers_used},{"maximum_supply",maximum_workforce_supply}}},{"shortage_recovery",shortage},
            {"checkpoints",checkpoints},{"recovery",recovery.report()},{"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_funds_or_population_injection",false},
            {"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"},{"claim_scope","Bounded sparse supplied-source paid A–E chains, nine actual plant kinds plus fishing/hunting, and20400 same-city restored ticks; no universal economic stability."}});
        std::cout<<"PASS paid advanced Food logistics A–E, actual origins and20400 continuation\n";return 0;
    }catch(const std::exception& e){if(!output.empty())try{l::write(output/"report.json",{{"status","FAIL"},{"reason",e.what()}});}catch(...){}std::cerr<<"Advanced Food acceptance FAIL: "<<e.what()<<'\n';return 1;}
}
