#include "HempReconfigurationFixture.h"
#include "maps/SandboxPlacement.h"
#include "persistence/RecoveryStore.h"
#include <functional>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>
#include <string_view>

namespace {
namespace t=oe_hemp_reconfiguration_fixture;
namespace sim=t::sim;namespace save=t::save;namespace fs=std::filesystem;
using Json=nlohmann::json;using t::check;
template<class Action>void rejects(Action action,const char* why) {
    try {action();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
std::map<fs::path,std::string> inventory(const fs::path& root) {
    std::map<fs::path,std::string> out;
    for(const auto& item:fs::recursive_directory_iterator(root))if(item.is_regular_file())
        out.emplace(fs::relative(item.path(),root),t::f::read_text(item.path()));
    return out;
}
sim::World roundtrip(const t::Fixture& f,const sim::World& world,const std::string& name) {
    const auto path=f.root.path/name;const auto before=world.snapshot();
    save::write_save(path,f.document(world),f.root.data,f.mask());const auto bytes=t::f::read_text(path);
    const auto document=save::read_save(path);const auto json=Json::parse(bytes);
    check(document.source_schema_version==58&&document.world==before&&json.at("rules").at("version")==42&&
        json.at("rules").at("hemp_reconfiguration")==sim::hemp_reconfiguration_contract&&
        json.at("rules").at("hemp_reconfiguration_revision")==1&&
        json.at("rules").contains("advanced_food_logistics")&&json.at("rules").contains("salt_spices_meals")&&
        json.at("world").at("hemp_reconfiguration").at("revision")==1,
        "Canonical58 lost its exact generation, epochs or inherited41/40 contracts");
    auto restored=f.restore(document);check(restored.snapshot()==before,"Exact58 restore changed paid epoch/work/cargo authority");
    save::write_save(path,f.document(restored),f.root.data,f.mask());
    check(t::f::read_text(path)==bytes&&world.snapshot()==before,"Whole canonical58 roundtrip changed bytes or the source World");
    t::valid(restored);return restored;
}
struct Checkpoints {
    const t::Fixture& fixture;save::RecoveryStore recovery;std::string history;unsigned count=0;
    Checkpoints(const t::Fixture& f,const sim::World& world,const char* name):fixture(f),
        recovery(f.root.path/name,f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction),
        history(recovery.create_history(f.document(world),f.mask())){}
    void capture(const sim::World& world,const char* label) {
        const auto name=std::to_string(count++)+"-"+label+".json";auto loaded=roundtrip(fixture,world,name);auto expected=world;
        const auto canonical=t::f::read_text(fixture.root.path/name);
        const auto entry=recovery.write_checkpoint(history,fixture.document(world),fixture.mask());
        check(entry.loadable()&&entry.schema==58&&entry.rule_version==42&&entry.tick==world.ticks()&&
            t::f::read_text(entry.path)==canonical&&fixture.restore(save::read_save(entry.path)).snapshot()==world.snapshot(),
            "Ordinary Recovery changed exact58 epochs, references, physical cargo or publication bytes");
        for(unsigned tick=0;tick<64;++tick){expected.tick();loaded.tick();check(expected.snapshot()==loaded.snapshot(),
            "Canonical58 restored continuation changed actual field work, physical return or retained epoch history");}
    }
};
void epochs() {
    t::Fixture f;auto world=f.world();Checkpoints proof(f,world,"epochs58-recovery");proof.capture(world,"fresh-empty");
    auto scene=t::build(world);proof.capture(world,"paid-source-and-field");
    t::until(world,[&]{return world.building(scene.farm).progress>0&&world.building(scene.farm).progress<80;},"Paid Hemp never earned partial work");
    proof.capture(world,"actual-partial-work");t::earn_loaded_return(world,scene);t::drain(world,scene.field1);
    check(world.seasonal_hemp_grower_cargo(scene.grower)==1,"Drain save control lacks actual loaded Hemp cargo");proof.capture(world,"draining-loaded-return");
    t::until(world,[&]{return world.demolition_status(scene.field1).allowed;},"Draining actual Hemp return never settled");
    proof.capture(world,"drained-settled");t::remove(world,scene.field1);
    const auto closed=world.hemp_reconfiguration_state()->epochs.front();check(closed.end.has_value(),"Actual removal did not freeze its epoch end");
    const auto funds=world.treasury();sim::Command field{sim::CommandType::PlaceOriginalHempField,world.building(scene.field1).cell};field.building_id=scene.farm;
    t::f::buy(world,field);scene.field2=*world.building_owner_at(field.cell);
    check(world.hemp_reconfiguration_state()->epochs.back().start==*closed.end&&scene.field2>scene.field1&&
        world.treasury()==funds-world.construction_cost(field.type),"Paid replacement reset old work, reused identity or skipped its full price");
    proof.capture(world,"rebuilt-empty-old-receipt");
    t::until(world,[&]{return world.building(scene.farm).progress>0&&world.building(scene.farm).progress<80;},"Replacement Hemp never earned partial work");
    check(t::hemp(world,scene.farm).latest_trip->field_id==scene.field1&&t::hemp(world,scene.farm).last_receipt->field_id==scene.field1,
        "Partial new binding rewrote its genuinely completed old trip or receipt");proof.capture(world,"rebuilt-partial-old-receipt");
    t::earn_replacement_trip(world,scene);proof.capture(world,"replacement-loaded-old-receipt");
    t::until(world,[&]{const auto& farm=t::hemp(world,scene.farm);return farm.latest_trip->returned_tick&&farm.last_receipt->field_id==scene.field2;},
        "Replacement loaded Hemp never physically returned");proof.capture(world,"replacement-accepted-source-return");
    check(world.hemp_reconfiguration_state()->epochs.front()==closed,"Later work changed a closed field epoch");
}
Json& epoch(Json& value,std::size_t n){return value["world"]["hemp_reconfiguration"]["epochs"][n];}
Json& closed_journal(Json& value,sim::BuildingId id) {
    for(auto& row:value["world"]["agriculture_reconfiguration"]["entries"])if(row["building_id"]==static_cast<std::uint32_t>(id))return row;
    throw std::runtime_error("Hostile control lost its genuine closed journal row");
}
sim::AgricultureReconfigurationEntry& closed_journal(sim::WorldSnapshot& value,sim::BuildingId id) {
    for(auto& row:value.agriculture_reconfiguration->entries)if(row.building_id==id)return row;
    throw std::runtime_error("Hostile control lost its genuine closed journal row");
}
void hostile() {
    t::Fixture f;auto world=f.world();const auto scene=t::earn_rebuilt_partial(world);
    const auto path=f.root.path/"hostile58.json";roundtrip(f,world,path.filename().string());const auto canonical=t::f::read_text(path);
    const auto before=world.snapshot();
    const auto source_map=t::f::read_text(f.root.data/f.map_relative);
    const auto source_model=t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt");
    save::RecoveryStore recovery(f.root.path/"hostile58-recovery",f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto history=recovery.create_history(f.document(world),f.mask());const auto published=inventory(recovery.root());
    const auto json_refusal=[&](const std::function<void(Json&)>& edit) {
        auto value=Json::parse(canonical);edit(value);const auto supplied=value.dump();t::f::write_text(path,supplied);
        rejects([&]{(void)f.restore(save::read_save(path));},"Malformed/forged Hemp JSON was restored");
        check(t::f::read_text(path)==supplied,"Rejected Hemp reader rewrote supplied bytes");t::f::write_text(path,canonical);
    };
    const auto mutation=[&](const std::function<void(sim::WorldSnapshot&)>& edit,const std::function<void(Json&)>& edit_json) {
        auto bad=before;edit(bad);rejects([&]{(void)f.restore(bad);},"Forged Hemp epoch snapshot was restored");json_refusal(edit_json);
        auto document=f.document(world);document.world=bad;
        rejects([&]{save::write_save(path,document,f.root.data,f.mask());},"Forged Hemp epoch reached its canonical writer");
        rejects([&]{(void)recovery.write_checkpoint(history,document,f.mask());},"Forged Hemp epoch reached Recovery publication");
        check(t::f::read_text(path)==canonical&&inventory(recovery.root())==published&&world.snapshot()==before,
            "Rejected Hemp epoch mutation changed World, canonical target or Recovery inventory");
    };
    mutation([](auto& s){s.hemp_reconfiguration.reset();},[](auto& j){j["world"].erase("hemp_reconfiguration");});
    mutation([](auto& s){s.hemp_reconfiguration->epochs.clear();},[](auto& j){j["world"]["hemp_reconfiguration"]["epochs"]=Json::array();});
    mutation([](auto& s){s.hemp_reconfiguration->epochs.push_back(s.hemp_reconfiguration->epochs.back());},[](auto& j){auto& a=j["world"]["hemp_reconfiguration"]["epochs"];a.push_back(a.back());});
    mutation([](auto& s){s.hemp_reconfiguration->epochs[1].field_id=s.hemp_reconfiguration->epochs[0].field_id;},[](auto& j){epoch(j,1)["field_id"]=epoch(j,0)["field_id"];});
    mutation([&](auto& s){s.hemp_reconfiguration->epochs[1].farm_id=scene.city.farm;},[&](auto& j){epoch(j,1)["farm_id"]=static_cast<std::uint32_t>(scene.city.farm);});
    mutation([](auto& s){s.hemp_reconfiguration->epochs[0].start.productive_ticks=1;},[](auto& j){epoch(j,0)["start"]["productive_ticks"]=1;});
    mutation([](auto& s){s.hemp_reconfiguration->epochs[1].start.productive_ticks=UINT64_MAX;},[](auto& j){epoch(j,1)["start"]["productive_ticks"]=UINT64_MAX;});
    mutation([](auto& s){s.hemp_reconfiguration->epochs[0].end.reset();},[](auto& j){epoch(j,0)["end"]=nullptr;});
    mutation([](auto& s){s.hemp_reconfiguration->epochs[1].end=s.hemp_reconfiguration->epochs[0].end;},[](auto& j){epoch(j,1)["end"]=epoch(j,0)["end"];});
    mutation([](auto& s){++s.hemp_reconfiguration->epochs[0].end->returned;},[](auto& j){epoch(j,0)["end"]["returned"]=epoch(j,0)["end"]["returned"].template get<std::uint64_t>()+1;});
    mutation([](auto& s){s.hemp_reconfiguration->epochs[1].binding_sequence=0;},[](auto& j){epoch(j,1)["binding_sequence"]=0;});
    mutation([&](auto& s){s.hemp_reconfiguration->epochs[1].binding_sequence=*closed_journal(s,scene.field1).removed_sequence;},[&](auto& j){epoch(j,1)["binding_sequence"]=closed_journal(j,scene.field1)["removed_sequence"];});
    mutation([&](auto& s){closed_journal(s,scene.field1).removed_tick.reset();},[&](auto& j){closed_journal(j,scene.field1)["removed_tick"]=nullptr;});
    mutation([&](auto& s){closed_journal(s,scene.field1).removed_sequence.reset();},[&](auto& j){closed_journal(j,scene.field1)["removed_sequence"]=nullptr;});
    mutation([&](auto& s){for(auto& r:s.seasonal_agriculture->hemp_farms)if(r.farm_id==scene.farm)r.last_receipt->field_id=scene.field2;},[&](auto& j){
        for(auto& r:j["world"]["seasonal_agriculture"]["hemp_farms"])if(r["farm_id"]==static_cast<std::uint32_t>(scene.farm))r["last_receipt"]["field_id"]=static_cast<std::uint32_t>(scene.field2);});
    for(const auto edit:std::array<std::function<void(Json&)>,9>{{
        [](auto& j){j["rules"]["hemp_reconfiguration"]="unqualified";},[](auto& j){j["rules"]["hemp_reconfiguration_revision"]=2;},
        [](auto& j){j["world"]["hemp_reconfiguration"]["revision"]=2;},[](auto& j){j["world"]["hemp_reconfiguration"]["unexpected_stock"]=1;},
        [](auto& j){epoch(j,0)["start"]["productive_ticks"]=-1;},[](auto& j){epoch(j,0)["start"]["grown"]=1.5;},
        [](auto& j){epoch(j,0)["end"].erase("returned");},[](auto& j){epoch(j,1)["extra"]=0;},
        [](auto& j){j["schema_version"]=57;}}})json_refusal(edit);
    for(const std::string needle:{"\"revision\": 1","\"productive_ticks\": 0"}) {
        auto duplicate=canonical;const auto at=duplicate.find(needle);check(at!=std::string::npos,"Duplicate-key hostile lacks its control field");
        duplicate.insert(at,needle+",");t::f::write_text(path,duplicate);
        rejects([&]{(void)save::read_save(path);},"Schema58 duplicate JSON key was accepted");
        check(t::f::read_text(path)==duplicate,"Duplicate-key reader changed supplied bytes");t::f::write_text(path,canonical);
    }
    check(world.snapshot()==before&&inventory(recovery.root())==published&&t::f::read_text(path)==canonical&&
        t::f::read_text(f.root.data/f.map_relative)==source_map&&t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt")==source_model,
        "Hemp hostile suite changed paid authority, source inputs or existing publication bytes");
}
void historical() {
    t::Fixture f;auto world=f.world();const auto scene=t::build(world);(void)scene;
    const auto fresh=f.root.path/"new58.json";roundtrip(f,world,fresh.filename().string());const auto bytes58=t::f::read_text(fresh);
    t::a::Fixture old;auto previous=old.world();t::a::build(previous);const auto old_file=old.root.path/"old57.json";
    t::a::roundtrip(old,previous,old_file.filename().string().c_str());const auto bytes57=t::f::read_text(old_file);const auto json57=Json::parse(bytes57);
    check(!json57["rules"].contains("hemp_reconfiguration")&&!json57["world"].contains("hemp_reconfiguration")&&!previous.hemp_reconfiguration_state(),
        "Historical41 acquired successor marker, state or saved fields");
    rejects([&]{(void)save::restore_advanced_food_logistics(save::read_save(fresh),f.root.data,f.mask(),f.policy,f.model,f.terrain,f.boundary);},
        "Historical41 explicit restore silently migrated a42 World");
    rejects([&]{save::write_save(old_file,f.document(world),f.root.data,f.mask());},"Rule42 writer overwrote an older57 save");
    rejects([&]{save::write_save(fresh,old.document(previous),old.root.data,old.mask());},"Historical41 writer overwrote a58 save");
    check(t::f::read_text(old_file)==bytes57&&t::f::read_text(fresh)==bytes58,"Cross-generation refusal changed existing save bytes");
    for(const std::string damaged:{"{\"schema_version\":58,\"broken\":","{\"schema_version\":\"58\",\"broken\":",
        "{\"schema_version\":58,\"schema_version\":1}","{\"padding\":0,\"schema_version\":58"}) {
        t::f::write_text(fresh,damaged);rejects([&]{save::write_save(fresh,old.document(previous),old.root.data,old.mask());},
            "Older writer overwrote a damaged protected58 target");check(t::f::read_text(fresh)==damaged,"Protected damaged58 target was rewritten");
    }
    t::f::write_text(fresh,bytes58);
    for(const auto place:{0,1,2}) {
        auto value=json57;
        if(place==0)value["rules"]["hemp_reconfiguration"]=sim::hemp_reconfiguration_contract;
        if(place==1)value["world"]["hemp_reconfiguration"]=Json::parse(bytes58)["world"]["hemp_reconfiguration"];
        if(place==2)value["hemp_reconfiguration_revision"]=1;
        t::f::write_text(old_file,value.dump());const auto supplied=t::f::read_text(old_file);
        rejects([&]{(void)save::read_save(old_file);},"Historical57 reader accepted foreign Hemp epoch authority");
        check(t::f::read_text(old_file)==supplied,"Historical foreign-authority refusal rewrote bytes");
    }
    t::f::write_text(old_file,bytes57);t::a::roundtrip(old,previous,old_file.filename().string().c_str());
    check(t::f::read_text(old_file)==bytes57,"Historical41 canonical bytes changed after successor operations");
}
void recovery() {
    t::Fixture f;
    // Branching reads the checkpoint without prepared dependencies. Earn this
    // case under the same complete source-derived policy that Recovery must
    // reconstruct, rather than the shared fixture's handmade land policy.
    f.policy=openemperor::maps::read_sandbox_map_permissions(f.root.data,f.map_relative,f.mask(),
        sim::kBridgesMapPermissionsPolicyVersion);
    const auto reread=openemperor::maps::read_sandbox_map_permissions(f.root.data,f.map_relative,f.mask(),
        sim::kBridgesMapPermissionsPolicyVersion);
    check(reread->canonical_state()==f.policy->canonical_state(),"Recovery source policy changed under its own exact buildable mask");
    auto world=f.world();const auto scene=t::earn_rebuilt_partial(world);
    save::RecoveryStore store(f.root.path/"recovery58",f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto history=store.create_history(f.document(world),f.mask());t::earn_replacement_trip(world,scene);
    const auto entry=store.write_checkpoint(history,f.document(world),f.mask());const auto document=save::read_save(entry.path);
    check(entry.loadable()&&entry.schema==58&&entry.rule_version==42&&document.world==world.snapshot(),"Loaded old-receipt42 Recovery identity differs");
    check(save::map_permissions_fingerprint(*reread,document.map_sha256)==document.map_permissions_sha256,
        "Canonical58 Recovery policy does not match independently reconstructed source permissions");
    const auto before=inventory(store.root());auto bad=document;bad.world.hemp_reconfiguration->epochs[0].end.reset();
    rejects([&]{(void)store.write_checkpoint(history,bad,f.mask());},"Invalid closed epoch was published to an existing Recovery history");
    rejects([&]{(void)store.create_history(bad,f.mask());},"Invalid epoch created a Recovery history");
    check(inventory(store.root())==before,"Failed58 Recovery publication changed an earlier checkpoint or metadata");
    const auto branch=store.create_history(document,f.mask(),save::RecoveryParent{history,entry.sequence});
    const auto catalog=store.catalog();check(branch!=history&&catalog.histories.size()==2,"Exact58 Recovery branch replaced its parent history");
    auto loaded=f.restore(document);auto original=world;
    for(unsigned tick=0;tick<128;++tick){loaded.tick();original.tick();check(loaded.snapshot()==original.snapshot(),"Loaded58 Recovery branch continuation changed real return or epoch accounting");}
    const auto payload=t::f::read_text(entry.path);auto corrupt=Json::parse(payload);epoch(corrupt,0)["end"]["returned"]=UINT64_MAX;
    t::f::write_text(entry.path,corrupt.dump());const auto supplied=t::f::read_text(entry.path);
    rejects([&]{(void)f.restore(save::read_save(entry.path));},"Corrupt58 Recovery payload was restored");
    const auto broken=store.catalog();bool rejected=false;
    for(const auto& h:broken.histories)for(const auto& row:h.entries)if(row.path==entry.path)rejected=!row.loadable();
    check(rejected&&t::f::read_text(entry.path)==supplied,"Recovery catalog accepted or rewrote a corrupt epoch payload");
}
} // namespace
int main(int argc,char** argv) {try {
    if(argc!=3||std::string_view(argv[1])!="--case")throw std::runtime_error("Use --case epochs|hostile|historical|recovery");
    const std::string_view name=argv[2];if(name=="epochs")epochs();else if(name=="hostile")hostile();
    else if(name=="historical")historical();else if(name=="recovery")recovery();else throw std::runtime_error("Unknown Hemp save case");
    std::cout<<"Exact58 Hemp save/Recovery case "<<name<<" passed\n";return 0;
}catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
