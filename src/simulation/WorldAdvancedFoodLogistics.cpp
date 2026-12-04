#include "simulation/World.h"
#include "simulation/original/OriginalRulesModel.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <tuple>

namespace openemperor::simulation {
namespace {
[[noreturn]] void invalid(const char* why){throw std::invalid_argument(why);}
template<class Rows,class Key> decltype(auto) row(Rows& rows,BuildingId id,Key key){
    auto it=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return key(r)==id;});
    if(it==rows.end())invalid("Advanced Food logistics lost its exact paid owner");return *it;
}
const auto owner=[](const auto& r){return r.building_id;};
const auto wh=[](const auto& r){return r.warehouse_id;};
const auto shop=[](const auto& r){return r.shop_id;};
const auto body=[](const auto& r){return r.id;};
ProcessedFoodAmounts cargo(const ProcessedFoodTrip& t){ProcessedFoodAmounts a{};for(std::size_t g=0;g<a.size();++g)a[g]=t.loaded[g]-t.delivered[g]-t.returned[g];return a;}
int volume(const ProcessedFoodAmounts& a){return food_batch::volume(a);}
std::uint64_t plus(std::uint64_t a,std::uint64_t b){return b>UINT64_MAX-a?UINT64_MAX:a+b;}
std::uint64_t food_events(std::uint64_t tick){return (tick>=40?1+(tick-40)/816:0)+(tick>=397?1+(tick-397)/816:0);}
std::uint64_t food_event_tick(std::uint64_t n){const auto offset=n%2?397U:40U;return n/2>(UINT64_MAX-offset)/816?UINT64_MAX:offset+n/2*816;}
const std::optional<std::vector<Cell>>* route(const CourierState& c,BuildingId id){
    const auto it=std::lower_bound(c.dynamic_target_routes.begin(),c.dynamic_target_routes.end(),id,[](const auto& p,BuildingId key){return p.first<key;});
    return it==c.dynamic_target_routes.end()||it->first!=id?nullptr:&it->second;
}
bool house_role(CourierRole r){return r==CourierRole::OriginalFoodToHouse||r==CourierRole::OriginalMealsToHouse||r==CourierRole::OriginalWarehouseFood;}
bool policy_target(Object source,Object target,std::uint8_t mode,BuildingId id,BuildingId relay){
    if(source==Object::OriginalFoodShop66)return mode==0?original_house_kind(target):mode==1&&target==Object::Market;
    if(source!=Object::Warehouse||mode>3)return false;
    if(mode==3)return target==Object::Warehouse&&id==relay;
    if(mode==2)return original_house_kind(target);
    if(mode==1)return target==Object::Market;
    return original_house_kind(target)||target==Object::Market||target==Object::OriginalMill53||target==Object::OriginalFoodShop66;
}
}
Command set_warehouse_food_route(BuildingId id,WarehouseFoodRouteMode mode,BuildingId target){Command c{CommandType::SetWarehouseFoodRoute};c.building_id=id;c.food_route_mode=std::uint8_t(mode);c.food_route_target=target;return c;}
Command set_shop_meal_route(BuildingId id,ShopMealRouteMode mode){Command c{CommandType::SetShopMealRoute};c.building_id=id;c.food_route_mode=std::uint8_t(mode);return c;}
World World::create_advanced_food_logistics(std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,std::shared_ptr<const OriginalTerrainFacts> t,std::shared_ptr<const LandTradeBoundaryFacts> b){
    if(!p||!m||!t||!b)invalid("Rule41 requires prepared source model, terrain and boundary context");
    auto w=create_irrigation_generation(kAdvancedFoodLogisticsRuleVersion,std::move(p),std::move(m),std::move(t),std::move(b));
    w.validate_food_processing_model();w.initialize_fishing_sites();w.initialize_hunting_habitats();w.validate_fishing_context();w.validate_hunting_context();return w;
}
World World::restore_advanced_food_logistics(const WorldSnapshot& s,std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,std::shared_ptr<const OriginalTerrainFacts> t,std::shared_ptr<const LandTradeBoundaryFacts> b){
    if(s.profile!=RulesProfile::CityV16||s.rule_version!=kAdvancedFoodLogisticsRuleVersion||!p||!m||!t||!b)invalid("Advanced Food restore requires exact Rule41 and source context");
    validate_advanced_food_logistics_snapshot(s);
    auto w=restore_irrigation_generation(kAdvancedFoodLogisticsRuleVersion,s,std::move(p),std::move(m),std::move(t),std::move(b));
    w.validate_salt_spices_meals_state();w.validate_food_processing_model();w.validate_fishing_context();w.validate_hunting_context();w.validate_advanced_food_logistics_state();return w;
}
CommandResult World::validate_food_routing_command(Command c)const{
    const auto no=[&](const char* why){return CommandResult{false,false,why,command_sequence_,ticks_};};
    if(!advanced_food_logistics_enabled()||!advanced_food_logistics_)return no("Food routing requires explicit Rule41");
    if(command_sequence_==UINT64_MAX)return no("Food routing command counter exhausted");
    const auto b=std::find_if(buildings_.begin(),buildings_.end(),[&](const auto& b){return b.id==c.building_id;});
    if(b==buildings_.end()||!b->placed||agriculture_draining(b->id))return no("Routing requires a live paid owner outside Drain");
    if(c.type==CommandType::SetShopMealRoute){
        if(b->kind!=Object::OriginalFoodShop66||c.food_route_mode>1||c.food_route_target!=BuildingId{})return no("Shop routing requires DirectHouse or its bound ParentMarket");
        const auto& r=row(advanced_food_logistics_->shops,b->id,shop);
        return {true,r.route!=ShopMealRouteMode(c.food_route_mode),"FoodShop future-trip routing",command_sequence_,ticks_};
    }
    if(c.type!=CommandType::SetWarehouseFoodRoute||b->kind!=Object::Warehouse||c.food_route_mode>3)return no("Warehouse routing requires its bounded authored mode");
    if(c.food_route_mode!=3&&c.food_route_target!=BuildingId{})return no("Only Relay routing may bind another Warehouse");
    if(c.food_route_mode==3){
        auto target=c.food_route_target;
        const auto to=std::find_if(buildings_.begin(),buildings_.end(),[&](const auto& b){return b.id==target;});
        if(to==buildings_.end()||!to->placed||agriculture_draining(target)||to->kind!=Object::Warehouse||target==b->id)return no("Relay requires another live paid Warehouse");
        for(std::size_t n=0;n<advanced_food_logistics_->warehouses.size();++n){
            if(target==b->id)return no("Warehouse relay cycle refused; choose an acyclic route");
            const auto& next=row(advanced_food_logistics_->warehouses,target,wh);
            if(next.route!=WarehouseFoodRouteMode::Relay)break;
            target=next.relay_target;
        }
        if(target==b->id)return no("Warehouse relay cycle refused; choose an acyclic route");
    }
    const auto& r=row(advanced_food_logistics_->warehouses,b->id,wh);
    return {true,r.route!=WarehouseFoodRouteMode(c.food_route_mode)||r.relay_target!=c.food_route_target,"Warehouse future-trip routing",command_sequence_,ticks_};
}
CommandResult World::execute_food_routing_command(Command c){
    auto result=validate_food_routing_command(c);if(!result.accepted||!result.changed)return result;
    if(c.type==CommandType::SetWarehouseFoodRoute){auto& r=row(advanced_food_logistics_->warehouses,c.building_id,wh);r.route=WarehouseFoodRouteMode(c.food_route_mode);r.relay_target=c.food_route_target;r.configured_tick=ticks_;r.command_sequence=command_sequence_+1;}
    else{auto& r=row(advanced_food_logistics_->shops,c.building_id,shop);r.route=ShopMealRouteMode(c.food_route_mode);r.configured_tick=ticks_;r.command_sequence=command_sequence_+1;}
    performance::increment(performance::Counter::WorldExecutes);result.sequence=++command_sequence_;return result;
}
ProcessedFoodAmounts World::advanced_food_load(const CourierState& c,BuildingId target)const{
    ProcessedFoodAmounts empty{};if(!processed_food_||!advanced_food_logistics_)return empty;
    const auto& to=building(target);auto available=row(processed_food_->stocks,c.owner,owner).amounts;
    const auto& held=row(processed_food_->stocks,target,owner).amounts;
    ProcessedFoodAmounts incoming{},returning{};
    for(const auto& t:processed_food_->trips){const auto carried=cargo(t);for(std::size_t g=0;g<carried.size();++g){if(t.target==target&&t.phase==OriginalGoodsTransferPhase::Loaded)incoming[g]+=carried[g];if(t.source==target)returning[g]+=carried[g];}}
    for(std::size_t g=0;g<available.size();++g){
        const bool meal=g>=processed_food_first_meal;
        if(c.role==CourierRole::OriginalFoodToMarket||to.kind==Object::OriginalMill53||(to.kind==Object::Market&&c.role==CourierRole::OriginalWarehouseFood)) {if(meal)available[g]=0;}
        if(c.role==CourierRole::OriginalMealsToShop||c.role==CourierRole::OriginalMealsToHouse||to.kind==Object::OriginalFoodShop66){if(!meal)available[g]=0;}
        if(to.kind==Object::OriginalMill53)available[g]=std::min(available[g],std::max(0,2-held[g]-incoming[g]));
        if(to.kind==Object::Warehouse)available[g]=std::min(available[g],std::max(0,food_warehouse_kind_intake-held[g]-incoming[g]-returning[g]));
    }
    const auto space=std::min(4,original_food_headroom(target));if(space<=0)return empty;
    if(!original_house_kind(to.kind))return food_batch::mixed_portions(available,std::uint64_t(std::min(space,volume(available))));
    const auto& h=row(original_economy_->houses,target,owner).house;
    if(h.occupants<=0)return empty;
    int raw=0;for(std::size_t g=0;g<processed_food_first_meal;++g)raw+=held[g]+incoming[g];
    const auto raw_room=std::max(0,4-raw);
    const auto required=std::max<int>(h.food_quality,original_rules_model_->house_rules().value(original::house_row(h.type),original::HouseField::FoodQuality));
    if(required<0||required>100)return empty;
    auto historical=food_batch::mixed_portions(available,std::uint64_t(std::min(space,volume(available))));
    int raw_selected=0;for(std::size_t g=0;g<processed_food_first_meal;++g)raw_selected+=historical[g];
    if(volume(historical)&&raw_selected<=raw_room&&agriculture_batch_quality(historical).value>=required)return historical;
    auto rest=available;ProcessedFoodAmounts selected{},best{};int raw_count=0;
    constexpr std::array<int,12> scores{20,80,60,70,90,75,85,20,40,60,80,100};
    for(int n=0;n<space;++n){std::optional<std::size_t> chosen;
        for(std::size_t g=0;g<rest.size();++g)if(rest[g]&&(g>=processed_food_first_meal||raw_count<raw_room)&&(!chosen||scores[g]>scores[*chosen]))chosen=g;
        if(!chosen)break;--rest[*chosen];++selected[*chosen];if(*chosen<processed_food_first_meal)++raw_count;
        if(agriculture_batch_quality(selected).value<required)break;best=selected;
    }
    return best;
}
CourierDispatchDecision World::advanced_food_dispatch_status(const CourierState& c)const{
    if(!processed_food_||!advanced_food_logistics_)return {CourierDispatchStatus::Disabled,{}};
    const auto& source=building(c.owner);const auto& physical=row(processed_food_->stocks,c.owner,owner).amounts;
    bool stock=false;for(std::size_t g=0;g<physical.size();++g)if(physical[g]&&((c.role!=CourierRole::OriginalMealsToHouse&&c.role!=CourierRole::OriginalMealsToShop)||g>=processed_food_first_meal))stock=true;
    if(!stock)return {CourierDispatchStatus::NoStock,{}};
    std::uint8_t mode=0;BuildingId relay{},parent{};
    if(c.role==CourierRole::OriginalWarehouseFood){const auto& r=row(advanced_food_logistics_->warehouses,c.owner,wh);mode=std::uint8_t(r.route);relay=r.relay_target;}
    if(c.role==CourierRole::OriginalMealsToHouse){mode=std::uint8_t(row(advanced_food_logistics_->shops,c.owner,shop).route);parent=row(food_processing_->shops,c.owner,shop).market_id;}
    const auto dispatch_tick=tick_staffing_active_?ticks_:plus(ticks_,1);const auto through=tick_staffing_active_?ticks_-1:ticks_;
    const auto edge=std::uint64_t(active_rules().courier_edge_ticks);
    std::array<const BuildingState*,Rules::city_v15_building_limit> targets{};std::size_t count=0,start=0;
    for(const auto& b:buildings_)if(b.id!=source.id&&courier_can_target(c.role,b,profile_,rule_version_)){
        if(count==targets.size())invalid("Advanced Food receiver catalog exceeded unchanged body bound");targets[count++]=&b;
    }
    for(std::size_t i=0;i<count;++i)if(c.last_dispatched_target==targets[i]->id)start=(i+1)%count;
    struct Choice{BuildingId target{};std::uint64_t deadline=0;std::size_t turn=0,distance=0;};std::optional<Choice> best;
    bool eligible=false,room=false,road=false,quality=false;
    for(std::size_t turn=0;turn<count;++turn){const auto& b=*targets[(start+turn)%count];
        if(!b.placed||agriculture_draining(b.id)||!b.operating_enabled||building_on_fire(b.id)||(b.kind==Object::Warehouse&&!building_staffed_for_tick(b.id)))continue;
        if(c.role==CourierRole::OriginalWarehouseFood&&!policy_target(source.kind,b.kind,mode,b.id,relay))continue;
        if(c.role==CourierRole::OriginalMealsToHouse&&(!policy_target(source.kind,b.kind,mode,b.id,{})||(b.kind==Object::Market&&b.id!=parent)))continue;
        const bool is_house=original_house_kind(b.kind);
        if(is_house&&row(original_economy_->houses,b.id,owner).house.occupants<=0)continue;
        eligible=true;if(original_food_headroom(b.id)<=0)continue;room=true;
        const auto load=advanced_food_load(c,b.id);if(!volume(load)){if(is_house)quality=true;continue;}
        const auto* prepared=route(c,b.id);if(!prepared||!*prepared||(**prepared).size()<2){road=true;continue;}
        const auto distance=(**prepared).size()-1;
        if(!edge||distance>UINT64_MAX/edge/2){road=true;continue;}
        const auto arrival=plus(dispatch_tick,std::uint64_t(distance)*edge-1),next_departure=plus(dispatch_tick,std::uint64_t(distance)*edge*2);
        auto deadline=food_event_tick(plus(food_events(through),2));
        if(is_house){const int held=original_food_stock(b.id);if(held>4)continue;
            int covered=held;deadline=food_event_tick(plus(food_events(through),held?std::uint64_t(held-1):0));
            struct Input{std::uint64_t eta;int amount;CourierId id;};std::array<Input,8> inputs{};std::size_t n=0;
            for(const auto& t:processed_food_->trips){if(t.target!=b.id||t.transfer.courier_id==c.id||t.phase!=OriginalGoodsTransferPhase::Loaded)continue;
                auto actor=std::find_if(couriers_.begin(),couriers_.end(),[&](const auto& a){return a.id==t.transfer.courier_id;});
                if(actor==couriers_.end()||!house_role(actor->role)||!actor->enabled||actor->phase!=CourierPhase::ToWarehouse||actor->route_pending||actor->target!=b.id||actor->path_vertex+1>=actor->path.size()||actor->edge_progress<0||std::uint64_t(actor->edge_progress)>=edge)continue;
                const auto edges=actor->path.size()-1-actor->path_vertex;if(edges>UINT64_MAX/edge)continue;
                if(n==inputs.size())invalid("House input exceeds existing four Market/two Shop/two Warehouse channels");
                inputs[n++]={plus(dispatch_tick,std::uint64_t(edges)*edge-std::uint64_t(actor->edge_progress)-1),volume(cargo(t)),actor->id};
            }
            std::sort(inputs.begin(),inputs.begin()+n,[](const auto& a,const auto& b){return std::pair{a.eta,a.id}<std::pair{b.eta,b.id};});
            for(std::size_t i=0;i<n;++i)if(inputs[i].eta<=deadline){covered+=inputs[i].amount;deadline=food_event_tick(plus(food_events(through),std::uint64_t(covered-1)));}
            // Existing commitments coalesce only while actual physical ETAs can
            // cover this actor's full real outward/return opportunity.
            if(covered>held&&deadline>=next_departure)continue;
            (void)arrival;
        }
        const Choice candidate{b.id,deadline,turn,distance};
        if(!best||std::tie(candidate.deadline,candidate.turn,candidate.distance)<std::tie(best->deadline,best->turn,best->distance))best=candidate;
    }
    if(best)return {CourierDispatchStatus::Ready,best->target};
    return {road?CourierDispatchStatus::NoRoad:quality?CourierDispatchStatus::NoQualifiedFood:!eligible?CourierDispatchStatus::NoTarget:!room?CourierDispatchStatus::TargetFull:CourierDispatchStatus::NoTarget,{}};
}
void World::prepare_food_routing_dispatch(AdvancedFoodLogisticsState& s,const CourierState& c,const ProcessedFoodTrip& t)const{
    if(c.role!=CourierRole::OriginalWarehouseFood&&c.role!=CourierRole::OriginalMealsToHouse)return;
    FoodRoutingDispatchWitness w;w.transfer=t.transfer;w.source=t.source;w.target=t.target;w.dispatch_tick=ticks_;
    if(c.role==CourierRole::OriginalWarehouseFood){const auto& r=row(s.warehouses,c.owner,wh);w.route=std::uint8_t(r.route);w.relay_target=r.relay_target;w.configured_tick=r.configured_tick;w.command_sequence=r.command_sequence;}
    else{const auto& r=row(s.shops,c.owner,shop);w.route=std::uint8_t(r.route);w.configured_tick=r.configured_tick;w.command_sequence=r.command_sequence;}
    auto it=std::lower_bound(s.dispatches.begin(),s.dispatches.end(),c.id,[](const auto& a,CourierId id){return a.transfer.courier_id<id;});
    if(it!=s.dispatches.end()&&it->transfer.courier_id==c.id)*it=w;else s.dispatches.insert(it,w);
}
AdvancedFoodLogisticsStatus World::advanced_food_logistics_status(BuildingId id)const{
    AdvancedFoodLogisticsStatus r;r.building_id=id;if(!advanced_food_logistics_||!processed_food_){r.blocker="Rule41 required";return r;}
    const auto at=std::find_if(processed_food_->stocks.begin(),processed_food_->stocks.end(),[&](const auto& s){return s.building_id==id;});
    if(at==processed_food_->stocks.end()){r.blocker="No Food account";return r;}
    const auto& b=building(id);r.amounts=at->amounts;r.consumed=at->consumed;r.capacity=b.kind==Object::Warehouse?32:original_house_kind(b.kind)?8:16;
    for(const auto& t:processed_food_->trips){auto a=cargo(t);for(std::size_t g=0;g<a.size();++g){if(t.target==id&&t.phase==OriginalGoodsTransferPhase::Loaded)r.incoming_amounts[g]+=a[g];if(t.source==id)r.return_amounts[g]+=a[g];}}
    r.incoming=volume(r.incoming_amounts);r.return_reserved=volume(r.return_amounts);
    if(b.kind==Object::Warehouse){const auto& p=row(advanced_food_logistics_->warehouses,id,wh);r.policy_owner=true;r.warehouse_route=p.route;if(p.route==WarehouseFoodRouteMode::Relay)r.relay_target=p.relay_target;constexpr const char* names[]{"Automatic","Markets","Houses","Warehouse relay"};r.route_name=names[std::size_t(p.route)];}
    else if(b.kind==Object::OriginalFoodShop66){r.policy_owner=true;r.shop_route=row(advanced_food_logistics_->shops,id,shop).route;r.route_name=r.shop_route==ShopMealRouteMode::DirectHouse?"Direct Houses":"Parent Market";}
    if(original_house_kind(b.kind)){const auto& h=row(original_economy_->houses,id,owner).house;r.quality_current=h.food_quality;r.quality_required=original_rules_model_->house_rules().value(original::house_row(h.type),original::HouseField::FoodQuality);}
    if(!b.placed)r.blocker="Retired paid owner";else if(agriculture_draining(id))r.blocker="Drain: settle existing physical transfers";else if(!b.operating_enabled)r.blocker="Operation paused";else if(building_on_fire(id))r.blocker="On fire";else if(!original_house_kind(b.kind)&&!building_staffed_for_tick(id))r.blocker="Full source staffing required";
    else{for(const auto& c:couriers_)if(c.owner==id&&(c.role==CourierRole::OriginalWarehouseFood||c.role==CourierRole::OriginalMealsToHouse||c.role==CourierRole::OriginalFoodToHouse)){
        if(c.phase!=CourierPhase::IdleAtWorkshop){r.blocker=c.route_pending?"Physical cargo waiting for road repair":"Physical delivery or reserved return";break;}
        const auto d=courier_dispatch_status(c.id);r.blocker=d.status==CourierDispatchStatus::Ready?"Qualified physical destination":d.status==CourierDispatchStatus::NoQualifiedFood?"Missing qualified Food":d.status==CourierDispatchStatus::NoRoad?"No legal prepared route":d.status==CourierDispatchStatus::TargetFull?"Destination capacity reserved":d.status==CourierDispatchStatus::NoStock?"No physical stock":"No current eligible demand";break;}}
    return r;
}
void World::validate_advanced_food_logistics_snapshot(const WorldSnapshot& w){
    if(!simulation::advanced_food_logistics_enabled(w.profile,w.rule_version)){if(w.advanced_food_logistics)invalid("Historical generations reject Rule41 routing authority");return;}
    if(!w.advanced_food_logistics||!w.food_warehouses||!w.food_processing||!w.processed_food||!w.original_economy)invalid("Rule41 requires routing and inherited sole Food authority");
    const auto& s=*w.advanced_food_logistics;
    if(w.width<=0||w.height<=0||w.width>512||w.height>512||w.buildings.size()>82)invalid("Advanced Food snapshot requires bounded complete paid geometry");
    for(const auto& b:w.buildings){
        if(b.cell.x<0||b.cell.y<0||b.cell.x>=w.width||b.cell.y>=w.height)invalid("Food route geometry lies outside the source map");
        const auto footprint=building_footprint(w.profile,w.rule_version,b.kind);
        if(footprint.width>w.width-b.cell.x||footprint.height>w.height-b.cell.y)invalid("Food route geometry lacks a complete paid footprint");
    }
    if(s.warehouses.size()!=w.food_warehouses->warehouses.size()||s.shops.size()!=w.food_processing->shops.size()||s.markets.size()!=w.food_warehouses->markets.size()||s.warehouses.size()>2||s.shops.size()>2||s.markets.size()>4||s.dispatches.size()>4)invalid("Advanced Food metadata exceeded unchanged paid owner/channel bounds");
    const auto* retirement=w.agriculture_reconfiguration?&*w.agriculture_reconfiguration:nullptr;
    const auto clock=[&](BuildingId id,std::uint64_t tick,std::uint64_t sequence){
        const auto& b=row(w.buildings,id,body);const auto* drain=agriculture_reconfiguration_entry(retirement,id);
        if(tick>agriculture_retirement_tick(retirement,id,w.ticks)||sequence>w.command_sequence||(sequence&&tick<b.placed_tick)||(!sequence&&tick)||
           (sequence&&drain&&(tick>drain->started_tick||(tick==drain->started_tick&&sequence>drain->started_sequence))))
            invalid("Food route configuration lost its paid pre-Drain command epoch");
    };
    for(std::size_t i=0;i<s.warehouses.size();++i){const auto& r=s.warehouses[i];const auto& b=row(w.buildings,r.warehouse_id,body);clock(b.id,r.configured_tick,r.command_sequence);
        if(b.kind!=Object::Warehouse||(i&&!(s.warehouses[i-1].warehouse_id<b.id))||std::uint8_t(r.route)>3||(r.route!=WarehouseFoodRouteMode::Relay&&r.relay_target!=BuildingId{})||(!r.command_sequence&&(r.route!=WarehouseFoodRouteMode::Automatic||r.relay_target!=BuildingId{})))invalid("Warehouse routing requires canonical paid identities and a valid explicit mode");
        if(r.route==WarehouseFoodRouteMode::Relay){clock(r.relay_target,r.configured_tick,r.command_sequence);auto target=r.relay_target;for(std::size_t n=0;n<=s.warehouses.size();++n){if(target==b.id)invalid("Warehouse relay cycle is forbidden");const auto& next=row(s.warehouses,target,wh);if(row(w.buildings,target,body).kind!=Object::Warehouse)invalid("Relay requires its real paid Warehouse");if(next.route!=WarehouseFoodRouteMode::Relay)break;if(n==s.warehouses.size())invalid("Unbounded relay chain");target=next.relay_target;}}
    }
    for(std::size_t i=0;i<s.shops.size();++i){const auto& r=s.shops[i];const auto& b=row(w.buildings,r.shop_id,body);clock(b.id,r.configured_tick,r.command_sequence);if(b.kind!=Object::OriginalFoodShop66||(i&&!(s.shops[i-1].shop_id<b.id))||std::uint8_t(r.route)>1||(!r.command_sequence&&r.route!=ShopMealRouteMode::DirectHouse))invalid("Shop routing requires canonical paid identity and its bounded mode");}
    for(std::size_t i=0;i<s.markets.size();++i){const auto& r=s.markets[i];const auto& b=row(w.buildings,r.market_id,body);if(b.kind!=Object::Market||(i&&!(s.markets[i-1].market_id<b.id)))invalid("Market meal provenance requires every canonical paid Market");const auto& stock=row(w.processed_food->stocks,b.id,owner);for(std::size_t g=0;g<5;++g)if(bool(stock.received[7+g])!=r.first_meals[g].has_value())invalid("Market meal reception requires its immutable first actual Shop arrival");}
    std::size_t policies=0;
    for(const auto& t:w.processed_food->trips){const auto& b=row(w.buildings,t.source,body);if(b.kind!=Object::Warehouse&&b.kind!=Object::OriginalFoodShop66)continue;++policies;
        auto it=std::find_if(s.dispatches.begin(),s.dispatches.end(),[&](const auto& d){return d.transfer==t.transfer;});if(it==s.dispatches.end())invalid("Policy-directed Food trip requires its actual dispatch-policy witness");const auto& d=*it;
        if(d.source!=t.source||d.target!=t.target||!d.dispatch_tick||d.dispatch_tick>w.ticks||d.dispatch_tick<=b.placed_tick||d.configured_tick>d.dispatch_tick||d.command_sequence>w.command_sequence||(!d.command_sequence&&d.configured_tick)||!policy_target(b.kind,row(w.buildings,d.target,body).kind,d.route,d.target,d.relay_target))invalid("Food dispatch policy, target or actual paid chronology is invalid");
        const auto c=std::find_if(w.couriers.begin(),w.couriers.end(),[&](const auto& c){return c.id==d.transfer.courier_id;});
        if(c==w.couriers.end()||c->owner!=b.id||c->role!=(b.kind==Object::Warehouse?CourierRole::OriginalWarehouseFood:CourierRole::OriginalMealsToHouse))invalid("Food policy witness lost its counted source channel");
        for(std::size_t g=0;g<t.loaded.size();++g)if(t.loaded[g]>0){
            const FoodProcessingArrival* first=nullptr;
            if(b.kind==Object::Warehouse){const auto& input=row(w.food_warehouses->warehouses,b.id,wh).first_received[g];if(input)first=&*input;}
            else{
                if(g<processed_food_first_meal)invalid("Shop dispatch cannot acquire raw Food identity");
                const auto& record=row(w.food_processing->shops,b.id,shop);
                const auto& input=g==11?record.first_grade5:record.first_meals[g-processed_food_first_meal];if(input)first=&*input;
            }
            if(!first||d.dispatch_tick<=first->tick)invalid("Food dispatch predates its actual typed source input");
        }
        const auto& target=row(w.buildings,d.target,body);
        const auto source_horizon=agriculture_retirement_tick(retirement,b.id,w.ticks);
        const auto* target_drain=agriculture_reconfiguration_entry(retirement,target.id);
        const auto target_horizon=target_drain?std::min(target_drain->started_tick,agriculture_retirement_tick(retirement,target.id,w.ticks)):
            agriculture_retirement_tick(retirement,target.id,w.ticks);
        if(d.dispatch_tick<=target.placed_tick||d.dispatch_tick>target_horizon)invalid("Food dispatch predates its paid target or follows target Drain");
        clock(b.id,d.configured_tick,d.command_sequence);
        if(b.kind==Object::Warehouse&&d.route==std::uint8_t(WarehouseFoodRouteMode::Relay))clock(d.relay_target,d.configured_tick,d.command_sequence);
        if((!d.command_sequence&&(d.route||d.relay_target!=BuildingId{}||d.configured_tick))||
           (d.command_sequence&&d.configured_tick<b.placed_tick)||d.dispatch_tick>source_horizon||d.accepted_tick>target_horizon||d.returned_tick>source_horizon||
           (b.kind==Object::OriginalFoodShop66&&d.relay_target!=BuildingId{})||
           (b.kind==Object::Warehouse&&d.route!=std::uint8_t(WarehouseFoodRouteMode::Relay)&&d.relay_target!=BuildingId{}))invalid("Food dispatch borrowed unconfigured policy or closed-owner time");
        const auto gap=footprint_distance(b.cell,building_footprint(w.profile,w.rule_version,b.kind),target.cell,building_footprint(w.profile,w.rule_version,target.kind));
        const auto travel=std::uint64_t(std::max(2,gap))*5;
        if((d.accepted_tick&&(d.accepted_tick>w.ticks||d.accepted_tick<d.dispatch_tick||d.accepted_tick-d.dispatch_tick<travel-1))||
           (d.returned_tick&&(d.returned_tick>w.ticks||d.returned_tick<d.dispatch_tick||
             (d.accepted_tick&&(d.returned_tick<d.accepted_tick||d.returned_tick-d.accepted_tick<travel)))))invalid("Food acceptance/return predates its real physical trip");
        if(c->phase!=CourierPhase::IdleAtWorkshop){
            if(c->path.empty()||c->path_vertex>=c->path.size()||c->edge_progress<0||c->edge_progress>=5||
               (c->edge_progress&&c->path_vertex+1>=c->path.size()))invalid("Food clock witness lacks a complete current/begun movement cell");
            const auto here=c->path[c->path_vertex];
            if(here.x<0||here.y<0||here.x>=w.width||here.y>=w.height)invalid("Food current cell leaves source geometry");
            const auto point_work=[&](const auto& origin){
                return std::uint64_t(footprint_distance(origin.cell,building_footprint(w.profile,w.rule_version,origin.kind),here,{1,1}))*5+
                    std::uint64_t(c->edge_progress);
            };
            if(c->phase==CourierPhase::Returning&&d.accepted_tick){
                if(w.ticks-d.accepted_tick<point_work(target))invalid("Food return position predates actual accepted-arrival work");
            }else{
                const auto work=point_work(b);
                if(work&&w.ticks-d.dispatch_tick<work-1)invalid("Food current/begun position predates actual dispatch work");
            }
        }
        if((t.phase==OriginalGoodsTransferPhase::Completed)!=bool(d.accepted_tick)||
           ((t.phase==OriginalGoodsTransferPhase::Loaded||t.phase==OriginalGoodsTransferPhase::Returning)&&(d.accepted_tick||d.returned_tick))||
           (t.phase==OriginalGoodsTransferPhase::Returned&&!d.returned_tick)||
           (c->phase==CourierPhase::IdleAtWorkshop&&!d.returned_tick)||
           (c->phase!=CourierPhase::IdleAtWorkshop&&d.returned_tick))invalid("Food terminal phase contradicts actual acceptance/return epochs");
        if(b.kind==Object::Warehouse){const auto& r=row(s.warehouses,b.id,wh);if(d.command_sequence>r.command_sequence||(d.command_sequence<r.command_sequence&&r.configured_tick<d.dispatch_tick)||(d.command_sequence==r.command_sequence&&(d.route!=std::uint8_t(r.route)||d.relay_target!=r.relay_target||d.configured_tick!=r.configured_tick)))invalid("Warehouse dispatch cannot borrow a future or different route configuration");}
        else{const auto& r=row(s.shops,b.id,shop);if(d.command_sequence>r.command_sequence||(d.command_sequence<r.command_sequence&&r.configured_tick<d.dispatch_tick)||(d.command_sequence==r.command_sequence&&(d.route!=std::uint8_t(r.route)||d.configured_tick!=r.configured_tick)))invalid("Shop dispatch cannot borrow a future or different route configuration");if(d.route==1&&row(w.food_processing->shops,b.id,shop).market_id!=d.target)invalid("Shop meal relay requires its immutable parent Market");}
    }
    // Market channels already retain their sole cargo in ProcessedFoodTrip.
    // First typed input + current/begun movement supplies a conservative live
    // causal lower bound without adding another clock, cargo or receipt ledger.
    for(const auto& t:w.processed_food->trips){
        const auto& source=row(w.buildings,t.source,body);
        if(source.kind!=Object::Market||(t.phase!=OriginalGoodsTransferPhase::Loaded&&t.phase!=OriginalGoodsTransferPhase::Returning))continue;
        const auto actor=std::find_if(w.couriers.begin(),w.couriers.end(),[&](const auto& c){return c.id==t.transfer.courier_id;});
        if(actor==w.couriers.end()||actor->owner!=source.id||actor->role!=CourierRole::OriginalFoodToHouse||actor->path.empty()||
           actor->path_vertex>=actor->path.size()||actor->edge_progress<0||actor->edge_progress>=5||
           (actor->edge_progress&&actor->path_vertex+1>=actor->path.size()))invalid("Market Food input clock lacks its actual complete movement path");
        const auto here=actor->path[actor->path_vertex];
        if(here.x<0||here.y<0||here.x>=w.width||here.y>=w.height)invalid("Market Food current cell leaves source geometry");
        const auto work=std::uint64_t(footprint_distance(source.cell,building_footprint(w.profile,w.rule_version,source.kind),here,{1,1}))*5+
            std::uint64_t(actor->edge_progress);
        for(std::size_t g=0;g<t.loaded.size();++g)if(t.loaded[g]>0){
            const auto& first=g<processed_food_first_meal?row(w.food_warehouses->markets,source.id,[](const auto& r){return r.market_id;}).first_received[g]:
                row(s.markets,source.id,[](const auto& r){return r.market_id;}).first_meals[g-processed_food_first_meal];
            if(!first||first->tick>=w.ticks||w.ticks-first->tick<work)invalid("Market Food position predates its actual typed input work");
        }
    }
    if(policies!=s.dispatches.size())invalid("Duplicate or orphan Food dispatch-policy witness");
    for(std::size_t i=1;i<s.dispatches.size();++i)if(!(s.dispatches[i-1].transfer.courier_id<s.dispatches[i].transfer.courier_id))invalid("Food policy dispatch witnesses must be canonical and unique");
}
void World::validate_advanced_food_logistics_state()const{if(advanced_food_logistics_enabled()||advanced_food_logistics_)validate_advanced_food_logistics_snapshot(snapshot());}
} // namespace openemperor::simulation
