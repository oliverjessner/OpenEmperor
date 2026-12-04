#include "simulation/CityStartGuidance.h"
#include "simulation/original/OriginalRulesModel.h"

#include <algorithm>
#include <array>
#include <limits>

namespace openemperor::simulation {
namespace {

constexpr std::array<Object,6> supply_kinds{
    Object::ClaySource,Object::Pottery,Object::Warehouse,
    Object::Farm,Object::Market,Object::ServicePost};

std::optional<CommandType> command_for(Object kind) {
    switch (kind) {
    case Object::ClaySource: return CommandType::PlaceClaySource;
    case Object::Pottery: return CommandType::PlacePottery;
    case Object::Warehouse: return CommandType::PlaceWarehouse;
    case Object::Farm: return CommandType::PlaceFarm;
    case Object::Market: return CommandType::PlaceMarket;
    case Object::ServicePost: return CommandType::PlaceServicePost;
    default: return std::nullopt;
    }
}

bool has_kind(const World& world,Object kind) {
    return std::ranges::any_of(world.buildings(),[&](const BuildingState& building) {
        return building.placed && building.kind==kind;
    });
}

StarterSupplyCondition facility_condition(const World& world,Object kind) {
    bool found=false,enabled=false,burning=false,staffed=false,no_road=false,awaiting=false,active=false;
    for (const auto& building:world.buildings()) {
        if (!building.placed || building.kind!=kind) continue;
        found=true;
        if (world.operation_controls_supported() && world.operation_controllable_for_rules(building.kind) &&
            !building.operating_enabled) continue;
        enabled=true;
        if (world.building_on_fire(building.id)) { burning=true; continue; }
        if (!world.building_staffed(building.id)) continue;
        staffed=true;
        bool owns_courier=false;
        for (const auto& courier:world.couriers()) {
            if (!courier.enabled || courier.owner!=building.id) continue;
            owns_courier=true;
            const auto status=world.courier_dispatch_status(courier.id).status;
            no_road=no_road || status==CourierDispatchStatus::NoRoad ||
                status==CourierDispatchStatus::NoTarget ||
                status==CourierDispatchStatus::WaitingForRoadRevision;
            awaiting=awaiting || status==CourierDispatchStatus::NoStock;
            active=active || status==CourierDispatchStatus::Ready ||
                status==CourierDispatchStatus::AlreadyMoving ||
                status==CourierDispatchStatus::TargetFull;
        }
        if (!owns_courier) {
            if (kind==Object::Pottery)
                awaiting=awaiting || building.output==0;
            else active=true;
        }
    }
    if (!found) return StarterSupplyCondition::MissingBuilding;
    if (!enabled) return StarterSupplyCondition::Paused;
    if (!staffed && burning) return StarterSupplyCondition::OnFire;
    if (!staffed) return StarterSupplyCondition::Unstaffed;
    if (no_road && !active) return StarterSupplyCondition::NoReachableTarget;
    if (awaiting && !active) return StarterSupplyCondition::AwaitingGoods;
    return StarterSupplyCondition::DeliveringOrReady;
}

StarterFacilityInstance facility_instance(const World& world,const BuildingState& building) {
    StarterFacilityInstance result;
    result.id=building.id;
    result.kind=building.kind;
    result.workers_required=world.workforce_required(building.id);
    result.workers_assigned=world.workers_assigned(building.id);
    result.operating_enabled=building.operating_enabled;
    result.burning=world.building_on_fire(building.id);
    bool owns_courier=false,no_road=false,awaiting=false,active=false;
    for (const auto& courier:world.couriers()) {
        if (!courier.enabled || courier.owner!=building.id) continue;
        owns_courier=true;
        result.delivery_active=result.delivery_active ||
            courier.phase!=CourierPhase::IdleAtWorkshop;
        // Current staffing and operation decide the facility condition below.
        // A previously dispatched trip remains a separate fact, even on pause.
        const auto status=world.courier_dispatch_status(courier.id).status;
        no_road=no_road || status==CourierDispatchStatus::NoRoad ||
            status==CourierDispatchStatus::NoTarget ||
            status==CourierDispatchStatus::WaitingForRoadRevision;
        awaiting=awaiting || status==CourierDispatchStatus::NoStock;
        active=active || status==CourierDispatchStatus::Ready ||
            status==CourierDispatchStatus::AlreadyMoving ||
            status==CourierDispatchStatus::TargetFull;
    }
    if (world.operation_controls_supported() && world.operation_controllable_for_rules(building.kind) &&
        !result.operating_enabled) result.condition=StarterSupplyCondition::Paused;
    else if (result.burning) result.condition=StarterSupplyCondition::OnFire;
    else if (!world.building_staffed(building.id)) result.condition=StarterSupplyCondition::Unstaffed;
    else {
        if (!owns_courier) {
            if (building.kind==Object::Pottery) awaiting=building.output==0;
            else active=true;
        }
        result.condition=no_road && !active ? StarterSupplyCondition::NoReachableTarget:
            awaiting && !active ? StarterSupplyCondition::AwaitingGoods:
            StarterSupplyCondition::DeliveringOrReady;
    }
    return result;
}

std::optional<std::int64_t> funds_gap(std::int64_t cost,std::int64_t funds) {
    if (funds>=cost) return 0;
    if (funds<0 && cost>INT64_MAX+funds) return std::nullopt;
    return cost-funds;
}

std::optional<std::uint64_t> add_tick(std::uint64_t tick,std::uint64_t amount) {
    if(amount>UINT64_MAX-tick)return {};
    return tick+amount;
}
std::optional<std::uint64_t> unvisited_ignition(const BuildingState& body,std::uint64_t completed) {
    const auto next=add_tick(completed,1);if(!next)return {};
    const bool burning=body.fire_until_tick>completed;
    auto first=std::max(*next,burning?body.fire_until_tick:body.fire_protection_until_tick);
    if(first<=body.placed_tick){const auto after=add_tick(body.placed_tick,1);if(!after)return {};first=*after;}
    const auto step=Rules::fire_risk_step_ticks;
    if(const auto remainder=(first-body.placed_tick)%step){const auto rounded=add_tick(first,step-remainder);if(!rounded)return {};first=*rounded;}
    const int risk=burning?0:body.fire_risk;
    return add_tick(first,static_cast<std::uint64_t>(Rules::fire_risk_threshold-risk-1)*step);
}
StarterFireVisit fire_visit(const World& world,const CourierState& actor,std::uint64_t dispatched,bool journal_matches) {
    StarterFireVisit result;result.courier_id=actor.id;result.owner=actor.owner;result.target=actor.target;
    result.phase=actor.phase;result.dispatch_tick=dispatched;result.route_pending=actor.route_pending;result.edge_progress=actor.edge_progress;
    const auto edge=world.active_rules().courier_edge_ticks;
    if(!journal_matches||!actor.enabled||actor.route_pending||actor.path_vertex>=actor.path.size()||
        actor.path_vertex+1>=actor.path.size()||edge<=0||actor.edge_progress<0||actor.edge_progress>=edge)return result;
    result.remaining_edges=actor.path.size()-1-actor.path_vertex;
    if(result.remaining_edges>UINT64_MAX/static_cast<std::uint64_t>(edge))return result;
    const auto remaining=static_cast<std::uint64_t>(result.remaining_edges)*static_cast<std::uint64_t>(edge)-static_cast<std::uint64_t>(actor.edge_progress);
    result.eta_tick=add_tick(world.ticks(),remaining);
    if(result.eta_tick){result.route_usable=true;result.eta_remaining=remaining;}
    return result;
}
CityStartGuidance original_start(const World& world) {
    CityStartGuidance result;result.applicable=result.original_bootstrap=true;
    result.tick=world.ticks();result.command_sequence=world.command_sequence();
    result.funds_current=world.treasury();result.taxes_received_total=world.taxes_collected_total();
    result.taxes_have_been_collected=result.taxes_received_total>0;result.maintenance=world.maintenance_projection();
    result.workforce_supply=world.workforce_supply();result.workforce_used=world.workforce_used();
    result.workforce_required_now=result.workforce_active_demand=world.active_workforce_required();
    result.workforce_installed_demand=world.workforce_required();
    const auto& protection=*world.original_production_state()->fire_protection;
    for(const auto& body:world.buildings()) {
        if(!body.placed)continue;
        if(original_house_kind(body.kind))++result.household_count;
        else result.facility_instances.push_back(facility_instance(world,body));
        if(fire_eligible(body.kind,world.profile(),world.rule_version())) {
            StarterFireBuilding item;item.id=body.id;item.kind=body.kind;item.risk=body.fire_risk;item.operating=body.operating_enabled;
            item.burning=world.building_on_fire(body.id);item.protected_now=world.building_fire_protected(body.id);
            item.burn_remaining=world.fire_remaining(body.id);item.protection_remaining=world.fire_protection_remaining(body.id);
            item.next_ignition_tick=unvisited_ignition(body,world.ticks());
            ++result.fire_eligible;result.fire_burning+=item.burning;result.fire_protected+=item.protected_now;
            if(item.next_ignition_tick&&(!result.earliest_ignition_tick||*item.next_ignition_tick<*result.earliest_ignition_tick))result.earliest_ignition_tick=item.next_ignition_tick;
            for(const auto& trip:protection.trips)if(trip.target==body.id) {
                const auto actor=std::find_if(world.couriers().begin(),world.couriers().end(),[&](const auto& c){return c.id==trip.courier_id;});
                if(actor==world.couriers().end()||actor->role!=CourierRole::FireInspector||actor->phase!=CourierPhase::ToWarehouse||actor->owner!=trip.owner||actor->target!=trip.target)continue;
                const bool matches=!trip.travelled.empty()&&actor->path_vertex<actor->path.size()&&trip.travelled.back()==actor->path[actor->path_vertex];
                item.incoming.push_back(fire_visit(world,*actor,trip.dispatched_tick,matches));
            }
            result.fire_buildings.push_back(std::move(item));
        }
        if(body.kind==Object::FireWatch) {
            StarterFireWatch watch;watch.id=body.id;watch.operating=body.operating_enabled;watch.burning=world.building_on_fire(body.id);
            watch.workers_assigned=world.workers_assigned(body.id);watch.workers_required=world.workforce_required(body.id);
            watch.road_connected=!world.building_entrances(body.id).empty();
            for(const auto& actor:world.couriers())if(actor.owner==body.id&&actor.role==CourierRole::FireInspector) {
                watch.dispatch_status=world.courier_dispatch_status(actor.id).status;
                if(actor.phase==CourierPhase::ToWarehouse) {
                    for(const auto& trip:protection.trips)if(trip.courier_id==actor.id&&trip.owner==actor.owner&&trip.target==actor.target) {
                        const bool matches=!trip.travelled.empty()&&actor.path_vertex<actor.path.size()&&trip.travelled.back()==actor.path[actor.path_vertex];
                        watch.visit=fire_visit(world,actor,trip.dispatched_tick,matches);break;
                    }
                }else if(actor.phase==CourierPhase::Returning) {
                    for(auto it=protection.arrivals.rbegin();it!=protection.arrivals.rend();++it)if(it->trip.courier_id==actor.id&&it->trip.owner==actor.owner&&it->trip.target==actor.target) {
                        watch.visit=fire_visit(world,actor,it->trip.dispatched_tick,true);break;
                    }
                }
            }
            watch.blocker=watch.burning?"Watch is burning; its dispatched Inspector may still finish":!watch.operating?"Resume Watch operation for future patrols":
                watch.workers_assigned<watch.workers_required?"Make workers available; prioritize the Watch or pause optional jobs":
                !watch.road_connected?"Connect the Watch to the paid road network":
                watch.dispatch_status==CourierDispatchStatus::NoRoad||watch.dispatch_status==CourierDispatchStatus::WaitingForRoadRevision?"Repair the interrupted road to a real target":
                courier_dispatch_status_name(watch.dispatch_status);
            result.fire_watches.push_back(std::move(watch));
        }
    }
    result.household_slots_remaining=result.household_count<Rules::city_v10_household_limit?Rules::city_v10_household_limit-result.household_count:0;
    const auto model=world.original_rules_model();
    result.workforce_required_for_starter=model->building_value(original::ModelBuilding::Farmhouse,original::BuildingField::Employees)+
        model->building_value(original::ModelBuilding::Well,original::BuildingField::Employees)+
        model->building_value(original::ModelBuilding::AncestralShrine,original::BuildingField::Employees)+Rules::market_workers+2*Rules::fire_watch_workers;
    result.starter_workforce_shortfall=std::max(0,result.workforce_required_for_starter-result.workforce_supply);
    const std::array plan{std::pair{Object::OriginalWaterWell72,CommandType::PlaceOriginalWaterWell},
        std::pair{Object::OriginalAncestorShrine214,CommandType::PlaceOriginalAncestorShrine},std::pair{Object::OriginalFoodFarm,CommandType::PlaceOriginalFoodFarm},
        std::pair{Object::OriginalWheatField,CommandType::PlaceOriginalWheatField},std::pair{Object::Market,CommandType::PlaceMarket},std::pair{Object::FireWatch,CommandType::PlaceFireWatch}};
    for(const auto& [kind,command]:plan) {
        const auto count=std::count_if(world.buildings().begin(),world.buildings().end(),[&](const auto& b){return b.placed&&b.kind==kind;});
        const auto needed=kind==Object::FireWatch?2:1;
        if(count>=needed)continue;
        const auto cost=world.construction_cost(command)*(needed-count);
        result.missing_supply_buildings.push_back(kind);result.missing_supply_costs.push_back({kind,cost});result.minimum_missing_building_funds+=cost;
    }
    result.suggested_additional_houses=result.household_count<4?4-result.household_count:0;
    result.suggested_house_cost=static_cast<std::int64_t>(result.suggested_additional_houses)*world.construction_cost(CommandType::PlaceHousehold);
    result.minimum_missing_building_funds+=result.suggested_house_cost;
    result.missing_building_funds_gap=funds_gap(result.minimum_missing_building_funds,world.treasury());
    result.complete_supply_chain=result.missing_supply_buildings.empty()&&result.household_count>=4;
    result.fire_warning="Fire: "+std::to_string(result.fire_burning)+" burning | protected "+std::to_string(result.fire_protected)+"/"+std::to_string(result.fire_eligible);
    if(!result.fire_eligible)result.fire_warning="No paid buildings at fire risk yet; start with four connected Houses (7)";
    else if(result.fire_watches.empty())result.fire_warning+=" | Build Fire Watches (F); connect roads and staff them";
    else {
        const auto blocked=std::find_if(result.fire_watches.begin(),result.fire_watches.end(),[](const auto& w){return w.burning||!w.operating||w.workers_assigned<w.workers_required||!w.road_connected||w.dispatch_status==CourierDispatchStatus::NoRoad||w.dispatch_status==CourierDispatchStatus::WaitingForRoadRevision;});
        if(blocked!=result.fire_watches.end())result.fire_warning+=" | Watch #"+std::to_string(static_cast<unsigned>(blocked->id))+": "+blocked->blocker;
        else if(result.fire_watches.size()<2)result.fire_warning+=" | Build a second paid Fire Watch (F)";
        else result.fire_warning+=" | Incoming Inspector is not protection";
    }
    if(result.household_count<4)result.next_step="Build four connected Houses (7); immigration starts after actual age120, then every40 ticks";
    else if(!has_kind(world,Object::OriginalWaterWell72))result.next_step="Build a staffed Well (Q), connected to the Houses";
    else if(!has_kind(world,Object::OriginalAncestorShrine214))result.next_step="Build the connected Ancestor Shrine (Y) for basic housing needs";
    else if(result.fire_watches.size()<2)result.next_step="Buy two Fire Watches (F), connect them and give their four jobs priority";
    else if(!world.total_population())result.next_step="Wait for real immigration; new Houses grant no workers";
    else if(!has_kind(world,Object::OriginalFoodFarm))result.next_step="Build one Food Farm (O); it needs its full source-model staff";
    else if(!has_kind(world,Object::OriginalWheatField))result.next_step="Select the Food Farm (Ctrl-O), then place an in-range Wheat Field (W)";
    else if(!has_kind(world,Object::Market))result.next_step="Build a connected Market (0); wait for actual crop return and House delivery";
    else if(result.starter_workforce_shortfall)result.next_step="Allow immigration and water visits; review staffing before adding optional jobs";
    else result.next_step="Watch actual staffing, source returns and House consumption; T shows the bounded start plan";
    result.bootstrap_steps={
        "1. Four paid Houses on one short road; wait for actual immigration, not free workers.",
        "2. Connect a staffed Well and Ancestor Shrine; actual visits support the homes.",
        "3. Buy two Fire Watches early (F), connect roads, keep operation on and prioritize four Watch jobs.",
        "4. One fully staffed Food Farm + Wheat + Market; Wheat opens at year tick"+std::to_string(2*seasonal_month_ticks)+".",
        "5. Use short road connections; only real Farm return, Market/House arrival and consumption prove Food supply.",
        "6. Pause optional jobs when short staffed; paused buildings still face fire risk and installed upkeep.",
        "This is a bounded start plan, not a promise of universal protection or sustainable city income."};
    return result;
}

StarterBudgetWarning budget_warning(CityStartGuidance status,
                                    std::int64_t purchase_cost,std::int64_t after) {
    StarterBudgetWarning result;
    result.purchase_cost=purchase_cost;
    result.funds_after_purchase=after;
    result.minimum_remaining_building_funds=status.minimum_missing_building_funds;
    result.minimum_remaining_house_funds=status.minimum_house_funds_for_starter;
    result.minimum_remaining_start_cost=result.minimum_remaining_building_funds+
        result.minimum_remaining_house_funds;
    result.additional_houses_needed=status.houses_needed_for_shortfall;
    result.household_slots_remaining=status.household_slots_remaining;
    result.starter_workforce_within_house_limit=status.starter_workforce_within_house_limit;
    result.remaining_missing_supply_buildings=std::move(status.missing_supply_buildings);
    result.missing_supply_costs=std::move(status.missing_supply_costs);
    result.missing_building_funds_gap=funds_gap(result.minimum_remaining_building_funds,after);
    result.maintenance=status.maintenance;
    // Road purchases have no hypothetical World and no ownership-cost change.
    // The same arithmetic also preserves the concrete purchase's derived costs.
    result.maintenance.funds_after_interval.reset();
    if (result.maintenance.interval_cost && after>=INT64_MIN+*result.maintenance.interval_cost)
        result.maintenance.funds_after_interval=after-*result.maintenance.interval_cost;
    return result;
}

std::size_t house_limit(const World& world) {
    return scalable_profile(world.profile()) ?
        Rules::city_v10_household_limit:household_limit;
}

std::vector<std::uint8_t> copy_buildable_mask(const World& world) {
    std::vector<std::uint8_t> result;
    for (int y=0;y<world.height();++y)
        for (int x=0;x<world.width();++x)
            result.push_back(world.buildable({x,y}) ? 1U:0U);
    return result;
}

} // namespace

const char* starter_building_name(Object kind) {
    switch (kind) {
    case Object::ClaySource: return "Clay Source";
    case Object::Pottery: return "Pottery";
    case Object::Warehouse: return "Warehouse";
    case Object::Farm: return "Farm";
    case Object::Market: return "Market";
    case Object::ServicePost: return "Service Post";
    case Object::Household: return "House";
    case Object::Well: return "Well";
    case Object::HealthPost: return "Health Post";
    case Object::FireWatch: return "Fire Watch";
    case Object::OriginalFoodFarm:return "Food Farm";
    case Object::OriginalWheatField:return "Wheat Field";
    case Object::OriginalWaterWell72:return "Well";
    case Object::OriginalAncestorShrine214:return "Ancestor Shrine";
    default: return "Building";
    }
}

CityStartGuidance inspect_city_start(const World& world) {
    if(world.hemp_reconfiguration_enabled())return original_start(world);
    CityStartGuidance result;
    result.applicable=market_profile(world.profile());
    if (!result.applicable) return result;
    result.funds_current=world.treasury();
    result.taxes_received_total=world.taxes_collected_total();
    result.maintenance=world.maintenance_projection();
    result.workforce_supply=world.workforce_supply();
    result.workforce_required_now=world.active_workforce_required();
    result.workforce_active_demand=world.active_workforce_required();
    result.workforce_installed_demand=world.workforce_required();
    result.workforce_used=world.workforce_used();
    result.workforce_required_for_starter=result.workforce_installed_demand;
    for (const auto kind:supply_kinds) {
        const bool present=has_kind(world,kind);
        result.facilities.push_back({kind,facility_condition(world,kind)});
        if (present) continue;
        result.missing_supply_buildings.push_back(kind);
        const auto command=command_for(kind);
        if (command) {
            const auto cost=world.construction_cost(*command);
            result.missing_supply_costs.push_back({kind,cost});
            result.minimum_missing_building_funds+=cost;
            result.workforce_required_for_starter+=kind==Object::ClaySource ? Rules::clay_source_workers:
                kind==Object::Pottery ? Rules::pottery_workers:
                kind==Object::Warehouse ? Rules::warehouse_workers:
                kind==Object::Farm ? Rules::farm_workers:
                kind==Object::Market ? Rules::market_workers:Rules::service_post_workers;
        }
    }
    for (const auto& building:world.buildings()) {
        if (building.placed && building.kind!=Object::Household && building.kind!=Object::Well)
            result.facility_instances.push_back(facility_instance(world,building));
        if (!building.placed || building.kind!=Object::Household) continue;
        ++result.household_count;
        const auto demand=world.household_demand_status(building.id);
        const auto remaining=building.demand_progress>=Rules::household_demand_ticks ? 0U:
            static_cast<unsigned>(Rules::household_demand_ticks-building.demand_progress);
        result.households.push_back({building.id,demand.pottery_available,demand.food_available,
            demand.service_available,remaining,
            world.household_move_in_grace_remaining(building.id),building.last_demand_status,
            world.household_tax_contributed(building.id),demand.burning,demand.sick,demand.ready,
            world.household_service_remaining(building.id),
            building.reserved_incoming,building.reserved_food_incoming});
        result.households_ready_now+=demand.ready;
        result.households_burning+=demand.burning;
        result.households_sick+=demand.sick;
        result.households_missing_pottery+=!demand.pottery_available;
        result.households_missing_food+=demand.food_required && !demand.food_available;
        result.households_missing_service+=demand.service_required && !demand.service_available;
    }
    const auto limit=house_limit(world);
    result.household_slots_remaining=result.household_count<limit ? limit-result.household_count:0;
    result.complete_supply_chain=result.missing_supply_buildings.empty() &&
        result.household_count>0;
    result.taxes_have_been_collected=world.taxes_collected_total()>0;
    result.starter_workforce_shortfall=std::max(0,result.workforce_required_for_starter-
                                                    result.workforce_supply);
    if (result.starter_workforce_shortfall>0) {
        const auto per_house=static_cast<std::size_t>(Rules::household_initial_population);
        const auto desired=(static_cast<std::size_t>(result.starter_workforce_shortfall)+
                            per_house-1U)/per_house;
        result.houses_needed_for_shortfall=desired;
        result.starter_workforce_within_house_limit=desired<=result.household_slots_remaining;
        result.suggested_additional_houses=std::min(desired,result.household_slots_remaining);
        const auto house_cost=world.construction_cost(CommandType::PlaceHousehold);
        result.minimum_house_funds_for_starter=static_cast<std::int64_t>(desired)*house_cost;
        result.suggested_house_cost=static_cast<std::int64_t>(result.suggested_additional_houses)*
            house_cost;
        result.affordable_suggested_houses=house_cost>0 ? std::min(result.suggested_additional_houses,
            static_cast<std::size_t>(std::max<std::int64_t>(0,world.treasury())/house_cost)):0;
        const auto funds=world.treasury();
        // City-v16 debt may be INT64_MIN. This display-only shortfall saturates
        // when it cannot fit, without changing the construction reserve.
        result.suggested_house_funds_missing=funds<0 &&
            result.suggested_house_cost>std::numeric_limits<std::int64_t>::max()+funds ?
            std::numeric_limits<std::int64_t>::max():
            std::max<std::int64_t>(0,result.suggested_house_cost-funds);
    }
    result.missing_building_funds_gap=funds_gap(result.minimum_missing_building_funds,
                                               world.treasury());
    result.construction_funds_gap=funds_gap(result.minimum_missing_building_funds+
        result.minimum_house_funds_for_starter,world.treasury());
    return result;
}

std::optional<StarterBudgetWarning> starter_budget_warning(const World& world,Command command) {
    const std::array commands{command};
    return starter_budget_warning(world,std::span<const Command>(commands));
}

std::optional<StarterBudgetWarning> starter_budget_warning(
    const World& world,std::span<const Command> commands) {
    if (!market_profile(world.profile()) ||
        (world.profile()==RulesProfile::CityV11 && world.rule_version()<2) ||
        world.taxes_collected_total()>0) return std::nullopt;
    const auto snapshot=world.snapshot();
    // Exact21 carries immutable source/model/geometry context that generic
    // historical restore intentionally cannot admit. This event-only candidate
    // retains that context and runs the same paid commands; old profiles keep
    // their exact existing restore/preflight path and optional reserve warning.
    auto hypothetical=world.authored_land_trade_enabled() ? World(world):world.map_permissions() ?
        World::restore(snapshot,world.map_permissions()):
        World::restore(snapshot,copy_buildable_mask(world));
    for (const auto command:commands) {
        const auto result=hypothetical.execute(command);
        if (!result.accepted) return std::nullopt;
    }
    if (hypothetical.treasury()>world.treasury()) return std::nullopt;
    const auto purchase_cost=world.treasury()-hypothetical.treasury();
    if (purchase_cost<=0 || purchase_cost>world.treasury()) return std::nullopt;
    auto status=inspect_city_start(hypothetical);
    const auto building_reserve=status.minimum_missing_building_funds;
    const auto house_reserve=status.minimum_house_funds_for_starter;
    if (building_reserve<0 || house_reserve<0 ||
        house_reserve>std::numeric_limits<std::int64_t>::max()-building_reserve)
        return std::nullopt;
    const auto reserve=building_reserve+house_reserve;
    const auto after=hypothetical.treasury();
    if (status.starter_workforce_within_house_limit && after>=reserve)
        return std::nullopt;
    return budget_warning(std::move(status),purchase_cost,after);
}

std::optional<StarterBudgetWarning> starter_budget_warning_for_road_purchase(
    const World& world,std::int64_t purchase_cost) {
    if (!market_profile(world.profile()) ||
        (world.profile()==RulesProfile::CityV11 && world.rule_version()<2) ||
        world.taxes_collected_total()>0 || purchase_cost<=0 || purchase_cost>world.treasury())
        return std::nullopt;
    auto status=inspect_city_start(world);
    const auto building_reserve=status.minimum_missing_building_funds;
    const auto house_reserve=status.minimum_house_funds_for_starter;
    if (building_reserve<0 || house_reserve<0 ||
        house_reserve>std::numeric_limits<std::int64_t>::max()-building_reserve)
        return std::nullopt;
    const auto reserve=building_reserve+house_reserve;
    const auto after=world.treasury()-purchase_cost;
    if (status.starter_workforce_within_house_limit && after>=reserve) return std::nullopt;
    return budget_warning(std::move(status),purchase_cost,after);
}

} // namespace openemperor::simulation
