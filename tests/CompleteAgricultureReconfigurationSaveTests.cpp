#include "CompleteAgricultureReconfigurationFixture.h"
#include "persistence/RecoveryStore.h"
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>

namespace {
namespace t=oe_complete_agriculture_reconfiguration_fixture;
namespace sim=t::sim;
namespace save=t::save;
namespace f=t::f;
namespace fs=std::filesystem;
using Json=nlohmann::json;
using t::check;
template<class Action>void refuses(Action action,const char* why) {
    try{action();}catch(const std::exception&){return;}throw std::runtime_error(why);
}
std::map<fs::path,std::string> inventory(const fs::path& root) {
    std::map<fs::path,std::string> result;
    for(const auto& entry:fs::recursive_directory_iterator(root))if(entry.is_regular_file())
        result.emplace(fs::relative(entry.path(),root),f::read_text(entry.path()));
    return result;
}
void pending_loaded_settled_closed_and_rebuilt_preserve_real_authority() {
    t::Fixture fixture;auto world=fixture.world();constexpr std::array<std::size_t,1> kinds{4};
    const auto city=t::q::build(world,kinds);const auto field=city.fields.front();
    const auto source_map=f::read_text(fixture.root.data/f::map_relative);
    const auto source_model=f::read_text(fixture.root.data/"Model/EmperorBuildingModels.txt");
    save::RecoveryStore recovery(fixture.root.path/"owner-recovery55",fixture.root.data,
        save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto history=recovery.create_history(fixture.document(world),fixture.mask());
    unsigned stage=0;
    const auto checkpoint=[&]{const auto path=fixture.root.path/("owner-stage55-"+std::to_string(stage++)+".json");
        save::write_save(path,fixture.document(world),fixture.root.data,fixture.mask());
        const auto bytes=f::read_text(path);const auto document=save::read_save(path);const auto json=Json::parse(bytes);
        check(document.source_schema_version==55&&document.world.rule_version==39&&document.world==world.snapshot()&&
            json.at("rules").at("complete_agriculture_reconfiguration")==sim::complete_agriculture_reconfiguration_contract&&
            json.at("rules").at("complete_agriculture_reconfiguration_revision")==1&&
            json.at("rules").contains("quality_aware_food_dispatch")&&json.at("rules").contains("irrigated_harvest")&&
            !json.at("world").contains("complete_agriculture_reconfiguration"),
            "Schema55 lacks exact/inherited markers or introduced a parallel owner ledger");
        auto restored=fixture.restore(document);check(restored.snapshot()==world.snapshot(),"Owner lifecycle roundtrip changed actual authority");
        auto expected=world;for(unsigned tick=0;tick<32;++tick){expected.tick();restored.tick();
            check(expected.snapshot()==restored.snapshot(),"Owner lifecycle independent continuation diverged");}
        const auto entry=recovery.write_checkpoint(history,fixture.document(world),fixture.mask());
        check(entry.loadable()&&entry.schema==55&&entry.rule_version==39&&entry.tick==world.ticks()&&
            f::read_text(entry.path)==bytes&&fixture.restore(save::read_save(entry.path)).snapshot()==world.snapshot(),
            "Recovery failed exact55 owner/stock/actor/journal publication");};
    checkpoint();
    t::until(world,[&]{const auto& worker=t::inherited::worker(world,city.farm);return worker.latest_trip&&
        !worker.latest_trip->returned_tick&&worker.latest_trip->field_id==field&&
        world.agriculture_field_progress(field)>0&&world.agriculture_field_progress(field)<80;},
        "Save control did not earn partial physical Field work");
    t::drain(world,field);t::drain(world,city.farm);checkpoint();
    t::until(world,[&]{const auto& worker=t::inherited::worker(world,city.farm);return worker.latest_trip&&
        !worker.latest_trip->returned_tick&&sim::physical_food_trip_cargo(*worker.latest_trip)>0;},
        "Pending Farm drain never earned a real loaded Grower return");checkpoint();
    t::until(world,[&]{return t::inherited::receipt(world,field).returned>0&&world.demolition_status(field).allowed;},
        "Pending Farm/Field never settled real harvest and return");checkpoint();
    t::remove(world,field);t::until(world,[&]{return world.demolition_status(city.farm).allowed;},
        "Farm stock/courier never settled before explicit final removal");checkpoint();
    t::remove(world,city.farm);checkpoint();
    const auto rebuilt=t::purchase(world,sim::CommandType::PlaceOriginalFoodFarm,world.building(city.farm).cell);
    check(rebuilt>city.farm&&!world.building(city.farm).placed,"Rebuilt Farm recycled the closed source identity");
    const auto new_field=t::crop(world,rebuilt,0,world.building(field).cell);
    check(new_field>field&&t::inherited::field(world,field).crop==sim::AgricultureCrop::Soybean,
        "New source/crop binding replaced immutable earlier crop identity");checkpoint();
    const auto catalog=recovery.catalog();check(catalog.histories.size()==1&&!catalog.truncated,
        "Owner Recovery changed ordinary bounded history admission");
    const auto& entries=catalog.histories.front().entries;
    check(entries.size()==6&&std::all_of(entries.begin(),entries.end(),[](const auto& entry){
        return entry.loadable()&&entry.schema==55&&entry.rule_version==39;}),
        "Owner Recovery changed ordinary start-plus-five rotation");
    check(f::read_text(fixture.root.data/f::map_relative)==source_map&&
        f::read_text(fixture.root.data/"Model/EmperorBuildingModels.txt")==source_model,
        "Owner save/Recovery or reconfiguration changed supplied source bytes");t::valid(world);
}
void hostile_closed_owner_and_duplicate_markers_refuse_atomically() {
    t::Fixture fixture;auto world=fixture.world();const auto owner=t::purchase(world,sim::CommandType::PlaceWarehouse,{90,110});
    t::drain(world,owner);t::remove(world,owner);const auto path=fixture.root.path/"hostile-owner55.json";
    (void)t::roundtrip(fixture,world,"hostile-owner55.json");
    const auto bytes=f::read_text(path);const auto canonical=Json::parse(bytes);const auto before=world.snapshot();
    const auto reject=[&](auto mutate,const char* why){auto value=canonical;mutate(value);
        const auto supplied=value.dump();f::write_text(path,supplied);
        refuses([&]{(void)fixture.restore(save::read_save(path));},why);
        check(world.snapshot()==before&&f::read_text(path)==supplied,
            "Rejected55 owner restore changed live authority or hostile input bytes");f::write_text(path,bytes);};
    reject([](auto& j){j["rules"].erase("complete_agriculture_reconfiguration");},"Missing55 contract accepted");
    reject([](auto& j){j["rules"]["complete_agriculture_reconfiguration"]="different";},"Wrong55 contract accepted");
    reject([](auto& j){j["rules"].erase("complete_agriculture_reconfiguration_revision");},"Missing55 revision accepted");
    reject([](auto& j){j["rules"]["complete_agriculture_reconfiguration_revision"]=2;},"Wrong55 revision accepted");
    reject([](auto& j){j["rules"].erase("quality_aware_food_dispatch");},"Schema55 lost inherited54 marker");
    reject([](auto& j){j["rules"].erase("irrigated_harvest");},"Schema55 lost inherited53 marker");
    reject([](auto& j){j["rules"]["version"]=38;},"Schema55 accepted older rule identity");
    reject([](auto& j){j["schema_version"]=54;},"Schema55 owner history silently migrated backward");
    reject([](auto& j){j["world"]["complete_agriculture_reconfiguration"]={{"stock",0}};},"Invented parallel55 owner stock accepted");
    reject([](auto& j){j["world"]["agriculture_reconfiguration"]["entries"]=Json::array();},
        "Closed owner accepted without its exact paid retirement journal");
    reject([](auto& j){j["world"]["agriculture_reconfiguration"]["entries"][0]["removed_tick"]=nullptr;},
        "Closed owner accepted without terminal removal chronology");
    auto duplicate=bytes;const std::string key="\"complete_agriculture_reconfiguration_revision\": 1";
    const auto at=duplicate.find(key);check(at!=std::string::npos,"Duplicate55 control lacks its required marker");
    duplicate.replace(at,key.size(),key+",\n    "+key);f::write_text(path,duplicate);
    refuses([&]{(void)save::read_save(path);},"Duplicate55 JSON save key accepted");
    check(f::read_text(path)==duplicate&&world.snapshot()==before,"Duplicate55 refusal mutated supplied bytes or live World");
    f::write_text(path,bytes);
    save::RecoveryStore recovery(fixture.root.path/"hostile-owner-recovery55",fixture.root.data,
        save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto document=fixture.document(world);const auto history=recovery.create_history(document,fixture.mask());
    const auto retained=inventory(recovery.root());auto forged=document;
    for(auto& b:forged.world.buildings)if(b.id==owner)b.placed=true;
    refuses([&]{save::write_save(path,forged,fixture.root.data,fixture.mask());},"Writer resurrected a retired paid Warehouse");
    refuses([&]{(void)recovery.write_checkpoint(history,forged,fixture.mask());},"Recovery resurrected a retired paid Warehouse");
    check(inventory(recovery.root())==retained&&f::read_text(path)==bytes&&world.snapshot()==before,
        "Hostile55 writer/Recovery failure changed earlier published files or live authority");
    refuses([&]{save::write_save(path,document,fixture.root.data,fixture.mask(),save::WriteFault::BeforeRename);},
        "Schema55 atomic publication fault was ignored");
    check(f::read_text(path)==bytes&&world.snapshot()==before,"Failed55 publication replaced retained bytes");
}
void generations54_and55_never_migrate_or_overwrite() {
    t::Fixture fixture;auto current=fixture.world();
    auto old=sim::World::create_quality_aware_food_dispatch(fixture.policy,fixture.model,fixture.terrain);
    const auto path55=fixture.root.path/"current55.json",path54=fixture.root.path/"old54.json";
    (void)t::roundtrip(fixture,current,"current55.json");
    save::write_save(path54,fixture.document(old),fixture.root.data,fixture.mask());
    const auto bytes55=f::read_text(path55),bytes54=f::read_text(path54);
    const auto json55=Json::parse(bytes55),json54=Json::parse(bytes54);
    const auto doc55=save::read_save(path55),doc54=save::read_save(path54);
    check(doc54.source_schema_version==54&&doc54.world.rule_version==38&&
        !json54.at("rules").contains("complete_agriculture_reconfiguration")&&
        json55.at("world")==json54.at("world")&&
        save::restore_quality_aware_food_dispatch(doc54,fixture.root.data,fixture.mask(),fixture.policy,fixture.model,fixture.terrain).snapshot()==old.snapshot(),
        "Historical schema54 changed or successor introduced parallel saved authority");
    refuses([&]{(void)fixture.restore(doc54);},"Schema54 implicitly migrated to Rule39");
    refuses([&]{(void)sim::World::restore_complete_agriculture_reconfiguration(old.snapshot(),fixture.policy,fixture.model,fixture.terrain);},
        "World schema54 snapshot implicitly migrated to39");
    refuses([&]{(void)save::restore_quality_aware_food_dispatch(doc55,fixture.root.data,fixture.mask(),fixture.policy,fixture.model,fixture.terrain);},
        "Rule38 API silently admitted schema55");
    refuses([&]{(void)sim::World::restore_quality_aware_food_dispatch(current.snapshot(),fixture.policy,fixture.model,fixture.terrain);},
        "World Rule38 restore silently admitted39");
    refuses([&]{save::write_save(path54,fixture.document(current),fixture.root.data,fixture.mask());},"Rule39 overwrote historical54");
    refuses([&]{save::write_save(path55,fixture.document(old),fixture.root.data,fixture.mask());},"Rule38 overwrote55");
    auto mixed=fixture.document(current);mixed.source_schema_version=54;
    refuses([&]{save::write_save(path55,mixed,fixture.root.data,fixture.mask());},"Rule39 migrated retained54 document identity");
    check(f::read_text(path55)==bytes55&&f::read_text(path54)==bytes54,"Cross-generation refusal changed canonical bytes");
    save::RecoveryStore recovery(fixture.root.path/"generation55",fixture.root.data,
        save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto history=recovery.create_history(fixture.document(current),fixture.mask());const auto retained=inventory(recovery.root());
    refuses([&]{(void)recovery.write_checkpoint(history,fixture.document(old),fixture.mask());},"Recovery mixed54/55 in one history");
    check(inventory(recovery.root())==retained,"Cross-generation Recovery mutated retained history");
}
} // namespace
int main(){try{pending_loaded_settled_closed_and_rebuilt_preserve_real_authority();
    hostile_closed_owner_and_duplicate_markers_refuse_atomically();generations54_and55_never_migrate_or_overwrite();
    std::cout<<"Complete Agriculture schema55 owner lifecycle, Recovery, hostile and exact historical generation tests passed\n";
    return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
