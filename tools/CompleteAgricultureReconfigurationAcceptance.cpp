// Supplied-model owner closure through ordinary paid World commands. The
// shared helpers' authored model/map factories are never instantiated here.
#include "../tests/LuxuryProgressionFixture.h"
#include "../tests/OriginalLongplayFixture.h"
#include "../tests/CheckpointRecoveryProof.h"
#include "simulation/CompleteAgricultureReconfigurationContract.h"
#include "FoodNativePlaytest.h"

#include <array>
#include <map>

namespace l=oe_luxury_progression;
namespace p=oe_food_playtest;
namespace {
using Id=sim::BuildingId;
using C=sim::CommandType;
constexpr const char* usage="openemperor-complete-agriculture-reconfiguration-acceptance --data ABS --output FRESH_.local/agri-mac15/SUBDIR [--map Cities/Chengdu.map] [--replay PRIOR_RUN_DIR]";
struct Input {
    fs::path path;std::string bytes;fs::perms permissions;fs::file_time_type modified;
    explicit Input(fs::path value):path(std::move(value)) {
        l::no_symlinks(path);l::check(fs::is_regular_file(path)&&fs::file_size(path)<=64U*1024U*1024U,"Require bounded regular source input");
        bytes=l::q::f::read_text(path);permissions=fs::status(path).permissions();modified=fs::last_write_time(path);
    }
    void unchanged()const {l::check(l::q::f::read_text(path)==bytes&&fs::status(path).permissions()==permissions&&fs::last_write_time(path)==modified,"Read-only source/replay input changed");}
};
struct Options {fs::path data,output,map="Cities/Chengdu.map",replay;};
Options options(int argc,char** argv) {
    std::map<std::string,std::string> values;
    for(int n=1;n<argc;n+=2){l::check(n+1<argc,usage);const std::string key=argv[n];
        l::check(key=="--data"||key=="--output"||key=="--map"||key=="--replay",usage);
        l::check(values.emplace(key,argv[n+1]).second,"Duplicate acceptance argument");}
    l::check(values.contains("--data")&&values.contains("--output"),usage);Options out;
    l::no_symlinks(values.at("--data"));out.data=fs::canonical(values.at("--data"));
    if(values.contains("--map"))out.map=values.at("--map");
    l::check(!out.map.is_absolute()&&!out.map.empty(),"Require a relative supplied map");
    for(const auto& part:out.map)l::check(part!="..","Map cannot escape source root");
    if(values.contains("--replay")){l::no_symlinks(values.at("--replay"));out.replay=fs::canonical(values.at("--replay"));}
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
} // namespace
int main(int argc,char** argv) {
    fs::path output;
    try {
        if(argc==2&&std::string_view(argv[1])=="--help"){std::cout<<usage<<'\n';return 0;}
        const auto options=::options(argc,argv);output=options.output;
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
