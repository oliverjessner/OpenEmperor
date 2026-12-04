#include "simulation/World.h"
#include "simulation/FoodShopPlacementGeometry.h"
#include "simulation/original/OriginalRulesModel.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace openemperor::simulation {
namespace {
[[noreturn]] void invalid(const char* reason){throw std::invalid_argument(reason);}
void add(std::uint64_t& value,std::uint64_t n){if(n>UINT64_MAX-value)invalid("Food processing history overflow");value+=n;}
template<class Rows,class Key> decltype(auto) find(Rows& rows,BuildingId id,Key key){
    auto at=std::lower_bound(rows.begin(),rows.end(),id,[&](const auto& row,BuildingId target){return key(row)<target;});
    if(at==rows.end()||key(*at)!=id)invalid("Food processing lost its exact paid owner");return *at;
}
const auto body_key=[](const auto& b){return b.id;};
const auto stock_key=[](const auto& b){return b.building_id;};
std::size_t grade5_variant(const FoodProcessingBatch& batch){
    unsigned bases=0;for(auto n:batch.ingredients){if(n>1)invalid("Grade5 requires distinct raw ingredients");bases+=n;}
    if(batch.grade==5&&bases==4&&batch.supplements==std::array<std::uint8_t,2>{0,1})return 0;
    if(batch.grade==5&&bases==3&&batch.supplements==std::array<std::uint8_t,2>{1,1})return 1;
    invalid("Grade5 requires four bases plus Spices or three bases plus Salt and Spices");
}
const std::optional<FoodProcessingArrival>& shop_grade_arrival(const FoodProcessingShop& shop,std::size_t grade){
    return grade<4 ? shop.first_meals[grade]:shop.first_grade5;
}
const std::optional<FoodProcessingArrival>& house_grade_arrival(const MealHouseHistory& house,std::size_t grade){
    return grade<4 ? house.first_by_grade[grade]:house.first_grade5;
}
template<class Buildings,class Building>
bool shop_closed_before(const Buildings& buildings,BuildingId previous,const Building& next,const AgricultureReconfigurationState* reconfiguration){
    const auto& old=find(buildings,previous,body_key);
    const auto* closed=agriculture_reconfiguration_entry(reconfiguration,previous);
    const auto* later=agriculture_reconfiguration_entry(reconfiguration,next.id);
    return !old.placed&&old.id<next.id&&closed&&closed->removed_tick&&closed->removed_sequence&&
        *closed->removed_tick<=next.placed_tick&&(!later||*closed->removed_sequence<later->started_sequence);
}
std::optional<std::uint64_t> next_food_event(std::uint64_t tick){
    std::optional<std::uint64_t> result;
    for(const std::uint64_t offset:{40,397}){
        std::uint64_t candidate=offset;
        if(tick>offset){const auto delta=tick-offset;const auto periods=delta/816+static_cast<unsigned>(delta%816!=0);
            if(periods>(UINT64_MAX-offset)/816)continue;candidate=offset+periods*816;}
        if(!result||candidate<*result)result=candidate;
    }
    return result;
}
std::uint64_t food_events(std::uint64_t tick){return (tick>=40 ? 1+(tick-40)/816:0)+(tick>=397 ? 1+(tick-397)/816:0);}
template<class Buildings>
std::uint64_t arrival_travel(const Buildings& buildings,BuildingId source,BuildingId target){
    const auto& from=find(buildings,source,body_key);const auto& to=find(buildings,target,body_key);
    const auto gap=footprint_distance(from.cell,building_footprint(RulesProfile::CityV16,kFoodProcessingRuleVersion,from.kind),
        to.cell,building_footprint(RulesProfile::CityV16,kFoodProcessingRuleVersion,to.kind));
    return static_cast<std::uint64_t>(std::max(2,gap))*5;
}
template<class Buildings>
void validate_arrival(const FoodProcessingArrival& arrival,const ProcessedFoodState& food,const Buildings& buildings,BuildingId target,std::size_t slot,std::uint64_t tick,const AgricultureReconfigurationState* reconfiguration){
    const auto& owner=find(buildings,target,body_key);const auto& source=find(buildings,arrival.source,body_key);
    const auto& stock=find(food.stocks,target,stock_key);
    const auto trip=std::find_if(food.trips.begin(),food.trips.end(),[&](const auto& t){return t.transfer.courier_id==arrival.transfer.courier_id;});
    if(!arrival.tick||arrival.tick>tick||arrival.tick>agriculture_retirement_tick(reconfiguration,target,tick)||
       arrival.tick>agriculture_retirement_tick(reconfiguration,source.id,tick)||arrival.tick<=owner.placed_tick||arrival.tick<=source.placed_tick||arrival.amount<1||arrival.amount>4||
       !arrival.transfer.sequence||arrival.transfer.sequence>arrival.tick-source.placed_tick||
       static_cast<std::uint64_t>(arrival.amount)>stock.received[slot]||trip==food.trips.end()||trip->source!=arrival.source||
       arrival.transfer.sequence>trip->transfer.sequence||arrival.tick-source.placed_tick<arrival_travel(buildings,arrival.source,target)||arrival.tick-owner.placed_tick<arrival_travel(buildings,arrival.source,target))
        invalid("First Food arrival lost its exact physical supplier, positive amount or paid travel epoch");
    if(trip->transfer==arrival.transfer&&(trip->phase!=OriginalGoodsTransferPhase::Completed||trip->target!=target||trip->delivered[slot]!=arrival.amount))
        invalid("First Food arrival contradicts its retained actual transport");
    if(stock.quality_witness&&stock.quality_witness->transfer==arrival.transfer&&
       (stock.quality_witness->tick!=arrival.tick||stock.quality_witness->accepted[slot]!=arrival.amount))
        invalid("First grade arrival contradicts its retained full House witness");
}
template<class Buildings>
const std::optional<FoodProcessingArrival>& distributor_grade_input(BuildingId source,std::size_t grade,
        const Buildings& buildings,const FoodProcessingState& processing,const FoodWarehousesState* warehouses,
        const AdvancedFoodLogisticsState* advanced){
    const auto& owner=find(buildings,source,body_key);
    if(grade>=5)invalid("Meal distributor grade outside existing five lots");
    if(owner.kind==Object::OriginalFoodShop66)return shop_grade_arrival(find(processing.shops,source,[](const auto& row){return row.shop_id;}),grade);
    if(advanced&&owner.kind==Object::Market)return find(advanced->markets,source,[](const auto& row){return row.market_id;}).first_meals[grade];
    if(advanced&&warehouses&&owner.kind==Object::Warehouse)return find(warehouses->warehouses,source,[](const auto& row){return row.warehouse_id;}).first_received[7+grade];
    invalid("Meal distributor lacks a permitted physical input owner");
}

template<class Buildings>
void validate_grade5_consumption(const MealHouseHistory& row,const ProcessedFoodStock& stock,
        const ProcessedFoodState& food,const Buildings& buildings,std::uint64_t tick,const FoodProcessingState& processing,
        const FoodWarehousesState* warehouses,const AdvancedFoodLogisticsState* advanced){
    if(bool(stock.consumed[11])!=row.first_grade5_consumption.has_value())invalid("Grade5 consumption requires its immutable actual first event");
    if(!row.first_grade5_consumption)return;
    const auto& use=*row.first_grade5_consumption;const auto& a=use.arrival;
    const auto& owner=find(buildings,row.house_id,body_key);
    const auto trip=std::find_if(food.trips.begin(),food.trips.end(),[&](const auto& t){return t.transfer.courier_id==a.transfer.courier_id;});
    if(!row.first_grade5||!use.tick||use.tick>tick||use.tick<row.first_grade5->tick||
       !((use.tick>=40&&(use.tick-40)%816==0)||(use.tick>=397&&(use.tick-397)%816==0))||
       !a.tick||a.tick>use.tick||a.tick<row.first_grade5->tick||a.tick<=owner.placed_tick||a.tick-owner.placed_tick<120||
       !a.transfer.sequence||trip==food.trips.end()||a.transfer.sequence>trip->transfer.sequence||
       !stock.quality_witness||a.tick>stock.quality_witness->tick||
       (stock.quality_witness->transfer==a.transfer&&*stock.quality_witness!=a)||
       (stock.quality_witness->tick==a.tick&&*stock.quality_witness!=a)||
       (row.first_receipt.transfer==a.transfer&&row.first_receipt!=a))
        invalid("Grade5 consumption lost its actual first event or retained arrival witness");
    const auto& source=find(buildings,trip->source,body_key);
    if((source.kind!=Object::Market&&source.kind!=Object::OriginalFoodShop66&&!(advanced&&source.kind==Object::Warehouse))||a.tick<=source.placed_tick||
       a.transfer.sequence>a.tick-source.placed_tick||a.tick-source.placed_tick<arrival_travel(buildings,source.id,owner.id))
        invalid("Grade5 consumption arrival has no possible paid physical distributor");
    if(trip->transfer==a.transfer&&(trip->phase!=OriginalGoodsTransferPhase::Completed||trip->target!=owner.id||trip->delivered!=a.accepted))
        invalid("Grade5 consumption arrival contradicts its retained actual trip");
    std::uint64_t accepted=0,available=0,lower_meals=0,used_before=0,prior=0;
    std::uint8_t minimum=UINT8_MAX,maximum=0;
    for(std::size_t g=0;g<processed_food_count;++g){
        if(a.accepted[g]<0||a.accepted[g]>4||use.received_before[g]>stock.received[g]||
           use.consumed_before[g]>stock.consumed[g]||a.consumed_before[g]>use.consumed_before[g]||
           a.consumed_before[g]>use.received_before[g]||
           static_cast<std::uint64_t>(a.accepted[g])>use.received_before[g]-a.consumed_before[g]||
           use.consumed_before[g]>use.received_before[g])
            invalid("Grade5 consumption prefix invents received or consumed Food");
        if(a.accepted[g]&&(!advanced ? ((g>=processed_food_first_meal)!=(source.kind==Object::OriginalFoodShop66)):
            source.kind==Object::OriginalFoodShop66&&g<processed_food_first_meal))
            invalid("Grade5 consumption arrival changed raw/meal distributor identity");
        if(advanced&&a.accepted[g]&&g>=processed_food_first_meal){
            const auto& first=distributor_grade_input(source.id,g-processed_food_first_meal,buildings,processing,warehouses,advanced);
            if(!first||a.tick<=first->tick||a.tick-first->tick<arrival_travel(buildings,source.id,owner.id))
                invalid("Grade5 consumption arrival predates its distributor's real meal input");
        }
        const auto after_arrival=use.received_before[g]-a.consumed_before[g];
        const auto before_use=use.received_before[g]-use.consumed_before[g];
        if(after_arrival>8||before_use>8)invalid("Grade5 consumption prefix exceeds actual House capacity");
        add(available,after_arrival);add(accepted,static_cast<std::uint64_t>(a.accepted[g]));
        add(prior,after_arrival-static_cast<std::uint64_t>(a.accepted[g]));add(used_before,use.consumed_before[g]);
        const bool lower=g>=processed_food_first_meal&&g<11;
        if(lower){add(lower_meals,after_arrival);if(before_use)invalid("Grade5 bypassed an available lower meal grade");}
        if(use.consumed_before[g]!=a.consumed_before[g]+(lower?after_arrival:0))
            invalid("Grade5 first consumption changed the sole meal-first Food sink");
        if(g>=processed_food_first_meal&&use.received_before[g]){
            const auto& first=house_grade_arrival(row,g-processed_food_first_meal);
            if(!first||first->tick>a.tick||static_cast<std::uint64_t>(first->amount)>use.received_before[g])
                invalid("Grade5 consumption borrows a later meal receipt");
        }
        if(use.received_before[g]>static_cast<std::uint64_t>(a.accepted[g])){
            ProcessedFoodAmounts one{};one[g]=1;const auto score=agriculture_batch_quality(one).value;
            minimum=std::min(minimum,score);maximum=std::max(maximum,score);
        }
    }
    if(!accepted||accepted>4||available>8||!use.received_before[11]||use.consumed_before[11]||a.consumed_before[11]||
       used_before>food_events(use.tick-1)-food_events(owner.placed_tick+119)||
       food_events(use.tick)!=food_events(a.tick-1)+lower_meals+1||
       (!prior&&a.previous_quality)||(prior&&(a.previous_quality<minimum||a.previous_quality>maximum)))
        invalid("Grade5 first consumption lacks actual stock, exact event ordinal or witnessed quality");
    if(row.first_consumption&&((row.first_consumption->grade==5&&row.first_consumption->tick!=use.tick)||
       (row.first_consumption->grade!=5&&row.first_consumption->tick>=use.tick)))
        invalid("Grade5 consumption contradicts the immutable first meal event");
    if(stock.quality_witness->tick<=use.tick&&use.received_before!=stock.received)
        invalid("Grade5 consumption omitted an already accepted actual arrival");
}

// First proofs can share one atomic multi-kind arrival. Publication checks
// their bounded keys together; ordinary ticks create these proofs only through
// the real monotone courier path and do not sort or rebuild this index.
void validate_first_transfer_keys(const FoodProcessingState& state,const FoodWarehousesState* warehouses,const ProcessedFoodState& food,const AdvancedFoodLogisticsState* advanced){
    struct Binding {OriginalGoodsTransferKey transfer;BuildingId source{},target{};std::uint64_t tick=0;std::size_t slot=0;std::int32_t amount=0;};
    constexpr std::size_t bound=food_processing_mill_limit*7+food_processing_shop_limit*5+Rules::city_v10_household_limit*(5+processed_food_count*2)+Rules::city_v10_warehouse_limit*processed_food_count*2+Rules::city_v11_market_limit*12;
    std::array<Binding,bound> rows{};std::size_t count=0;
    const auto append=[&](const FoodProcessingArrival& a,BuildingId target,std::size_t slot){
        if(count==rows.size())invalid("Bounded first transfer proof index exhausted");
        rows[count++]={a.transfer,a.source,target,a.tick,slot,a.amount};
    };
    for(const auto& m:state.mills)for(std::size_t g=0;g<7;++g)if(m.first_ingredients[g])append(*m.first_ingredients[g],m.mill_id,g);
    for(const auto& shop:state.shops)for(std::size_t g=0;g<5;++g)if(shop_grade_arrival(shop,g))append(*shop_grade_arrival(shop,g),shop.shop_id,7+g);
    for(const auto& house:state.houses){
        for(std::size_t g=0;g<5;++g)if(house_grade_arrival(house,g))append(*house_grade_arrival(house,g),house.house_id,7+g);
        // The full immutable first witness asserts zero slots as well.
        const FoodProcessingArrival* first=nullptr;
        for(std::size_t g=0;g<5;++g){const auto& a=house_grade_arrival(house,g);if(a&&a->transfer==house.first_receipt.transfer){first=&*a;break;}}
        if(!first)invalid("Full first meal witness lost its actual grade supplier");
        for(std::size_t g=0;g<processed_food_count;++g)append(FoodProcessingArrival{house.first_receipt.transfer,first->source,house.first_receipt.tick,house.first_receipt.accepted[g]},house.house_id,g);
        if(house.first_grade5_consumption){
            const auto& witness=house.first_grade5_consumption->arrival;
            const auto trip=std::find_if(food.trips.begin(),food.trips.end(),[&](const auto& t){return t.transfer.courier_id==witness.transfer.courier_id;});
            if(trip==food.trips.end())invalid("Grade5 consumption lost its retained physical arrival channel");
            for(std::size_t g=0;g<processed_food_count;++g)append(FoodProcessingArrival{witness.transfer,trip->source,witness.tick,witness.accepted[g]},house.house_id,g);
        }
    }
    if(warehouses){
        for(const auto& row:warehouses->warehouses)for(std::size_t g=0;g<processed_food_count;++g){
            if(row.first_received[g])append(*row.first_received[g],row.warehouse_id,g);
            if(row.first_delivered[g]){const auto& a=*row.first_delivered[g];append(FoodProcessingArrival{a.transfer,row.warehouse_id,a.tick,a.amount},a.target,g);}
        }
        for(const auto& row:warehouses->markets)for(std::size_t g=0;g<7;++g)if(row.first_received[g])append(*row.first_received[g],row.market_id,g);
    }
    if(advanced)for(const auto& row:advanced->markets)for(std::size_t g=0;g<5;++g)if(row.first_meals[g])append(*row.first_meals[g],row.market_id,7+g);
    const auto key=[](const auto& r){return std::pair{r.transfer.courier_id,r.transfer.sequence};};
    std::sort(rows.begin(),rows.begin()+static_cast<std::ptrdiff_t>(count),[&](const auto& a,const auto& b){return key(a)<key(b);});
    std::optional<Binding> previous;
    for(std::size_t begin=0;begin<count;){
        const auto& first=rows[begin];std::array<std::optional<std::int32_t>,processed_food_count> amounts{};std::size_t end=begin;
        while(end<count&&key(rows[end])==key(first)){
            const auto& row=rows[end++];
            if(row.source!=first.source||row.target!=first.target||row.tick!=first.tick)
                invalid("One atomic Food transfer key cannot certify different owners or arrival epochs");
            if(amounts[row.slot]&&*amounts[row.slot]!=row.amount)invalid("One atomic Food transfer contradicts its retained per-kind amounts");
            amounts[row.slot]=row.amount;
        }
        if(advanced)for(const auto& dispatch:advanced->dispatches)if(dispatch.transfer==first.transfer&&
            (dispatch.source!=first.source||dispatch.target!=first.target||dispatch.accepted_tick!=first.tick))
            invalid("First Food receipt contradicts its latest actual routing acceptance epoch");
        int volume=0;for(const auto& n:amounts)if(n)volume+=*n;
        if(volume<=0||volume>4)invalid("One atomic first Food arrival exceeds its actual Cart volume");
        // There is at most one dispatch per courier/World tick. A canceled
        // trip may turn back after its begun edge, so it cannot be assigned
        // the duration of a complete outward/return visit.
        if(previous&&previous->transfer.courier_id==first.transfer.courier_id&&
           (previous->source!=first.source||first.tick<=previous->tick||
            first.transfer.sequence-previous->transfer.sequence>first.tick-previous->tick))
            invalid("Retained first Food arrivals contradict their monotone physical courier sequence");
        previous=first;begin=end;
    }
}
template<class Buildings>
void validate_processing(const FoodProcessingState& state,const ProcessedFoodState& food,const Buildings& buildings,std::uint64_t tick,bool publication,const FoodWarehousesState* warehouses,const AgricultureReconfigurationState* reconfiguration,const SaltSpicesMealsState* supplements,const AdvancedFoodLogisticsState* advanced){
    const bool grade5=supplements!=nullptr;
    if(advanced&&(!grade5||!warehouses||advanced->warehouses.size()>Rules::city_v10_warehouse_limit||
       advanced->shops.size()>food_processing_shop_limit||advanced->markets.size()>Rules::city_v11_market_limit||
       advanced->dispatches.size()>Rules::city_v10_warehouse_limit+food_processing_shop_limit))
        invalid("Advanced Food logistics lost its bounded inherited processing/warehouse authority");
    const auto version=warehouses ? kFoodWarehousesRuleVersion:kFoodProcessingRuleVersion;
    if(buildings.size()>Rules::original_production_building_limit||food.stocks.size()>original_food_stock_limit(RulesProfile::CityV16,version)||
       food.trips.size()>original_food_trip_limit(RulesProfile::CityV16,version))invalid("Food processing publication exceeds its unchanged World bounds");
    if(state.mills.size()>food_processing_mill_limit||state.shops.size()>food_processing_shop_limit ||
       std::count_if(buildings.begin(),buildings.end(),[](const auto& b){return b.kind==Object::OriginalMill53;})!=static_cast<std::ptrdiff_t>(state.mills.size()) ||
       std::count_if(buildings.begin(),buildings.end(),[](const auto& b){return b.kind==Object::OriginalFoodShop66;})!=static_cast<std::ptrdiff_t>(state.shops.size()))
        invalid("Food processing must bind every paid Mill and FoodShop exactly once");
    for(std::size_t i=0;i<state.mills.size();++i){
        const auto& m=state.mills[i];const auto& b=find(buildings,m.mill_id,body_key);const auto& stock=find(food.stocks,m.mill_id,stock_key);
        const auto* supplement=grade5 ? &find(supplements->stocks,m.mill_id,stock_key):nullptr;
        const auto through=agriculture_retirement_tick(reconfiguration,b.id,tick);
        if(!grade5&&m.grade5!=Grade5ProcessingHistory{})invalid("Historical Mill rejects Grade5 history");
        if((i&&!(state.mills[i-1].mill_id<m.mill_id))||b.kind!=Object::OriginalMill53||
           (!b.placed&&!agriculture_closed(reconfiguration,b.id))||through>tick||b.placed_tick>through||(!b.placed&&m.active)||
           m.requested_grade<1||m.requested_grade>(grade5?5:4)||m.completed>m.started||m.started-m.completed!=static_cast<unsigned>(m.active.has_value()) ||
           m.productive_ticks>through-b.placed_tick || (m.started && m.started>m.productive_ticks))
            invalid("Mill recipe identity, finite sequence or staffed-work age invalid");
        for(std::size_t g=0;g<7;++g){
            if(bool(stock.received[g])!=m.first_ingredients[g].has_value())invalid("Every actual Mill ingredient requires its immutable first physical arrival");
            if(!m.first_ingredients[g])continue;
            const auto& arrival=*m.first_ingredients[g];validate_arrival(arrival,food,buildings,m.mill_id,g,tick,reconfiguration);
            const auto& source=find(buildings,arrival.source,body_key);const auto travel=arrival_travel(buildings,arrival.source,m.mill_id);
            if(arrival.amount>2)invalid("First raw Mill arrival exceeds its per-kind physical admission");
            if(warehouses&&source.kind==Object::Warehouse){
                const auto& history=find(warehouses->warehouses,source.id,[](const auto& row){return row.warehouse_id;});
                if(!history.first_received[g]||!history.first_delivered[g]||arrival.tick<=history.first_received[g]->tick||
                   arrival.tick-history.first_received[g]->tick<travel||arrival.tick<history.first_delivered[g]->tick)
                    invalid("Mill Warehouse input predates its actual raw receipt or physical forwarding");
            }else if(g<5){
                if(source.kind!=Object::OriginalFoodFarm)invalid("Mill crop has no actual Farm supplier");
                bool possible=false;for(const auto& field:food.fields)if(field.farm_id==source.id&&static_cast<std::size_t>(field.crop)==g){
                    const auto placed=find(buildings,field.field_id,body_key).placed_tick;
                    // First crop origin needs at least one outward/return edge,
                    // wait5, wet growth64 and harvest5. Its Farm Cart dispatch
                    // follows actual return on the next tick (minimum83).
                    possible|=arrival.tick>placed&&arrival.tick-placed>=83+travel;}
                if(!possible)invalid("First Mill crop receipt predates any paid compatible physical harvest");
            }else {
                const auto expected=g==5?Object::OriginalFishingQuay:Object::OriginalHuntersTent;
                const std::uint64_t minimum_work=g==5?60:80; // real work + actual dock/tent unload
                if(source.kind!=expected||arrival.tick-source.placed_tick<minimum_work+travel-1)
                    invalid("First Fish/Meat ingredient predates real producer work, unload and land transport");
            }
        }
        const auto validate_batch=[&](const FoodProcessingBatch& batch,bool finished,std::uint64_t through){
            if(!batch.sequence||batch.sequence>m.started||batch.started_tick<=b.placed_tick||batch.started_tick>through||batch.grade<1||batch.grade>(grade5?5:4))
                invalid("Mill batch lost its paid start, grade or monotone recipe identity");
            unsigned count=0;for(auto n:batch.ingredients){if(n>1)invalid("Mill recipe requires distinct physical ingredients");count+=n;}
            const auto required=food_processing_work_per_ingredient*batch.grade;
            if(batch.grade==5)(void)grade5_variant(batch);
            else if(batch.supplements!=std::array<std::uint8_t,2>{})invalid("Grades1-4 cannot debit supplements");
            if((batch.grade<5&&count!=batch.grade)||(finished ? batch.work!=required:batch.work>=required)||!batch.work||batch.work>through-batch.started_tick+1)
                invalid("Mill recipe work, actual ingredients or completion opportunity invalid");
            for(std::size_t g=0;g<7;++g)if(batch.ingredients[g]){
                const auto used=batch.grade==5 ? m.grade5.ingredients_consumed[g]:m.ingredients_consumed[batch.grade-1][g];
                if(batch.ingredients[g]>used||!m.first_ingredients[g]||batch.started_tick<=m.first_ingredients[g]->tick)
                    invalid("Mill batch input debit predates its actual physical ingredient arrival");
            }
            if(batch.grade==5)for(std::size_t g=0;g<2;++g)if(batch.supplements[g]){
                if(!supplement||batch.supplements[g]>supplement->recipe_consumed[g]||!supplement->first_received[g]||batch.started_tick<=supplement->first_received[g]->tick)
                    invalid("Grade5 supplement debit predates its actual physical Mill receipt");
            }
            if(batch.sequence>UINT64_MAX/20||(batch.sequence-1)*20>batch.started_tick-b.placed_tick-1)
                invalid("Mill batch sequence cannot precede its own prior staffed jobs");
        };
        if(m.active){validate_batch(*m.active,false,through);if(m.active->sequence!=m.started)invalid("Mill active recipe sequence is not its exact next job");}
        if(m.last_receipt){
            const auto& receipt=*m.last_receipt;validate_batch(receipt.batch,true,receipt.completed_tick);
            if(!m.completed||receipt.batch.sequence!=m.completed||receipt.completed_tick>through||
               !food_processing_completed_grade(m,receipt.batch.grade)||
               (m.active && (m.active->sequence!=receipt.batch.sequence+1 || m.active->started_tick<=receipt.completed_tick)))
                invalid("Mill completion receipt contradicts its actual latest batch");
        }else if(m.completed)invalid("Mill output requires its actual completed-work receipt");
        for(std::size_t g=0;g<4;++g){
            if(bool(m.completed_by_grade[g])!=m.first_completions[g].has_value())invalid("Every produced grade requires its immutable first completed recipe");
            if(!m.first_completions[g])continue;
            const auto& receipt=*m.first_completions[g];validate_batch(receipt.batch,true,receipt.completed_tick);
            if(receipt.batch.grade!=g+1||receipt.batch.sequence>m.completed||receipt.completed_tick>through||
               (m.last_receipt&&(receipt.batch.sequence>m.last_receipt->batch.sequence||receipt.completed_tick>m.last_receipt->completed_tick))||
               (m.last_receipt&&receipt.batch.sequence==m.last_receipt->batch.sequence&&receipt!=*m.last_receipt))
                invalid("First grade completion contradicts actual Mill sequence, grade or last receipt");
            for(std::size_t p=0;p<g;++p)if(m.first_completions[p]){
                const auto& peer=*m.first_completions[p];
                if(peer.batch.sequence==receipt.batch.sequence||
                   (peer.batch.sequence<receipt.batch.sequence ? peer.completed_tick>=receipt.batch.started_tick:receipt.completed_tick>=peer.batch.started_tick))
                    invalid("First grade recipes overlap their one physical Mill work channel");
            }
        }
        std::uint64_t starts5=m.grade5.completed;
        const bool active5=m.active&&m.active->grade==5;
        if(active5)add(starts5,1);
        const std::uint64_t salt=supplement ? supplement->recipe_consumed[0]:0;
        const std::uint64_t spices=supplement ? supplement->recipe_consumed[1]:0;
        const std::uint64_t active_b=active5&&grade5_variant(*m.active)==1;
        if(spices!=starts5||salt>starts5||salt<active_b||salt-active_b>m.grade5.completed)
            invalid("Grade5 jobs must debit one real Spices portion and exact optional Salt");
        const auto completed_b=salt-active_b;
        const auto completed_a=m.grade5.completed-completed_b;
        std::array<const FoodProcessingReceipt*,6> first{};
        std::array<std::uint64_t,6> class_completed{};
        for(std::size_t g=0;g<4;++g){first[g]=m.first_completions[g] ? &*m.first_completions[g]:nullptr;class_completed[g]=m.completed_by_grade[g];}
        class_completed[4]=completed_a;class_completed[5]=completed_b;
        for(std::size_t variant=0;variant<2;++variant){
            const auto& receipt=m.grade5.first_completions[variant];
            if(bool(class_completed[4+variant])!=receipt.has_value())invalid("Each Grade5 alternative requires its immutable first actual completion");
            if(!receipt)continue;
            validate_batch(receipt->batch,true,receipt->completed_tick);
            if(receipt->batch.grade!=5||grade5_variant(receipt->batch)!=variant||receipt->batch.sequence>m.completed||receipt->completed_tick>through||
               (m.last_receipt&&(receipt->batch.sequence>m.last_receipt->batch.sequence||receipt->completed_tick>m.last_receipt->completed_tick))||
               (m.last_receipt&&receipt->batch.sequence==m.last_receipt->batch.sequence&&*receipt!=*m.last_receipt))
                invalid("First Grade5 alternative completion contradicts its actual sequence or last receipt");
            first[4+variant]=&*receipt;
        }
        // Six bounded release classes retain four old grades and both legal
        // Grade5 alternatives. No unbounded per-job recipe journal is added.
        for(std::size_t g=0;g<first.size();++g)if(first[g]){
            std::uint64_t suffix=0;
            for(std::size_t peer=0;peer<first.size();++peer)if(first[peer]&&first[peer]->batch.sequence>=first[g]->batch.sequence)add(suffix,class_completed[peer]);
            if(suffix>m.completed-first[g]->batch.sequence+1)invalid("Completed Mill recipe prefix has no possible available recipe class");
            for(std::size_t peer=0;peer<g;++peer)if(first[peer]){
                const auto& a=*first[peer];const auto& b=*first[g];
                if(a.batch.sequence==b.batch.sequence||(a.batch.sequence<b.batch.sequence ? a.completed_tick>=b.batch.started_tick:b.completed_tick>=a.batch.started_tick))
                    invalid("First Mill recipe classes overlap their one staffed work channel");
            }
        }
        std::array<const FoodProcessingBatch*,8> known{};std::size_t known_count=0;
        for(const auto* receipt:first)if(receipt)known[known_count++]=&receipt->batch;
        if(m.last_receipt)known[known_count++]=&m.last_receipt->batch;
        if(m.active)known[known_count++]=&*m.active;
        std::sort(known.begin(),known.begin()+static_cast<std::ptrdiff_t>(known_count),[](const auto* a,const auto* b){return a->sequence<b->sequence;});
        std::array<std::array<std::uint64_t,7>,6> proved_inputs{};std::array<std::uint64_t,6> proved_jobs{};
        for(std::size_t k=0;k<known_count;++k){const auto& batch=*known[k];
            if(k&&known[k-1]->sequence==batch.sequence){if(*known[k-1]!=batch)invalid("One Mill recipe sequence has contradictory immutable batches");continue;}
            const auto recipe=batch.grade==5 ? 4+grade5_variant(batch):static_cast<std::size_t>(batch.grade-1);
            ++proved_jobs[recipe];for(std::size_t g=0;g<7;++g)proved_inputs[recipe][g]+=batch.ingredients[g];}
        std::array<std::uint64_t,6> class_starts=class_completed;
        if(m.active){const auto recipe=active5 ? 4+grade5_variant(*m.active):static_cast<std::size_t>(m.active->grade-1);add(class_starts[recipe],1);}
        for(std::size_t recipe=0;recipe<first.size();++recipe)if(proved_jobs[recipe]>class_starts[recipe])invalid("Known Mill jobs exceed their actual recipe class count");
        for(std::size_t g=0;g<4;++g)for(std::size_t input=0;input<7;++input)
            if(proved_inputs[g][input]>m.ingredients_consumed[g][input])invalid("Distinct retained Mill jobs reused one ingredient debit");
        for(std::size_t input=0;input<7;++input)if(proved_inputs[4][input]+proved_inputs[5][input]>m.grade5.ingredients_consumed[input])
            invalid("Distinct retained Grade5 jobs reused one raw ingredient debit");
        std::uint64_t completed=0,work=0;
        for(std::size_t grade=0;grade<4;++grade){
            const auto cycles=m.completed_by_grade[grade];add(completed,cycles);
            if(cycles>UINT64_MAX/(food_processing_work_per_ingredient*(grade+1)))invalid("Mill work history overflows");
            add(work,cycles*food_processing_work_per_ingredient*(grade+1));
            auto starts=cycles;if(m.active&&m.active->grade==grade+1)add(starts,1);
            if(starts>UINT64_MAX/(grade+1))invalid("Mill ingredient history overflows");
            std::uint64_t input=0;
            for(auto n:m.ingredients_consumed[grade]){if(n>starts)invalid("Mill ingredient category was debited twice in one recipe");add(input,n);}
            if(input!=starts*(grade+1))invalid("Mill consumed ingredients do not equal committed recipes");
        }
        if(starts5>UINT64_MAX/4||m.grade5.completed>UINT64_MAX/(food_processing_work_per_ingredient*5))invalid("Grade5 history overflows");
        std::uint64_t raw5=0;
        for(auto n:m.grade5.ingredients_consumed){if(n>starts5)invalid("One Grade5 recipe debited a raw kind twice");add(raw5,n);}
        if(raw5!=starts5*4-salt)invalid("Grade5 raw and supplement debits do not equal its legal recipe alternatives");
        add(completed,m.grade5.completed);add(work,m.grade5.completed*food_processing_work_per_ingredient*5);
        if(m.last_receipt){const auto& receipt=*m.last_receipt;const auto required=std::uint64_t(food_processing_work_per_ingredient)*receipt.batch.grade;
            if(work>receipt.completed_tick-b.placed_tick || work<required || work-required>receipt.batch.started_tick-b.placed_tick-1)
                invalid("Latest Mill receipt borrowed staffed work from after its actual completion epoch");}
        if(m.active){if(work>m.active->started_tick-b.placed_tick-1)invalid("Active Mill recipe borrowed prior completed work from its own future");add(work,m.active->work);}
        if(completed!=m.completed||work!=m.productive_ticks)invalid("Mill work/output/active batch equation invalid");
        for(std::size_t g=0;g<7;++g){std::uint64_t input=0;for(const auto& row:m.ingredients_consumed)add(input,row[g]);add(input,m.grade5.ingredients_consumed[g]);
            if(stock.consumed[g]!=input)invalid("Mill inputs must be debited once in the sole Food authority");}
        for(std::size_t g=7;g<processed_food_count;++g)if(stock.consumed[g]||stock.received[g])
            invalid("Mill cannot consume or receive its own processed output");
    }
    for(std::size_t i=0;i<state.shops.size();++i){
        const auto& shop=state.shops[i];const auto& b=find(buildings,shop.shop_id,body_key);const auto& market=find(buildings,shop.market_id,body_key);
        if((i&&!(state.shops[i-1].shop_id<shop.shop_id))||b.kind!=Object::OriginalFoodShop66||(!b.placed&&!agriculture_closed(reconfiguration,b.id))||market.kind!=Object::Market||!market.placed||
           !(market.id<b.id)||market.placed_tick>b.placed_tick||b.placed_tick>tick||
           !food_shop_cardinal_adjacent(b.cell,market.cell))
            invalid("FoodShop requires its exact earlier paid cardinal-adjacent parent Market");
        for(std::size_t p=0;p<i;++p)if(state.shops[p].market_id==shop.market_id&&
            !shop_closed_before(buildings,state.shops[p].shop_id,b,reconfiguration))
            invalid("A Market cannot bind overlapping paid FoodShop lifetimes");
        const auto& stock=find(food.stocks,b.id,stock_key);
        if(!grade5&&shop.first_grade5)invalid("Historical FoodShop rejects Grade5 receipts");
        for(std::size_t g=0;g<(grade5?5U:4U);++g){
            const auto& first=shop_grade_arrival(shop,g);
            if(bool(stock.received[7+g])!=first.has_value())invalid("Every Shop meal grade requires its first actual physical Mill receipt");
            if(!first)continue;
            const auto& arrival=*first;validate_arrival(arrival,food,buildings,b.id,7+g,tick,reconfiguration);
            if(warehouses&&find(buildings,arrival.source,body_key).kind==Object::Warehouse){
                const auto& history=find(warehouses->warehouses,arrival.source,[](const auto& row){return row.warehouse_id;});
                if(!history.first_received[7+g]||!history.first_delivered[7+g]||arrival.tick<=history.first_received[7+g]->tick||
                   arrival.tick-history.first_received[7+g]->tick<arrival_travel(buildings,arrival.source,b.id)||arrival.tick<history.first_delivered[7+g]->tick)
                    invalid("First Shop grade predates its actual Warehouse meal receipt and physical forwarding");
            }else {
                const auto& producer=find(state.mills,arrival.source,[](const auto& m){return m.mill_id;});
                const auto* completion=food_processing_first_completed_grade(producer,static_cast<std::uint8_t>(g+1));
                if(!completion||arrival.tick<=completion->completed_tick||
                   arrival.tick-completion->completed_tick<arrival_travel(buildings,arrival.source,b.id)-1)
                    invalid("First Shop grade arrived before its actual Mill completion and physical transport");
            }
        }
        std::optional<BuildingId> admitted_parent;
        for(const auto& candidate:buildings)if(candidate.placed&&candidate.kind==Object::Market&&candidate.id<b.id&&
            food_shop_cardinal_adjacent(b.cell,candidate.cell)){
            bool bound=false;for(std::size_t p=0;p<i;++p)bound|=state.shops[p].market_id==candidate.id&&
                !shop_closed_before(buildings,state.shops[p].shop_id,b,reconfiguration);
            if(bound)continue;
            if(admitted_parent)invalid("Saved FoodShop had ambiguous unbound parents at its actual paid placement");
            admitted_parent=candidate.id;
        }
        if(admitted_parent!=shop.market_id)invalid("Saved FoodShop parent differs from its actual paid placement admission");
    }
    if(advanced){
        if(std::count_if(buildings.begin(),buildings.end(),[](const auto& b){return b.placed&&b.kind==Object::Market;})!=static_cast<std::ptrdiff_t>(advanced->markets.size()))
            invalid("Advanced meal provenance requires every paid Market exactly once");
        for(std::size_t i=0;i<advanced->markets.size();++i){
            const auto& row=advanced->markets[i];const auto& b=find(buildings,row.market_id,body_key);const auto& stock=find(food.stocks,b.id,stock_key);
            if((i&&!(advanced->markets[i-1].market_id<b.id))||!b.placed||b.kind!=Object::Market||b.placed_tick>tick)
                invalid("Market meal provenance lost its sorted paid owner");
            for(std::size_t grade=0;grade<5;++grade){
                const auto& first=row.first_meals[grade];
                if(bool(stock.received[7+grade])!=first.has_value())invalid("Every Market meal grade requires its immutable first physical Shop arrival");
                if(!first)continue;
                validate_arrival(*first,food,buildings,b.id,7+grade,tick,reconfiguration);
                const auto& shop=find(state.shops,first->source,[](const auto& value){return value.shop_id;});
                const auto& supplied=shop_grade_arrival(shop,grade);
                if(shop.market_id!=b.id||!supplied||first->tick<=supplied->tick||
                   first->tick-supplied->tick<arrival_travel(buildings,shop.shop_id,b.id))
                    invalid("Market meal receipt predates its bound Shop's actual input or physical outward hop");
            }
        }
    }
    if(state.houses.size()>Rules::city_v10_household_limit)invalid("Meal recipient history exceeds the existing House bound");
    for(std::size_t i=0;i<state.houses.size();++i){
        const auto& row=state.houses[i];const auto& b=find(buildings,row.house_id,body_key);const auto& stock=find(food.stocks,row.house_id,stock_key);const auto& witness=row.first_receipt;
        if((i&&!(state.houses[i-1].house_id<row.house_id))||!original_house_kind(b.kind)||!b.placed||!witness.tick||witness.tick>tick||
           witness.tick<b.placed_tick||witness.tick-b.placed_tick<120||!witness.transfer.sequence||witness.transfer.sequence>witness.tick)
            invalid("First meal receipt lacks its sorted actual occupied-House identity and arrival time");
        if(!stock.quality_witness||witness.tick>stock.quality_witness->tick||
           (stock.quality_witness->transfer==witness.transfer&&*stock.quality_witness!=witness))
            invalid("Immutable first meal witness contradicts the retained full House arrival");
        std::uint8_t minimum=UINT8_MAX,maximum=0;std::uint64_t raw_received=0,raw_used_before=0;
        for(std::size_t g=0;g<7;++g){add(raw_received,stock.received[g]);add(raw_used_before,witness.consumed_before[g]);
            if(witness.consumed_before[g]>stock.received[g])invalid("First meal witness consumes raw Food before any physical reception");
            if(stock.received[g]){ProcessedFoodAmounts single{};single[g]=1;const auto score=agriculture_batch_quality(single).value;minimum=std::min(minimum,score);maximum=std::max(maximum,score);}}
        if(witness.previous_quality>90||(witness.previous_quality&&(raw_received<=raw_used_before||witness.previous_quality<minimum||witness.previous_quality>maximum))||
           raw_used_before>food_events(witness.tick-1)-food_events(b.placed_tick+119))
            invalid("First meal previous quality or consumed prefix has no possible actual raw Food origin");
        if(!grade5&&(row.first_grade5||row.first_grade5_consumption))invalid("Historical House rejects Grade5 receipt or consumption provenance");
        const auto first_event=next_food_event(witness.tick);
        std::uint8_t first_consumed_grade=0;
        for(std::size_t g=0;g<(grade5?5U:4U);++g){
            const auto& first=house_grade_arrival(row,g);
            if(bool(stock.received[7+g])!=first.has_value())invalid("Every House meal grade requires its first actual Shop arrival");
            if(!first)continue;
            const auto& arrival=*first;validate_arrival(arrival,food,buildings,b.id,7+g,tick,reconfiguration);
            const auto& supplied=distributor_grade_input(arrival.source,g,buildings,state,warehouses,advanced);
            if(!supplied||arrival.tick<=supplied->tick||
               arrival.tick-supplied->tick<arrival_travel(buildings,arrival.source,b.id)||arrival.tick<witness.tick)
                invalid("First House grade predates actual Shop input or physical outward transport");
            if(witness.accepted[7+g]&&(arrival.transfer!=witness.transfer||arrival.tick!=witness.tick||arrival.amount!=witness.accepted[7+g]))
                invalid("First meal full witness disagrees with its exact per-grade arrival");
            if(first_event&&arrival.tick<=*first_event&&!first_consumed_grade)first_consumed_grade=static_cast<std::uint8_t>(g+1);
        }
        if(first_event&&*first_event<=tick&&(!first_consumed_grade||!row.first_consumption))invalid("Occupied House skipped its first actual meal consumption event");
        std::uint64_t accepted=0,consumed=0,total_accepted=0;
        for(std::size_t g=0;g<processed_food_count;++g){
            if(witness.accepted[g]<0||witness.accepted[g]>4||static_cast<std::uint64_t>(witness.accepted[g])>stock.received[g]||witness.consumed_before[g]>stock.consumed[g])
                invalid("First meal arrival exceeds actual Food histories");
            add(total_accepted,static_cast<std::uint64_t>(witness.accepted[g]));
            if(g<7){if(!advanced&&witness.accepted[g])invalid("FoodShop cannot deliver raw ingredients as meals");}
            else {
                if(witness.consumed_before[g])invalid("First meal arrival follows invented earlier meal consumption");
                accepted+=static_cast<unsigned>(witness.accepted[g]);add(consumed,stock.consumed[g]);
            }
        }
        const auto trip=std::find_if(food.trips.begin(),food.trips.end(),[&](const auto& t){return t.transfer.courier_id==witness.transfer.courier_id;});
        if(!accepted||accepted>4||total_accepted>4||(!grade5&&witness.accepted[11])||trip==food.trips.end()||witness.transfer.sequence>trip->transfer.sequence||
           (find(buildings,trip->source,body_key).kind!=Object::OriginalFoodShop66&&
            !(advanced&&(find(buildings,trip->source,body_key).kind==Object::Market||find(buildings,trip->source,body_key).kind==Object::Warehouse))))
            invalid("First meal receipt has no actual paid FoodShop supplier sequence");
        const auto& supplier=find(buildings,trip->source,body_key);
        if(advanced&&supplier.kind==Object::OriginalFoodShop66)for(std::size_t g=0;g<7;++g)
            if(witness.accepted[g])invalid("Direct FoodShop meal witness cannot contain raw Food");
        if(witness.tick<=supplier.placed_tick||witness.transfer.sequence>witness.tick-supplier.placed_tick)
            invalid("First meal receipt predates its paid FoodShop supplier or possible real sequence");
        if(trip->transfer==witness.transfer&&(trip->target!=b.id||trip->phase!=OriginalGoodsTransferPhase::Completed||trip->delivered!=witness.accepted))
            invalid("First meal receipt contradicts its retained actual arrival");
        if(bool(consumed)!=row.first_consumption.has_value())invalid("Actual meal consumption must retain its immutable first witness");
        if(row.first_consumption){const auto& use=*row.first_consumption;
            if(!first_event||use.tick!=*first_event||use.tick>tick||use.grade!=first_consumed_grade||use.grade<1||use.grade>(grade5?5:4)||!stock.consumed[6+use.grade]||
               !((use.tick>=40&&(use.tick-40)%816==0)||(use.tick>=397&&(use.tick-397)%816==0)))
                invalid("First meal consumption lost its actual grade, sole event or arrival chronology");}
        if(grade5)validate_grade5_consumption(row,stock,food,buildings,tick,state,warehouses,advanced);
    }
    for(const auto& stock:food.stocks)if(original_house_kind(find(buildings,stock.building_id,body_key).kind)){
        bool received=false;for(std::size_t g=7;g<processed_food_count;++g)received|=stock.received[g]!=0;
        const auto at=std::lower_bound(state.houses.begin(),state.houses.end(),stock.building_id,[](const auto& row,BuildingId id){return row.house_id<id;});
        if(received!=(at!=state.houses.end()&&at->house_id==stock.building_id))invalid("House meal histories require exactly one actual first receipt");
    }

    if(publication)validate_first_transfer_keys(state,warehouses,food,advanced);
}
}
Command set_mill_recipe(BuildingId id,std::uint8_t grade){Command c{CommandType::SetMillRecipe};c.building_id=id;c.recipe_grade=grade;return c;}
World World::create_food_processing(std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,std::shared_ptr<const OriginalTerrainFacts> t){
    auto w=create_irrigation_generation(kFoodProcessingRuleVersion,std::move(p),std::move(m),std::move(t));
    w.validate_food_processing_model();w.initialize_fishing_sites();w.initialize_hunting_habitats();w.validate_fishing_context();w.validate_hunting_context();return w;
}
World World::restore_food_processing(const WorldSnapshot& s,std::shared_ptr<const MapPermissions> p,std::shared_ptr<const original::OriginalRulesModel> m,std::shared_ptr<const OriginalTerrainFacts> t){
    if(s.profile!=RulesProfile::CityV16||s.rule_version!=kFoodProcessingRuleVersion)invalid("Food processing restore requires exact Rule34");
    validate_food_processing_snapshot(s);
    auto w=restore_irrigation_generation(kFoodProcessingRuleVersion,s,std::move(p),std::move(m),std::move(t));
    w.validate_food_processing_model();w.validate_fishing_context();w.validate_hunting_context();return w;
}
void World::validate_food_processing_model() const{
    if(!original_rules_model_)invalid("Food processing requires an explicitly prepared source model");
    for(const auto kind:{original::ModelBuilding::Mill,original::ModelBuilding::FoodShop}){
        if(!original_rules_model_->supports_building(kind)||original_rules_model_->building_value(kind,original::BuildingField::Cost)<=0)
            invalid("Mill and FoodShop require separately prepared positive source prices");
        const auto workers=original_rules_model_->building_value(kind,original::BuildingField::Employees);
        if(workers<=0||workers>INT16_MAX)invalid("Mill/FoodShop require bounded positive source staffing");
    }
}
std::optional<BuildingId> World::food_shop_parent(Cell cell) const{
    if(!food_processing_enabled()||!food_processing_)return {};
    std::optional<BuildingId> result;
    for(const auto& b:buildings_)if(b.placed&&b.kind==Object::Market&&food_shop_cardinal_adjacent(cell,b.cell)){
        if(food_shop_market_bound(b.id))continue;
        if(result)return {};result=b.id;
    }
    return result;
}
bool World::food_shop_market_bound(BuildingId market) const{
    return food_processing_&&std::any_of(food_processing_->shops.begin(),food_processing_->shops.end(),[&](const auto& shop){
        return shop.market_id==market&&(!complete_agriculture_reconfiguration_enabled()||
            building(shop.shop_id).placed||!agriculture_closed(&*agriculture_reconfiguration_,shop.shop_id));
    });
}
int World::food_processing_output_reservation(BuildingId id) const{
    if(!food_processing_)return 0;
    const auto at=std::lower_bound(food_processing_->mills.begin(),food_processing_->mills.end(),id,[](const auto& m,BuildingId key){return m.mill_id<key;});
    return at!=food_processing_->mills.end()&&at->mill_id==id&&at->active ? at->active->grade:0;
}
void World::advance_food_processing(){
    const bool grade5=simulation::salt_spices_meals_enabled(profile_,rule_version_);
    for(auto& m:food_processing_->mills){
        const auto& b=building(m.mill_id);
        if(!b.placed||!b.operating_enabled||building_on_fire(b.id)||!building_staffed_for_tick(b.id)||building_entrances(b.id).empty())continue;
        auto& stock=find(processed_food_->stocks,b.id,stock_key);
        if(!m.active){
            if(complete_agriculture_reconfiguration_enabled()&&agriculture_draining(b.id))continue;
            if(m.started==UINT64_MAX||m.productive_ticks==UINT64_MAX)continue;
            FoodProcessingBatch batch;batch.sequence=m.started+1;batch.started_tick=ticks_;batch.grade=m.requested_grade;
            unsigned count=0;
            const auto select=[&](unsigned wanted){batch.ingredients={};count=0;
                for(std::size_t g=0;g<7&&count<wanted;++g)if(stock.amounts[g]>0){batch.ingredients[g]=1;++count;}};
            if(batch.grade==5){
                if(!grade5)invalid("Historical Mill cannot select Grade5");
                select(4);
                if(count==4&&can_consume_supplements(b.id,SupplementAmounts{0,1}))batch.supplements={0,1};
                else {select(3);if(count!=3||!can_consume_supplements(b.id,SupplementAmounts{1,1}))continue;batch.supplements={1,1};}
                std::int64_t reserved=0,held=0;for(auto n:stock.amounts)held+=n;
                for(const auto& trip:processed_food_->trips)if(trip.source==b.id||(trip.target==b.id&&trip.phase==OriginalGoodsTransferPhase::Loaded))
                    for(std::size_t g=0;g<processed_food_count;++g)reserved+=std::int64_t(trip.loaded[g])-trip.delivered[g]-trip.returned[g];
                if(held+reserved+5-static_cast<std::int64_t>(count)>16)continue;
                if(m.completed==UINT64_MAX||m.grade5.completed==UINT64_MAX)continue;
            }else {select(batch.grade);if(count!=batch.grade)continue;}
            // Every Food/history/output admission precedes the atomic cross-ledger
            // commit. Supplements are authored unit portions, never raw100/400.
            for(std::size_t g=0;g<7;++g)if(batch.ingredients[g]&&
                (stock.consumed[g]==UINT64_MAX||(batch.grade==5 ? m.grade5.ingredients_consumed[g]:m.ingredients_consumed[batch.grade-1][g])==UINT64_MAX))
                throw std::overflow_error("Mill ingredient debit history exhausted");
            if(batch.grade==5&&!consume_supplements(b.id,SupplementAmounts{batch.supplements[0],batch.supplements[1]}))continue;
            m.active=batch;++m.started;
            for(std::size_t g=0;g<7;++g)if(batch.ingredients[g]){
                --stock.amounts[g];++stock.consumed[g];
                if(batch.grade==5)++m.grade5.ingredients_consumed[g];else ++m.ingredients_consumed[batch.grade-1][g];
            }
        }
        if(m.productive_ticks==UINT64_MAX)throw std::overflow_error("Mill productive work history exhausted");
        auto& batch=*m.active;++batch.work;++m.productive_ticks;
        if(batch.work==food_processing_work_per_ingredient*batch.grade){
            const auto index=7+batch.grade-1;
            if(m.completed==UINT64_MAX||food_processing_completed_grade(m,batch.grade)==UINT64_MAX)throw std::overflow_error("Mill output history exhausted");
            if(batch.grade==5){
                auto& commits=salt_spices_meals_->recipe_commits;
                const auto commit=std::find_if(commits.begin(),commits.end(),[&](const auto& row){return row.mill_id==m.mill_id&&row.sequence==batch.sequence;});
                if(commit==commits.end()||commit->completed_tick)invalid("Grade5 completion requires its unsettled actual debit witness");
                commit->completed_tick=ticks_;
            }
            stock.amounts[index]+=batch.grade;++m.completed;
            m.last_receipt=FoodProcessingReceipt{batch,ticks_};
            if(batch.grade==5){++m.grade5.completed;const auto variant=grade5_variant(batch);
                if(!m.grade5.first_completions[variant])m.grade5.first_completions[variant]=m.last_receipt;}
            else {++m.completed_by_grade[batch.grade-1];if(!m.first_completions[batch.grade-1])m.first_completions[batch.grade-1]=m.last_receipt;}
            m.active.reset();
        }
    }
}
void World::validate_food_processing_snapshot(const WorldSnapshot& s){
    if(s.advanced_food_logistics.has_value()!=simulation::advanced_food_logistics_enabled(s.profile,s.rule_version))invalid("Advanced Food logistics requires exact Rule41");
    if(s.salt_spices_meals.has_value()!=simulation::salt_spices_meals_enabled(s.profile,s.rule_version))invalid("Supplement authority requires exact Rule40");
    if(!simulation::food_processing_enabled(s.profile,s.rule_version)){
        if(s.processed_food||s.food_processing)invalid("Historical generations reject processed Food authority");return;
    }
    if(!s.processed_food||!s.food_processing||s.hunting_food||s.fishing_food||s.agriculture)invalid("Rule34 requires its sole graded Food authority");
    if(s.food_warehouses.has_value()!=simulation::food_warehouses_enabled(s.profile,s.rule_version))invalid("Food Warehouse authority requires exact Rule35");
    if(s.salt_spices_meals.has_value()!=simulation::salt_spices_meals_enabled(s.profile,s.rule_version))invalid("Grade5 requires its exact supplement generation");
    validate_processing(*s.food_processing,*s.processed_food,s.buildings,s.ticks,true,s.food_warehouses ? &*s.food_warehouses:nullptr,
        simulation::complete_agriculture_reconfiguration_enabled(s.profile,s.rule_version)&&s.agriculture_reconfiguration ? &*s.agriculture_reconfiguration:nullptr,
        s.salt_spices_meals ? &*s.salt_spices_meals:nullptr,s.advanced_food_logistics ? &*s.advanced_food_logistics:nullptr);
}
void World::validate_food_processing_state() const{
    if(food_processing_enabled()){
        if(advanced_food_logistics_.has_value()!=advanced_food_logistics_enabled())invalid("Advanced Food logistics requires exact Rule41");
        if(food_warehouses_.has_value()!=food_warehouses_enabled())invalid("Food Warehouse authority requires exact Rule35");
        validate_processing(*food_processing_,*processed_food_,buildings_,ticks_,false,food_warehouses_ ? &*food_warehouses_:nullptr,
            complete_agriculture_reconfiguration_enabled()&&agriculture_reconfiguration_ ? &*agriculture_reconfiguration_:nullptr,
            salt_spices_meals_ ? &*salt_spices_meals_:nullptr,advanced_food_logistics_ ? &*advanced_food_logistics_:nullptr);
    }
    else if(food_processing_||processed_food_)invalid("Historical World rejects Food processing state");
}
FoodProcessingStatus World::food_processing_status(BuildingId id) const{
    FoodProcessingStatus result;result.building_id=id;
    if(!food_processing_||!processed_food_)return result;
    const auto& b=building(id);
    if(b.kind!=Object::OriginalMill53&&b.kind!=Object::OriginalFoodShop66)return result;
    const auto& stock=find(processed_food_->stocks,id,stock_key);
    std::copy_n(stock.amounts.begin(),7,result.ingredients.begin());std::copy_n(stock.amounts.begin()+7,5,result.meals.begin());
    if(salt_spices_meals_){const auto at=std::lower_bound(salt_spices_meals_->stocks.begin(),salt_spices_meals_->stocks.end(),id,[](const auto& row,BuildingId key){return row.building_id<key;});
        if(at!=salt_spices_meals_->stocks.end()&&at->building_id==id)result.supplements=at->amounts;}
    for(const auto& trip:processed_food_->trips){int remaining=0;for(std::size_t g=0;g<12;++g)remaining+=trip.loaded[g]-trip.delivered[g]-trip.returned[g];
        if(trip.target==id&&trip.phase==OriginalGoodsTransferPhase::Loaded)result.incoming+=remaining;
        if(trip.source==id)result.return_reserved+=remaining;}
    if(b.kind==Object::OriginalMill53){
        const auto& m=find(food_processing_->mills,id,[](const auto& row){return row.mill_id;});
        result.requested_grade=m.requested_grade;result.started=m.started;result.completed=m.completed;result.productive_ticks=m.productive_ticks;
        result.required_work=food_processing_work_per_ingredient*m.requested_grade;
        if(m.active){result.active_grade=m.active->grade;result.work=m.active->work;result.required_work=food_processing_work_per_ingredient*m.active->grade;result.processing_reserved=m.active->grade;result.active_supplements=m.active->supplements;}
    }else result.parent_market=find(food_processing_->shops,id,[](const auto& row){return row.shop_id;}).market_id;
    if(!b.operating_enabled)result.blocker="Operation paused";
    else if(building_on_fire(id))result.blocker="On fire";
    else if(!building_staffed_for_tick(id))result.blocker="Full source staffing required";
    else if(building_entrances(id).empty())result.blocker="No road access";
    else if(b.kind==Object::OriginalMill53&&!result.active_grade){unsigned distinct=0;for(auto n:result.ingredients)distinct+=n>0;
        int held=0;for(auto n:stock.amounts)held+=n;
        if(result.requested_grade==5&&simulation::salt_spices_meals_enabled(profile_,rule_version_)){
            if(!result.supplements[1])result.blocker="Waiting for physically delivered Spices";
            else if(distinct<3||(distinct<4&&!result.supplements[0]))result.blocker="Waiting for four raw kinds, or three raw kinds and physical Salt";
            else if(held+result.incoming+result.return_reserved+(distinct>=4?1:2)>16)result.blocker="Waiting for physical output or return headroom";
            else result.blocker="Ready for next Grade5 recipe";
        }else result.blocker=distinct<result.requested_grade ?
            (held+result.incoming+result.return_reserved>=16 ? "Full shared storage; waiting for physical output or return":"Waiting for distinct physical ingredients"):
            "Ready for next recipe";}
    else result.blocker=b.kind==Object::OriginalMill53 ? "Processing actual debited ingredients":"Physical meal distribution";
    return result;
}
} // namespace openemperor::simulation
