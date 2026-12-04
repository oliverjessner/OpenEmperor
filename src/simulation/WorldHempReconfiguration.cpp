#include "simulation/World.h"
#include "simulation/HempReconfigurationContext.h"
#include "simulation/AgriculturePlacementGeometry.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace openemperor::simulation {
namespace {
[[noreturn]] void invalid(const char* reason){throw std::invalid_argument(reason);}
template<class Rows,class Key> const auto& row(const Rows& rows,BuildingId id,Key key) {
    const auto at=std::find_if(rows.begin(),rows.end(),[&](const auto& value){return key(value)==id;});
    if(at==rows.end())invalid("Hemp epoch lost its exact paid owner");return *at;
}
const auto body_key=[](const auto& b){return b.id;};
const auto farm_key=[](const auto& b){return b.farm_id;};
template<class Bodies,class Couriers>
void validate_epochs(const HempReconfigurationState& state,const OriginalProductionState& production,
        const SeasonalAgricultureState& seasonal,const IrrigationProductivityState& water,
        const AgricultureReconfigurationState& retirement,const Bodies& bodies,const Couriers& couriers,
        std::uint64_t tick,std::uint64_t sequence) {
    if(state.epochs.size()>hemp_reconfiguration_epoch_limit||
       std::count_if(bodies.begin(),bodies.end(),[](const auto& b){return b.kind==Object::OriginalHempField;})!=static_cast<std::ptrdiff_t>(state.epochs.size()))
        invalid("Hemp epochs require every retained paid Field exactly once within two lifetime purchases");
    struct Event{std::uint64_t sequence,tick;};std::array<Event,18> events{};std::size_t count=0;
    if(retirement.entries.size()>agriculture_reconfiguration_limit)invalid("Hemp journal exceeds unchanged lifetime capacity");
    for(const auto& e:retirement.entries){
        if(e.removed_tick.has_value()!=e.removed_sequence.has_value()||e.started_tick>tick||e.started_sequence>sequence||
           (e.removed_tick&&(*e.removed_tick<e.started_tick||*e.removed_tick>tick||*e.removed_sequence<e.started_sequence||*e.removed_sequence>sequence)))
            invalid("Hemp journal removal tick/sequence is absent, reversed or outside its actual horizon");
        events[count++]={e.started_sequence,e.started_tick};
        if(e.removed_sequence&&*e.removed_sequence!=e.started_sequence)events[count++]={*e.removed_sequence,*e.removed_tick};
    }
    for(std::size_t n=0;n<state.epochs.size();++n) {
        const auto& e=state.epochs[n];const auto& field=row(bodies,e.field_id,body_key);const auto& farm=row(bodies,e.farm_id,body_key);
        const auto& base=row(production.hemp_farms,e.farm_id,farm_key);const auto& cycle=row(seasonal.hemp_farms,e.farm_id,farm_key);
        if((n&&!(state.epochs[n-1].field_id<e.field_id))||field.kind!=Object::OriginalHempField||farm.kind!=Object::OriginalHempFarm||
           !(farm.id<field.id)||farm.placed_tick>field.placed_tick||field.placed_tick>tick||
           !agriculture_placement_geometry::contains(agriculture_placement_geometry::Area::Hemp,farm.cell,field.cell)||
           e.binding_sequence<static_cast<std::uint32_t>(field.id)||e.binding_sequence>sequence)
            invalid("Hemp epoch binding is foreign, unordered or before its paid command");
        events[count++]={e.binding_sequence,field.placed_tick};
        const auto* drain=agriculture_reconfiguration_entry(&retirement,field.id);
        const auto* parent=agriculture_reconfiguration_entry(&retirement,farm.id);
        if((drain&&e.binding_sequence>=drain->started_sequence)||(parent&&e.binding_sequence>=parent->started_sequence))
            invalid("Hemp binding command does not precede its Field and Farm Drain");
        const HempFieldEpoch* previous=nullptr;bool later=false;
        for(std::size_t p=0;p<state.epochs.size();++p)if(state.epochs[p].farm_id==farm.id){
            if(p<n)previous=&state.epochs[p];
            if(p>n)later=true;
        }
        if(previous) {
            const auto* closed=agriculture_reconfiguration_entry(&retirement,previous->field_id);
            if(!previous->end||!closed||!closed->removed_sequence||!closed->removed_tick||
               *closed->removed_sequence>=e.binding_sequence||*closed->removed_tick>field.placed_tick||e.start!=*previous->end)
                invalid("Hemp replacement borrowed work or preceded the actual earlier Field removal");
        }else if(e.start!=HempEpochCounters{})invalid("First Hemp binding must observe zero inherited Farm work");
        const auto totals=hemp_epoch_totals(cycle,base.harvested);
        const auto view=resolve_hemp_field_epoch(state,farm.id,field.id,totals,&retirement,tick,sequence);
        if(field.placed==view.closed||view.through_tick<field.placed_tick||view.through_tick>tick||
           (later&&!view.closed)||(!later&&base.field_id!=field.id)||(!later&&view.closed&&totals!=*e.end))
            invalid("Hemp latest binding or frozen closed epoch disagrees with actual retained authority");
        const auto& c=view.counters;const auto progress=view.closed?0:static_cast<unsigned>(farm.progress);
        if(progress>80||c.productive_ticks>seasonal_work_opportunities(original::ModelBuilding::HempField,field.placed_tick,view.through_tick)||
           c.wasted_work>irrigation_earned_work(c.productive_ticks,&water,field.id))invalid("Hemp epoch work exceeds its own paid Field horizon");
        const auto earned=irrigation_earned_work(c.productive_ticks,&water,field.id)-c.wasted_work;
        if(c.picked>earned/80||earned-c.picked*80!=progress||c.grown<c.picked||c.grown-c.picked<c.expired_ready||
           c.grown-c.picked-c.expired_ready!=static_cast<unsigned>(progress==80)||c.expired_ready>c.wasted_work/80||
           c.returned>c.picked||c.picked>c.spawned||c.retired>c.spawned||c.returned>c.retired||
           (view.closed&&(c.picked!=c.returned||c.spawned!=c.retired)))
            invalid("Hemp epoch local work, harvest, return or actor equation invalid");
        if(view.closed)for(const auto& actor:couriers)if(actor.owner==farm.id&&actor.role==CourierRole::OriginalSeasonalHempGrower&&
            actor.phase!=CourierPhase::IdleAtWorkshop&&actor.target==field.id)invalid("Closed Hemp Field retains a live physical Grower");
    }
    for(const auto& base:production.hemp_farms) {
        const auto& cycle=row(seasonal.hemp_farms,base.farm_id,farm_key);const auto& farm=row(bodies,base.farm_id,body_key);
        const auto any=std::any_of(state.epochs.begin(),state.epochs.end(),[&](const auto& e){return e.farm_id==base.farm_id;});
        if(!any&&(base.field_id||hemp_epoch_totals(cycle,base.harvested)!=HempEpochCounters{}||farm.progress||cycle.ready_tick))
            invalid("Hemp source has work or binding before its actual first paid Field epoch");
    }
    std::sort(events.begin(),events.begin()+static_cast<std::ptrdiff_t>(count),[](const auto& a,const auto& b){return a.sequence<b.sequence;});
    for(std::size_t n=1;n<count;++n)if(events[n-1].sequence==events[n].sequence||events[n-1].tick>events[n].tick)
        invalid("Hemp binding reused another command or reversed actual journal chronology");
}
} // namespace
World World::create_hemp_reconfiguration(std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,
        std::shared_ptr<const OriginalTerrainFacts> t,std::shared_ptr<const LandTradeBoundaryFacts> b) {
    if(!p||!m||!t||!b)invalid("Rule42 requires prepared source model, terrain and boundary context");
    auto w=create_irrigation_generation(kHempReconfigurationRuleVersion,std::move(p),std::move(m),std::move(t),std::move(b));
    w.validate_food_processing_model();w.initialize_fishing_sites();w.initialize_hunting_habitats();w.validate_fishing_context();w.validate_hunting_context();return w;
}
World World::restore_hemp_reconfiguration(const WorldSnapshot& s,std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,
        std::shared_ptr<const OriginalTerrainFacts> t,std::shared_ptr<const LandTradeBoundaryFacts> b) {
    if(!simulation::hemp_reconfiguration_enabled(s.profile,s.rule_version)||!p||!m||!t||!b)invalid("Hemp restore requires exact Rule42 and source context");
    validate_hemp_reconfiguration_snapshot(s);
    auto w=restore_irrigation_generation(kHempReconfigurationRuleVersion,s,std::move(p),std::move(m),std::move(t),std::move(b));
    w.validate_salt_spices_meals_state();w.validate_food_processing_model();w.validate_fishing_context();w.validate_hunting_context();w.validate_advanced_food_logistics_state();w.validate_hemp_reconfiguration_state();return w;
}
void World::validate_hemp_reconfiguration_snapshot(const WorldSnapshot& s) {
    if(!simulation::hemp_reconfiguration_enabled(s.profile,s.rule_version)) {
        if(s.hemp_reconfiguration)invalid("Historical generation rejects Hemp reconfiguration authority");return;
    }
    if(!s.hemp_reconfiguration||!s.original_production||!s.seasonal_agriculture||!s.irrigation_productivity||!s.agriculture_reconfiguration)
        invalid("Rule42 requires complete bounded inherited Hemp epoch authority");
    validate_epochs(*s.hemp_reconfiguration,*s.original_production,*s.seasonal_agriculture,*s.irrigation_productivity,*s.agriculture_reconfiguration,s.buildings,s.couriers,s.ticks,s.command_sequence);
}
void World::validate_hemp_reconfiguration_state() const {
    if(hemp_reconfiguration_enabled())validate_epochs(*hemp_reconfiguration_,*original_production_,*seasonal_agriculture_,*irrigation_productivity_,*agriculture_reconfiguration_,buildings_,couriers_,ticks_,command_sequence_);
}
std::optional<HempFieldEpochView> World::hemp_field_epoch_view(BuildingId field) const {
    if(!hemp_reconfiguration_enabled())return {};
    const auto* e=hemp_field_epoch(&*hemp_reconfiguration_,field);if(!e)return {};
    const auto& base=row(original_production_->hemp_farms,e->farm_id,farm_key);const auto& cycle=row(seasonal_agriculture_->hemp_farms,e->farm_id,farm_key);
    auto result=resolve_hemp_field_epoch(*hemp_reconfiguration_,e->farm_id,field,hemp_epoch_totals(cycle,base.harvested),&*agriculture_reconfiguration_,ticks_,command_sequence_);
    if(!result.closed){result.progress=static_cast<std::uint32_t>(building(e->farm_id).progress);result.ready_tick=cycle.ready_tick;}return result;
}
bool World::hemp_reconfiguration_leaf(Object kind) const {return hemp_reconfiguration_enabled()&&kind==Object::OriginalHempField;}
bool World::hemp_reconfiguration_owner(Object kind) const {return hemp_reconfiguration_enabled()&&kind==Object::OriginalHempFarm;}
void World::append_hemp_epoch(BuildingId farm,BuildingId field) {
    if(!hemp_reconfiguration_enabled())return;
    const auto& base=row(original_production_->hemp_farms,farm,farm_key);const auto& cycle=row(seasonal_agriculture_->hemp_farms,farm,farm_key);
    hemp_reconfiguration_->epochs.push_back({field,farm,command_sequence_,hemp_epoch_totals(cycle,base.harvested),{}});
}
void World::close_hemp_epoch(BuildingId field) {
    if(!hemp_reconfiguration_enabled()||building(field).kind!=Object::OriginalHempField)return;
    auto at=std::find_if(hemp_reconfiguration_->epochs.begin(),hemp_reconfiguration_->epochs.end(),[&](const auto& e){return e.field_id==field;});
    if(at==hemp_reconfiguration_->epochs.end()||at->end)invalid("Hemp removal lost its open actual binding epoch");
    const auto& base=row(original_production_->hemp_farms,at->farm_id,farm_key);const auto& cycle=row(seasonal_agriculture_->hemp_farms,at->farm_id,farm_key);
    at->end=hemp_epoch_totals(cycle,base.harvested);
}
void World::prepare_demolition_obligations(BuildingId id,DemolitionStatus& status) const {
    if(!hemp_reconfiguration_enabled())return;
    const auto cells=building_cells(id);
    const auto claimed=[&](Cell cell){return std::find(cells.begin(),cells.end(),cell)!=cells.end();};
    for(const auto& c:couriers_) {
        if(c.phase==CourierPhase::IdleAtWorkshop)continue;
        const bool current=c.path_vertex<c.path.size()&&claimed(c.path[c.path_vertex]);
        const bool begun=c.edge_progress&&c.path_vertex<c.path.size()&&c.path_vertex+1<c.path.size()&&claimed(c.path[c.path_vertex+1]);
        const bool owned=c.owner==id,incoming=c.target==id;
        if(!owned&&!incoming&&!current&&!begun)continue;
        int cargo=c.cargo,reserved=c.reserved;
        if(c.role==CourierRole::OriginalSeasonalHempGrower){cargo=seasonal_hemp_grower_cargo(c.id);reserved=seasonal_hemp_reserved(&*seasonal_agriculture_,c.owner);}
        else if(c.role==CourierRole::OriginalFoodGrower){cargo=physical_food_grower_cargo(c.id);reserved=physical_food_grower_reservations(&*physical_food_growers_,c.owner);}
        else if(c.role==CourierRole::OriginalPlantationGrower) {
            cargo=plantation_grower_cargo(c.id);
            const auto& source=row(plantations_->sources,c.owner,[](const auto& value){return value.building_id;});
            reserved=source.latest_trip&&!source.latest_trip->returned_tick?1:0;
        }else {
            cargo=std::max(cargo,original_courier_cargo(c.id));
            if(c.phase==CourierPhase::ToWarehouse&&original_auxiliary_courier(c.role))reserved=original_auxiliary_cargo(c.id);
            else if(c.phase==CourierPhase::ToWarehouse&&original_food_courier(c.role))reserved=original_food_cargo(c.id);
            else for(const auto& trip:original_goods_->reservations)if(trip.transfer.courier_id==c.id)
                reserved=trip.phase==OriginalGoodsTransferPhase::Loaded?trip.loaded-trip.delivered-trip.returned:0;
        }
        if(status.obligations.size()==Rules::original_production_courier_limit)invalid("Removal obligation witnesses exceed the existing channel bound");
        status.obligations.push_back({c.id,c.role,c.owner,c.target,c.phase,cargo,reserved,owned,incoming,current,begun});
    }
}
} // namespace openemperor::simulation
