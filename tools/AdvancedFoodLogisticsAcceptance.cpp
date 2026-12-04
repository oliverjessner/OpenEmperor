// Supplied-source paid QA. The planner emits ordinary player commands;
// World alone owns admission, funds, immigration, navigation and inventories.
#include "../tests/LuxuryProgressionFixture.h"
#include "../tests/OriginalLongplayFixture.h"
#include "../tests/CheckpointRecoveryProof.h"
#include "../tests/AdvancedFoodLogisticsFixture.h"
#include "../tests/HempReconfigurationFixture.h"
#include "FoodNativePlaytest.h"
#include "simulation/original/IrrigationRules.h"
#include <deque>
#include <map>
#include <set>
#include <openssl/evp.h>

namespace l=oe_luxury_progression;
namespace p=oe_food_playtest;
namespace t=oe_advanced_food_logistics_fixture;
namespace {
using Id=sim::BuildingId;using C=sim::CommandType;
constexpr const char* usage="openemperor-advanced-food-logistics-acceptance --data ABS --output FRESH_.local/agri-mac17/SUBDIR [--map Cities/Chengdu.map] [--replay PRIOR_RUN_DIR] [--shore-proof | --actor-proof ABS_EXACT41_57_INPUT_SAVE | --hemp-proof]";
struct Input {
    fs::path path;std::string bytes;fs::perms mode;fs::file_time_type modified;
    explicit Input(fs::path value):path(std::move(value)) {
        l::no_symlinks(path);l::check(fs::is_regular_file(path)&&fs::file_size(path)<=64U*1024U*1024U,"Require bounded regular supplied input");
        bytes=l::q::f::read_text(path);mode=fs::status(path).permissions();modified=fs::last_write_time(path);
    }
    void unchanged()const {l::check(l::q::f::read_text(path)==bytes&&fs::status(path).permissions()==mode&&fs::last_write_time(path)==modified,"Read-only source/replay input changed");}
};
struct Options {fs::path data,output,map="Cities/Chengdu.map",replay;bool shore_proof=false;fs::path actor_proof;bool hemp_proof=false;};
Options options(int argc,char** argv) {
    std::map<std::string,std::string> values;bool shore=false,hemp=false;
    for(int n=1;n<argc;++n){const std::string key=argv[n];
        if(key=="--shore-proof"){l::check(!shore,"Duplicate shore-proof flag");shore=true;continue;}
        if(key=="--hemp-proof"){l::check(!hemp,"Duplicate hemp-proof flag");hemp=true;continue;}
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
    o.output=p::output_root(values.at("--output"),o.data,".local/agri-mac17");o.shore_proof=shore;o.hemp_proof=hemp;return o;
}
struct Context {
    l::q::Context map;std::shared_ptr<const orig::OriginalRulesModel> model;
    std::shared_ptr<const sim::OriginalTerrainFacts> terrain;std::shared_ptr<const sim::LandTradeBoundaryFacts> boundary;
    Context(const fs::path& data,const fs::path& selected):map(oe_longplay_fixture::real_map_context(data,selected)),
        model(l::save::prepare_advanced_food_logistics_rules_model(data)),terrain(l::save::prepare_playable_hunting_terrain_facts(data,selected)),
        boundary(l::save::prepare_land_trade_boundary_facts(data,selected)) {}
    sim::World create()const{return sim::World::create_advanced_food_logistics(map.policy,model,terrain,boundary);}
    auto document(const sim::World& w)const{return l::save::make_document(map.data,map.map_relative,map.mask,w);}
    sim::World restore(const l::save::SaveDocument& d)const {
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
} // namespace
int main(int argc,char** argv) {
    fs::path output;
    try {
        if(argc==2&&std::string_view(argv[1])=="--help"){std::cout<<usage<<'\n';return 0;}
        const auto o=options(argc,argv);output=o.output;if(o.hemp_proof)return hemp_proof(o);if(o.shore_proof)return shore_proof(o);if(!o.actor_proof.empty())return actor_proof(o);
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
