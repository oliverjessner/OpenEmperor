#include "simulation/World.h"
#include "simulation/original/OriginalRulesModel.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace openemperor::simulation {
namespace {
[[noreturn]] void invalid(const char* message){throw std::invalid_argument(message);}
template<class Rows> auto& stock(Rows& rows,BuildingId id){
    auto it=std::lower_bound(rows.begin(),rows.end(),id,[](const auto& a,BuildingId b){return a.building_id<b;});
    if(it==rows.end()||it->building_id!=id)invalid("Missing physical supplement owner");return *it;
}
template<class Rows> auto trip(Rows& rows,CourierId id){return std::find_if(rows.rbegin(),rows.rend(),[&](const auto& r){return r.transfer.courier_id==id;});}
const std::optional<std::vector<Cell>>* dynamic_route(const CourierState& c,BuildingId id){
    const auto it=std::find_if(c.dynamic_target_routes.begin(),c.dynamic_target_routes.end(),[&](const auto& r){return r.first==id;});return it==c.dynamic_target_routes.end()?nullptr:&it->second;
}
OriginalModelSource source(const original::OriginalRulesModel& m){return {m.provenance().format_version,m.provenance().sha256,std::uint64_t(m.provenance().byte_count),m.difficulty()};}
template<class State> int incoming(const State& s,BuildingId id,std::size_t kind){
    int result=0;
    for(const auto& t:s.trips)if(t.target==id&&std::size_t(t.resource)==kind&&t.phase==OriginalGoodsTransferPhase::Loaded)result+=t.loaded-t.delivered-t.returned;
    if(kind==1)for(const auto& o:s.orders)if(o.mill_id==id&&!o.completed_tick)result+=supplement_import_portion;
    return result;
}
template<class State> int return_room(const State& s,BuildingId id,std::size_t kind){
    int n=0;for(const auto& t:s.trips)if(t.source==id&&std::size_t(t.resource)==kind&&
        (t.phase==OriginalGoodsTransferPhase::Loaded||t.phase==OriginalGoodsTransferPhase::Returning))n+=t.loaded-t.delivered-t.returned;
    return n;
}
template<class Rows> const auto& by_id(const Rows& rows,auto id){auto it=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return r.id==id;});if(it==rows.end())invalid("Missing paid supplement identity");return *it;}
std::uint64_t leg(const BuildingSnapshot& a,const BuildingSnapshot& b){
    const auto ax=a.kind==Object::OriginalMill53?5:2,bx=b.kind==Object::OriginalMill53?5:2;
    const auto dx=std::max({std::int64_t(a.cell.x)-b.cell.x-bx+1,std::int64_t(b.cell.x)-a.cell.x-ax+1,std::int64_t{0}});
    const auto dy=std::max({std::int64_t(a.cell.y)-b.cell.y-bx+1,std::int64_t(b.cell.y)-a.cell.y-ax+1,std::int64_t{0}});
    return std::uint64_t(std::max(std::int64_t{2},dx+dy))*5;
}
std::uint64_t point_leg(const BuildingSnapshot& a,Cell p){
    const auto side=a.kind==Object::OriginalMill53?5:2;
    const auto dx=std::max({std::int64_t(a.cell.x)-p.x,std::int64_t(p.x)-a.cell.x-side+1,std::int64_t{0}});
    const auto dy=std::max({std::int64_t(a.cell.y)-p.y,std::int64_t(p.y)-a.cell.y-side+1,std::int64_t{0}});
    return std::uint64_t(dx+dy)*5;
}
void idle(CourierState& c){c.phase=CourierPhase::IdleAtWorkshop;c.path.clear();c.path_vertex=0;c.edge_progress=0;c.route_pending=false;c.route_checked_revision.reset();}
}
Command place_original_salt_mine(Cell p){return {CommandType::PlaceOriginalSaltMine,p};}
Command configure_supplement_import(BuildingId mill,BuildingId gateway){Command c{CommandType::ConfigureSupplementImport};c.building_id=mill;c.trade_gateway=gateway;return c;}
Command import_spices(BuildingId mill){Command c{CommandType::ImportSpices};c.building_id=mill;return c;}
World World::create_salt_spices_meals(std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,std::shared_ptr<const OriginalTerrainFacts> t,std::shared_ptr<const LandTradeBoundaryFacts> b){
    if(!p||!m||!t||!b)invalid("Rule40 requires prepared model, terrain and common boundary");
    auto w=create_irrigation_generation(kSaltSpicesMealsRuleVersion,std::move(p),std::move(m),std::move(t),std::move(b));
    w.validate_food_processing_model();w.initialize_fishing_sites();w.initialize_hunting_habitats();w.validate_fishing_context();w.validate_hunting_context();return w;
}
World World::restore_salt_spices_meals(const WorldSnapshot& s,std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,std::shared_ptr<const OriginalTerrainFacts> t,std::shared_ptr<const LandTradeBoundaryFacts> b){
    if(s.profile!=RulesProfile::CityV16||s.rule_version!=kSaltSpicesMealsRuleVersion||!s.salt_spices_meals||!p||!m||!t||!b||s.salt_spices_meals->model_source!=source(*m)||s.salt_spices_meals->source_map_sha256!=t->source_map_sha256()||b->source_map_sha256()!=t->source_map_sha256())invalid("Rule40 restore requires exact source/model/boundary and generation");
    validate_salt_spices_meals_snapshot(s);
    auto w=restore_irrigation_generation(kSaltSpicesMealsRuleVersion,s,std::move(p),std::move(m),std::move(t),std::move(b));w.validate_salt_spices_meals_state();w.validate_food_processing_model();w.validate_fishing_context();w.validate_hunting_context();return w;
}
bool World::supplement_courier(CourierRole role)const{return role==CourierRole::SaltMineCourier||role==CourierRole::SupplementCaravan;}
CommandResult World::validate_supplement_command(Command c,ProcessingPlacementInspection* inspection)const{
    const auto no=[&](const char* why){return CommandResult{false,false,why,command_sequence_,ticks_};};
    if(!salt_spices_meals_enabled()||!salt_spices_meals_)return no("Salt/Spices require explicit Rule40");
    if(command_sequence_>=UINT64_MAX-1||ticks_>UINT64_MAX-20)return no("Supplement command clock exhausted");
    const auto& s=*salt_spices_meals_;
    try{
        if(c.type==CommandType::PlaceOriginalSaltMine){
            if(c.orientation||c.cell.x<0||c.cell.y<0||c.cell.x>width_-2||c.cell.y>height_-2)return no("Salt Mine requires complete authored2x2 geometry");
            for(auto p:building_footprint_cells(profile_,rule_version_,Object::OriginalSaltMine37,c.cell)){
                if(!buildable(p)||object_at(p)!=Object::Empty||bridge_at(p)||bridge_bank_at(p)||ramp_endpoint(p)||source_cell_ramp_claim(p)||fixed_passage(p)||permissions_->protected_original(p)||!original_terrain_facts_->irrigation_boundary_allowed(p)||original_terrain_facts_->raw_terrain(p)!=0x80U||permissions_->cell_height(p)!=permissions_->cell_height(c.cell)||grower_navigation_cell_claimed(p)||fishing_boat_cell_claimed(p)||hunting_actor_cell_claimed(p)||
                   (irrigation_&&std::any_of(irrigation_->ditches.begin(),irrigation_->ditches.end(),[&](const auto& d){return d.cell==p;})))return no("Salt Mine requires complete empty source-qualified flat ordinary land");
                for(const auto& worker:couriers_)if(worker.phase!=CourierPhase::IdleAtWorkshop&&!worker.path.empty()&&(worker.path.at(worker.path_vertex)==p||(worker.edge_progress&&worker.path.at(worker.path_vertex+1)==p)))return no("Salt Mine overlaps an actual actor or begun edge");
            }
            const auto channels=couriers_.size()+(fishing_?fishing_->quays.size():0)+(hunting_?hunting_->tents.size()+3*hunting_->habitats.size():0)+grower_navigation_tracks_.size();
            const auto cost=construction_cost(c.type);
            const auto exhausted=[&](bool reached,const char* why){if(reached&&inspection)inspection->explanation=why;return reached;};
            if(exhausted(s.mines.size()>=salt_mine_limit,"Salt Mine lifetime purchase quota reached (2/2)")||
               exhausted(buildings_.size()>=Rules::original_production_building_limit,"Salt Mine paid body capacity reached (82/82)")||
               exhausted(channels>=Rules::original_production_courier_limit,"Salt Mine movement channel capacity reached (58/58)")||
               exhausted(next_building_id_==UINT32_MAX,"Salt Mine building identity counter exhausted")||
               exhausted(next_courier_id_==UINT32_MAX,"Salt Mine courier identity counter exhausted")||
               exhausted(road_revision_==UINT64_MAX,"Salt Mine road revision counter exhausted")||
               exhausted(cost<=0,"Salt Mine lacks a positive prepared construction price")||
               exhausted(std::uint64_t(cost)>UINT64_MAX-construction_spent_total_,"Salt Mine construction spending counter exhausted"))return no("Salt Mine lifetime building/channel or finance bound exhausted");
            if(treasury_<cost)return no("Insufficient Funds for paid Salt Mine");
        }else{
            const auto& mill=building(c.building_id);
            if(!mill.placed||mill.kind!=Object::OriginalMill53||agriculture_draining(mill.id))return no("Choose a live paid Mill outside Drain");
            const auto binding=std::find_if(s.bindings.begin(),s.bindings.end(),[&](const auto& b){return b.mill_id==mill.id;});
            BuildingId gateway{};
            if(c.type==CommandType::ConfigureSupplementImport){
                if(binding!=s.bindings.end())return no("Mill has permanent import binding; no refund or reassignment");
                const auto channels=couriers_.size()+(fishing_?fishing_->quays.size():0)+(hunting_?hunting_->tents.size()+3*hunting_->habitats.size():0)+grower_navigation_tracks_.size();
                if(channels>=Rules::original_production_courier_limit||next_courier_id_==UINT32_MAX)return no("Caravan lifetime channel budget exhausted");
                const auto& g=building(c.trade_gateway);gateway=g.id;
                if(!g.placed||g.kind!=Object::Warehouse||agriculture_draining(g.id)||!land_trade_boundary_->boundary_footprint(g.cell,2,2))return no("Gateway requires a paid Warehouse at the common source boundary");
                for(const auto p:building_cells(g.id))if(!permissions_->building_allowed(p)||permissions_->protected_original(p)||permissions_->cell_height(p)!=permissions_->cell_height(g.cell))return no("Gateway needs complete permitted level footprint");
                if(treasury_<supplement_license_cost||construction_spent_total_>UINT64_MAX-supplement_license_cost)return no("Insufficient Funds for paid supplement license");
                if(!find_building_route(mill.id,g.id))return no("Gateway has no physical road route");
            }else if(c.type==CommandType::ImportSpices){
                if(binding==s.bindings.end())return no("Configure a source-bound gateway first");gateway=binding->gateway_id;
                const auto& cart=courier(binding->courier_id);
                if(cart.phase!=CourierPhase::IdleAtWorkshop)return no("Caravan already has a real order");
                if(s.orders.size()>=supplement_order_limit)return no("Finite external Spices offer exhausted");
                if(treasury_<supplement_import_portion*supplement_spices_unit_price)return no("Insufficient Funds for prepaid Spices order");
                const auto& held=stock(s.stocks,mill.id);
                if(held.amounts[1]+incoming(s,mill.id,1)>supplement_mill_kind_capacity-supplement_import_portion)return no("Mill lacks reserved Spices headroom");
                const auto r=dynamic_route(cart,gateway);if(!r||!*r)return no("Gateway has no legal cached physical road route");
            }else return no("Unknown supplement command");
            if(c.type==CommandType::ImportSpices)for(auto id:{mill.id,gateway})if(!building(id).operating_enabled||building_on_fire(id)||!building_staffed(id))return no("Supplement source/gateway paused, on fire or unstaffed");
        }
        return {true,true,"Paid physical supplement command ready",command_sequence_,ticks_};
    }catch(const std::out_of_range&){return no("Missing paid supplement owner or gateway");}
}
CommandResult World::execute_supplement_command(Command c){
    auto checked=validate_supplement_command(c);if(!checked.accepted)return checked;
    auto w=*this;auto& s=*w.salt_spices_meals_;
    if(c.type==CommandType::PlaceOriginalSaltMine){
        auto id=static_cast<BuildingId>(w.next_building_id_++);w.buildings_.push_back({id,Object::OriginalSaltMine37,c.cell,true});w.buildings_.back().placed_tick=ticks_;
        for(auto p:building_footprint_cells(profile_,rule_version_,Object::OriginalSaltMine37,c.cell)){w.objects_[w.index(p)]=Object::OriginalSaltMine37;w.owners_[w.index(p)]=std::uint32_t(id);}
        s.mines.push_back({id,0,{}, {}});s.stocks.push_back({id});
        CourierState cart;cart.id=static_cast<CourierId>(w.next_courier_id_++);cart.role=CourierRole::SaltMineCourier;cart.owner=id;cart.target=id;cart.good=Good::Goods;cart.enabled=true;w.couriers_.push_back(std::move(cart));
        const auto cost=construction_cost(c.type);w.treasury_-=cost;w.construction_spent_total_+=std::uint64_t(cost);++w.road_revision_;
        w.tick_staffed_.clear();w.tick_staffing_active_=false;w.cached_route_.reset();w.refresh_routes();
    }else if(c.type==CommandType::ConfigureSupplementImport){
        CourierState cart;cart.id=static_cast<CourierId>(w.next_courier_id_++);cart.role=CourierRole::SupplementCaravan;cart.owner=c.building_id;cart.target=cart.owner;cart.good=Good::Goods;cart.enabled=true;w.couriers_.push_back(cart);
        s.bindings.push_back({c.building_id,c.trade_gateway,cart.id,ticks_,command_sequence_+1});
        std::sort(s.bindings.begin(),s.bindings.end(),[](const auto& a,const auto& b){return a.mill_id<b.mill_id;});
        w.treasury_-=supplement_license_cost;w.construction_spent_total_+=supplement_license_cost;w.refresh_routes();
    }else{
        const auto& b=*std::find_if(s.bindings.begin(),s.bindings.end(),[&](const auto& b){return b.mill_id==c.building_id;});auto& cart=w.mutable_courier(b.courier_id);
        s.orders.push_back({static_cast<SupplementOrderId>(s.next_order_id++),static_cast<SupplementCaravanId>(s.next_caravan_id++),b.mill_id,b.gateway_id,b.courier_id,SupplementResource::Spices,ticks_,command_sequence_+1,{},{}});
        cart.path=**dynamic_route(cart,b.gateway_id);cart.path_vertex=0;cart.edge_progress=0;cart.route_pending=false;cart.route_checked_revision.reset();cart.target=b.gateway_id;cart.last_dispatched_target=b.gateway_id;cart.phase=CourierPhase::ToWarehouse;cart.reserved=supplement_import_portion;
        w.treasury_-=supplement_import_portion*supplement_spices_unit_price;
    }
    ++w.command_sequence_;performance::increment(performance::Counter::WorldExecutes);*this=std::move(w);return {true,true,"Paid supplement command accepted; inventory requires physical arrival",command_sequence_,ticks_};
}
void World::advance_salt_spices_meals(){
    auto& s=*salt_spices_meals_;
    for(auto& mine:s.mines){const auto& b=building(mine.mine_id);auto& held=stock(s.stocks,b.id);
        if(!b.placed||!b.operating_enabled||building_on_fire(b.id)||!building_staffed_for_tick(b.id)||building_entrances(b.id).empty()||mine.productive_ticks/salt_mine_work_per_portion>=salt_mine_deposit||held.amounts[0]+return_room(s,b.id,0)>=salt_mine_capacity)continue;
        ++mine.productive_ticks;
        if(mine.productive_ticks%salt_mine_work_per_portion==0){mine.extracted_ticks.push_back(ticks_);++held.amounts[0];++held.received[0];if(!mine.first_extracted_tick)mine.first_extracted_tick=ticks_;}
    }
}
CourierDispatchDecision World::supplement_dispatch_status(const CourierState& c)const{
    if(!salt_spices_meals_enabled()||!salt_spices_meals_)return {CourierDispatchStatus::Disabled,{}};
    if(c.phase!=CourierPhase::IdleAtWorkshop)return {c.route_pending?CourierDispatchStatus::NoRoad:CourierDispatchStatus::AlreadyMoving,c.target};
    if(c.role==CourierRole::SupplementCaravan)return {CourierDispatchStatus::NoStock,{}};
    if(salt_spices_meals_->trips.size()>=supplement_trip_limit)return {CourierDispatchStatus::Disabled,{}};
    const auto& b=building(c.owner);if(!b.placed)return {CourierDispatchStatus::Disabled,{}};
    if(!b.operating_enabled)return {CourierDispatchStatus::OperationPaused,{}};
    if(building_on_fire(b.id))return {CourierDispatchStatus::OnFire,{}};
    if(!building_staffed_for_tick(b.id))return {CourierDispatchStatus::Unstaffed,{}};
    if(stock(salt_spices_meals_->stocks,b.id).amounts[0]<=0)return {CourierDispatchStatus::NoStock,{}};
    std::optional<BuildingId> best;std::size_t length=SIZE_MAX;bool full=false;
    for(const auto& [id,route]:c.dynamic_target_routes)if(route){const auto& target=building(id);if(!target.placed||agriculture_draining(id)||!target.operating_enabled||building_on_fire(id)||!building_staffed_for_tick(id))continue;
        const auto& held=stock(salt_spices_meals_->stocks,id);if(held.amounts[0]+incoming(*salt_spices_meals_,id,0)>=supplement_mill_kind_capacity){full=true;continue;}
        if(route->size()<length||(route->size()==length&&(!best||id<*best))){best=id;length=route->size();}
    }
    return {best?CourierDispatchStatus::Ready:full?CourierDispatchStatus::TargetFull:CourierDispatchStatus::NoTarget,best};
}
void World::dispatch_supplement(CourierState& c){
    const auto d=supplement_dispatch_status(c);if(d.status!=CourierDispatchStatus::Ready||!d.selected_target)return;
    auto& s=*salt_spices_meals_;auto& held=stock(s.stocks,c.owner);auto& target=stock(s.stocks,*d.selected_target);
    const int n=std::min({2,held.amounts[0],supplement_mill_kind_capacity-target.amounts[0]-incoming(s,target.building_id,0)});
    const auto old=trip(s.trips,c.id);const auto sequence=old==s.trips.rend()?1:old->transfer.sequence+1;
    SupplementTrip t{{c.id,sequence},c.owner,target.building_id,OriginalGoodsTransferPhase::Loaded,SupplementResource::Salt,n,0,0,ticks_,{},{}};
    s.trips.push_back(t);
    held.amounts[0]-=n;held.departed[0]+=std::uint64_t(n);c.cargo=n;c.reserved=n;c.target=target.building_id;c.last_dispatched_target=c.target;c.path=**dynamic_route(c,c.target);c.path_vertex=0;c.edge_progress=0;c.route_pending=false;c.route_checked_revision.reset();c.phase=CourierPhase::ToWarehouse;
}
void World::arrive_supplement(CourierState& c){
    auto& s=*salt_spices_meals_;
    if(c.role==CourierRole::SupplementCaravan){
        auto it=std::find_if(s.orders.rbegin(),s.orders.rend(),[&](const auto& o){return o.courier_id==c.id&&!o.completed_tick;});if(it==s.orders.rend())throw std::logic_error("Orphan actual Caravan");
        if(c.phase==CourierPhase::ToWarehouse){it->boundary_tick=ticks_;c.cargo=supplement_import_portion;c.phase=CourierPhase::Returning;}
        else{auto& held=stock(s.stocks,c.owner);if(!it->boundary_tick||c.cargo!=2||c.reserved!=2||held.amounts[1]>supplement_mill_kind_capacity-2)throw std::logic_error("Lost actual imported supplement reservation");held.amounts[1]+=2;held.received[1]+=2;
            if(!held.first_received[1])held.first_received[1]=SupplementArrival{{c.id,std::uint32_t(it->id)},it->gateway_id,ticks_,2};
            it->completed_tick=ticks_;c.cargo=0;c.reserved=0;idle(c);return;}
    }else{
        auto t=trip(s.trips,c.id);if(t==s.trips.rend())throw std::logic_error("Orphan actual Salt courier");
        if(c.phase==CourierPhase::ToWarehouse){const auto& b=building(c.target);auto& held=stock(s.stocks,c.target);
            if(b.placed&&b.operating_enabled&&!building_on_fire(b.id)&&building_staffed_for_tick(b.id)&&!agriculture_draining(b.id)){
                if(held.amounts[0]+c.cargo>supplement_mill_kind_capacity)throw std::logic_error("Lost Salt reservation");held.amounts[0]+=c.cargo;held.received[0]+=std::uint64_t(c.cargo);t->delivered=c.cargo;t->arrived_tick=ticks_;t->phase=OriginalGoodsTransferPhase::Completed;
                if(!held.first_received[0])held.first_received[0]=SupplementArrival{t->transfer,c.owner,ticks_,c.cargo};c.cargo=0;
            }else t->phase=OriginalGoodsTransferPhase::Returning;
            c.reserved=0;c.phase=CourierPhase::Returning;
        }else{if(c.cargo){auto& held=stock(s.stocks,c.owner);held.amounts[0]+=c.cargo;held.returned[0]+=std::uint64_t(c.cargo);t->returned=c.cargo;t->phase=OriginalGoodsTransferPhase::Returned;t->arrived_tick=ticks_;c.cargo=0;}t->settled_tick=ticks_;idle(c);return;}
    }
    if(valid_return_path(c)){std::reverse(c.path.begin(),c.path.end());c.path_vertex=0;}else{c.path={c.path.back()};c.path_vertex=0;c.route_pending=true;c.route_checked_revision.reset();reroute_v2(c);}
}
SupplementStatus World::supplement_status(BuildingId id)const{
    SupplementStatus r;r.building_id=id;if(!salt_spices_meals_){r.blocker="Rule40 required";return r;}const auto& s=*salt_spices_meals_;const auto& h=stock(s.stocks,id);r.held=h.amounts;r.recipe_consumed=h.recipe_consumed;r.external_spices_remaining=supplement_external_spices-int(s.orders.size())*2;r.import_funds_spent=s.orders.size()*12;
    for(std::size_t g=0;g<2;++g)r.incoming[g]=incoming(s,id,g);
    for(const auto& m:s.mines)if(m.mine_id==id){r.mined=m.productive_ticks/80;r.mining_progress=m.productive_ticks%80;}
    for(const auto& b:s.bindings)if(b.mill_id==id){r.gateway=b.gateway_id;for(const auto& o:s.orders)if(o.mill_id==id&&!o.completed_tick){r.caravan=o.caravan_id;r.physical_cargo=o.boundary_tick?2:0;}}
    for(const auto& t:s.trips)if(t.source==id||t.target==id)r.physical_cargo+=t.loaded-t.delivered-t.returned;
    const auto& b=building(id);
    if(!b.placed)r.blocker="Retired supplement owner";
    else if(building_on_fire(id))r.blocker="On fire";
    else if(!b.operating_enabled)r.blocker="Operation paused";
    else if(!building_staffed(id))r.blocker="Unstaffed";
    else if(building_entrances(id).empty())r.blocker="No road access";
    else if(b.kind==Object::OriginalSaltMine37){
        if(r.mined>=salt_mine_deposit)r.blocker="Finite Salt deposit exhausted";
        else if(r.held[0]+return_room(s,id,0)>=salt_mine_capacity)r.blocker="Salt storage/real return reservation full";
        else if(s.trips.size()>=supplement_trip_limit)r.blocker="Finite Salt trip journal exhausted";
        else r.blocker="Actual staffed mining; Salt requires physical Mill arrival";
    }else if(r.caravan)r.blocker="Actual Caravan outward/return commitment";
    else if(!r.gateway)r.blocker="Select paid source-bound gateway license";
    else if(s.orders.size()>=supplement_order_limit)r.blocker="Finite import offer/order journal exhausted";
    else if(r.held[1]+r.incoming[1]>0)r.blocker="Spices storage reserved; consume before ordering";
    else r.blocker="Explicit prepaid Spices order ready subject to gateway/route";
    return r;
}
void World::validate_salt_spices_meals_snapshot(const WorldSnapshot& w){
    const bool enabled=simulation::salt_spices_meals_enabled(w.profile,w.rule_version);
    if(!enabled){if(w.salt_spices_meals)invalid("Supplement authority requires exact Rule40");for(const auto& b:w.buildings)if(b.kind==Object::OriginalSaltMine37)invalid("Salt Mine requires Rule40");for(const auto& c:w.couriers)if(c.role==CourierRole::SaltMineCourier||c.role==CourierRole::SupplementCaravan)invalid("Supplement channel requires Rule40");return;}
    if(!w.salt_spices_meals||!w.food_processing||!w.processed_food||!w.original_economy||!w.original_economy->model_source||w.land_trade)invalid("Rule40 requires sole Food/processing/supplement authority, without Rule21 state");
    const auto& s=*w.salt_spices_meals;
    if(w.width<1||w.width>228||w.height<1||w.height>228)invalid("Supplement snapshot has invalid grid bounds");
    for(const auto& b:w.buildings){
        if(b.kind!=Object::OriginalSaltMine37&&b.kind!=Object::OriginalMill53&&b.kind!=Object::Warehouse)continue;
        const int side=b.kind==Object::OriginalMill53?5:2;
        if(b.cell.x<0||b.cell.y<0||b.cell.x>w.width-side||b.cell.y>w.height-side)invalid("Supplement paid footprint leaves source grid");
    }
    if(s.model_source!=*w.original_economy->model_source||s.source_map_sha256.size()!=64||s.mines.size()>salt_mine_limit||s.bindings.size()>2||s.orders.size()>supplement_order_limit||s.trips.size()>supplement_trip_limit||s.recipe_commits.size()>std::size_t(supplement_external_spices)||s.next_order_id!=s.orders.size()+1||s.next_caravan_id!=s.orders.size()+1)invalid("Invalid bounded supplement source or identities");
    if(w.construction_spent_total>UINT64_MAX-s.orders.size()*12)invalid("Supplement import expense cannot be represented");
    for(const auto& c:w.couriers)if(c.role==CourierRole::SaltMineCourier||c.role==CourierRole::SupplementCaravan){
        if(c.good!=Good::Goods||c.cargo<0||c.cargo>2||c.reserved<0||c.reserved>2||c.edge_progress<0||c.edge_progress>=5)invalid("Invalid supplement movement channel primitives");
        if(c.phase!=CourierPhase::IdleAtWorkshop&&(c.path.empty()||c.path_vertex>=c.path.size()||(c.edge_progress&&c.path_vertex+1>=c.path.size())))invalid("Supplement actor has no usable actual current/begun cell");
    }
    // Validate every untrusted primitive before any count, optional dereference
    // or signed reservation sum. The journal is finite and keys never repeat.
    for(std::size_t i=0;i<s.trips.size();++i){const auto& t=s.trips[i];
        const bool loaded=t.phase==OriginalGoodsTransferPhase::Loaded,back=t.phase==OriginalGoodsTransferPhase::Returning,done=t.phase==OriginalGoodsTransferPhase::Completed,returned=t.phase==OriginalGoodsTransferPhase::Returned;
        if(t.resource!=SupplementResource::Salt||t.loaded<1||t.loaded>2||t.delivered<0||t.delivered>2||t.returned<0||t.returned>2||t.delivered+t.returned>t.loaded||(!loaded&&!back&&!done&&!returned)||!t.transfer.sequence||
           bool(t.arrived_tick)!=(done||returned)||((loaded||back)&&(t.delivered||t.returned||t.settled_tick))||(done&&(t.delivered!=t.loaded||t.returned))||(returned&&(t.returned!=t.loaded||t.delivered||!t.settled_tick))||
           (t.settled_tick&&(!t.arrived_tick||*t.settled_tick<*t.arrived_tick||*t.settled_tick>w.ticks)))invalid("Malformed bounded Salt trip primitive or settlement");
        if(i&&(s.trips[i-1].dispatched_tick>t.dispatched_tick||(s.trips[i-1].dispatched_tick==t.dispatched_tick&&!(s.trips[i-1].transfer.courier_id<t.transfer.courier_id))))invalid("Salt dispatch journal is not canonical actual tick/channel order");
        for(std::size_t j=0;j<i;++j){const auto& p=s.trips[j];if(p.transfer.courier_id!=t.transfer.courier_id)continue;
            if(p.transfer.sequence>=t.transfer.sequence||!p.settled_tick||*p.settled_tick>=t.dispatched_tick)invalid("Salt channel lifetime keys overlap or repeat");
        }
    }
    for(std::size_t i=1;i<s.mines.size();++i)if(!(s.mines[i-1].mine_id<s.mines[i].mine_id))invalid("Salt Mine origin rows are not canonical unique paid IDs");
    std::size_t expected=0;
    for(const auto& b:w.buildings){
        if(b.kind!=Object::OriginalSaltMine37&&b.kind!=Object::OriginalMill53)continue;
        ++expected;const auto& held=stock(s.stocks,b.id);
        if(held.building_id!=b.id)invalid("Supplement stock owner mismatch");
        if(b.kind==Object::OriginalSaltMine37){
            if(!b.placed)invalid("Salt Mine retirement is not admitted");
            const auto m=std::find_if(s.mines.begin(),s.mines.end(),[&](const auto& row){return row.mine_id==b.id;});
            if(m==s.mines.end()||m->productive_ticks>std::uint64_t(salt_mine_deposit)*80||b.placed_tick>w.ticks||m->productive_ticks>w.ticks-b.placed_tick||bool(m->first_extracted_tick)!=(m->productive_ticks>=80)||
               (m->first_extracted_tick&&((*m->first_extracted_tick<b.placed_tick||*m->first_extracted_tick-b.placed_tick<80)||*m->first_extracted_tick>w.ticks||m->productive_ticks/80-1>(w.ticks-*m->first_extracted_tick)/80)))invalid("Salt origin lacks actual bounded paid mining work");
            if(m->extracted_ticks.size()>std::size_t(salt_mine_deposit)||m->extracted_ticks.size()!=m->productive_ticks/80||
               (m->extracted_ticks.empty()?m->first_extracted_tick.has_value():m->first_extracted_tick!=m->extracted_ticks.front()))invalid("Salt source work and exact extraction epochs differ");
            for(std::size_t epoch=0;epoch<m->extracted_ticks.size();++epoch){const auto at=m->extracted_ticks[epoch];
                if(at<b.placed_tick||at>w.ticks||at-b.placed_tick<(epoch+1)*80||(epoch&&(at<=m->extracted_ticks[epoch-1]||at-m->extracted_ticks[epoch-1]<80)))invalid("Salt extraction history borrowed future or parallel paid source work");
            }
            if(!m->extracted_ticks.empty()&&m->productive_ticks%80>w.ticks-m->extracted_ticks.back())invalid("Salt partial work borrowed time from before its last actual extraction");
            if(std::count_if(w.couriers.begin(),w.couriers.end(),[&](const auto& c){return c.owner==b.id&&c.role==CourierRole::SaltMineCourier;})!=1)invalid("Salt Mine must own exactly one counted physical channel");
        }
    }
    if(s.stocks.size()!=expected||s.mines.size()!=std::size_t(std::count_if(w.buildings.begin(),w.buildings.end(),[](const auto& b){return b.kind==Object::OriginalSaltMine37;})))invalid("Supplement rows require exact paid owner bijection");
    for(std::size_t i=0;i<s.stocks.size();++i){const auto& row=s.stocks[i];if(i&&!(s.stocks[i-1].building_id<row.building_id))invalid("Supplement stock rows must be canonical unique paid IDs");
        const auto& b=by_id(w.buildings,row.building_id);const bool mine=b.kind==Object::OriginalSaltMine37;
        if(!mine&&b.kind!=Object::OriginalMill53)invalid("Supplement stock has unsupported owner");
        SupplementCounters received{},departed{},returned{};std::array<std::optional<SupplementArrival>,2> first{};
        if(mine){auto m=std::find_if(s.mines.begin(),s.mines.end(),[&](const auto& m){return m.mine_id==b.id;});if(m==s.mines.end())invalid("Missing Salt origin");received[0]=m->productive_ticks/80;}
        for(const auto& t:s.trips){if(t.delivered&&!t.arrived_tick)invalid("Supplement delivery lacks its actual arrival tick");const auto k=std::size_t(t.resource);if(k>=2)invalid("Unknown supplement kind");if(t.source==b.id){departed[k]+=std::uint64_t(t.loaded);returned[k]+=std::uint64_t(t.returned);}if(t.target==b.id&&t.delivered){received[k]+=std::uint64_t(t.delivered);SupplementArrival a{t.transfer,t.source,*t.arrived_tick,t.delivered};if(!first[k]||a.tick<first[k]->tick||(a.tick==first[k]->tick&&a.transfer.courier_id<first[k]->transfer.courier_id))first[k]=a;}}
        for(const auto& o:s.orders)if(o.mill_id==b.id&&o.completed_tick){received[1]+=2;SupplementArrival a{{o.courier_id,std::uint32_t(o.id)},o.gateway_id,*o.completed_tick,2};if(!first[1]||a.tick<first[1]->tick||(a.tick==first[1]->tick&&a.transfer.courier_id<first[1]->transfer.courier_id))first[1]=a;}
        if(row.received!=received||row.departed!=departed||row.returned!=returned||row.first_received!=first)invalid("Supplement histories differ from actual complete physical trip journal");
        for(std::size_t k=0;k<2;++k){if(row.amounts[k]<0||row.amounts[k]>(mine?salt_mine_capacity:supplement_mill_kind_capacity)||departed[k]>received[k]+returned[k]||row.recipe_consumed[k]>received[k]+returned[k]-departed[k]||std::uint64_t(row.amounts[k])!=received[k]+returned[k]-departed[k]-row.recipe_consumed[k]||row.amounts[k]+incoming(s,b.id,k)+return_room(s,b.id,k)>(mine?salt_mine_capacity:supplement_mill_kind_capacity))invalid("Supplement stock, recipe debit, cargo or reserved headroom fails conservation");if(mine&&(k==1?(row.amounts[k]||received[k]||departed[k]||returned[k]||row.recipe_consumed[k]):row.recipe_consumed[k]!=0))invalid("Mine cannot import or consume recipe supplements");}
        if(!b.placed&&(row.amounts!=SupplementAmounts{}||incoming(s,b.id,0)||incoming(s,b.id,1)||return_room(s,b.id,0)||return_room(s,b.id,1)))invalid("Retired Mill retains supplement stock or physical commitments");
    }
    for(const auto& t:s.trips){
        const auto& a=by_id(w.buildings,t.source);const auto& b=by_id(w.buildings,t.target);const auto& c=by_id(w.couriers,t.transfer.courier_id);
        const bool loaded=t.phase==OriginalGoodsTransferPhase::Loaded,returning=t.phase==OriginalGoodsTransferPhase::Returning,complete=t.phase==OriginalGoodsTransferPhase::Completed,returned=t.phase==OriginalGoodsTransferPhase::Returned;
        if(a.kind!=Object::OriginalSaltMine37||b.kind!=Object::OriginalMill53||c.owner!=a.id||c.role!=CourierRole::SaltMineCourier||t.resource!=SupplementResource::Salt||t.loaded<1||t.loaded>2||t.delivered<0||t.returned<0||t.delivered+t.returned>t.loaded||(!loaded&&!returning&&!complete&&!returned)||!t.transfer.sequence||t.dispatched_tick<=a.placed_tick||t.dispatched_tick<b.placed_tick||t.dispatched_tick>w.ticks||bool(t.arrived_tick)!=(complete||returned)||
           (complete&&(t.delivered!=t.loaded||t.returned))||(returned&&(t.returned!=t.loaded||t.delivered))||((loaded||returning)&&(t.delivered||t.returned))||
           (t.arrived_tick&&(*t.arrived_tick>w.ticks||*t.arrived_tick<=t.dispatched_tick||*t.arrived_tick-t.dispatched_tick<leg(a,b)-1)))invalid("Invalid Salt transfer identities, quantities or physical event clocks");
        const auto origin=std::find_if(s.mines.begin(),s.mines.end(),[&](const auto& m){return m.mine_id==a.id;});
        if(origin==s.mines.end())invalid("Salt trip has no finite physical origin");
        std::uint64_t available=std::uint64_t(std::count_if(origin->extracted_ticks.begin(),origin->extracted_ticks.end(),[&](auto at){return at<=t.dispatched_tick;}));
        std::uint64_t dispatched=0;
        for(const auto& p:s.trips)if(p.source==a.id){
            if(p.dispatched_tick<=t.dispatched_tick)dispatched+=std::uint64_t(p.loaded);
            if(p.settled_tick&&*p.settled_tick<t.dispatched_tick)available+=std::uint64_t(p.returned);
        }
        if(dispatched>available)invalid("Salt dispatch borrowed an extraction or real return from its future");
        // Per-channel monotone dispatch identities remain distinct across returns.
        const auto earlier=std::count_if(s.trips.begin(),s.trips.end(),[&](const auto& p){return p.transfer.courier_id==c.id&&p.transfer.sequence<t.transfer.sequence;});
        if(t.transfer.sequence!=std::uint64_t(earlier)+1)invalid("Salt trip sequence is not exact monotone history");
        const auto latest=std::find_if(s.trips.rbegin(),s.trips.rend(),[&](const auto& p){return p.transfer.courier_id==c.id;});
        if((loaded||returning)&&(&*latest!=&t||c.target!=b.id||c.phase!=(loaded?CourierPhase::ToWarehouse:CourierPhase::Returning)||c.cargo!=t.loaded||c.reserved!=(loaded?t.loaded:0)))invalid("Salt live cargo is not its actual current trip");
        if(&*latest==&t&&complete&&c.phase==CourierPhase::Returning&&(c.cargo||c.reserved))invalid("Delivered Salt retains cargo");
        if(returned&&*t.arrived_tick-t.dispatched_tick<2*leg(a,b)-1)invalid("Salt failed-delivery settlement precedes physical round trip");
        if(&*latest==&t&&c.phase!=CourierPhase::IdleAtWorkshop){
            const auto here=c.path[c.path_vertex];
            if(here.x<0||here.y<0||here.x>=w.width||here.y>=w.height)invalid("Supplement current cell leaves source grid");
            const auto distance=point_leg(c.phase==CourierPhase::ToWarehouse?a:b,here)+std::uint64_t(c.edge_progress);
            if(c.phase==CourierPhase::ToWarehouse){if(distance&&w.ticks-t.dispatched_tick<distance-1)invalid("Salt outward position precedes actual physical work");}
            else if(t.arrived_tick){if(w.ticks-*t.arrived_tick<distance)invalid("Salt return position precedes actual physical work");}
            else if(w.ticks-t.dispatched_tick<leg(a,b)+distance-1)invalid("Salt failed delivery return position precedes physical round trip");
        }
        if(t.settled_tick&&complete&&*t.settled_tick-*t.arrived_tick<leg(a,b))invalid("Salt source settlement precedes physical return");
        if(&*latest==&t&&(c.target!=t.target||c.last_dispatched_target!=t.target||c.last_dispatched_pottery))invalid("Salt retained cursor differs from its actual last physical trip");
        if(&*latest==&t&&(complete||returned)){
            if(t.settled_tick?(c.phase!=CourierPhase::IdleAtWorkshop||c.cargo||c.reserved):(c.phase!=CourierPhase::Returning||c.cargo||c.reserved))invalid("Salt settlement differs from actual channel phase");
        }
    }
    for(std::size_t i=0;i<s.bindings.size();++i){const auto& b=s.bindings[i];const auto& mill=by_id(w.buildings,b.mill_id);const auto& gate=by_id(w.buildings,b.gateway_id);const auto& c=by_id(w.couriers,b.courier_id);
        if((i&&!(s.bindings[i-1].mill_id<b.mill_id))||mill.kind!=Object::OriginalMill53||gate.kind!=Object::Warehouse||b.configured_tick<mill.placed_tick||b.configured_tick<gate.placed_tick||b.configured_tick>w.ticks||b.configured_sequence<=std::max(std::uint32_t(mill.id),std::uint32_t(gate.id))||b.configured_sequence>w.command_sequence||c.role!=CourierRole::SupplementCaravan||c.owner!=mill.id||c.good!=Good::Goods)invalid("Invalid paid immutable supplement binding");
    }
    for(std::size_t i=0;i<s.orders.size();++i){const auto& o=s.orders[i];const auto& mill=by_id(w.buildings,o.mill_id);const auto& gate=by_id(w.buildings,o.gateway_id);const auto& c=by_id(w.couriers,o.courier_id);
        const auto binding=std::find_if(s.bindings.begin(),s.bindings.end(),[&](const auto& b){return b.mill_id==o.mill_id&&b.gateway_id==o.gateway_id&&b.courier_id==o.courier_id;});
        if(std::uint32_t(o.id)!=i+1||std::uint32_t(o.caravan_id)!=i+1||binding==s.bindings.end()||o.resource!=SupplementResource::Spices||o.ordered_tick<binding->configured_tick||o.ordered_tick>w.ticks||o.ordered_sequence<=binding->configured_sequence||o.ordered_sequence>w.command_sequence||(i&&o.ordered_sequence<=s.orders[i-1].ordered_sequence)||
           (o.boundary_tick&&(*o.boundary_tick> w.ticks||*o.boundary_tick<=o.ordered_tick||*o.boundary_tick-o.ordered_tick<leg(mill,gate)))||
           (o.completed_tick&&(!o.boundary_tick||*o.completed_tick>w.ticks||*o.completed_tick<=*o.boundary_tick||*o.completed_tick-*o.boundary_tick<leg(mill,gate))))invalid("Invalid prepaid finite import identity or physical boundary/return event");
        for(std::size_t j=0;j<i;++j)if(s.orders[j].courier_id==o.courier_id&&(!s.orders[j].completed_tick||*s.orders[j].completed_tick>o.ordered_tick))invalid("Overlapping orders on one physical Caravan channel");
        if(!o.completed_tick){
            if(c.phase!=(o.boundary_tick?CourierPhase::Returning:CourierPhase::ToWarehouse)||c.path.empty()||c.path_vertex>=c.path.size())invalid("Live Caravan lost physical movement context");
            const auto here=c.path[c.path_vertex];
            if(here.x<0||here.y<0||here.x>=w.width||here.y>=w.height)invalid("Caravan current cell leaves source grid");
            const auto distance=point_leg(o.boundary_tick?gate:mill,here)+std::uint64_t(c.edge_progress);
            const auto since=o.boundary_tick.value_or(o.ordered_tick);
            if(w.ticks-since<distance)invalid("Caravan actual position precedes physical outward/return movement");
        }
        if(!o.completed_tick&&(c.phase!=(o.boundary_tick?CourierPhase::Returning:CourierPhase::ToWarehouse)||c.target!=gate.id||c.reserved!=2||c.cargo!=(o.boundary_tick?2:0)))invalid("Imported cargo and actual reserved return differ");
    }
    for(std::size_t i=0;i<s.recipe_commits.size();++i){const auto& d=s.recipe_commits[i];
        const auto m=std::find_if(w.food_processing->mills.begin(),w.food_processing->mills.end(),[&](const auto& m){return m.mill_id==d.mill_id;});
        if(m==w.food_processing->mills.end()||!d.sequence||d.sequence>m->started||d.tick>w.ticks||d.amounts[0]<0||d.amounts[0]>1||d.amounts[1]!=1||
           (i&&(s.recipe_commits[i-1].tick>d.tick||(s.recipe_commits[i-1].tick==d.tick&&!(s.recipe_commits[i-1].mill_id<d.mill_id)))))invalid("Invalid finite Grade5 physical debit witness");
        if(d.sequence>m->completed&&(!m->active||m->active->grade!=5||m->active->sequence!=d.sequence))invalid("Supplement debit has no completed or actual active Grade5 job");
        if(bool(d.completed_tick)!=(d.sequence<=m->completed)||(d.completed_tick&&(*d.completed_tick<d.tick||*d.completed_tick-d.tick<99||*d.completed_tick>w.ticks)))invalid("Grade5 physical debit lost its actual completed100-work receipt");
        const auto& paid_mill=by_id(w.buildings,d.mill_id);
        if(d.tick<=paid_mill.placed_tick||d.sequence-1>(d.tick-paid_mill.placed_tick-1)/20)invalid("Grade5 start lacks paid time for preceding Mill recipes");
        SupplementCounters consumed{std::uint64_t(d.amounts[0]),1},available{};
        for(std::size_t j=0;j<i;++j)if(s.recipe_commits[j].mill_id==d.mill_id){const auto& p=s.recipe_commits[j];
            if(p.sequence>=d.sequence||p.tick>=d.tick||d.tick-p.tick<100||!p.completed_tick||*p.completed_tick>=d.tick||d.sequence-p.sequence-1>(d.tick-*p.completed_tick-1)/20)invalid("Grade5 debits overlap their sole staffed Mill work channel");
            for(std::size_t k=0;k<2;++k)consumed[k]+=std::uint64_t(p.amounts[k]);
        }
        for(const auto& t:s.trips)if(t.target==d.mill_id&&t.delivered&&*t.arrived_tick<d.tick)available[0]+=std::uint64_t(t.delivered);
        for(const auto& o:s.orders)if(o.mill_id==d.mill_id&&o.completed_tick&&*o.completed_tick<d.tick)available[1]+=2;
        if(consumed[0]>available[0]||consumed[1]>available[1])invalid("Grade5 recipe borrowed a Salt/Spices physical receipt from its future");
    }
    for(const auto& m:w.food_processing->mills){
        SupplementCounters used{};std::size_t starts=0;
        for(const auto& d:s.recipe_commits)if(d.mill_id==m.mill_id){++starts;for(std::size_t k=0;k<2;++k)used[k]+=std::uint64_t(d.amounts[k]);}
        if(m.grade5.completed>supplement_recipe_commit_limit||starts!=m.grade5.completed+std::uint64_t(m.active&&m.active->grade==5)||used!=stock(s.stocks,m.mill_id).recipe_consumed)invalid("Grade5 starts and sole supplement debit history differ");
        const auto batch=[&](const FoodProcessingBatch& b){
            for(const auto& p:s.recipe_commits)if(p.mill_id==m.mill_id){
                if(p.sequence<b.sequence&&(!p.completed_tick||*p.completed_tick>=b.started_tick||b.sequence-p.sequence-1>(b.started_tick-*p.completed_tick-1)/20))invalid("Earlier Grade5 job completed after a later retained Mill batch began");
                if(p.sequence>b.sequence&&(p.tick<=b.started_tick||p.tick-b.started_tick<std::uint64_t(b.grade)*20))invalid("Later Grade5 job borrowed work time from an earlier retained Mill batch");
            }
            const auto d=std::find_if(s.recipe_commits.begin(),s.recipe_commits.end(),[&](const auto& d){return d.mill_id==m.mill_id&&d.sequence==b.sequence;});
            if(b.grade==5?(d==s.recipe_commits.end()||d->tick!=b.started_tick||d->amounts!=SupplementAmounts{b.supplements[0],b.supplements[1]}):d!=s.recipe_commits.end())invalid("Mill batch contradicts its exact atomic physical supplement debit");
        };
        const auto receipt=[&](const FoodProcessingReceipt& r){
            batch(r.batch);
            for(const auto& p:s.recipe_commits)if(p.mill_id==m.mill_id){
                if(p.sequence>r.batch.sequence&&(p.tick<=r.completed_tick||p.sequence-r.batch.sequence-1>(p.tick-r.completed_tick-1)/20))invalid("Grade5 job precedes actual earlier Mill completion");
                if(p.sequence==r.batch.sequence&&r.batch.grade==5&&p.completed_tick!=r.completed_tick)invalid("Grade5 completion receipt differs from actual Mill witness");
            }
        };
        if(m.active)batch(*m.active);if(m.last_receipt)receipt(*m.last_receipt);
        for(const auto& r:m.first_completions)if(r)receipt(*r);
        for(const auto& r:m.grade5.first_completions)if(r)receipt(*r);
    }
    for(const auto& c:w.couriers)if(c.role==CourierRole::SaltMineCourier){
        const auto t=trip(s.trips,c.id);
        if(t==s.trips.rend()&&(c.phase!=CourierPhase::IdleAtWorkshop||c.cargo||c.reserved||c.target!=c.owner||c.last_dispatched_target))invalid("Unused Salt channel retains cargo, position or dispatch history");
        if(c.phase==CourierPhase::IdleAtWorkshop&&(c.cargo||c.reserved))invalid("Idle Salt channel retains physical cargo or reservation");
    }
    for(const auto& c:w.couriers)if(c.role==CourierRole::SupplementCaravan){
        if(std::count_if(s.bindings.begin(),s.bindings.end(),[&](const auto& b){return b.courier_id==c.id;})!=1)invalid("Orphan counted Caravan channel");
        const auto active=std::count_if(s.orders.begin(),s.orders.end(),[&](const auto& o){return o.courier_id==c.id&&!o.completed_tick;});
        if(!active&&(c.phase!=CourierPhase::IdleAtWorkshop||c.cargo||c.reserved))invalid("Idle Caravan retains physical cargo");
        const auto latest=std::find_if(s.orders.rbegin(),s.orders.rend(),[&](const auto& o){return o.courier_id==c.id;});
        if(c.last_dispatched_pottery||(latest==s.orders.rend()?(c.target!=c.owner||c.last_dispatched_target.has_value()):(c.target!=latest->gateway_id||c.last_dispatched_target!=latest->gateway_id)))invalid("Caravan cursor differs from its actual paid order history");
    }
}
void World::validate_salt_spices_meals_state()const{
    if(!salt_spices_meals_enabled()){if(salt_spices_meals_)invalid("Unexpected supplement state");return;}
    const auto s=snapshot();validate_salt_spices_meals_snapshot(s);
    if(!land_trade_boundary_||!original_terrain_facts_||salt_spices_meals_->model_source!=source(*original_rules_model_)||salt_spices_meals_->source_map_sha256!=original_terrain_facts_->source_map_sha256()||land_trade_boundary_->source_map_sha256()!=salt_spices_meals_->source_map_sha256)invalid("Supplement state lost immutable model/terrain/boundary context");
    for(const auto& b:salt_spices_meals_->bindings){
        const auto& gate=building(b.gateway_id);
        if(!land_trade_boundary_->boundary_footprint(gate.cell,2,2))invalid("Supplement gateway lost common source boundary binding");
        for(const auto p:building_footprint_cells(profile_,rule_version_,gate.kind,gate.cell))if(!permissions_->building_allowed(p)||permissions_->protected_original(p)||permissions_->cell_height(p)!=permissions_->cell_height(gate.cell))invalid("Supplement gateway lost complete source-bound level geometry");
    }
    for(const auto& mine:salt_spices_meals_->mines){const auto& b=building(mine.mine_id);for(auto p:building_cells(b.id))if(!original_terrain_facts_->irrigation_boundary_allowed(p)||original_terrain_facts_->raw_terrain(p)!=0x80U||!permissions_->building_allowed(p)||permissions_->protected_original(p)||permissions_->cell_height(p)!=permissions_->cell_height(b.cell))invalid("Salt Mine restore lacks exact full raw ordinary land geometry");}
}
bool World::can_consume_supplements(BuildingId id,SupplementAmounts a)const{
    if(!salt_spices_meals_enabled()||!salt_spices_meals_)return false;
    if(a[0]<0||a[0]>1||a[1]!=1||salt_spices_meals_->recipe_commits.size()>=std::size_t(supplement_external_spices))return false;
    const auto& held=stock(salt_spices_meals_->stocks,id);
    for(std::size_t k=0;k<2;++k)if(a[k]<0||a[k]>1||held.amounts[k]<a[k]||held.recipe_consumed[k]>UINT64_MAX-std::uint64_t(a[k])||(a[k]&&(!held.first_received[k]||held.first_received[k]->tick>=ticks_)))return false;
    return true;
}
bool World::consume_supplements(BuildingId id,SupplementAmounts a){
    if(!can_consume_supplements(id,a))return false;
    const auto mill=std::find_if(food_processing_->mills.begin(),food_processing_->mills.end(),[&](const auto& m){return m.mill_id==id;});
    if(mill==food_processing_->mills.end()||mill->started==UINT64_MAX)return false;
    salt_spices_meals_->recipe_commits.push_back({id,mill->started+1,ticks_,a,{}});
    auto& held=stock(salt_spices_meals_->stocks,id);for(std::size_t k=0;k<2;++k){held.amounts[k]-=a[k];held.recipe_consumed[k]+=std::uint64_t(a[k]);}return true;
}
} // namespace openemperor::simulation
