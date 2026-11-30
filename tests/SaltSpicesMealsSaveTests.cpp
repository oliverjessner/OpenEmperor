#include "SaltSpicesMealsFixture.h"
#include "persistence/RecoveryStore.h"
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>

namespace {
namespace t=oe_salt_spices_meals_fixture;
namespace sim=t::sim;
namespace save=t::save;
namespace fs=std::filesystem;
using Json=nlohmann::json;
using t::check;
template<class Action>void rejects(Action action,const char* why) {
    try{action();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
std::map<fs::path,std::string> inventory(const fs::path& root) {
    std::map<fs::path,std::string> result;
    for(const auto& entry:fs::recursive_directory_iterator(root))
        if(entry.is_regular_file())result.emplace(fs::relative(entry.path(),root),t::f::read_text(entry.path()));
    return result;
}
bool loaded5(const sim::World& w,sim::BuildingId source,sim::BuildingId target={}) {
    for(const auto& trip:w.processed_food_state()->trips)if(trip.source==source&&
        (target==sim::BuildingId{}||trip.target==target)&&trip.loaded[11]>trip.delivered[11]+trip.returned[11])return true;
    return false;
}
void real_pipeline_checkpoints_and_recovery() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,true,false);
    const auto map=t::f::read_text(f.root.data/t::f::map_relative),model=t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt");
    save::RecoveryStore recovery(f.root.path/"supplements56-recovery",f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto history=recovery.create_history(f.document(w),f.mask());unsigned number=0;
    const auto checkpoint=[&](const char* label) {
        const auto filename="supplements56-"+std::to_string(number++)+"-"+label+".json";
        auto restored=t::roundtrip(f,w,filename.c_str());auto expected=w;
        const auto bytes=t::f::read_text(f.root.path/filename);const auto json=Json::parse(bytes);
        check(json.at("rules").at("salt_spices_meals")==sim::salt_spices_meals_contract&&
            json.at("rules").at("salt_spices_meals_revision")==1&&
            json.at("rules").contains("complete_agriculture_reconfiguration")&&
            json.at("rules").contains("quality_aware_food_dispatch")&&json.at("world").contains("salt_spices_meals")&&
            json.at("world").at("processed_food").at("stocks")[0].at("amounts").size()==12,
            "Schema56 lost exact/inherited contracts or expanded sole Food columns");
        for(int tick=0;tick<64;++tick){expected.tick();restored.tick();check(expected.snapshot()==restored.snapshot(),"Exact56 checkpoint continuation diverged");}
        const auto entry=recovery.write_checkpoint(history,f.document(w),f.mask());
        check(entry.loadable()&&entry.schema==56&&entry.rule_version==40&&entry.tick==w.ticks()&&
            t::f::read_text(entry.path)==bytes&&f.restore(save::read_save(entry.path)).snapshot()==w.snapshot(),
            "Recovery changed supplement origin, physical cargo, recipe or House event authority");
    };
    checkpoint("paid-empty");t::order(w,city.mill);checkpoint("prepaid-outbound");
    t::until(w,[&]{return w.salt_spices_meals_state()->orders.back().boundary_tick.has_value();},"Save control never physically loaded Spices");
    checkpoint("loaded-caravan");
    t::until(w,[&]{const auto& m=t::mill(w,city.mill);return m.active&&m.active->grade==5;},"Save control never started actual Grade5 work");
    checkpoint("active-grade5");t::operate(w,city.mill,false);checkpoint("paused-grade5");t::operate(w,city.mill,true);
    t::until(w,[&]{return loaded5(w,city.mill,city.shop);},"Save control never dispatched real Mill→Shop Grade5 cargo");
    checkpoint("loaded-mill-shop");
    t::until(w,[&]{return loaded5(w,city.shop);},"Save control never dispatched real Shop→House Grade5 cargo");
    checkpoint("loaded-shop-house");
    t::until(w,[&]{return t::consumption_witness5(w)&&t::consumed5(w)>0;},"Save control lacks actual Grade5 House consumption");
    checkpoint("actual-consumption");
    check(recovery.catalog().histories.size()==1&&!recovery.catalog().truncated&&number==8,
        "Schema56 Recovery bypassed ordinary bounded history admission");
    check(t::f::read_text(f.root.data/t::f::map_relative)==map&&t::f::read_text(f.root.data/"Model/EmperorBuildingModels.txt")==model,
        "Schema56 save/Recovery changed supplied source bytes");t::valid(w);
}
void malformed_markers_origins_recipes_and_receipts_refuse_atomically() {
    t::Fixture f;auto w=f.world();const auto city=t::build(w,true,false);t::order(w,city.mill);
    t::until(w,[&]{return t::consumption_witness5(w)&&t::consumed5(w)>0;},"Hostile56 control lacks genuinely earned Grade5 consumption");
    const auto path=f.root.path/"hostile56.json";(void)t::roundtrip(f,w,"hostile56.json");
    const auto bytes=t::f::read_text(path);const auto original=Json::parse(bytes);const auto legal=w.snapshot();
    const auto reject=[&](auto edit,const char* why) {
        auto json=original;edit(json);const auto supplied=json.dump();t::f::write_text(path,supplied);
        rejects([&]{(void)f.restore(save::read_save(path));},why);
        check(w.snapshot()==legal&&t::f::read_text(path)==supplied,"Rejected56 restore changed live World or hostile bytes");t::f::write_text(path,bytes);
    };
    reject([](auto& j){j["rules"].erase("salt_spices_meals");},"Missing56 marker accepted");
    reject([](auto& j){j["rules"]["salt_spices_meals"]="other";},"Wrong56 marker accepted");
    reject([](auto& j){j["rules"].erase("salt_spices_meals_revision");},"Missing56 revision accepted");
    reject([](auto& j){j["rules"]["salt_spices_meals_revision"]=2;},"Wrong56 revision accepted");
    reject([](auto& j){j["rules"].erase("complete_agriculture_reconfiguration");},"Schema56 lost inherited55 marker");
    reject([](auto& j){j["world"].erase("salt_spices_meals");},"Missing56 supplement authority accepted");
    reject([](auto& j){j["world"]["salt_spices_meals"]["next_caravan_id"]=1;},"Paid Caravan lifetime reused");
    reject([](auto& j){auto& r=j["world"]["salt_spices_meals"]["orders"];r.push_back(r[0]);},"Duplicate paid import order accepted");
    reject([](auto& j){j["world"]["salt_spices_meals"]["orders"][0]["boundary_tick"]=nullptr;},"Accepted Spices lost actual boundary origin");
    reject([](auto& j){j["world"]["salt_spices_meals"]["orders"][0]["completed_tick"]=nullptr;},"Accepted Spices lost actual return receipt");
    reject([](auto& j){auto& n=j["world"]["salt_spices_meals"]["stocks"][0]["amounts"][0];n=n.template get<std::int32_t>()+1;},"Forged Salt stock accepted");
    reject([](auto& j){auto& r=j["world"]["salt_spices_meals"]["stocks"];r.push_back(r[0]);},"Duplicate supplement stock authority accepted");
    reject([](auto& j){j["world"]["salt_spices_meals"]["mines"][0]["productive_ticks"]=UINT64_MAX;},"Unbounded finite Salt deposit accepted");
    reject([](auto& j){j["world"]["salt_spices_meals"]["mines"][0]["extracted_ticks"]=Json::array();},"Earned Salt lost exact physical extraction epochs");
    reject([](auto& j){j["world"]["salt_spices_meals"]["recipe_commits"]=Json::array();},"Grade5 recipe debit borrowed supplements without actual commitment witnesses");
    reject([](auto& j){j["world"]["salt_spices_meals"]["recipe_commits"][0].erase("completed_tick");},
        "Grade5 finite commitment lost its required completion field");
    reject([](auto& j){j["world"]["salt_spices_meals"]["recipe_commits"][0]["completed_tick"]=nullptr;},
        "Completed Grade5 batch lost its actual100-work completion epoch");
    reject([](auto& j){auto& row=j["world"]["salt_spices_meals"]["recipe_commits"][0];row["completed_tick"]=row["tick"];},
        "Finite Grade5 recipe completed before100 actual staffed work opportunities");
    reject([](auto& j){auto& n=j["world"]["food_processing"]["mills"][0]["grade5"]["completed"];n=n.template get<std::uint64_t>()+1;},"Invented Grade5 output accepted");
    reject([](auto& j){j["world"]["food_processing"]["mills"][0]["grade5"]["first_completions"][1]["batch"]["supplements"]={1,0};},
        "Salt-only Grade5 completion accepted");
    reject([](auto& j){j["world"]["food_processing"]["shops"][0]["first_grade5"]=nullptr;},"Shop Grade5 lost physical first arrival");
    reject([](auto& j){for(auto& h:j["world"]["food_processing"]["houses"])if(!h["first_grade5_consumption"].is_null()) {
        h["first_grade5_consumption"]["received_before"][11]=h["first_grade5_consumption"]["consumed_before"][11];break;}},
        "Grade5 consumption accepted without an earlier held portion");
    reject([](auto& j){for(auto& h:j["world"]["food_processing"]["houses"])if(!h["first_grade5_consumption"].is_null()) {
        h["first_grade5_consumption"].erase("arrival");break;}},"Grade5 consumption lost its actual captured arrival");
    reject([](auto& j){for(auto& h:j["world"]["food_processing"]["houses"])if(!h["first_grade5_consumption"].is_null()) {
        auto& tick=h["first_grade5_consumption"]["tick"];tick=tick.template get<std::uint64_t>()+1;break;}},
        "Grade5 consumption moved outside the sole actual Food-event ordinal");
    reject([](auto& j){for(auto& h:j["world"]["food_processing"]["houses"])if(!h["first_grade5_consumption"].is_null()) {
        h["first_grade5_consumption"]["arrival"]["tick"]=1;break;}},"Grade5 first use borrowed an arrival before paid physical distribution");
    reject([](auto& j){auto& n=j["world"]["treasury"];n=n.template get<std::int64_t>()+12;},"Invented supplement refund accepted");
    auto duplicate=bytes;const std::string key="\"salt_spices_meals_revision\": 1";const auto at=duplicate.find(key);
    check(at!=std::string::npos,"Duplicate56 control lacks marker");duplicate.replace(at,key.size(),key+",\n    "+key);
    t::f::write_text(path,duplicate);rejects([&]{(void)save::read_save(path);},"Duplicate56 JSON key accepted");t::f::write_text(path,bytes);
    save::RecoveryStore recovery(f.root.path/"hostile56-recovery",f.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto document=f.document(w);const auto history=recovery.create_history(document,f.mask());const auto retained=inventory(recovery.root());
    auto forged=document;forged.world.salt_spices_meals->next_order_id=1;
    rejects([&]{save::write_save(path,forged,f.root.data,f.mask());},"Writer published reused paid order identity");
    rejects([&]{(void)recovery.write_checkpoint(history,forged,f.mask());},"Recovery published reused paid order identity");
    check(t::f::read_text(path)==bytes&&inventory(recovery.root())==retained&&w.snapshot()==legal,
        "Rejected56 writer/Recovery replaced earlier published evidence");
    rejects([&]{save::write_save(path,document,f.root.data,f.mask(),save::WriteFault::BeforeRename);},"Schema56 publication fault ignored");
    check(t::f::read_text(path)==bytes,"Failed56 atomic publication replaced canonical save");
}
void historical55_is_exact_without_migration_or_cross_overwrite() {
    t::Fixture f;auto current=f.world();auto old=sim::World::create_complete_agriculture_reconfiguration(f.policy,f.model,f.terrain);
    const auto path56=f.root.path/"current56.json",path55=f.root.path/"historical55.json";
    (void)t::roundtrip(f,current,"current56.json");save::write_save(path55,f.document(old),f.root.data,f.mask());
    const auto bytes56=t::f::read_text(path56),bytes55=t::f::read_text(path55);const auto json55=Json::parse(bytes55);
    const auto doc55=save::read_save(path55),doc56=save::read_save(path56);
    check(doc55.source_schema_version==55&&doc55.world.rule_version==39&&!json55["rules"].contains("salt_spices_meals")&&
        !json55["world"].contains("salt_spices_meals")&&
        save::restore_complete_agriculture_reconfiguration(doc55,f.root.data,f.mask(),f.policy,f.model,f.terrain).snapshot()==old.snapshot(),
        "Historical55 gained supplement/Grade5 authority or changed exact restore");
    rejects([&]{(void)f.restore(doc55);},"Historical55 automatically migrated to56");
    rejects([&]{(void)save::restore_complete_agriculture_reconfiguration(doc56,f.root.data,f.mask(),f.policy,f.model,f.terrain);},"Historical39 API accepted56");
    rejects([&]{save::write_save(path55,f.document(current),f.root.data,f.mask());},"Rule40 overwrote historical55");
    rejects([&]{save::write_save(path56,f.document(old),f.root.data,f.mask());},"Rule39 overwrote56");
    check(t::f::read_text(path55)==bytes55&&t::f::read_text(path56)==bytes56,"Cross-generation refusal changed supplied bytes");
}
} // namespace
int main(){try {
    real_pipeline_checkpoints_and_recovery();malformed_markers_origins_recipes_and_receipts_refuse_atomically();
    historical55_is_exact_without_migration_or_cross_overwrite();
    std::cout<<"Salt/Spices schema56 actual cargo/recipe/House checkpoints, Recovery, hostile and historical exactness passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
