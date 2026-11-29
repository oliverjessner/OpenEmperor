#pragma once

// Independent authored map and model inputs. Paid construction, ordinary
// immigration, staffed work and real movement earn every positive quantity.
#include "AgricultureReconfigurationFixture.h"
#include "simulation/CompleteAgricultureReconfigurationContract.h"

namespace oe_complete_agriculture_reconfiguration_fixture {
namespace inherited=oe_agriculture_reconfiguration_fixture;
namespace sim=openemperor::simulation;
namespace save=openemperor::persistence;
namespace f=inherited::f;
namespace q=inherited::q;
namespace w=inherited::w;
namespace p=inherited::p;
using inherited::check;
using inherited::purchase;
using inherited::crop;
using inherited::stock;
using inherited::operate;
using inherited::refused;

struct Fixture:inherited::Fixture {
    using inherited::Fixture::Fixture;
    sim::World world()const {
        return sim::World::create_complete_agriculture_reconfiguration(policy,model,terrain);
    }
    sim::World restore(const sim::WorldSnapshot& snapshot)const {
        return sim::World::restore_complete_agriculture_reconfiguration(snapshot,policy,model,terrain);
    }
    sim::World restore(const save::SaveDocument& document)const {
        return save::restore_complete_agriculture_reconfiguration(document,root.data,mask(),policy,model,terrain);
    }
};
inline void valid(const sim::World& world) {
    check(world.rule_version()==39&&world.agriculture_reconfiguration_enabled()&&
        world.quality_aware_food_dispatch_enabled()&&world.processed_food_state()&&
        !world.hunting_food_state()&&!world.fishing_food_state()&&!world.original_agriculture_state()&&
        world.original_production_state()->food==sim::OriginalFoodState{},
        "Complete reconfiguration lost its explicit sole Food authority");
    const bool population=world.population_valid(),city=world.city_economy_valid(),
        production=world.production_balance_valid(),navigation=world.navigation_valid(),fire=world.fire_state_valid();
    if(!production)sim::World::validate_original_production_snapshot(world.snapshot());
    check(population&&city&&production&&navigation&&fire,
        "Complete reconfiguration broke shared World invariants tick="+std::to_string(world.ticks())+
        " population="+std::to_string(population)+" city="+std::to_string(city)+
        " production="+std::to_string(production)+" navigation="+std::to_string(navigation)+
        " fire="+std::to_string(fire)+" journal="+std::to_string(world.agriculture_reconfiguration_state()->entries.size()));
    check(world.buildings().size()<=82&&world.couriers().size()+world.fishing_state()->quays.size()+
        world.hunting_state()->tents.size()+3*world.hunting_state()->habitats.size()<=58&&
        world.agriculture_reconfiguration_state()->entries.size()<=8,
        "Owner retirement expanded lifetime body/channel/journal budgets");
    p::valid(world);
    const auto snapshot=world.snapshot();
    sim::World::validate_agriculture_reconfiguration_snapshot(snapshot);
    sim::World::validate_food_processing_snapshot(snapshot);
    sim::World::validate_food_warehouses_snapshot(snapshot);
    sim::World::validate_physical_food_growers_snapshot(snapshot);
    sim::World::validate_fishing_snapshot(snapshot);
    sim::World::validate_hunting_snapshot(snapshot);
}
template<class Predicate>inline void until(sim::World& world,Predicate done,const char* why,int limit=30000) {
    for(int n=0;n<limit&&!done();++n)world.tick();
    check(done(),std::string(why)+" tick="+std::to_string(world.ticks()));valid(world);
}
inline void ticks(sim::World& world,int count) {
    for(int n=0;n<count;++n)world.tick();valid(world);
}
inline sim::World roundtrip(const Fixture& fixture,const sim::World& world,const char* name) {
    const auto before=world.snapshot();const auto path=fixture.root.path/name;
    save::write_save(path,fixture.document(world),fixture.root.data,fixture.mask());
    const auto bytes=f::read_text(path);const auto document=save::read_save(path);
    check(document.source_schema_version==55&&document.world==before,
        "Schema55 changed exact owner/child/cargo/closed authority");
    auto restored=fixture.restore(document);
    check(restored.snapshot()==before,"Source-bound schema55 restore changed owner authority");
    save::write_save(path,fixture.document(restored),fixture.root.data,fixture.mask());
    check(f::read_text(path)==bytes&&world.snapshot()==before,
        "Schema55 canonical roundtrip changed bytes or the live World");
    valid(restored);return restored;
}
inline void drain(sim::World& world,sim::BuildingId id) {
    const auto before=world.snapshot();f::buy(world,sim::begin_agriculture_drain(id));
    check(world.agriculture_draining(id)&&world.ticks()==before.ticks&&world.treasury()==before.treasury,
        "Owner drain advanced time, changed money or failed to retain its request");
}
inline void remove(sim::World& world,sim::BuildingId id) {
    const auto before=world.snapshot();const auto cells=world.building_cells(id);
    check(world.demolition_status(id).allowed,"Owner lacks actual terminal removal authority");
    f::buy(world,sim::demolish_building(id));
    check(!world.building(id).placed&&world.agriculture_retired(id)&&
        world.treasury()==before.treasury&&world.ticks()==before.ticks&&
        world.next_building_id()==before.next_building_id&&world.buildings().size()==before.buildings.size()&&
        world.couriers().size()==before.couriers.size(),
        "Owner removal refunded, erased lifetime identities or released a counted channel");
    for(const auto cell:cells)check(world.building_owner_at(cell)!=id,
        "Retired owner retains a paid terrain/dock footprint claim");
    valid(world);
}
} // namespace oe_complete_agriculture_reconfiguration_fixture
