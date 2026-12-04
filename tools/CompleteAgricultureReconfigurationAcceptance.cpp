// Supplied-model owner closure through ordinary paid World commands. The
// shared helpers' authored model/map factories are never instantiated here.
#include "../tests/LuxuryProgressionFixture.h"
#include "../tests/OriginalLongplayFixture.h"
#include "../tests/CheckpointRecoveryProof.h"
#include "../tests/AdvancedFoodLogisticsFixture.h"
#include "simulation/CompleteAgricultureReconfigurationContract.h"
#include "simulation/HempReconfigurationState.h"
#include "simulation/original/IrrigationRules.h"
#include "FoodNativePlaytest.h"

#include <array>
#include <deque>
#include <map>
#include <set>
#include <openssl/evp.h>

namespace l=oe_luxury_progression;
namespace p=oe_food_playtest;
namespace {
using Id=sim::BuildingId;
using C=sim::CommandType;
constexpr const char* usage="openemperor-complete-agriculture-reconfiguration-acceptance --data ABS --output FRESH_.local/agri-mac15/SUBDIR [--map Cities/Chengdu.map] [--replay PRIOR_RUN_DIR] [--latest42 1]";
struct Input {
    fs::path path;std::string bytes;fs::perms permissions;fs::file_time_type modified;
    explicit Input(fs::path value):path(std::move(value)) {
        l::no_symlinks(path);l::check(fs::is_regular_file(path)&&fs::file_size(path)<=64U*1024U*1024U,"Require bounded regular source input");
        bytes=l::q::f::read_text(path);permissions=fs::status(path).permissions();modified=fs::last_write_time(path);
    }
    void unchanged()const {l::check(l::q::f::read_text(path)==bytes&&fs::status(path).permissions()==permissions&&fs::last_write_time(path)==modified,"Read-only source/replay input changed");}
};
struct Options {fs::path data,output,map="Cities/Chengdu.map",replay;bool latest42=false;};
Options options(int argc,char** argv) {
    std::map<std::string,std::string> values;
    for(int n=1;n<argc;n+=2){l::check(n+1<argc,usage);const std::string key=argv[n];
        l::check(key=="--data"||key=="--output"||key=="--map"||key=="--replay"||key=="--latest42",usage);
        l::check(values.emplace(key,argv[n+1]).second,"Duplicate acceptance argument");}
    l::check(values.contains("--data")&&values.contains("--output"),usage);Options out;
    l::no_symlinks(values.at("--data"));out.data=fs::canonical(values.at("--data"));
    if(values.contains("--map"))out.map=values.at("--map");
    l::check(!out.map.is_absolute()&&!out.map.empty(),"Require a relative supplied map");
    for(const auto& part:out.map)l::check(part!="..","Map cannot escape source root");
    if(values.contains("--replay")){l::no_symlinks(values.at("--replay"));out.replay=fs::canonical(values.at("--replay"));}
    if(values.contains("--latest42")){l::check(values.at("--latest42")=="1","Explicit --latest42 requires 1");out.latest42=true;}
    out.output=p::output_root(values.at("--output"),out.data,".local/agri-mac15");return out;
}
struct Context {
    l::q::Context map;std::shared_ptr<const orig::OriginalRulesModel> model;
    std::shared_ptr<const sim::OriginalTerrainFacts> terrain;
    Context(const fs::path& data,const fs::path& selected):map(oe_longplay_fixture::real_map_context(data,selected)),
        model(l::save::prepare_food_processing_rules_model(data)),terrain(l::save::prepare_playable_hunting_terrain_facts(data,selected)) {}
    sim::World create()const{return sim::World::create_complete_agriculture_reconfiguration(map.policy,model,terrain);}
    l::save::SaveDocument document(const sim::World& world)const{return l::save::make_document(map.data,map.map_relative,map.mask,world);}
    sim::World restore(const l::save::SaveDocument& doc)const {
        l::check(doc.source_schema_version==55&&doc.world.rule_version==39,"Require exact Rule39/schema55");
        return l::save::restore_complete_agriculture_reconfiguration(doc,map.data,map.mask,map.policy,model,terrain);
    }
};
std::size_t channels(const sim::World& world) {
    return world.couriers().size()+world.grower_navigation_tracks().size()+world.fishing_state()->quays.size()+
        world.hunting_state()->tents.size()+3*world.hunting_state()->habitats.size();
}
void valid(const sim::World& world) {
    l::check(world.rule_version()==39&&world.processed_food_state()&&!world.original_agriculture_state()&&!world.hunting_food_state()&&
        !world.fishing_food_state()&&world.original_production_state()->food==sim::OriginalFoodState{},"Lost sole inherited Food authority");
    l::check(world.population_valid()&&world.city_economy_valid()&&world.production_balance_valid()&&world.navigation_valid()&&world.fire_state_valid(),"Shared World invariant failed");
    l::check(world.buildings().size()<=82&&channels(world)<=58&&world.agriculture_reconfiguration_state()->entries.size()<=8,"Existing lifetime budget exceeded");
    sim::World::validate_agriculture_reconfiguration_snapshot(world.snapshot());
    for(const auto good:l::luxury_goods)l::check(world.original_goods_balance(good).conserved,"Goods conservation failed");
    for(std::size_t n=0;n<sim::original_aux_material_count;++n)
        l::check(world.original_auxiliary_balance(static_cast<sim::OriginalAuxMaterial>(n)).conserved,"Material conservation failed");
}
Json encode(const sim::Command& c){return {{"type",static_cast<unsigned>(c.type)},{"cell",{c.cell.x,c.cell.y}},{"orientation",c.orientation}};}
void execute(sim::World& world,sim::Command command) {
    const auto result=world.execute(command);l::check(result.accepted&&result.changed,std::string("Ordinary paid command refused: ")+result.reason);
}
sim::Command place(sim::World& world,C type,Json& paid_commands) {
    for(int y=0;y<world.height();++y)for(int x=0;x<world.width();++x)
        for(std::uint8_t orientation=0;orientation<(type==C::PlaceOriginalFishingQuay?4:1);++orientation) {
            sim::Command command{type,{x,y}};command.orientation=orientation;
            if(!world.validate(command).accepted)continue;
            execute(world,command);paid_commands.push_back(encode(command));return command;
        }
    throw std::runtime_error("No admitted paid placement for requested source-bound owner");
}
sim::Command shop(sim::World& world,Json& paid_commands) {
    for(int y=0;y<world.height();++y)for(int x=0;x<world.width();++x) {
        sim::Command market{C::PlaceMarket,{x,y}};if(!world.validate(market).accepted)continue;
        auto candidate=world;execute(candidate,market);
        for(int dy=-2;dy<=1;++dy)for(int dx=-2;dx<=1;++dx) {
            sim::Command command{C::PlaceOriginalFoodShop,{x+dx,y+dy}};
            if(!candidate.validate(command).accepted)continue;
            execute(candidate,command);paid_commands.push_back(encode(market));paid_commands.push_back(encode(command));
            world=std::move(candidate);return command;
        }
    }
    throw std::runtime_error("No admitted paid Market/cardinal-adjacent FoodShop pair");
}
struct Kind {const char* name;C command;};
constexpr std::array kinds{
    Kind{"food-farm193",C::PlaceOriginalFoodFarm},Kind{"tea-shed237",C::PlaceOriginalTeaCuringShed},
    Kind{"lacquer-refinery238",C::PlaceOriginalLacquerRefinery},Kind{"silkworm-shed239",C::PlaceOriginalSilkwormShed},
    Kind{"fishing-quay31",C::PlaceOriginalFishingQuay},Kind{"hunters-tent33",C::PlaceOriginalHuntersTent},
    Kind{"mill53",C::PlaceOriginalMill},Kind{"food-shop66",C::PlaceOriginalFoodShop},Kind{"food-warehouse",C::PlaceWarehouse}};
Json scenario(const Context& context,const Options& options,Kind kind,Json& checkpoints) {
    const auto output=options.output/kind.name;fs::create_directories(output);auto world=context.create();
    l::check(world.ticks()==0&&world.command_sequence()==0&&world.total_population()==0&&world.buildings().empty(),"Scenario did not start with empty paid World0");
    Json commands=Json::array();const auto command=kind.command==C::PlaceOriginalFoodShop?shop(world,commands):place(world,kind.command,commands);
    const auto old=*world.building_owner_at(command.cell);const auto original=world.snapshot();const auto claims=world.building_cells(old);
    oe_checkpoint_recovery::Proof recovery(output,context.map.data);
    const auto capture=[&](const char* label) {
        valid(world);const auto manual=output/(std::string(label)+".save.json");
        l::save::write_save(manual,context.document(world),context.map.data,context.map.mask);
        const auto doc=l::save::read_save(manual);auto restored=context.restore(doc);
        l::check(restored.snapshot()==world.snapshot(),"Schema55 fresh restore changed owner closure");
        const auto roundtrip=output/(std::string(label)+".roundtrip.json");
        l::save::write_save(roundtrip,context.document(restored),context.map.data,context.map.mask);
        l::check(l::q::f::read_text(manual)==l::q::f::read_text(roundtrip),"Schema55 canonical roundtrip differs");
        recovery.capture(label,doc,context.map.mask,world,manual,[&](const auto& saved){return context.restore(saved);});
        const auto relative=fs::relative(manual,options.output).generic_string();
        if(!options.replay.empty()) {
            Input prior(options.replay/relative);l::check(prior.bytes==l::q::f::read_text(manual),"Separate process canonical checkpoint differs");prior.unchanged();
        }
        checkpoints.push_back({{"scenario",kind.name},{"label",label},{"file",relative},{"tick",world.ticks()},
            {"canonical_roundtrip_exact",true},{"recovery_exact",true},{"separate_process_exact",!options.replay.empty()}});
    };
    capture("empty-settled");const auto status=world.demolition_status(old);
    l::check(status.allowed,std::string("Paid empty/settled owner remained refused: ")+status.reason);
    execute(world,sim::demolish_building(old));
    l::check(!world.building(old).placed&&world.agriculture_retired(old)&&world.treasury()==original.treasury&&
        world.next_building_id()==original.next_building_id&&world.ticks()==original.ticks&&world.couriers().size()==original.couriers.size()&&
        channels(world)==original.couriers.size()+original.fishing->quays.size()+original.hunting->tents.size()+3*original.hunting->habitats.size(),
        "Removal refunded, reused identity, erased channel or changed clock");
    for(const auto cell:claims)l::check(world.building_owner_at(cell)!=old,"Retired owner retained a complete physical claim");
    for(const auto& actor:original.couriers) {
        const auto& retained=world.courier(actor.id);l::check(retained.id==actor.id&&retained.owner==actor.owner&&retained.role==actor.role,
            "Removal erased or reassigned an historical courier identity");
    }
    capture("closed");const auto funds=world.treasury();const auto cost=world.construction_cost(command.type);
    execute(world,command);commands.push_back(encode(command));const auto fresh=*world.building_owner_at(command.cell);
    l::check(old<fresh&&world.treasury()==funds-cost&&!world.building(old).placed,"Rebuild bypassed actual source price or old/new identity separation");
    for(const auto& actor:world.couriers())if(actor.owner==fresh)
        for(const auto& earlier:original.couriers)l::check(actor.id!=earlier.id,"Rebuild recycled a retained movement channel");
    capture("rebuilt");auto restored=context.restore(l::save::read_save(output/"rebuilt.save.json"));
    for(unsigned n=0;n<64;++n){world.tick();restored.tick();l::check(world.snapshot()==restored.snapshot(),"Independent restored owner continuation diverged");}
    capture("continued");
    return {{"owner",kind.name},{"old_id",static_cast<unsigned>(old)},{"new_id",static_cast<unsigned>(fresh)},
        {"source_model_price",cost},{"commands",commands},{"empty_settled_removal",true},{"no_refund",true},
        {"closed_history_and_channels_retained",true},{"complete_claims_released",true},{"same_footprint_paid_rebuild",true},
        {"restored_continuation_ticks",64},{"recovery",recovery.report()}};
}
// Latest integration is an explicit additional proof. The historical Rule39
// empty-owner recipe above remains unchanged, including its canonical outputs.
namespace latest {
namespace t=oe_advanced_food_logistics_fixture;
struct Source {
    l::q::Context map;std::shared_ptr<const orig::OriginalRulesModel> model;
    std::shared_ptr<const sim::OriginalTerrainFacts> terrain;
    std::shared_ptr<const sim::LandTradeBoundaryFacts> boundary;
    Source(const fs::path& data,const fs::path& selected):map(oe_longplay_fixture::real_map_context(data,selected)),
        model(l::save::prepare_advanced_food_logistics_rules_model(data)),
        terrain(l::save::prepare_playable_hunting_terrain_facts(data,selected)),
        boundary(l::save::prepare_land_trade_boundary_facts(data,selected)) {}
    sim::World create()const{return sim::World::create_hemp_reconfiguration(map.policy,model,terrain,boundary);}
    auto document(const sim::World& w)const{return l::save::make_document(map.data,map.map_relative,map.mask,w);}
    sim::World restore(const l::save::SaveDocument& d)const {
        l::check(d.source_schema_version==58&&d.world.rule_version==42,"Require exact latest Rule42/schema58");
        return l::save::restore_hemp_reconfiguration(d,map.data,map.mask,map.policy,model,terrain,boundary);
    }
};
std::string digest(std::string_view bytes) {
    std::array<unsigned char,EVP_MAX_MD_SIZE> output{};unsigned size=0;
    l::check(EVP_Digest(bytes.data(),bytes.size(),output.data(),&size,EVP_sha256(),nullptr)==1&&size==32,"Cannot hash canonical QA payload");
    constexpr char hex[]="0123456789abcdef";std::string result;result.reserve(64);
    for(unsigned n=0;n<size;++n){result+=hex[output[n]>>4];result+=hex[output[n]&15];}return result;
}
void valid(const sim::World& w) {
    l::check(w.rule_version()==42&&w.hemp_reconfiguration_enabled()&&w.processed_food_state()&&w.salt_spices_meals_state()&&
        !w.original_agriculture_state()&&!w.hunting_food_state()&&!w.fishing_food_state()&&
        w.original_production_state()->food==sim::OriginalFoodState{},"Latest lifecycle lost sole exact42 authority");
    l::check(w.population_valid()&&w.city_economy_valid()&&w.production_balance_valid()&&w.navigation_valid()&&w.fire_state_valid(),
        "Latest lifecycle broke shared World invariants at tick="+std::to_string(w.ticks()));
    l::check(w.buildings().size()<=82&&channels(w)<=58&&w.agriculture_reconfiguration_state()->entries.size()<=8&&
        w.hemp_reconfiguration_state()->epochs.size()<=2,"Latest lifecycle exceeded retained lifetime budgets");
    t::conservation(w);sim::World::validate_hemp_reconfiguration_snapshot(w.snapshot());
    for(unsigned n=0;n<orig::goods_count;++n)l::check(w.original_goods_balance(static_cast<orig::Goods>(n)).conserved,"Goods conservation failed");
    for(unsigned n=0;n<sim::original_aux_material_count;++n)l::check(w.original_auxiliary_balance(static_cast<sim::OriginalAuxMaterial>(n)).conserved,"Aux conservation failed");
}
Json command_json(const sim::Command& c) {
    return {{"type",static_cast<unsigned>(c.type)},{"cell",{c.cell.x,c.cell.y}},{"owner",static_cast<unsigned>(c.building_id)},
        {"orientation",c.orientation},{"operating",c.operating_enabled},{"grade",c.recipe_grade},
        {"route",c.food_route_mode},{"route_target",static_cast<unsigned>(c.food_route_target)},
        {"priority",static_cast<unsigned>(c.workforce_priority)},{"gateway",static_cast<unsigned>(c.trade_gateway)}};
}
// Reuse the established paid-QA proposal pattern: searches run only before
// measured ticks; World validates/builds every candidate and owns all routes.
bool road(const sim::World& w,sim::Cell c){return w.in_bounds(c)&&l::base::initial_road(w,c);}
bool reachable_fields(const sim::World& w) {
    for(const auto& farm:w.physical_food_growers_state()->farms)for(const auto& field:w.agriculture_fields())if(field.farm_id==farm.farm_id&&w.building(field.field_id).placed) {
        const auto& actor=w.courier(farm.courier_id);const auto at=std::find_if(actor.dynamic_target_routes.begin(),actor.dynamic_target_routes.end(),[&](const auto& r){return r.first==field.field_id;});
        if(at==actor.dynamic_target_routes.end()||!at->second||at->second->size()<2)return false;
    }
    for(const auto& source:w.plantations_state()->sources)for(const auto& plant:w.plantations_state()->plants)if(plant.source_id==source.building_id&&w.building(plant.plant_id).placed) {
        const auto& actor=w.courier(source.courier_id);const auto at=std::find_if(actor.dynamic_target_routes.begin(),actor.dynamic_target_routes.end(),[&](const auto& r){return r.first==plant.plant_id;});
        if(at==actor.dynamic_target_routes.end()||!at->second||at->second->size()<2)return false;
    }return true;
}
bool connect(sim::World& w,p::Plan& plan,Id owner) {
    if(w.find_building_route(owner,plan.market))return true;
    std::vector<sim::Cell> goals;
    for(const auto c:w.building_cells(owner))for(const auto d:std::array<sim::Cell,4>{{{1,0},{-1,0},{0,1},{0,-1}}}) {
        const sim::Cell n{c.x+d.x,c.y+d.y};if(w.in_bounds(n)&&!w.building_owner_at(n)&&(road(w,n)||w.validate({C::PlaceRoad,n}).accepted))goals.push_back(n);
    }
    std::stable_sort(goals.begin(),goals.end(),[&](auto a,auto b){return p::distance(a,w.building(plan.market).cell)<p::distance(b,w.building(plan.market).cell);});
    auto starts=plan.roads;unsigned attempts=0;
    for(const auto goal:goals) {
        std::stable_sort(starts.begin(),starts.end(),[&](auto a,auto b){return p::distance(a,goal)<p::distance(b,goal);});
        for(std::size_t n=0;n<std::min<std::size_t>(starts.size(),12);++n)for(const auto& cells:p::road_options(starts[n],goal)) {
            if(++attempts>512)return false;if(cells.empty()||cells.size()>300)continue;
            auto candidate=w;auto paid=plan;bool okay=true;
            for(const auto cell:cells)if(!road(candidate,cell)&&!p::buy(candidate,paid,{C::PlaceRoad,cell})){okay=false;break;}
            if(okay&&candidate.find_building_route(owner,paid.market)&&reachable_fields(candidate)){w=std::move(candidate);plan=std::move(paid);return true;}
        }
    }return false;
}
bool outside_fields(const sim::World& w,const p::Plan& plan,sim::Object kind,sim::Cell cell) {
    const auto origin=w.building(plan.farm).cell;
    for(const auto c:sim::building_footprint_cells(w.profile(),w.rule_version(),kind,cell))
        if(c.x>=origin.x-3&&c.x<=origin.x+5&&c.y>=origin.y-3&&c.y<=origin.y+5)return false;
    return true;
}
Id body(sim::World& w,p::Plan& plan,C type,bool oriented=false) {
    std::vector<sim::Command> candidates;
    for(int y=0;y<w.height();++y)for(int x=0;x<w.width();++x)for(std::uint8_t o=0;o<(oriented?4:1);++o) {
        sim::Command c{type,{x,y}};c.orientation=o;
        if(!outside_fields(w,plan,*sim::placed_object(type),c.cell))continue;
        if(!oriented&&std::none_of(plan.roads.begin(),plan.roads.end(),[&](auto r){return p::distance(c.cell,r)<=7;}))continue;
        if(w.validate(c).accepted)candidates.push_back(c);
    }
    const auto distance=[&](sim::Cell c){int best=10000;for(const auto r:plan.roads)best=std::min(best,p::distance(c,r));return best;};
    std::stable_sort(candidates.begin(),candidates.end(),[&](const auto& a,const auto& b){return distance(a.cell)<distance(b.cell);});
    unsigned attempts=0;
    for(const auto c:candidates) {
        if(++attempts>80)break;auto candidate=w;auto paid=plan;
        if(!p::buy(candidate,paid,c))continue;const auto id=*candidate.building_owner_at(c.cell);
        if(type==C::PlaceOriginalFishingQuay){const auto dock=orig::fishing_quay_geometry(c.cell,c.orientation).dock;bool can_fish=false;
            for(const auto& site:candidate.fishing_state()->sites)if(site.cell!=dock){const auto route=candidate.find_fishing_route(dock,site.cell,id);can_fish|=route&&route->size()>1;}
            if(!can_fish)continue;}
        if(connect(candidate,paid,id)){w=std::move(candidate);plan=std::move(paid);return id;}
    }throw std::runtime_error("Bounded latest paid source planner has no connected placement: command="+std::to_string(static_cast<unsigned>(type)));
}
Id leaf(sim::World& w,p::Plan& paid,C type,Id owner) {
    const auto c=w.building(owner).cell;
    for(int y=c.y-3;y<=c.y+5;++y)for(int x=c.x-3;x<=c.x+5;++x) {
        sim::Command command{type,{x,y}};command.building_id=owner;if(!w.validate(command).accepted)continue;
        auto candidate=w;auto plan=paid;if(!p::buy(candidate,plan,command)||!reachable_fields(candidate))continue;
        const auto id=*candidate.building_owner_at(command.cell);w=std::move(candidate);paid=std::move(plan);return id;
    }throw std::runtime_error("No admitted physically reachable child for current paid source");
}
p::Plan base(sim::World& w,C crop=C::PlaceOriginalMilletField,bool watches=true) {
    auto blueprint=p::city_blueprints().front();
    for(auto& c:blueprint.commands)if(c.type==C::PlaceOriginalMilletField)c.type=crop;
    if(!watches)std::erase_if(blueprint.commands,[](const auto& c){return c.type==C::PlaceFireWatch;});
    p::Plan plan;plan.origin={107,134};plan.layout="latest42-linear8";
    for(auto c:blueprint.commands) {
        c.cell={c.cell.x+plan.origin.x,c.cell.y+plan.origin.y};
        if(c.type==crop){(void)leaf(w,plan,crop,plan.farm);continue;}
        l::check(p::buy(w,plan,c),"Actual Chengdu latest42 base recipe refused: command="+std::to_string(static_cast<unsigned>(c.type))+
            " cell="+std::to_string(c.cell.x)+","+std::to_string(c.cell.y));
        if(c.type==C::PlaceOriginalFoodFarm)plan.farm=*w.building_owner_at(c.cell);
        if(c.type==C::PlaceMarket)plan.market=*w.building_owner_at(c.cell);
        if(c.type==C::PlaceHousehold)plan.homes.push_back(*w.building_owner_at(c.cell));
    }l::check(reachable_fields(w),"Base crop has no genuine prepared Grower route");return plan;
}
const sim::PlantationPlant& plant(const sim::World& w,Id id){for(const auto& r:w.plantations_state()->plants)if(r.plant_id==id)return r;throw std::runtime_error("Missing paid plant");}
const sim::PlantationSource& source(const sim::World& w,Id id){for(const auto& r:w.plantations_state()->sources)if(r.building_id==id)return r;throw std::runtime_error("Missing paid source");}
sim::Command replacement(const sim::World& w,Id id) {
    const auto kind=w.building(id).kind;
    for(const auto type:{C::PlaceOriginalFoodFarm,C::PlaceOriginalWheatField,C::PlaceOriginalMilletField,C::PlaceOriginalRiceField,
        C::PlaceOriginalCabbageField,C::PlaceOriginalSoybeanField,C::PlaceOriginalTeaBush,C::PlaceOriginalLacquerTree,C::PlaceOriginalMulberryTree,
        C::PlaceOriginalTeaCuringShed,C::PlaceOriginalLacquerRefinery,C::PlaceOriginalSilkwormShed,C::PlaceIrrigationPump,
        C::PlaceOriginalFishingQuay,C::PlaceOriginalHuntersTent,C::PlaceOriginalMill,C::PlaceOriginalFoodShop,C::PlaceWarehouse})if(sim::placed_object(type)==kind) {
        sim::Command c{type,w.building(id).cell};
        for(const auto& f:w.agriculture_fields())if(f.field_id==id)c.building_id=f.farm_id;
        for(const auto& p:w.plantations_state()->plants)if(p.plant_id==id)c.building_id=p.source_id;
        for(const auto& p:w.irrigation_state()->pumps)if(p.building_id==id)c.orientation=p.orientation;
        for(const auto& q:w.fishing_state()->quays)if(q.quay_id==id)c.orientation=q.orientation;
        return c;
    }throw std::runtime_error("Unmapped supported lifecycle command");
}
struct Run {
    const Source& context;const Options& options;std::string name;fs::path output;sim::World world;
    std::optional<sim::World> paired;oe_checkpoint_recovery::Proof recovery;
    Json checkpoints=Json::array(),commands=Json::array(),refusals=Json::array(),lifecycles=Json::array();
    bool completed=false;
    Run(const Source& c,const Options& o,std::string label,const p::Plan& plan):context(c),options(o),name(std::move(label)),output(o.output/name),
        world(c.create()),recovery(output,c.map.data,digest) {
        fs::create_directories(output);l::check(!world.ticks()&&!world.command_sequence()&&world.buildings().empty(),"Each city requires actual fresh World0");
        Json initial=Json::array();for(const auto command:plan.commands){act(command,"initial-paid-plan");initial.push_back(command_json(command));}
        l::check(!world.ticks()&&!world.total_population(),"Paid plan granted time or population");
        l::write(output/"criteria-before-ticks.json",{{"city",name},{"rule",42},{"schema",58},{"maximum_tick",40000},
            {"journal_limit",8},{"body_limit",82},{"channel_limit",58},{"initial_commands",initial},{"injection",false}});
        capture("paid-zero");
    }
    ~Run() {
        try {if(!fs::exists(output/"commands.json"))l::write(output/"commands.json",commands);
            l::write(output/"city-progress.json",{{"city",name},{"status",completed?"COMPLETE":"FAILED_OR_INTERRUPTED"},
                {"tick",world.ticks()},{"checkpoints",checkpoints},{"commands",commands}});
        }catch(...){} // A diagnostic write never replaces the original failure.
    }
    void act(sim::Command c,const char* why) {
        l::check(commands.size()<2048,"Latest city exceeds bounded ordinary command inventory");const auto before=world.snapshot();
        const auto result=world.execute(c);l::check(result.accepted&&result.changed,std::string(why)+": "+result.reason);
        if(paired)l::check(paired->execute(c).accepted&&paired->snapshot()==world.snapshot(),"Restored command continuation differs");
        commands.push_back({{"tick",world.ticks()},{"command",command_json(c)},{"funds_before",before.treasury},{"funds_after",world.treasury()},
            {"sequence_before",before.command_sequence},{"sequence_after",world.command_sequence()},{"reason",why}});
    }
    void tick(){l::check(world.ticks()<40000,"Predeclared latest city tick ceiling reached");world.tick();if(paired){paired->tick();l::check(paired->snapshot()==world.snapshot(),"Full canonical restored tick continuation differs");}}
    template<class P>void until(P done,const char* why) {
        while(world.ticks()<40000&&!done())tick();
        if(!done()){std::string details=std::string(why)+" city="+name+" tick="+std::to_string(world.ticks())+" pop="+std::to_string(world.total_population());
            for(const auto& b:world.buildings())if(b.placed&&world.agriculture_draining(b.id))details+=" id="+std::to_string(static_cast<unsigned>(b.id))+":"+world.demolition_status(b.id).reason;
            throw std::runtime_error(details);}
    }
    void capture(const std::string& label,Json facts=Json::object()) {
        valid(world);const auto path=output/(label+".save.json");l::save::write_save(path,context.document(world),context.map.data,context.map.mask);
        const auto document=l::save::read_save(path);auto fresh=context.restore(document);l::check(fresh.snapshot()==world.snapshot(),"Latest canonical restore differs");
        const auto roundtrip=output/(label+".roundtrip.json");l::save::write_save(roundtrip,context.document(fresh),context.map.data,context.map.mask);
        const auto bytes=l::q::f::read_text(path);l::check(bytes==l::q::f::read_text(roundtrip),"Whole canonical58 roundtrip bytes differ");
        recovery.capture(label,document,context.map.mask,world,path,[&](const auto& d){return context.restore(d);});
        if(!options.replay.empty()){Input prior(options.replay/name/path.filename());l::check(prior.bytes==bytes,"Fresh-process canonical58 payload differs");prior.unchanged();}
        checkpoints.push_back({{"label",label},{"file",(fs::path(name)/path.filename()).generic_string()},{"tick",world.ticks()},
            {"sequence",world.command_sequence()},{"sha256",digest(bytes)},{"facts",facts},{"canonical_roundtrip_exact",true},{"recovery_exact",true},
            {"separate_process_exact",!options.replay.empty()}});paired=std::move(fresh);
    }
    void refuse(sim::Command c,const char* why) {
        const auto before=world.snapshot();const auto result=world.execute(c);
        l::check(!result.accepted&&!result.changed&&world.snapshot()==before,std::string("Atomic refusal failed: ")+why);
        refusals.push_back({{"why",why},{"reason",result.reason},{"tick",world.ticks()},{"command",command_json(c)},{"snapshot_unchanged",true}});
    }
    void pause_resume(Id id,const char* label="paused-source") {
        const auto before=world.ticks();act(sim::set_building_operation(id,false),"pause-paid-source");capture(label);
        act(sim::set_building_operation(id,true),"resume-paid-source");l::check(world.ticks()==before,"Pause/resume advanced time");
    }
    void drain(Id id){act(sim::begin_agriculture_drain(id),"explicit-Drain-preserving-paid-work-cargo-stock");}
    void remove(Id id,const char* label) {
        l::check(world.demolition_status(id).allowed,"Removal requires actual complete settlement");const auto before=world.snapshot();const auto claims=world.building_cells(id);
        act(sim::demolish_building(id),"remove-physically-settled-paid-identity");
        l::check(!world.building(id).placed&&world.agriculture_retired(id)&&world.treasury()==before.treasury&&
            world.ticks()==before.ticks&&world.next_building_id()==before.next_building_id&&world.couriers().size()==before.couriers.size(),"Removal refunded/recycled/deleted authority");
        for(const auto c:claims)l::check(world.building_owner_at(c)!=id,"Retired identity kept physical claims");capture(label);
    }
    Id rebuild(Id old,sim::Command c,const char* label) {
        const auto before=world.snapshot();const auto cost=world.construction_cost(c.type);act(c,"full-source-price-new-identity-rebuild");const auto id=*world.building_owner_at(c.cell);
        l::check(id>old&&static_cast<unsigned>(id)==before.next_building_id&&world.treasury()==before.treasury-cost&&!world.building(old).placed,
            "Rebuild lost full-price/monotone old-new identity separation");
        for(const auto& next:world.couriers())if(next.owner==id)for(const auto& prior:before.couriers)l::check(next.id!=prior.id,"Rebuild reused historical channel");
        lifecycles.push_back({{"old_id",static_cast<unsigned>(old)},{"new_id",static_cast<unsigned>(id)},{"cost",cost},{"command",command_json(c)},
            {"no_refund",true},{"full_price_new_id",true}});capture(label);return id;
    }
    Json finish() {
        const auto through=world.ticks()+64;while(world.ticks()<through)tick();capture("continued-64");l::write(output/"commands.json",commands);
        if(!options.replay.empty()){Input prior(options.replay/name/"commands.json");l::check(prior.bytes==l::q::f::read_text(output/"commands.json"),"Independent paid command/tick/Funds/sequence inventory differs");}
        completed=true;
        return {{"city",name},{"checkpoints",checkpoints},{"commands",commands},{"refusals",refusals},{"lifecycles",lifecycles},
            {"final_tick",world.ticks()},{"journal_entries",world.agriculture_reconfiguration_state()->entries.size()},
            {"retained_bodies",world.buildings().size()},{"retained_channels",channels(world)},{"recovery",recovery.report()}};
    }
};
Json food_city(const Source& context,const Options& options,C type,const char* name) {
    auto candidate=context.create();auto paid=base(candidate,type);const auto farm=paid.farm;
    const auto at=std::find_if(candidate.agriculture_fields().begin(),candidate.agriculture_fields().end(),[&](const auto& f){return f.farm_id==farm;});
    l::check(at!=candidate.agriculture_fields().end(),"Paid crop city lacks actual child");const auto field=at->field_id;
    std::vector<Id> protected_ids;
    if(type==C::PlaceOriginalWheatField){protected_ids.push_back(body(candidate,paid,C::PlaceOriginalSaltMine));protected_ids.push_back(body(candidate,paid,C::PlaceHealthPost));
        protected_ids.push_back(paid.homes.front());protected_ids.push_back(paid.market);
        for(const auto& b:candidate.buildings())if(b.kind==sim::Object::FireWatch||b.kind==sim::Object::OriginalWaterWell72||b.kind==sim::Object::OriginalAncestorShrine214)protected_ids.push_back(b.id);}
    Run run(context,options,name,paid);auto& w=run.world;const auto field_command=replacement(w,field),farm_command=replacement(w,farm);
    for(const auto id:protected_ids){const auto s=w.demolition_status(id);l::check(!s.removal_supported&&!s.allowed&&!s.reason.empty(),"Protected type gained latest42 removal authority");
        run.refuse(sim::begin_agriculture_drain(id),"Protected Salt/House/Watch/service Drain remains unsupported");run.refuse(sim::demolish_building(id),"Protected type remains unavailable regardless of empty stock");}
    run.pause_resume(farm);run.pause_resume(field,"paused-field");
    run.until([&]{const auto& f=t::q::farm(w,farm);return f.latest_trip&&f.latest_trip->field_id==field&&!f.latest_trip->returned_tick&&
        w.physical_food_grower_cargo(f.courier_id)>0&&w.courier(f.courier_id).edge_progress>0;},"Actual crop never earned a loaded begun Grower return");
    const auto picked=t::q::farm(w,farm).latest_trip->harvested_tick;const auto returned=t::q::receipt_field(w,field).returned;
    run.capture("loaded-grower",{{"farm",static_cast<unsigned>(farm)},{"field",static_cast<unsigned>(field)},
        {"cargo",w.physical_food_grower_cargo(t::q::farm(w,farm).courier_id)},{"edge_progress",w.courier(t::q::farm(w,farm).courier_id).edge_progress}});
    run.refuse(sim::begin_agriculture_drain(farm),"Farm cannot skip explicit child Drain");
    run.drain(field);run.drain(farm);run.refuse(sim::demolish_building(farm),"Loaded parent/child obligations remain physical");run.capture("loaded-drain");
    run.until([&]{return t::q::receipt_field(w,field).returned>returned;},"Draining actual crop lost its physical Farm receipt");
    l::check(picked.has_value(),"Loaded worker has no genuine harvest epoch");run.capture("actual-source-return");
    run.until([&]{for(const auto& trip:w.processed_food_state()->trips)if(trip.source==farm&&t::cargo(trip)>0)return true;return false;},
        "Draining Farm retained Food instead of a real loaded evacuation trip");run.capture("loaded-Food-evacuation",{{"farm",static_cast<unsigned>(farm)}});
    run.until([&]{return w.demolition_status(field).allowed;},"Actual drained crop did not settle or expire");run.remove(field,"field-closed");
    run.until([&]{return w.demolition_status(farm).allowed;},"Actual drained Farm did not evacuate retained Food/actors");run.remove(farm,"farm-closed");
    const auto new_farm=run.rebuild(farm,farm_command,"farm-rebuilt");auto new_field_command=field_command;new_field_command.building_id=new_farm;
    (void)run.rebuild(field,new_field_command,"field-rebuilt");return run.finish();
}
Json material_city(const Source& context,const Options& options,C source_type,C plant_type,const char* name) {
    auto candidate=context.create();auto paid=base(candidate);const auto owner=body(candidate,paid,source_type);
    const auto child=leaf(candidate,paid,plant_type,owner);(void)body(candidate,paid,C::PlaceWarehouse);
    if(source_type==C::PlaceOriginalLacquerRefinery){(void)body(candidate,paid,C::PlaceOriginalLoggingShed);(void)body(candidate,paid,C::PlaceOriginalLacquerwareMaker);}
    if(source_type==C::PlaceOriginalSilkwormShed)(void)body(candidate,paid,C::PlaceOriginalWeaver);
    Run run(context,options,name,paid);auto& w=run.world;const auto child_command=replacement(w,child),owner_command=replacement(w,owner);
    run.pause_resume(owner);run.refuse(sim::set_building_operation(child,false),"Plant has no independent Pause control; use its actual shed operation control");
    run.until([&]{const auto& s=source(w,owner);return s.latest_trip&&s.latest_trip->plant_id==child&&s.latest_trip->picked_tick&&!s.latest_trip->returned_tick&&
        w.courier(s.courier_id).edge_progress>0;},"Actual plant never earned a loaded material Grower return");
    const auto before=plant(w,child).returned;run.capture("loaded-material-grower",{{"source",static_cast<unsigned>(owner)},{"plant",static_cast<unsigned>(child)},
        {"cargo",w.plantation_grower_cargo(source(w,owner).courier_id)},{"edge_progress",w.courier(source(w,owner).courier_id).edge_progress}});
    run.refuse(sim::begin_agriculture_drain(owner),"Shed cannot skip explicit plant Drain");run.drain(child);run.drain(owner);
    run.refuse(sim::demolish_building(owner),"Loaded material worker/source stock cannot be discarded");run.capture("loaded-drain");
    run.until([&]{return plant(w,child).returned>before;},"Actual material cargo never physically returned to its source");run.capture("actual-material-return");
    run.until([&]{for(const auto& trip:w.original_goods_state()->reservations)if(trip.source==owner&&trip.loaded>trip.delivered+trip.returned)return true;
        for(const auto& trip:w.original_production_state()->industry.aux_trips)if(trip.source==owner&&trip.loaded>trip.delivered+trip.returned)return true;return false;},
        "Material source did not physically load Goods/Aux evacuation cargo");run.capture("loaded-Goods-evacuation",{{"source",static_cast<unsigned>(owner)}});
    run.until([&]{return w.demolition_status(child).allowed;},"Drained plant work/return did not settle");run.remove(child,"plant-closed");
    run.until([&]{return w.demolition_status(owner).allowed;},"Shed did not physically evacuate Goods/Aux stock and settle its courier");run.remove(owner,"shed-closed");
    const auto fresh=run.rebuild(owner,owner_command,"shed-rebuilt");auto c=child_command;c.building_id=fresh;(void)run.rebuild(child,c,"plant-rebuilt");return run.finish();
}
Json animal_city(const Source& context,const Options& options,bool fishing) {
    auto candidate=context.create();auto paid=base(candidate);const auto owner=body(candidate,paid,fishing?C::PlaceOriginalFishingQuay:C::PlaceOriginalHuntersTent,fishing);
    Run run(context,options,fishing?"quay-loaded":"tent-loaded",paid);auto& w=run.world;const auto command=replacement(w,owner);run.pause_resume(owner);
    std::uint64_t actor_id=0,unloaded=0;int cargo=0;
    run.until([&]{
        if(fishing){for(const auto& a:w.fishing_state()->boats)if(a.quay_id==owner&&a.cargo>0&&a.phase==sim::FishingBoatPhase::Returning&&a.edge_progress>0){actor_id=a.id.value;cargo=a.cargo;return true;}}
        else {for(const auto& a:w.hunting_state()->hunters)if(a.tent_id==owner&&a.cargo>0&&a.edge_progress>0){actor_id=a.id.value;cargo=a.cargo;return true;}}
        return false;
    },"Paid animal source never earned actual caught/hunted loaded return");
    if(fishing){for(const auto& q:w.fishing_state()->quays)if(q.quay_id==owner)unloaded=q.unloaded;}
    else {for(const auto& q:w.hunting_state()->tents)if(q.tent_id==owner)unloaded=q.unloaded;}
    run.capture(fishing?"loaded-boat":"loaded-hunter",{{"owner",static_cast<unsigned>(owner)},{"actor_id",actor_id},{"cargo",cargo},{"unloaded_before",unloaded}});
    run.drain(owner);run.refuse(sim::demolish_building(owner),"Active Boat/Hunter and real cargo cannot be erased");run.capture("loaded-drain");
    run.until([&]{if(fishing){for(const auto& q:w.fishing_state()->quays)if(q.quay_id==owner)return q.unloaded>=unloaded+static_cast<unsigned>(cargo);}
        else {for(const auto& q:w.hunting_state()->tents)if(q.tent_id==owner)return q.unloaded>=unloaded+static_cast<unsigned>(cargo);}return false;},
        "Drain lost actual caught/hunted source unload");run.capture("actual-unload");
    run.until([&]{return w.demolition_status(owner).allowed;},"Animal source did not physically evacuate stock/courier/dock/prey obligations");
    run.remove(owner,"owner-closed");(void)run.rebuild(owner,command,"owner-rebuilt");return run.finish();
}
Json processing_city(const Source& context,const Options& options) {
    auto candidate=context.create();auto paid=base(candidate,C::PlaceOriginalWheatField);const auto shop=body(candidate,paid,C::PlaceOriginalFoodShop),mill=body(candidate,paid,C::PlaceOriginalMill);
    l::check(p::buy(candidate,paid,sim::set_mill_recipe(mill,1)),"Normal grade1 recipe selection refused");
    Run run(context,options,"mill-shop-loaded",paid);auto& w=run.world;run.pause_resume(mill);run.pause_resume(shop,"paused-shop");
    const auto mill_command=replacement(w,mill),shop_command=replacement(w,shop);
    run.until([&]{return t::mill(w,mill).active.has_value();},"Actual paid Mill never committed raw ingredients");
    const auto committed=t::mill(w,mill).started;run.capture("committed-recipe",{{"mill",static_cast<unsigned>(mill)},{"started",committed}});
    // Stop future input at the real producer. Already dispatched cargo remains
    // authoritative and is processed normally; no raw ingredient has a reverse route.
    for(const auto& field:w.agriculture_fields())if(field.farm_id==paid.farm)run.drain(field.field_id);
    run.drain(paid.farm);
    run.until([&]{return w.demolition_status(paid.farm).active_couriers==0;},"Paid Farm real returning Food/Grower did not settle");
    bool mill_loaded=false,shop_loaded=false;
    run.until([&]{
        for(const auto& trip:w.processed_food_state()->trips)if(t::cargo(trip)>0) {
            if(!mill_loaded&&trip.source==mill){mill_loaded=true;run.capture("loaded-mill-food",{{"source",static_cast<unsigned>(mill)},{"target",static_cast<unsigned>(trip.target)},{"cargo",t::cargo(trip)}});}
            if(!shop_loaded&&trip.source==shop){shop_loaded=true;run.capture("loaded-shop-food",{{"source",static_cast<unsigned>(shop)},{"target",static_cast<unsigned>(trip.target)},{"cargo",t::cargo(trip)}});}
        }
        const auto& stock=t::stock(w,mill).amounts;
        return mill_loaded&&shop_loaded&&std::all_of(stock.begin(),stock.begin()+7,[](int n){return n==0;})&&
            std::none_of(w.couriers().begin(),w.couriers().end(),[&](const auto& c){return c.phase!=sim::CourierPhase::IdleAtWorkshop&&c.target==mill;});
    },"Actual Mill/Shop failed physical meals or retained raw input never finished processing");
    run.drain(mill);run.capture("mill-draining");
    run.until([&]{return w.demolition_status(mill).allowed;},"Actual Mill committed recipe/meals/courier failed settlement");run.remove(mill,"mill-closed");
    run.drain(shop);run.capture("shop-draining");run.until([&]{return w.demolition_status(shop).allowed;},"Shop did not physically deliver meals/return");run.remove(shop,"shop-closed");
    (void)run.rebuild(mill,mill_command,"mill-rebuilt");(void)run.rebuild(shop,shop_command,"shop-rebuilt");return run.finish();
}
Json warehouse_city(const Source& context,const Options& options) {
    auto candidate=context.create();auto paid=base(candidate,C::PlaceOriginalWheatField);const auto warehouse=body(candidate,paid,C::PlaceWarehouse);
    l::check(p::buy(candidate,paid,sim::set_building_operation(paid.market,false)),"Pause actual Market input competition refused");
    Run run(context,options,"warehouse-loaded",paid);auto& w=run.world;const auto command=replacement(w,warehouse);run.pause_resume(warehouse);
    run.until([&]{for(const auto& trip:w.processed_food_state()->trips)if(trip.target==warehouse&&t::cargo(trip)>0)return true;return false;},
        "No physically loaded Warehouse input trip");run.capture("loaded-warehouse-input",{{"warehouse",static_cast<unsigned>(warehouse)}});
    for(const auto& field:w.agriculture_fields())if(field.farm_id==paid.farm)run.drain(field.field_id);run.drain(paid.farm);
    run.until([&]{return std::any_of(t::stock(w,warehouse).amounts.begin(),t::stock(w,warehouse).amounts.end(),[](int n){return n>0;});},"Actual Warehouse incoming cargo did not arrive");
    run.refuse(sim::demolish_building(warehouse),"Nonempty Warehouse stock cannot be discarded");run.drain(warehouse);run.capture("nonempty-drain");
    run.act(sim::set_building_operation(paid.market,true),"resume-actual-Market-receiver");
    run.until([&]{for(const auto& trip:w.processed_food_state()->trips)if(trip.source==warehouse&&t::cargo(trip)>0)return true;return false;},"Warehouse stock did not physically evacuate");
    run.capture("loaded-warehouse-output",{{"warehouse",static_cast<unsigned>(warehouse)}});
    run.until([&]{return w.demolition_status(warehouse).allowed;},"Warehouse actual stock/cargo/incoming commitments never settled");run.remove(warehouse,"warehouse-closed");
    (void)run.rebuild(warehouse,command,"warehouse-rebuilt");return run.finish();
}
std::vector<sim::Cell> network(const sim::World& w,Id pump,Id field,sim::Cell& cut) {
    std::uint8_t orientation=0;for(const auto& row:w.irrigation_state()->pumps)if(row.building_id==pump)orientation=row.orientation;
    const auto shape=orig::pump_geometry(w.building(pump).cell,orientation);const auto crop=w.building(field).cell;
    const auto admitted=[&](const std::vector<sim::Cell>& cells,sim::Cell seed) {
        if(cells.size()<21||cells.size()>sim::irrigation_gesture_limit)return false;
        std::set<std::pair<int,int>> unique;
        for(const auto c:cells)if(!unique.emplace(c.x,c.y).second||(c!=seed&&std::find(shape.seeds.begin(),shape.seeds.end(),c)!=shape.seeds.end()))return false;
        if(!w.validate_irrigation_batch(cells).accepted)return false;auto trial=w;
        return trial.execute_irrigation_batch(cells).accepted&&reachable_fields(trial);
    };
    for(const auto seed:shape.seeds) {
        if(!w.validate({C::PlaceIrrigationDitch,seed}).accepted)continue;
        std::vector<sim::Cell> goals;
        for(int dy=-5;dy<=5;++dy)for(int dx=-5;dx<=5;++dx){const sim::Cell c{crop.x+dx,crop.y+dy};if(orig::field_in_irrigation_range(crop,c)&&w.validate({C::PlaceIrrigationDitch,c}).accepted)goals.push_back(c);}
        std::stable_sort(goals.begin(),goals.end(),[&](auto a,auto b){return p::distance(seed,a)<p::distance(seed,b);});if(goals.size()>24)goals.resize(24);
        for(const auto goal:goals)for(const auto& first:p::road_options(seed,goal)) {
            if(admitted(first,seed)){cut=seed;return first;}
            for(const auto d:std::array<sim::Cell,4>{{{1,0},{-1,0},{0,1},{0,-1}}}) {
                const sim::Cell end{goal.x+24*d.x,goal.y+24*d.y};if(!w.in_bounds(end))continue;
                for(const auto& tail:p::road_options(goal,end)) {
                    if(first.empty()||tail.empty()||first.size()+tail.size()>sim::irrigation_gesture_limit+1)continue;
                    auto cells=first;cells.insert(cells.end(),tail.begin()+1,tail.end());if(admitted(cells,seed)){cut=seed;return cells;}
                }
            }
        }
    }return {};
}
Json pump_city(const Source& context,const Options& options) {
    auto candidate=context.create();p::Plan initial;sim::Command pump_command{C::PlaceIrrigationPump,{100,139}};pump_command.orientation=3;
    l::check(p::buy(candidate,initial,pump_command),"Predeclared actual Chengdu Pump0 source geometry refused");const auto pump=*candidate.building_owner_at(pump_command.cell);
    auto paid=base(candidate,C::PlaceOriginalWheatField,false);paid.commands.insert(paid.commands.begin(),initial.commands.begin(),initial.commands.end());
    l::check(connect(candidate,paid,pump),"Actual Pump cannot join paid no-Watch road network");
    const auto field=candidate.agriculture_fields().front().field_id;sim::Cell cut{};const auto cells=network(candidate,pump,field,cut);
    l::check(!cells.empty(),"Bounded normal batch planner found no single-seed21-cell actual crop network");
    Run run(context,options,"pump-fire",paid);auto& w=run.world;
    const auto batch_before=w.snapshot();const auto admitted=w.execute_irrigation_batch(cells);
    l::check(admitted.accepted&&admitted.changed,"Ordinary full paid irrigation batch refused");
    if(run.paired)l::check(run.paired->execute_irrigation_batch(cells).accepted&&run.paired->snapshot()==w.snapshot(),"Restored actual paid ditch transaction differs");
    Json points=Json::array();for(const auto c:cells)points.push_back({c.x,c.y});
    run.commands.push_back({{"kind","ditch_batch"},{"tick",w.ticks()},{"cells",points},{"funds_before",batch_before.treasury},{"funds_after",w.treasury()},
        {"sequence_before",batch_before.command_sequence},{"sequence_after",w.command_sequence()}});
    const auto wet=[&]{std::size_t n=0;for(const auto& d:w.irrigation_state()->ditches)n+=w.irrigation_ditch_wet(d.cell);return n;};
    const auto facts=[&]{const auto s=w.irrigation_pump_status(pump);return Json{{"pump",static_cast<unsigned>(pump)},{"field",static_cast<unsigned>(field)},
        {"wet_ditches",wet()},{"water_available",w.irrigation_field_status(w.building(field).cell).water_available},
        {"burning",w.building_on_fire(pump)},{"assigned_workers",s.assigned_workers},{"staffed",s.staffed},
        {"operating",s.operating},{"supplying",s.supplying},{"fire_remaining",w.fire_remaining(pump)},
        {"last_phase_tick",s.last_phase_tick?Json(*s.last_phase_tick):Json(nullptr)},
        {"eligible_since_tick",s.eligible_since_tick?Json(*s.eligible_since_tick):Json(nullptr)}};};
    run.until([&]{return wet()>=21&&w.irrigation_field_status(w.building(field).cell).water_available;},"Actual paid no-Watch Pump never supplied its crop network");
    l::check(w.ticks()<1900,"Initial source staffing/water arrived after predeclared fire control boundary");run.capture("wet-network",facts());
    run.act({C::RemoveIrrigationDitch,cut},"cut-the-only-actual-paid-Pump-seed");l::check(!wet(),"Sole-seed cut retained actual wet cache");run.capture("cut-dry",facts());
    run.act({C::PlaceIrrigationDitch,cut},"repair-paid-seed-at-full-price");l::check(!wet(),"Ditch repair skipped phase27 refill");run.capture("repaired-before-phase",facts());
    run.until([&]{return wet()>=21;},"Actual repaired network failed next-phase refill");run.capture("repaired-wet",facts());
    run.act(sim::set_building_operation(pump,false),"pause-actual-Pump");l::check(!wet(),"Paused Pump kept supplied wet cache");run.capture("paused-dry",facts());
    run.act(sim::set_building_operation(pump,true),"resume-actual-Pump");l::check(!wet(),"Pump restart skipped phase27");run.capture("restarted-before-phase",facts());
    run.until([&]{return wet()>=21;},"Actual restarted Pump failed refill");run.capture("restarted-wet",facts());
    l::check(w.ticks()<1999,"Actual pause/cut/refill chain overran predeclared Pump prefire witness");
    run.until([&]{return w.ticks()==1999;},"No-Watch Pump did not reach actual prefire tick1999");
    l::check(w.building(pump).placed_tick==0&&!w.building_on_fire(pump)&&w.workers_assigned(pump)>0&&wet()>=21&&
        w.irrigation_field_status(w.building(field).cell).water_available,"Actual no-Watch Pump was not staffed/wet immediately before natural ignition");
    run.capture("wet-before-natural-fire-1999",facts());run.tick();
    l::check(w.ticks()==2000&&w.building_on_fire(pump)&&w.fire_remaining(pump)==600&&!wet()&&
        !w.irrigation_field_status(w.building(field).cell).water_available,"Actual Pump fire failed immediate wet-loss boundary2000");
    run.refuse(sim::demolish_building(pump),"Burning Pump removal cannot erase actual fire");run.capture("actual-Pump-fire-dry-2000",facts());
    run.until([&]{return w.ticks()==2600;},"Actual Pump fire did not reach natural600-tick expiry");
    l::check(!w.building_on_fire(pump)&&!wet(),"Natural expiry fabricated immediate wet refill");run.capture("natural-expiry-before-refill",facts());
    run.until([&]{return w.workers_assigned(pump)>0;},"Ordinary postfire immigration did not restore actual Pump staffing");
    run.until([&]{return wet()>=21;},"Naturally expired/re-staffed Pump did not refill at an actual irrigation phase");
    const auto status=w.irrigation_pump_status(pump);l::check(status.last_phase_tick&&status.eligible_since_tick&&*status.last_phase_tick>=*status.eligible_since_tick,
        "Postfire supply lacks real eligibility/phase epoch");run.capture("postfire-real-refill",facts());
    run.drain(pump);l::check(!wet(),"Draining actual Pump kept its wet supply");
    run.until([&]{return w.demolition_status(pump).allowed;},"Actual Pump could not settle before retirement");run.remove(pump,"pump-closed");
    const auto fresh=run.rebuild(pump,pump_command,"pump-rebuilt-before-phase");l::check(!wet(),"New paid Pump bypassed its eligibility/refill epoch");
    run.until([&]{return wet()>=21&&w.irrigation_field_status(w.building(field).cell).supplying_pump==fresh;},"Full-price new Pump failed its real phase27 refill");
    run.capture("rebuilt-real-refill",{{"pump",static_cast<unsigned>(fresh)},{"wet_ditches",wet()},{"assigned_workers",w.workers_assigned(fresh)}});return run.finish();
}
int proof(const Options& options) {
    l::check(options.map=="Cities/Chengdu.map","Latest42 integration declares the actual Chengdu source geometry only");
    Input model(options.data/"Model/EmperorBuildingModels.txt"),map(options.data/options.map);Source context(options.data,options.map);
    std::vector<Input> creator;std::uintmax_t total=0;
    if(!options.replay.empty()) {
        l::check(!l::below(options.output,options.replay)&&!l::below(options.replay,options.output),"Latest Creator/Replay outputs must be disjoint");
        for(const auto& e:fs::recursive_directory_iterator(options.replay)){l::check(!e.is_symlink()&&(e.is_regular_file()||e.is_directory()),"Creator tree must contain ordinary owned files/directories only");
            if(e.is_regular_file()){total+=e.file_size();l::check(creator.size()<1024&&total<=512U*1024U*1024U,"Creator proof exceeds bounded evidence allowance");creator.emplace_back(e.path());}}
    }
    const Json inventory=Json::array({"food-wheat","food-millet","food-rice","food-cabbage","food-soy","material-tea","material-lacquer","material-mulberry",
        "pump-fire","quay-loaded","tent-loaded","mill-shop-loaded","warehouse-loaded"});
    l::write(options.output/"criteria-before-cities.json",{{"format","openemperor-latest42-lifecycle-criteria-v1"},{"cities",inventory},
        {"maximum_ticks_per_city",40000},{"journal_limit_per_city",8},{"retained_body_limit",82},{"retained_channel_limit",58},
        {"Hemp","Separate unchanged --hemp-proof actual42/58 city: two lifetime Farms/two Fields/four closures"},
        {"Supplements","Separate mixed42 loaded Salt/Spices canonical/Recovery checkpoints; Mine remains protected"},
        {"injection",false}});
    Json cities=Json::array();
    for(const auto [type,name]:std::array<std::pair<C,const char*>,5>{{{C::PlaceOriginalWheatField,"food-wheat"},{C::PlaceOriginalMilletField,"food-millet"},
        {C::PlaceOriginalRiceField,"food-rice"},{C::PlaceOriginalCabbageField,"food-cabbage"},{C::PlaceOriginalSoybeanField,"food-soy"}}})cities.push_back(food_city(context,options,type,name));
    cities.push_back(material_city(context,options,C::PlaceOriginalTeaCuringShed,C::PlaceOriginalTeaBush,"material-tea"));
    cities.push_back(material_city(context,options,C::PlaceOriginalLacquerRefinery,C::PlaceOriginalLacquerTree,"material-lacquer"));
    cities.push_back(material_city(context,options,C::PlaceOriginalSilkwormShed,C::PlaceOriginalMulberryTree,"material-mulberry"));
    cities.push_back(pump_city(context,options));cities.push_back(animal_city(context,options,true));cities.push_back(animal_city(context,options,false));
    cities.push_back(processing_city(context,options));cities.push_back(warehouse_city(context,options));
    model.unchanged();map.unchanged();for(const auto& input:creator)input.unchanged();
    if(!options.replay.empty()){std::size_t count=0;for(const auto& e:fs::recursive_directory_iterator(options.replay)){l::check(!e.is_symlink(),"Creator gained symlink");count+=e.is_regular_file();}l::check(count==creator.size(),"Creator evidence inventory changed");}
    l::write(options.output/"report.json",{{"format","openemperor-latest42-lifecycle-proof-v1"},{"status","PASS"},{"rule",42},{"policy",3},{"schema",58},
        {"contract",sim::hemp_reconfiguration_contract},{"contract_revision",sim::hemp_reconfiguration_revision},{"map",options.map.generic_string()},
        {"map_sha256",context.terrain->source_map_sha256()},{"model_sha256",context.model->provenance().sha256},{"cities",cities},
        {"source_bytes_mode_mtime_unchanged",true},{"separate_process_exact",!options.replay.empty()},{"snapshot_stock_funds_population_or_timer_injection",false},
        {"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"},{"economic_stability","NOT_ESTABLISHED"},
        {"claim_scope","Finite actual paid42/58 retirement/rebuild cities; separate Hemp and mixed Supplement proofs remain required"}});
    std::cout<<"PASS actual paid42/58 lifecycle cities, natural Pump fire/wet loss, canonical Recovery and independent replay; native/human NOT_RUN\n";return 0;
}
} // namespace latest
} // namespace
int main(int argc,char** argv) {
    fs::path output;
    try {
        if(argc==2&&std::string_view(argv[1])=="--help"){std::cout<<usage<<'\n';return 0;}
        const auto options=::options(argc,argv);output=options.output;
        if(options.latest42)return latest::proof(options);
        Input model(options.data/"Model/EmperorBuildingModels.txt"),map(options.data/options.map);
        Context context(options.data,options.map);Json results=Json::array(),checkpoints=Json::array();
        for(const auto kind:kinds)results.push_back(scenario(context,options,kind,checkpoints));
        model.unchanged();map.unchanged();
        const Json report={{"format","openemperor-complete-agriculture-reconfiguration-acceptance-v1"},{"status","PASS"},
            {"rule",39},{"policy",3},{"schema",55},{"contract",sim::complete_agriculture_reconfiguration_contract},
            {"contract_revision",sim::complete_agriculture_reconfiguration_revision},{"map",options.map.generic_string()},
            {"owners",results},{"checkpoints",checkpoints},{"owner_count",9},{"separate_process_replay_exact",!options.replay.empty()},
            {"source_bytes_mode_mtime_unchanged",true},{"snapshot_stock_or_population_injection",false},
            {"claim_scope","Nine real-model paid empty/settled owners; source-bound removal, new identity rebuild, persistence and independent replay. No active cargo or integrated-city claim."},
            {"native_metal","NOT_RUN"},{"human_acceptance","NOT_RUN"}};
        l::write(output/"report.json",report);std::cout<<"PASS: Rule39/schema55 nine source-bound empty/settled owner lifecycles\n";return 0;
    } catch(const std::exception& error) {
        if(!output.empty())try{l::write(output/"report.json",{{"status","FAIL"},{"reason",error.what()}});}catch(...){}
        std::cerr<<"Complete Agriculture reconfiguration acceptance FAIL: "<<error.what()<<'\n';return 1;
    }
}
