#include "app/SandboxView.h"
#include "app/WalkerAnimationSelection.h"
#include "app/ServiceCoverage.h"
#include "maps/LandscapeProvenance.h"
#include "maps/RegeneratedMapRenderPlan.h"

#include "maps/SandboxPlacement.h"
#include "maps/MapRulesCheck.h"
#include "renderer/StoredCamera.h"
#include "renderer/WellFallbackRenderer.h"
#include "renderer/HealthPostFallbackRenderer.h"
#include "renderer/OriginalEliteHouseFallbackRenderer.h"
#include "renderer/BridgeRenderer.h"
#include "renderer/RampRenderer.h"
#include "app/WalkerPose.h"
#include "app/SandboxVisualOrder.h"
#include "assets/PlantationVisualProfile.h"
#include "assets/IrrigationVisualProfile.h"
#include "simulation/original/IrrigationRules.h"
#include "simulation/original/FishingRules.h"
#include "simulation/original/SeasonRules.h"
#include "core/Version.h"
#include "simulation/CityStartGuidance.h"
#include "simulation/OriginalEconomyStarter.h"
#include "simulation/original/OriginalRulesModel.h"
#include "simulation/OriginalIndustryGoodsContext.h"
#include "simulation/OriginalTerrainFacts.h"
#include "simulation/OriginalHousingDiagnosis.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace openemperor {
namespace {
// Authored ground-only presentation for an actual Common2x2 Vacant House.
// The front-cell ground is shared with native House sprites. The complete
// logical footprint spans x +/-80 and y -60..20 around that point; every
// primitive below stays inset. No source image or lifecycle choice is implied.
constexpr double vacant_foundation_half_width=72;
constexpr double vacant_foundation_half_height=36;
bool draw_vacant_foundation(SDL_Renderer* renderer,scene::Point ground,double zoom,bool preview) {
    SDL_BlendMode previous=SDL_BLENDMODE_NONE;
    if(preview && (!SDL_GetRenderDrawBlendMode(renderer,&previous) ||
        !SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND)))return false;
    struct RestoreBlend {
        SDL_Renderer* renderer;SDL_BlendMode previous;bool active;
        ~RestoreBlend() { if(active)(void)SDL_SetRenderDrawBlendMode(renderer,previous); }
    } restore{renderer,previous,preview};
    const float alpha=preview ? .45F:1.F;
    const auto quad=[&](const std::array<scene::Point,4>& offsets,SDL_Color color) {
        std::array<SDL_Vertex,4> vertices{};
        for(std::size_t i=0;i<offsets.size();++i)
            vertices[i]={{static_cast<float>(ground.x+offsets[i].x*zoom),
                          static_cast<float>(ground.y+offsets[i].y*zoom)},
                         {color.r/255.F,color.g/255.F,color.b/255.F,alpha},{}};
        constexpr int indices[]{0,1,2,0,2,3};
        return SDL_RenderGeometry(renderer,nullptr,vertices.data(),4,indices,6);
    };
    const auto diamond=[&](double width,double height,SDL_Color color) {
        return quad({scene::Point{0,-20-height},{width,-20},{0,-20+height},{-width,-20}},color);
    };
    // Dark edge, cleared earth, pale masonry and an unroofed earthen interior
    // remain distinguishable on both light and dark grass without selection.
    if(!diamond(vacant_foundation_half_width,vacant_foundation_half_height,{61,50,37,255}) ||
       !diamond(68,34,{185,143,91,255}) || !diamond(52,26,{222,212,183,255}) ||
       !diamond(43,21.5,{113,89,64,255}))return false;
    // Two short inset timber planks distinguish a prepared plot from a roof.
    return quad({scene::Point{-27,-23},{-5,-12},{-10,-9.5},{-32,-20.5}},{193,158,108,255}) &&
        quad({scene::Point{-18,-28},{4,-17},{-1,-14.5},{-23,-25.5}},{222,187,131,255});
}
bool hit_vacant_foundation(scene::Point point,scene::Point ground,double zoom) {
    return zoom>0 && std::abs((point.x-ground.x)/zoom)/vacant_foundation_half_width+
        std::abs((point.y-ground.y)/zoom+20)/vacant_foundation_half_height<=1;
}
// Authored canvas shelter for the actual2x2 Tent. Coordinates use the same
// logical front-cell ground as native buildings; no Original sprite is implied.
struct HuntingTentFace { std::array<scene::Point,4> points; SDL_Color color; };
constexpr std::array<HuntingTentFace,12> hunting_tent_faces{{
    {{{{0,-56},{68,-22},{0,12},{-68,-22}}},{96,77,51,255}},
    {{{{-27,-85},{10,-66},{-28,-2},{-65,-21}}},{216,186,126,255}},
    {{{{-27,-85},{11,-37},{48,-18},{10,-66}}},{129,138,94,255}},
    {{{{10,-66},{-28,-2},{-7,-10},{10,-52}}},{233,210,154,255}},
    {{{{10,-66},{48,-18},{28,-18},{10,-52}}},{170,150,105,255}},
    {{{{10,-52},{-7,-10},{28,-18},{28,-18}}},{53,45,34,255}},
    {{{{-28,-2},{48,-18},{54,-12},{-22,4}}},{142,111,71,255}},
    {{{{-65,-21},{-61,-19},{-61,-35},{-65,-37}}},{85,61,37,255}},
    {{{{8,-66},{12,-65},{12,-17},{8,-16}}},{87,62,37,255}},
    {{{{-35,4},{-31,6},{-31,-4},{-35,-6}}},{88,63,38,255}},
    {{{{54,-10},{58,-8},{58,-20},{54,-22}}},{88,63,38,255}},
    {{{{-55,-15},{-42,-9},{-42,-5},{-55,-11}}},{156,119,73,255}}
}};
constexpr auto hunting_tent_vertices=[] {
    std::array<SDL_Vertex,hunting_tent_faces.size()*4> vertices{};
    for(std::size_t i=0;i<hunting_tent_faces.size();++i)for(std::size_t p=0;p<4;++p) {
        const auto& face=hunting_tent_faces[i];vertices[4*i+p]={{float(face.points[p].x),float(face.points[p].y)},
            {face.color.r/255.F,face.color.g/255.F,face.color.b/255.F,1.F},{}};
    }
    return vertices;
}();
constexpr auto hunting_tent_indices=[] {
    std::array<int,hunting_tent_faces.size()*6> indices{};
    for(std::size_t i=0;i<hunting_tent_faces.size();++i) {
        const int n=static_cast<int>(i*4);const std::array<int,6> triangle{n,n+1,n+2,n,n+2,n+3};
        std::copy(triangle.begin(),triangle.end(),indices.begin()+static_cast<std::ptrdiff_t>(i*6));
    }
    return indices;
}();
bool draw_hunting_tent_fallback(SDL_Renderer* renderer,scene::Point ground,double zoom,bool preview) {
    if (!renderer || !std::isfinite(ground.x) || !std::isfinite(ground.y) || !std::isfinite(zoom) || zoom<=0) return false;
    auto vertices=hunting_tent_vertices;
    for(auto& vertex:vertices) {
        vertex.position={float(ground.x+vertex.position.x*zoom),float(ground.y+vertex.position.y*zoom)};
        vertex.color.a=preview ? .45F:1.F;
    }
    SDL_BlendMode previous;
    if(!SDL_GetRenderDrawBlendMode(renderer,&previous) || !SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND))return false;
    const bool drawn=SDL_RenderGeometry(renderer,nullptr,vertices.data(),static_cast<int>(vertices.size()),hunting_tent_indices.data(),static_cast<int>(hunting_tent_indices.size()));
    const bool restored=SDL_SetRenderDrawBlendMode(renderer,previous);return drawn && restored;
}
bool hit_hunting_tent_fallback(scene::Point point,scene::Point ground,double zoom) {
    if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(zoom) || zoom<=0) return false;
    const auto cross=[](scene::Point a,scene::Point b,scene::Point p){return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);};
    for(const auto& face:hunting_tent_faces)for(const auto triangle:{std::array<unsigned,3>{0,1,2},std::array<unsigned,3>{0,2,3}}) {
        std::array<scene::Point,3> vertices{};
        for(std::size_t i=0;i<3;++i)vertices[i]={float(ground.x+face.points[triangle[i]].x*zoom),float(ground.y+face.points[triangle[i]].y*zoom)};
        const auto a=vertices[0],b=vertices[1],c=vertices[2];if(cross(a,b,c)==0)continue;
        const auto ab=cross(a,b,point),bc=cross(b,c,point),ca=cross(c,a,point);
        if((ab>=0 && bc>=0 && ca>=0)||(ab<=0 && bc<=0 && ca<=0))return true;
    }
    return false;
}
const char* original_house_section_name(original_house_ui::Section section) {
    switch (section) {
    case original_house_ui::Section::State:return "State";
    case original_house_ui::Section::Needs:return "Needs";
    case original_house_ui::Section::Goods:return "Goods";
    case original_house_ui::Section::Visits:return "Visits";
    }
    return "State";
}
const char* original_house_overlay_name(original_house_ui::Overlay overlay) {
    switch (overlay) {
    case original_house_ui::Overlay::Off:return "Off";
    case original_house_ui::Overlay::Supply:return "Supply";
    case original_house_ui::Overlay::Desirability:return "DES";
    case original_house_ui::Overlay::Risk:return "Risk";
    }
    return "Off";
}
SDL_Color original_house_status_color(original_house_ui::Status status) {
    switch (status) {
    case original_house_ui::Status::Good:return {92,173,125,46};
    case original_house_ui::Status::Warning:return {218,170,76,46};
    case original_house_ui::Status::Bad:return {205,102,87,46};
    case original_house_ui::Status::Unknown:return {148,157,172,38};
    }
    return {148,157,172,38};
}
const char* agriculture_production_status(bool plantations,bool playable=false,bool multi_field=false,bool physical=false) {
    if (physical) return "AUTHORED physical Growers; only real Farm returns credit Food";
    if (multi_field) return "AUTHORED80 field work units per harvest; finite shared Farm labor";
    if (playable) return "AUTHORED80-tick harvests: Wheat/Millet/Rice/Cabbage/BeanCurd";
    if (plantations) return "AUTHORED Wheat/Millet; Rice/Cabbage/Soy locked";
    return simulation::agriculture_production_clock_verified ? "Original production clock verified":
        "Production locked: Original tending/harvest timing unverified";
}
const char* physical_grower_phase_name(simulation::PhysicalFoodGrowerPhase phase) {
    switch(phase) {
    case simulation::PhysicalFoodGrowerPhase::Outward:return "Outward";
    case simulation::PhysicalFoodGrowerPhase::Waiting:return "Waiting at field";
    case simulation::PhysicalFoodGrowerPhase::Working:return "Tending field";
    case simulation::PhysicalFoodGrowerPhase::Returning:return "Returning to Farm";
    }
    return "Unknown";
}
constexpr std::array agriculture_food_names{"Wheat","Millet","Rice","Cabbage","Bean Curd (Soy)"};
bool processing_food_courier(simulation::CourierRole role) {
    return role==simulation::CourierRole::OriginalFoodToMarket || role==simulation::CourierRole::OriginalFoodToHouse ||
        role==simulation::CourierRole::OriginalMealsToShop || role==simulation::CourierRole::OriginalMealsToHouse ||
        role==simulation::CourierRole::OriginalWarehouseFood;
}
bool authored_food_cart(simulation::CourierRole role) {
    return role==simulation::CourierRole::OriginalMealsToShop || role==simulation::CourierRole::OriginalMealsToHouse ||
        role==simulation::CourierRole::OriginalWarehouseFood;
}
const char* agriculture_food_name(std::size_t crop,bool grade5=false) {
    if (grade5 && crop==11) return "Dinners grade5";
    constexpr std::array names{"Wheat","Millet","Rice","Cabbage","Bean Curd (Soy)","Fish","Meat",
        "Dinners grade1","Dinners grade2","Dinners grade3","Dinners grade4","Dinners grade5 (locked)"};
    return crop<names.size() ? names[crop]:"Unknown Food";
}
template<class Function> decltype(auto) visit_agriculture_food(const simulation::World& world,Function&& function) {
    if (world.processed_food_state()) return function(*world.processed_food_state());
    if (world.hunting_food_state()) return function(*world.hunting_food_state());
    if (world.fishing_food_state()) return function(*world.fishing_food_state());
    if (world.original_agriculture_state()) return function(*world.original_agriculture_state());
    throw std::logic_error("Agriculture presentation lost its versioned Food state");
}

bool agriculture_inspection_kind(simulation::Object kind) {
    return kind==simulation::Object::OriginalFoodFarm || kind==simulation::Object::OriginalWheatField ||
        kind==simulation::Object::OriginalMilletField || kind==simulation::Object::OriginalRiceField ||
        kind==simulation::Object::OriginalCabbageField || kind==simulation::Object::OriginalSoybeanField ||
        kind==simulation::Object::OriginalHempFarm || kind==simulation::Object::OriginalHempField ||
        simulation::original_industry_plant(kind) || kind==simulation::Object::OriginalTeaCuringShed237 ||
        kind==simulation::Object::OriginalLacquerRefinery238 || kind==simulation::Object::OriginalSilkwormShed239;
}
std::string reference_slots(const std::array<std::int8_t,4>& slots,std::uint8_t count) {
    std::string text;
    for(std::size_t index=0;index<count;++index) {
        if(index)text+=",";
        text+=std::to_string(static_cast<int>(slots[index]));
    }
    return text.empty() ? "none":text;
}
std::string seasonal_windows(const original::SeasonRule& rule) {
    std::string text;
    for(std::size_t i=0;i<rule.start_slots.size();++i) {
        if(rule.start_slots[i]<0 || rule.end_slots[i]<0)continue;
        if(!text.empty())text+=", ";
        text+="["+std::to_string(rule.start_slots[i])+","+std::to_string(rule.end_slots[i])+")";
    }
    return text;
}
void append_irrigation_productivity_lines(std::vector<std::string>& lines,
        const simulation::IrrigationProductivityStatus& status) {
    if(!status.supported)return;
    lines.push_back("Irrigation productivity | AUTHORED +1 per4 wet growth ticks");
    lines.push_back(std::string("Actual water ")+(status.water_available ? "WET":"DRY")+
        (status.supplying_pump ? " | Pump #"+std::to_string(static_cast<unsigned>(*status.supplying_pump)):" | Pump none"));
    lines.push_back(status.wet_ditch ? "Supplying Ditch "+std::to_string(status.wet_ditch->x)+","+
        std::to_string(status.wet_ditch->y):"Supplying Ditch none");
    lines.push_back("Current growth increment "+std::to_string(status.next_increment)+
        (status.bonus_active ? " | wet bonus eligible":" | wet bonus inactive"));
    lines.push_back("Wet carry "+std::to_string(status.carry)+"/4 | retained across dry and blocked work");
    lines.push_back("Actual base work "+std::to_string(status.base_work_ticks)+" | wet work "+std::to_string(status.wet_work_ticks));
    lines.push_back("Bonus earned "+std::to_string(status.bonus_work)+" | clipped at80 "+std::to_string(status.clipped_bonus));
    lines.push_back(status.work_eligible ? "Next productive opportunity: eligible now":
        "Next productive opportunity: await eligible growth");
    lines.push_back("Work blocker: "+(status.work_eligible ? std::string("none"):status.reason));
    lines.push_back("Only real eligible wet growth advances carry; harvest work has no bonus");
}
bool append_agriculture_stock_lines(const simulation::World& world,simulation::BuildingId id,
        std::vector<std::string>& lines,int capacity) {
    if (!world.original_agriculture_enabled()) return false;
    return visit_agriculture_food(world,[&](const auto& state) {
    for (const auto& stock:state.stocks) if (stock.building_id==id) {
        int total=0;
        for (const auto amount:stock.amounts) total+=amount;
        lines.push_back("Food total "+std::to_string(total)+"/"+std::to_string(capacity));
        for (std::size_t crop=0;crop<stock.amounts.size();++crop) {
            std::int64_t incoming=0;
            for (const auto& trip:state.trips) if (trip.target==id && trip.phase==simulation::OriginalGoodsTransferPhase::Loaded)
                incoming+=std::int64_t(trip.loaded[crop])-trip.delivered[crop]-trip.returned[crop];
            lines.push_back(std::string(agriculture_food_name(crop,world.salt_spices_meals_enabled()))+" "+std::to_string(stock.amounts[crop])+" | inbound "+std::to_string(incoming));
        }
        lines.push_back("Food demand misses "+std::to_string(stock.missed_demands));
        if (world.playable_agriculture_enabled()) {
            const auto moving=std::count_if(state.trips.begin(),state.trips.end(),[&](const auto& trip) {
                return (trip.source==id || trip.target==id) && (trip.phase==simulation::OriginalGoodsTransferPhase::Loaded ||
                    trip.phase==simulation::OriginalGoodsTransferPhase::Returning);
            });
            lines.push_back("Physical Food deliveries active "+std::to_string(moving));
            const bool blocked=std::any_of(world.couriers().begin(),world.couriers().end(),[&](const auto& courier) {
                return courier.owner==id && courier.route_pending;
            });
            if (blocked) lines.push_back("Delivery road blocked; cargo retained until paid repair");
            // Keep the complete versioned Food stock ahead of cumulative history.
            for (std::size_t crop=0;crop<stock.amounts.size();++crop) {
                lines.push_back(std::string(agriculture_food_name(crop,world.salt_spices_meals_enabled()))+" Arrived "+std::to_string(stock.received[crop]));
                lines.push_back("  Dispatched "+std::to_string(stock.departed[crop])+" | consumed "+std::to_string(stock.consumed[crop]));
            }
        }
        break;
    }
    return true;
    });
}
void append_supplement_lines(const simulation::World& world,simulation::BuildingId id,
        std::vector<std::string>& lines) {
    if (!world.salt_spices_meals_enabled() || !world.salt_spices_meals_state()) return;
    const auto status=world.supplement_status(id);
    const auto& state=*world.salt_spices_meals_state();
    lines.push_back("Supplements: "+status.blocker);
    for (std::size_t kind=0;kind<simulation::supplement_count;++kind) {
        const std::string name=kind==0 ? "Salt":"Spices";
        lines.push_back(name+" stock "+std::to_string(status.held[kind])+" | incoming "+
            std::to_string(status.incoming[kind])+" | recipe consumed "+std::to_string(status.recipe_consumed[kind]));
    }
    lines.push_back("Physical supplement cargo "+std::to_string(status.physical_cargo)+"; distinct from owner stock");
    for (const auto& stock:state.stocks) if (stock.building_id==id) {
        for (std::size_t kind=0;kind<simulation::supplement_count;++kind) {
            const std::string name=kind==0 ? "Salt":"Spices";
            lines.push_back(name+(world.building(id).kind==simulation::Object::OriginalSaltMine37 ? " extracted ":" arrived ")+
                std::to_string(stock.received[kind])+" | departed "+
                std::to_string(stock.departed[kind])+" | returned "+std::to_string(stock.returned[kind]));
            if (stock.first_received[kind]) lines.push_back("First physical "+name+" arrival tick "+
                std::to_string(stock.first_received[kind]->tick)+" from #"+
                std::to_string(static_cast<unsigned>(stock.first_received[kind]->source)));
        }
    }
    if (world.building(id).kind==simulation::Object::OriginalSaltMine37) {
        lines.push_back("Extracted "+std::to_string(status.mined)+"/16 | current work "+std::to_string(status.mining_progress)+"/80");
        lines.push_back("Mine stock8; finite lifetime16; no replenishment or raw ore claim");
        lines.push_back("Retained Salt trip journal "+std::to_string(state.trips.size())+"/"+
            std::to_string(simulation::supplement_trip_limit)+"; full history refuses a new dispatch");
    } else {
        lines.push_back("Mill supplement capacity2 Salt +2 Spices; separate from Food");
        lines.push_back(status.gateway ? "Licensed Warehouse gateway #"+std::to_string(static_cast<unsigned>(*status.gateway)):
            "No import license: Bind gateway costs40 Funds");
        lines.push_back("Spices:2 per order,12 Funds prepaid; finite external "+std::to_string(status.external_spices_remaining)+"/16");
        lines.push_back("Import Funds spent "+std::to_string(status.import_funds_spent)+" | lifetime orders "+std::to_string(state.orders.size())+"/8");
        if (status.caravan) lines.push_back("Actual caravan lifetime #"+std::to_string(static_cast<unsigned>(*status.caravan)));
        lines.push_back("Shift-B: select Mill, then Warehouse, Bind again | Shift-I: order");
    }
    for (const auto& trip:state.trips) if (trip.source==id || trip.target==id)
        lines.push_back(std::string(trip.resource==simulation::SupplementResource::Salt ? "Salt":"Spices")+
            " trip #"+std::to_string(trip.transfer.sequence)+" loaded "+std::to_string(trip.loaded)+
            " | delivered "+std::to_string(trip.delivered)+" | returned "+std::to_string(trip.returned));
    for (const auto& order:state.orders) if (order.mill_id==id) {
        lines.push_back("Import #"+std::to_string(static_cast<unsigned>(order.id))+" ordered tick "+std::to_string(order.ordered_tick));
        lines.push_back(order.completed_tick ? "Physical Mill return tick "+std::to_string(*order.completed_tick):
            order.boundary_tick ? "Loaded at real boundary tick "+std::to_string(*order.boundary_tick):"Outbound empty; no Spices loaded yet");
    }
}
// Prepared only at World publication. Rendering consumes the resulting rows.
std::vector<std::string> advanced_food_lines(const simulation::World& world,simulation::BuildingId id) {
    const auto status=world.advanced_food_logistics_status(id);
    const auto& body=world.building(id);
    const bool house=simulation::original_house_kind(body.kind);
    std::vector<std::string> lines{
        "AUTHORED physical Food logistics",
        "Food logistics status: "+(status.blocker.empty() ?
            std::string(house ? "Read current House needs":"No additional blocker reported"):status.blocker)};
    if(!status.route_name.empty())lines.insert(lines.begin()+1,"Food route: "+status.route_name);
    if(status.relay_target)lines.push_back("Relay target: paid Warehouse #"+std::to_string(static_cast<unsigned>(*status.relay_target)));
    int held=0;for(const auto amount:status.amounts)held+=amount;
    lines.push_back("Food held "+std::to_string(held)+"/"+std::to_string(status.capacity)+
        " | inbound "+std::to_string(status.incoming)+" | return room "+std::to_string(status.return_reserved));
    if(body.kind==simulation::Object::Warehouse)
        lines.push_back("Food compartment32 shared; per kind4 includes incoming and return room");
    if(house)lines.push_back("FoodQuality current "+std::to_string(status.quality_current)+
        " | current requirement "+std::to_string(status.quality_required));
    if(status.policy_owner) {
        lines.push_back("Shift-L next route | Ctrl-Shift-L previous route");
        lines.push_back("Routing changes future loads; actual loaded cargo keeps its commitment");
    }
    if(!house)for(std::size_t kind=0;kind<status.amounts.size();++kind) {
        lines.push_back(std::string(agriculture_food_name(kind,true))+" held "+std::to_string(status.amounts[kind])+
            " | inbound "+std::to_string(status.incoming_amounts[kind])+" | return "+std::to_string(status.return_amounts[kind]));
    }
    if(const auto& state=world.advanced_food_logistics_state()) {
        for(const auto& market:state->markets)if(market.market_id==id)
            for(std::size_t grade=0;grade<market.first_meals.size();++grade)if(const auto& first=market.first_meals[grade])
                lines.push_back("First accepted Dinners grade"+std::to_string(grade+1)+" tick "+std::to_string(first->tick)+
                    " from #"+std::to_string(static_cast<unsigned>(first->source))+" courier #"+
                    std::to_string(static_cast<unsigned>(first->transfer.courier_id))+":"+std::to_string(first->transfer.sequence));
        for(const auto& dispatch:state->dispatches)if(dispatch.source==id) {
            constexpr std::array warehouse_modes{"Automatic","Markets","Houses","Relay"};
            constexpr std::array shop_modes{"Direct House","Parent Market"};
            const auto route=body.kind==simulation::Object::Warehouse ? warehouse_modes.at(dispatch.route):shop_modes.at(dispatch.route);
            lines.push_back(std::string("Last dispatch used ")+route+" at tick "+std::to_string(dispatch.dispatch_tick)+
                " to #"+std::to_string(static_cast<unsigned>(dispatch.target)));
        }
    }
    if(body.kind==simulation::Object::Warehouse)for(const auto& history:world.food_warehouses_state()->warehouses)if(history.warehouse_id==id)
        for(std::size_t kind=0;kind<history.first_received.size();++kind) {
            if(const auto& first=history.first_received[kind])lines.push_back(std::string("First received ")+agriculture_food_name(kind,true)+
                " tick "+std::to_string(first->tick)+" from #"+std::to_string(static_cast<unsigned>(first->source)));
            if(const auto& first=history.first_delivered[kind])lines.push_back(std::string("First accepted outbound ")+agriculture_food_name(kind,true)+
                " tick "+std::to_string(first->tick)+" at #"+std::to_string(static_cast<unsigned>(first->target)));
        }
    for(const auto& trip:world.processed_food_state()->trips)if(trip.source==id || trip.target==id) {
        const char* phase=trip.phase==simulation::OriginalGoodsTransferPhase::Loaded ? "Loaded":
            trip.phase==simulation::OriginalGoodsTransferPhase::Returning ? "Returning":
            trip.phase==simulation::OriginalGoodsTransferPhase::Returned ? "Returned":"Completed";
        lines.push_back(std::string(phase)+" Food transfer #"+std::to_string(static_cast<unsigned>(trip.transfer.courier_id))+":"+
            std::to_string(trip.transfer.sequence)+" | source #"+std::to_string(static_cast<unsigned>(trip.source))+
            " -> target #"+std::to_string(static_cast<unsigned>(trip.target)));
        for(std::size_t kind=0;kind<trip.loaded.size();++kind)if(trip.loaded[kind])
            lines.push_back(std::string(agriculture_food_name(kind,true))+" cargo "+
                std::to_string(trip.loaded[kind]-trip.delivered[kind]-trip.returned[kind])+" | accepted "+
                std::to_string(trip.delivered[kind])+" | returned "+std::to_string(trip.returned[kind]));
    }
    for(const auto& courier:world.couriers())if(courier.owner==id && processing_food_courier(courier.role)) {
        lines.push_back("Food channel #"+std::to_string(static_cast<unsigned>(courier.id))+": "+simulation::delivery_phase_name(courier.phase));
        lines.push_back(courier.route_pending ? "Road interrupted; physical cargo and reservations retained":
            "Prepared physical route; only actual accepted arrival credits stock");
    }
    return lines;
}

struct IndustryTool {
    sandbox_ui::Action action;
    simulation::CommandType command;
    simulation::Object kind;
    const char* name;
    const char* recipe;
};
constexpr std::array<IndustryTool,12> industry_tools{{
    {sandbox_ui::Action::OriginalLoggingShed,simulation::CommandType::PlaceOriginalLoggingShed,simulation::Object::OriginalLoggingShed38,"Logging","Managed forestry -> Wood"},
    {sandbox_ui::Action::OriginalBronzeSmelter,simulation::CommandType::PlaceOriginalBronzeSmelter,simulation::Object::OriginalBronzeSmelter39,"Smelter","Wood + managed Ore -> Bronze"},
    {sandbox_ui::Action::OriginalBronzewareMaker,simulation::CommandType::PlaceOriginalBronzewareMaker,simulation::Object::OriginalBronzewareMaker42,"Bronzeware","Bronze + Clay -> Bronzeware"},
    {sandbox_ui::Action::OriginalLacquerwareMaker,simulation::CommandType::PlaceOriginalLacquerwareMaker,simulation::Object::OriginalLacquerwareMaker44,"Lacquerware","Wood + Lacquer -> Lacquerware"},
    {sandbox_ui::Action::OriginalPaperMaker,simulation::CommandType::PlaceOriginalPaperMaker,simulation::Object::OriginalPaperMaker45,"Paper Maker","Hemp -> Paper"},
    {sandbox_ui::Action::OriginalWeaver,simulation::CommandType::PlaceOriginalWeaver,simulation::Object::OriginalWeaver47,"Weaver","RawSilk -> Silk"},
    {sandbox_ui::Action::OriginalTeaCuringShed,simulation::CommandType::PlaceOriginalTeaCuringShed,simulation::Object::OriginalTeaCuringShed237,"Tea Shed","Paid Tea Bush -> Tea"},
    {sandbox_ui::Action::OriginalLacquerRefinery,simulation::CommandType::PlaceOriginalLacquerRefinery,simulation::Object::OriginalLacquerRefinery238,"Refinery","Paid Lacquer Tree -> Lacquer"},
    {sandbox_ui::Action::OriginalSilkwormShed,simulation::CommandType::PlaceOriginalSilkwormShed,simulation::Object::OriginalSilkwormShed239,"Silkworm","Paid Mulberry -> RawSilk"},
    {sandbox_ui::Action::OriginalTeaBush,simulation::CommandType::PlaceOriginalTeaBush,simulation::Object::OriginalTeaBush26,"Tea Bush","Adjacent free Tea Shed required"},
    {sandbox_ui::Action::OriginalLacquerTree,simulation::CommandType::PlaceOriginalLacquerTree,simulation::Object::OriginalLacquerTree27,"Lacquer Tree","Adjacent free Refinery required"},
    {sandbox_ui::Action::OriginalMulberryTree,simulation::CommandType::PlaceOriginalMulberryTree,simulation::Object::OriginalMulberryTree28,"Mulberry","Adjacent free Silkworm required"}
}};
const IndustryTool* industry_tool(int tool) {
    return tool>=29 && tool<=40 ? &industry_tools[static_cast<std::size_t>(tool-29)]:nullptr;
}
const IndustryTool* industry_action(sandbox_ui::Action action) {
    for (const auto& tool:industry_tools) if (tool.action==action) return &tool;
    return nullptr;
}
const IndustryTool* industry_kind(simulation::Object kind) {
    for (const auto& tool:industry_tools) if (tool.kind==kind) return &tool;
    return nullptr;
}
constexpr std::array<const char*,original::goods_count> goods_names{
    "Hemp","Ceramics","Tea","Silk","Bronzeware","Lacquerware"};
constexpr std::array<const char*,5> aux_names{"Wood","Bronze","RawSilk","Lacquer","Paper"};
// Eager constant template shared by authored Theatre drawing and picking.
constexpr std::array<simulation::Cell,16> theatre_ground_offsets=[] {
    std::array<simulation::Cell,16> cells{};
    for(int y=0;y<4;++y)for(int x=0;x<4;++x)cells[static_cast<std::size_t>(y*4+x)]={x,y};
    return cells;
}();
const char* original_difficulty_name(original::Difficulty difficulty) {
    constexpr std::array names{"Very easy","Easy","Normal","Hard","Very hard"};
    return names.at(static_cast<std::size_t>(difficulty));
}
std::uint64_t original_debt(std::int64_t funds) {
    return funds<0 ? static_cast<std::uint64_t>(-(funds+1))+1U:0U;
}
std::optional<std::uint64_t> next_original_tax_tick(std::uint64_t tick) {
    const auto remaining=simulation::original_tax_interval_ticks-tick%simulation::original_tax_interval_ticks;
    if (tick>UINT64_MAX-remaining) return {};
    return tick+remaining;
}
template<class Courier> int displayed_courier_cargo(const simulation::World& world,const Courier& courier) {
    if (courier.role==simulation::CourierRole::SaltMineCourier || courier.role==simulation::CourierRole::SupplementCaravan)
        return courier.cargo;
    if (courier.role==simulation::CourierRole::OriginalSeasonalHempGrower) return world.seasonal_hemp_grower_cargo(courier.id);
    if (courier.role==simulation::CourierRole::OriginalFoodGrower) return world.physical_food_grower_cargo(courier.id);
    if (courier.role==simulation::CourierRole::OriginalPlantationGrower)
        return world.plantation_grower_cargo(courier.id);
    return world.original_production_enabled() ?
        std::max(courier.cargo,world.original_courier_cargo(courier.id)):courier.cargo;
}
template<class Courier> int displayed_courier_reservation(const simulation::World& world,const Courier& courier) {
    if(courier.role==simulation::CourierRole::OriginalSeasonalHempGrower)
        return simulation::seasonal_hemp_reserved(&*world.seasonal_agriculture_state(),world.courier(courier.id).owner);
    if(courier.role==simulation::CourierRole::OriginalFoodGrower)
        return simulation::physical_food_grower_reservations(&*world.physical_food_growers_state(),world.courier(courier.id).owner);
    if (world.original_production_enabled() && courier.phase==simulation::CourierPhase::ToWarehouse &&
        (courier.role==simulation::CourierRole::OriginalAuxToWarehouse || courier.role==simulation::CourierRole::OriginalAuxSupplier))
        return world.original_auxiliary_cargo(courier.id);
    if (world.original_production_enabled() && courier.phase==simulation::CourierPhase::ToWarehouse &&
        processing_food_courier(courier.role))
        return world.original_food_cargo(courier.id);
    if (world.original_production_enabled() && world.original_goods_state()) {
        for (const auto& row:world.original_goods_state()->reservations)
            if (row.transfer.courier_id==courier.id)
                return row.phase==simulation::OriginalGoodsTransferPhase::Loaded ?
                    row.loaded-row.delivered-row.returned:0;
    }
    return courier.reserved;
}
void append_seasonal_hemp_lines(const simulation::World& world,simulation::BuildingId farm,
        std::vector<std::string>& lines) {
    if(!world.seasonal_agriculture_enabled())return;
    for(const auto& source:world.seasonal_agriculture_state()->hemp_farms) if(source.farm_id==farm) {
        const auto& actor=world.courier(source.courier_id);
        lines.push_back(world.agriculture_reconfiguration_enabled() ?
            "Hemp Grower: AUTHORED state-driven art":"Hemp Grower* AUTHORED marker");
        lines.push_back("Grower channel #"+std::to_string(static_cast<unsigned>(source.courier_id))+" | "+
            simulation::courier_phase_name(actor.phase));
        lines.push_back("Grown "+std::to_string(source.grown)+" | picked "+std::to_string(source.picked));
        lines.push_back("Spawned "+std::to_string(source.spawned)+" | retired "+std::to_string(source.retired));
        lines.push_back("Hemp cargo "+std::to_string(world.seasonal_hemp_grower_cargo(source.courier_id))+"/1 | return reserved "+
            std::to_string(simulation::seasonal_hemp_reserved(&*world.seasonal_agriculture_state(),farm)));
        if(source.latest_trip) {
            const auto& trip=*source.latest_trip;
            lines.push_back("Hemp Grower lifetime #"+std::to_string(trip.grower_id.value));
            lines.push_back(trip.returned_tick ? "Actual Hemp Farm return received":trip.picked_tick ?
                "Picked Hemp; physical return required":"Travelling to actual Hemp pickup");
            if(actor.route_pending)lines.push_back("Grower route blocked; begun edge and cargo retained");
        } else lines.push_back("Hemp Grower idle; no visible actor");
    }
}
WalkerPose resolved_walker_pose(const simulation::World& world,const simulation::CourierState& courier,
                               const assets::WalkerRoleVisual& visual) {
    auto pose=walker_pose(courier,world.ticks(),visual);
    pose.loaded=displayed_courier_cargo(world,courier)>0;
    return pose;
}
// Presentation palette: Poor, Neutral, Good. Simulation owns category thresholds.
constexpr std::array<SDL_Color,3> housing_palette{{{210,83,75,45},
    {204,169,81,45},{78,174,128,45}}};
bool food_market_visual(std::optional<assets::WalkerVisualRole> role) {
    return role==assets::WalkerVisualRole::Supplier || role==assets::WalkerVisualRole::Distributor;
}
const char* courier_role_label(simulation::CourierRole role) {
    switch (role) {
    case simulation::CourierRole::Clay: return "Clay";
    case simulation::CourierRole::Pottery: return "Pottery";
    case simulation::CourierRole::AuthoredLandTrader: return "AuthoredLandTrader";
    case simulation::CourierRole::Household: return "Household";
    case simulation::CourierRole::Food: return "Food";
    case simulation::CourierRole::Service: return "Service";
    case simulation::CourierRole::MarketPotteryInbound: return "MarketPotteryInbound";
    case simulation::CourierRole::MarketFoodInbound: return "MarketFoodInbound";
    case simulation::CourierRole::MarketPotteryDistribution: return "MarketPotteryDistribution";
    case simulation::CourierRole::MarketFoodDistribution: return "MarketFoodDistribution";
    case simulation::CourierRole::FireInspector: return "FireInspector";
    case simulation::CourierRole::HealthWorker: return "HealthWorker";
    case simulation::CourierRole::OriginalHempToWarehouse: return "HempToWarehouse";
    case simulation::CourierRole::OriginalFoodToMarket: return "FoodToMarket";
    case simulation::CourierRole::OriginalFoodToHouse: return "FoodToHouse";
    case simulation::CourierRole::OriginalMealsToShop: return "Dinners to Food Shop (AUTHORED)";
    case simulation::CourierRole::OriginalMealsToHouse: return "Dinners to House (AUTHORED)";
    case simulation::CourierRole::OriginalWarehouseFood: return "Warehouse Food (AUTHORED)";
    case simulation::CourierRole::SaltMineCourier: return "Salt courier (AUTHORED)";
    case simulation::CourierRole::SupplementCaravan: return "Spices caravan (AUTHORED)";
    case simulation::CourierRole::OriginalAncestor: return "Ancestor";
    case simulation::CourierRole::OriginalWater: return "Water";
    case simulation::CourierRole::OriginalDaoist: return "Daoist";
    case simulation::CourierRole::OriginalBuddhist: return "Buddhist";
    case simulation::CourierRole::OriginalConfucian: return "Confucian";
    case simulation::CourierRole::OriginalMusic: return "Music";
    case simulation::CourierRole::OriginalMusicPerformer: return "Music performer34";
    case simulation::CourierRole::OriginalVenueMusic: return "Venue Music walker36";
    case simulation::CourierRole::OriginalAcrobat: return "Acrobat";
    case simulation::CourierRole::OriginalDrama: return "Drama";
    case simulation::CourierRole::OriginalLuxuryToWarehouse: return "LuxuryToWarehouse";
    case simulation::CourierRole::OriginalAuxToWarehouse: return "MaterialToWarehouse";
    case simulation::CourierRole::OriginalAuxSupplier: return "MaterialSupplier";
    case simulation::CourierRole::OriginalPlantationGrower: return "Plantation Grower26";
    case simulation::CourierRole::OriginalFoodGrower: return "Food Grower (AUTHORED)";
    case simulation::CourierRole::OriginalSeasonalHempGrower: return "Hemp Grower (AUTHORED)";

    case simulation::CourierRole::None: return "None";
    }
    return "Unknown";
}
std::optional<original::ServiceRole> original_service_role(simulation::CourierRole role) {
    switch (role) {
    case simulation::CourierRole::HealthWorker: return original::ServiceRole::Herbalist;
    case simulation::CourierRole::Service: return original::ServiceRole::Acupuncture;
    case simulation::CourierRole::OriginalAncestor: return original::ServiceRole::Ancestor;
    case simulation::CourierRole::OriginalDaoist: return original::ServiceRole::Daoist;
    case simulation::CourierRole::OriginalBuddhist: return original::ServiceRole::Buddhist;
    case simulation::CourierRole::OriginalConfucian: return original::ServiceRole::Confucian;
    case simulation::CourierRole::OriginalMusic: return original::ServiceRole::Music;
    case simulation::CourierRole::OriginalVenueMusic: return original::ServiceRole::Music;
    case simulation::CourierRole::OriginalAcrobat: return original::ServiceRole::Acrobat;
    case simulation::CourierRole::OriginalDrama: return original::ServiceRole::Drama;
    default: return std::nullopt;
    }
}
const char* courier_good_label(simulation::Good good) {
    switch (good) {
    case simulation::Good::Clay: return "Clay";
    case simulation::Good::Pottery: return "Pottery";
    case simulation::Good::Food: return "Food";
    case simulation::Good::Goods: return "Goods";
    }
    return "Unknown";
}
const char* displayed_courier_good(const simulation::World& world,const simulation::CourierState& courier) {
    if (courier.role==simulation::CourierRole::SaltMineCourier) return courier.cargo ? "Salt":"Empty";
    if (courier.role==simulation::CourierRole::SupplementCaravan) return courier.cargo ? "Spices":"Empty";
    if(courier.role==simulation::CourierRole::OriginalSeasonalHempGrower)
        return world.seasonal_hemp_grower_cargo(courier.id) ? "Hemp":"Empty";
    if (courier.role==simulation::CourierRole::OriginalFoodGrower) {
        if (!world.physical_food_grower_cargo(courier.id)) return "Empty";
        for (const auto& farm:world.physical_food_growers_state()->farms)
            if(farm.courier_id==courier.id && farm.latest_trip) return agriculture_food_name(static_cast<std::size_t>(farm.latest_trip->crop));
        return "Unknown crop";
    }
    if (courier.role==simulation::CourierRole::OriginalPlantationGrower) {
        if (!world.plantation_grower_cargo(courier.id)) return "Empty";
        switch (world.building(courier.owner).kind) {
        case simulation::Object::OriginalTeaCuringShed237:return "Tea";
        case simulation::Object::OriginalLacquerRefinery238:return "Lacquer";
        case simulation::Object::OriginalSilkwormShed239:return "RawSilk";
        default:return "Unknown plantation cargo";
        }
    }
    if (world.original_production_enabled() &&
        (courier.role==simulation::CourierRole::OriginalAuxToWarehouse || courier.role==simulation::CourierRole::OriginalAuxSupplier)) {
        for (const auto& trip:world.original_production_state()->industry.aux_trips)
            if (trip.transfer.courier_id==courier.id && world.original_auxiliary_cargo(courier.id)>0)
                return aux_names[static_cast<std::size_t>(trip.material)];
        return "Empty";
    }
    if (world.original_production_enabled()) if (const auto good=world.original_courier_good(courier.id)) {
        switch (*good) {
        case original::Goods::Hemp:return "Hemp";
        case original::Goods::Ceramics:return "Ceramics";
        case original::Goods::Tea:return "Tea";
        case original::Goods::Silk:return "Silk";
        case original::Goods::Bronzeware:return "Bronzeware";
        case original::Goods::Lacquerware:return "Lacquerware";
        }
    }
    if (world.original_production_enabled() && (courier.role==simulation::CourierRole::OriginalHempToWarehouse ||
        courier.role==simulation::CourierRole::OriginalLuxuryToWarehouse ||
        courier.role==simulation::CourierRole::MarketPotteryInbound ||
        courier.role==simulation::CourierRole::MarketPotteryDistribution)) return "Empty";
    return courier_good_label(courier.good);
}
std::string actual_goods_courier_name(const simulation::World& world,const simulation::CourierState& courier) {
    if(processing_food_courier(courier.role))return "Physical Food courier";
    const bool distributor=courier.role==simulation::CourierRole::MarketPotteryDistribution;
    const bool supplier=courier.role==simulation::CourierRole::MarketPotteryInbound;
    if(!distributor&&!supplier)return courier_role_label(courier.role);
    std::array<bool,original::goods_count> kinds{};
    for(const auto& cargo:world.original_goods_state()->cargo)if(cargo.transfer.courier_id==courier.id&&cargo.amount>0)
        kinds[static_cast<std::size_t>(cargo.good)]=true;
    const auto count=std::count(kinds.begin(),kinds.end(),true);
    const char* role=distributor?" distributor":" supplier";
    if(!count)return std::string("Goods")+role+" (empty)";
    if(count>1)return std::string("Mixed Goods")+role;
    constexpr const char* names[]={"Hemp","Pottery","Tea","Silk","Bronzeware","Lacquerware"};
    return std::string(names[static_cast<std::size_t>(std::find(kinds.begin(),kinds.end(),true)-kinds.begin())])+role;
}
int displayed_original_stock(const simulation::World& world,simulation::BuildingId id,original::Goods good) {
    if (!world.original_goods_state()) return 0;
    for (const auto& row:world.original_goods_state()->stocks)
        if (row.building_id==id) return row.amounts[static_cast<std::size_t>(good)];
    return 0;
}
const char* storage_direction_label(assets::StorageDirection direction) {
    switch (direction) {
    case assets::StorageDirection::PosX: return "pos_x";
    case assets::StorageDirection::NegX: return "neg_x";
    case assets::StorageDirection::PosY: return "pos_y";
    case assets::StorageDirection::NegY: return "neg_y";
    }
    return "unknown";
}
std::optional<assets::StorageDirection> current_storage_direction(
        const simulation::CourierState& courier) {
    if (courier.path.size()<2 || courier.path_vertex>=courier.path.size()-1) return std::nullopt;
    const auto from=courier.path[courier.path_vertex],to=courier.path[courier.path_vertex+1];
    const auto dx=std::int64_t(to.x)-from.x,dy=std::int64_t(to.y)-from.y;
    if (dx==1 && dy==0) return assets::StorageDirection::PosX;
    if (dx==-1 && dy==0) return assets::StorageDirection::NegX;
    if (dx==0 && dy==1) return assets::StorageDirection::PosY;
    if (dx==0 && dy==-1) return assets::StorageDirection::NegY;
    return std::nullopt;
}
const char* tool_name(simulation::RulesProfile rules,int tool) {
    if (simulation::production_profile(rules)) {
        if (const auto* industry=industry_tool(tool)) return industry->recipe;
        switch (tool) {
        case 0: return "Market";
        case 1: return "Road";
        case 2: return "Clay source";
        case 3: return "Pottery";
        case 4: return "Warehouse";
        case 6: return "Remove road";
        case 7: return "Household";
        case 8: return "Farm";
        case 9: return "Service post";
        case 11: return "Fire Watch";
        case 12: return "Well";
        case 16: return "Hemp Farm";
        case 17: return "Hemp Field: select a Farm, then place an adjacent paid field";
        case 18: return "Food Farmhouse: 3x3, buy an adjacent field separately";
        case 19: return "Wheat Field: select a Food Farm, place adjacent field";
        case 20: return "Millet Field: select a Food Farm, place adjacent field";
        case 43: return "Rice Field: requires source fertility100 and an eligible paid Farmhouse";
        case 44: return "Cabbage Field: place within a paid Farmhouse work area";
        case 45: return "Soy Field: distinct Bean Curd food output; paid Farmhouse required";
        case 46: return "Ditch202: drag connected paid cells; only an operating source supplies water";
        case 47: return "Pump203: shoreline2x2; eight intake-water cells; rotate with R";
        case 48: return "Remove installed Ditch; no refund; disconnected sections lose water";
        case 49: return "Fishing Quay31: oriented2x2 shore body plus dock; R rotates";
        case 50: return "Hunters Tent33: paid2x2 source; physical hunter and finite prey";
        case 53: return "Salt Mine37: authored2x2; finite16 Salt;80 staffed ticks per portion";
        case 51: return "Mill53: real ingredients; staffed processing; graded Dinners";
        case 52: return "Food Shop66: cardinal-adjacent to one paid Market; physical meals";
        case 21: return "Ancestor Shrine: 2x2, staffed visitors grant Ancestor access";
        case 22: return "Water Well: 2x2, staffed actual visits supply water";
        case 23: return "Daoist: 2x2, staffed actual visits supply religion";
        case 24: return "Buddhist: 2x2, staffed actual visits supply religion";
        case 25: return "Confucian: 3x3, staffed actual visits supply religion";
        case 26: return "Music School: experimental direct school-to-House visits";
        case 27: return "Acrobat School: experimental direct school-to-House visits";
        case 28: return "Drama School: experimental direct school-to-House visits";
        case 41: return "Elite plot: paid2x2; free4x4 growth area needed for first residents";
        case 42: return "Theatre75: paid4x4; actual Music arrival; no House effect";

        default: return "Select";
        }
    }
    switch (tool) {
    case 1: return "Road";
    case 2: return "Workshop";
    case 3: return "Warehouse";
    default: return "Select";
    }
}
const char* object_name(simulation::Object object) {
    switch (object) {
    case simulation::Object::Empty: return "Empty";
    case simulation::Object::Road: return "Road";
    case simulation::Object::Workshop: return "Workshop";
    case simulation::Object::Warehouse: return "Warehouse";
    case simulation::Object::ClaySource: return "Clay source";
    case simulation::Object::Pottery: return "Pottery";
    case simulation::Object::Household: return "Household";
    case simulation::Object::OriginalElitePlot: return "Elite plot (2x2; needs4x4)";
    case simulation::Object::OriginalEliteHouse: return "Elite house (4x4)";
    case simulation::Object::Farm: return "Farm";
    case simulation::Object::ServicePost: return "Service post";
    case simulation::Object::Market: return "Market";
    case simulation::Object::Well: return "Well";
    case simulation::Object::OriginalInfluenceSource: return "Well72 influence source";
    case simulation::Object::HealthPost: return "Health Post";
    case simulation::Object::FireWatch: return "Fire Watch";
    case simulation::Object::OriginalHempFarm: return "Hemp Farm";
    case simulation::Object::OriginalHempField: return "Hemp Field";
    case simulation::Object::OriginalFoodFarm: return "Food Farmhouse";
    case simulation::Object::OriginalWheatField: return "Wheat Field";
    case simulation::Object::OriginalMilletField: return "Millet Field";
    case simulation::Object::OriginalRiceField: return "Rice Field";
    case simulation::Object::OriginalCabbageField: return "Cabbage Field";
    case simulation::Object::OriginalSoybeanField: return "Soy Field (Bean Curd)";
    case simulation::Object::OriginalAncestorShrine214: return "Ancestor Shrine";
    case simulation::Object::OriginalWaterWell72: return "Water Well";
    case simulation::Object::OriginalDaoistShrine215: return "Daoist";
    case simulation::Object::OriginalBuddhistShrine217: return "Buddhist";
    case simulation::Object::OriginalConfucianAcademy219: return "Confucian";
    case simulation::Object::OriginalMusicSchool211: return "Music School";
    case simulation::Object::OriginalAcrobatSchool212: return "Acrobat School";
    case simulation::Object::OriginalDramaSchool213: return "Drama School";
    case simulation::Object::OriginalIrrigationPump: return "Irrigation Pump203";
    case simulation::Object::OriginalTheatre75: return "Theatre Pavilion75 (4x4)";
    case simulation::Object::OriginalFishingQuay: return "Fishing Quay";
    case simulation::Object::OriginalHuntersTent: return "Hunters Tent";
    case simulation::Object::OriginalSaltMine37: return "Salt Mine37 (AUTHORED)";
    case simulation::Object::OriginalMill53: return "Mill53 (AUTHORED)";
    case simulation::Object::OriginalFoodShop66: return "Food Shop66 (AUTHORED)";
    case simulation::Object::OriginalLoggingShed38:
    case simulation::Object::OriginalBronzeSmelter39:
    case simulation::Object::OriginalBronzewareMaker42:
    case simulation::Object::OriginalLacquerwareMaker44:
    case simulation::Object::OriginalPaperMaker45:
    case simulation::Object::OriginalWeaver47:
    case simulation::Object::OriginalTeaCuringShed237:
    case simulation::Object::OriginalLacquerRefinery238:
    case simulation::Object::OriginalSilkwormShed239:
    case simulation::Object::OriginalTeaBush26:
    case simulation::Object::OriginalLacquerTree27:
    case simulation::Object::OriginalMulberryTree28:
        return industry_kind(object)->name;

    }
    return "Unknown";
}
const char* normal_agriculture_name(simulation::Object object) {
    switch(object) {
    case simulation::Object::OriginalFoodFarm:return "Food Farm";
    case simulation::Object::OriginalHempFarm:return "Hemp Farm";
    case simulation::Object::OriginalTeaCuringShed237:return "Tea Curing Shed";
    case simulation::Object::OriginalLacquerRefinery238:return "Lacquer Refinery";
    case simulation::Object::OriginalSilkwormShed239:return "Silkworm Shed";
    case simulation::Object::OriginalHuntersTent:return "Hunters Tent";
    case simulation::Object::OriginalSaltMine37:return "Salt Mine";
    case simulation::Object::OriginalMill53:return "Mill";
    case simulation::Object::OriginalFoodShop66:return "Food Shop";
    default:return object_name(object);
    }
}
simulation::CommandType command_type(simulation::RulesProfile rules,int tool,bool influence=false) {
    if (simulation::production_profile(rules)) {
        if (const auto* industry=industry_tool(tool)) return industry->command;
        switch (tool) {
        case 0: return simulation::CommandType::PlaceMarket;
        case 1: return simulation::CommandType::PlaceRoad;
        case 2: return simulation::CommandType::PlaceClaySource;
        case 3: return simulation::CommandType::PlacePottery;
        case 4: return simulation::CommandType::PlaceWarehouse;
        case 6: return simulation::CommandType::RemoveRoad;
        case 8: return simulation::CommandType::PlaceFarm;
        case 9: return simulation::CommandType::PlaceServicePost;
        case 11: return simulation::CommandType::PlaceFireWatch;
        case 12: return influence ? simulation::CommandType::PlaceOriginalInfluenceSource:
            simulation::CommandType::PlaceWell;
        case 13: return simulation::CommandType::PlaceHealthPost;
        case 15: return simulation::CommandType::PlaceRamp;
        case 14: return simulation::CommandType::PlaceBridge;
        case 16: return simulation::CommandType::PlaceOriginalHempFarm;
        case 17: return simulation::CommandType::PlaceOriginalHempField;
        case 18: return simulation::CommandType::PlaceOriginalFoodFarm;
        case 19: return simulation::CommandType::PlaceOriginalWheatField;
        case 20: return simulation::CommandType::PlaceOriginalMilletField;
        case 43: return simulation::CommandType::PlaceOriginalRiceField;
        case 44: return simulation::CommandType::PlaceOriginalCabbageField;
        case 45: return simulation::CommandType::PlaceOriginalSoybeanField;
        case 46: return simulation::CommandType::PlaceIrrigationDitch;
        case 47: return simulation::CommandType::PlaceIrrigationPump;
        case 48: return simulation::CommandType::RemoveIrrigationDitch;
        case 49: return simulation::CommandType::PlaceOriginalFishingQuay;
        case 50: return simulation::CommandType::PlaceOriginalHuntersTent;
        case 51: return simulation::CommandType::PlaceOriginalMill;
        case 52: return simulation::CommandType::PlaceOriginalFoodShop;
        case 53: return simulation::CommandType::PlaceOriginalSaltMine;
        case 21: return simulation::CommandType::PlaceOriginalAncestorShrine;
        case 22: return simulation::CommandType::PlaceOriginalWaterWell;
        case 23: return simulation::CommandType::PlaceOriginalDaoistShrine;
        case 24: return simulation::CommandType::PlaceOriginalBuddhistShrine;
        case 25: return simulation::CommandType::PlaceOriginalConfucianAcademy;
        case 26: return simulation::CommandType::PlaceOriginalMusicSchool;
        case 27: return simulation::CommandType::PlaceOriginalAcrobatSchool;
        case 28: return simulation::CommandType::PlaceOriginalDramaSchool;
        case 41: return simulation::CommandType::PlaceOriginalElitePlot;
        case 42: return simulation::CommandType::PlaceOriginalTheatre;

        default: return simulation::CommandType::PlaceHousehold;
        }
    }
    switch (tool) {
    case 1: return simulation::CommandType::PlaceRoad;
    case 2: return simulation::CommandType::PlaceWorkshop;
    default: return simulation::CommandType::PlaceWarehouse;
    }
}
const char* profile_title(simulation::RulesProfile rules) {
    switch (rules) {
    case simulation::RulesProfile::LogisticsV1: return "Logistics v1";
    case simulation::RulesProfile::ProductionV2: return "Production v2";
    case simulation::RulesProfile::HouseholdV3: return "Household v3";
    case simulation::RulesProfile::SettlementV4: return "Settlement v4";
    case simulation::RulesProfile::IndustryV5: return "Industry v5";
    case simulation::RulesProfile::CityV6: return "City v6";
    case simulation::RulesProfile::CityV7: return "City v7";
    case simulation::RulesProfile::CityV8: return "City v8";
    case simulation::RulesProfile::CityV9: return "City v9";
    case simulation::RulesProfile::CityV10: return "City v10";
    case simulation::RulesProfile::CityV11: return "City v11";
    case simulation::RulesProfile::CityV12: return "City v12";
    case simulation::RulesProfile::CityV14: return "City v14";
    case simulation::RulesProfile::CityV16: return "City v16";
    case simulation::RulesProfile::CityV15: return "City v15";
    case simulation::RulesProfile::CityV13: return "City v13";
    }
    return "Sandbox";
}

std::optional<int> grouped_tool_id(sandbox_ui::Action action) {
    using A=sandbox_ui::Action;
    if(const auto* industry=industry_action(action))return 29+static_cast<int>(industry-industry_tools.data());
    static constexpr std::pair<A,int> tools[]={{A::Market,0},{A::Road,1},{A::Clay,2},{A::Pottery,3},
        {A::Warehouse,4},{A::Select,5},{A::RemoveRoad,6},{A::Household,7},{A::Farm,8},{A::ServicePost,9},
        {A::FireWatch,11},{A::Well,12},{A::HealthPost,13},{A::Bridge,14},{A::Ramp,15},
        {A::OriginalHempFarm,16},{A::OriginalHempField,17},{A::OriginalFoodFarm,18},
        {A::OriginalWheatField,19},{A::OriginalMilletField,20},{A::OriginalAncestorShrine,21},
        {A::OriginalWaterWell,22},{A::OriginalDaoistShrine,23},{A::OriginalBuddhistShrine,24},
        {A::OriginalConfucianAcademy,25},{A::OriginalMusicSchool,26},{A::OriginalAcrobatSchool,27},
        {A::OriginalDramaSchool,28},{A::OriginalElitePlot,41},{A::OriginalTheatre,42},
        {A::OriginalRiceField,43},{A::OriginalCabbageField,44},{A::OriginalSoybeanField,45},
        {A::IrrigationDitch,46},{A::IrrigationPump,47},{A::RemoveIrrigationDitch,48},
        {A::OriginalFishingQuay,49},{A::OriginalHuntersTent,50},{A::OriginalMill,51},
        {A::OriginalFoodShop,52},{A::OriginalSaltMine,53}};
    for(const auto& [candidate,tool]:tools)if(candidate==action)return tool;
    return std::nullopt;
}
const char* grouped_action_name(sandbox_ui::Action action) {
    using A=sandbox_ui::Action;
    if(const auto* industry=industry_action(action))return industry->name;
    switch(action) {
    case A::Select:return "Select";case A::Road:return "Road";
    case A::OriginalMill:return "Mill";case A::OriginalFoodShop:return "Food Shop";
    case A::OriginalSaltMine:return "Salt Mine";case A::OriginalElitePlot:return "Elite plot";
    case A::Well:return "Influence Well";
    case A::HealthPost:return "Herbalist";case A::ServicePost:return "Acupuncture";
    case A::OriginalSoybeanField:return "Soy / Bean Curd";case A::OriginalConfucianAcademy:return "Academy";
    case A::IrrigationPump:return "Pump";case A::IrrigationDitch:return "Ditch";
    case A::RemoveRoad:return "Remove Road";case A::RemoveIrrigationDitch:return "Remove Ditch";
    case A::RotateIrrigationPump:return "Rotate Pump";case A::RotateFishingQuay:return "Rotate Quay";
    case A::IrrigationOverlay:return "Irrigation view";case A::Desirability:return "Desirability";
    case A::CycleMillRecipe:return "Recipe grade";case A::ConfigureSupplementImport:return "Bind gateway";
    case A::ImportSpices:return "Order Spices";case A::CycleFoodRoute:return "Next Food route";
    case A::PreviousFoodRoute:return "Prior Food route";case A::Bridge:return "Bridge";case A::Ramp:return "Ramp";
    case A::Reset:return "Reset camera";
    default:break;
    }
    if(const auto tool=grouped_tool_id(action))if(const auto kind=simulation::placed_object(command_type(simulation::RulesProfile::CityV16,*tool)))return object_name(*kind);
    return "Action";
}
std::string shore_roles_label(const simulation::ShorePlacementCell& cell) {
    using R=simulation::ShoreCellRole;std::string result;
    for(const auto& [role,label]:std::array<std::pair<R,char>,5>{{{R::Body,'B'},{R::Water,'W'},{R::Land,'L'},{R::Dock,'D'},{R::Seed,'S'}}})
        if(cell.has_role(role))result+=label;
    return result;
}
std::string shore_checks_label(std::uint32_t mask) {
    using C=simulation::ShoreCellCheck;std::string result;
    constexpr std::array checks{
        std::pair{C::InBounds,"map bounds"},std::pair{C::Boundary,"source boundary"},
        std::pair{C::WaterPermission,"qualified water"},std::pair{C::LandPermission,"permitted land"},
        std::pair{C::Unprotected,"Original protection"},std::pair{C::ZeroHeight,"zero source height"},
        std::pair{C::RawTerrain,"source terrain"},std::pair{C::NoInfrastructure,"bridge/ramp/passage"},
        std::pair{C::NoFixedPassage,"fixed passage"},std::pair{C::NoOwner,"paid owner"},std::pair{C::Empty,"empty cell"},
        std::pair{C::NoDitch,"paid Ditch"},std::pair{C::NoActor,"actor or begun edge"},std::pair{C::NoWorker,"worker or begun edge"}};
    for(const auto& [check,label]:checks)if(mask&static_cast<std::uint32_t>(check)) {
        if(!result.empty())result+=", ";result+=label;
    }
    return result;
}

std::string joined_buildings(const std::vector<simulation::Object>& kinds) {
    std::string result;
    for (std::size_t i=0;i<kinds.size();++i) {
        if (i) result+=i+1==kinds.size() ? " and ":", ";
        result+=simulation::starter_building_name(kinds[i]);
    }
    return result;
}
}

std::unique_ptr<SandboxView> SandboxView::create_original_fire_protection(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original fire-protection difficulty");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalFireProtectionRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}
std::unique_ptr<SandboxView> SandboxView::create_original_sustainable_economy(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original sustainable-economy difficulty");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalSustainableRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}
std::unique_ptr<SandboxView> SandboxView::create_original_cardinal_water(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original cardinal-water difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule14 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalCardinalWaterRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}
std::unique_ptr<SandboxView> SandboxView::create_original_market_logistics(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original market-logistics difficulty");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalMarketLogisticsRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_inspector_coordination(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original Inspector-coordination difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule15 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalInspectorCoordinationRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}
std::unique_ptr<SandboxView> SandboxView::create_original_deadline_fire_dispatch(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original deadline-fire-dispatch difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule16 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalDeadlineFireDispatchRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_deadline_service_dispatch(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original deadline-service-dispatch difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule17 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalDeadlineServiceDispatchRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_deadline_food_dispatch(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original deadline-food-dispatch difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule18 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalDeadlineFoodDispatchRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_music_venues(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original music-venue difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule22 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalMusicVenuesRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_venue_house_service(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original venue-House-service difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule23 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalVenueHouseServiceRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_agriculture(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original Agriculture difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule24 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalAgricultureRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_plantations(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original Agriculture difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule25 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalPlantationsRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_irrigation(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original Irrigation difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule26 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalIrrigationRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_playable_agriculture(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Playable Agriculture difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule27 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kPlayableAgricultureRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_agriculture_reconfiguration(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Agriculture reconfiguration difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule36 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kAgricultureReconfigurationRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_irrigated_harvest(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Irrigated harvest difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule37 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kIrrigatedHarvestRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_quality_aware_food_dispatch(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid quality-aware Food difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule38 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kQualityAwareFoodDispatchRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_hemp_reconfiguration(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Hemp reconfiguration difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule42 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kHempReconfigurationRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_advanced_food_logistics(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Advanced Food logistics difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule41 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kAdvancedFoodLogisticsRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_salt_spices_meals(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Salt and Spices difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule40 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kSaltSpicesMealsRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_complete_agriculture_reconfiguration(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid complete Agriculture reconfiguration difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule39 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kCompleteAgricultureReconfigurationRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_food_warehouses(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Food warehouses difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule35 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kFoodWarehousesRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_food_processing(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Food processing difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule34 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kFoodProcessingRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_irrigation_productivity(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Irrigation Productivity difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule33 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kIrrigationProductivityRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_seasonal_agriculture(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Seasonal Agriculture difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule32 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kSeasonalAgricultureRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_physical_food_growers(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Physical Food Growers difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule31 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kPhysicalFoodGrowersRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;return result;
}

std::unique_ptr<SandboxView> SandboxView::create_multi_field_agriculture(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Multi-field Agriculture difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule30 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kMultiFieldAgricultureRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_playable_hunting(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Playable Hunting difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule29 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kPlayableHuntingRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_playable_fishing(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid Playable Fishing difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule28 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kPlayableFishingRuleVersion,true));
    result->original_requested_difficulty_=difficulty;result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_original_safe_demolition(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original safe-demolition difficulty");
    if (session.input_sha256.empty())
        throw std::invalid_argument("Rule19 requires a source-bound map session");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalSafeDemolitionRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

std::unique_ptr<SandboxView> SandboxView::create_authored_land_trade(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid authored trade model difficulty");
    if (session.input_sha256.empty()) throw std::invalid_argument("Rule21 requires a source-bound map session");
    auto result=std::make_unique<SandboxView>(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kAuthoredLandTradeRuleVersion);
    result->original_requested_difficulty_=difficulty;
    return result;
}

SandboxView::SandboxView(maps::StoredMapSession session,bool demo,simulation::RulesProfile rules,
                         std::uint32_t rule_version)
    : SandboxView(std::move(session),demo,rules,rule_version,false) {}

#if defined(OPENEMPEROR_ORIGINAL_ECONOMY_SAVE_FIXTURE)
std::unique_ptr<SandboxView> SandboxView::create_original_economy_save_fixture(
        maps::StoredMapSession session) {
    return std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalEconomyRuleVersion,true));
}
std::unique_ptr<SandboxView> SandboxView::create_original_influence_save_fixture(
        maps::StoredMapSession session) {
    return std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalInfluenceRuleVersion,true));
}
std::unique_ptr<SandboxView> SandboxView::create_original_goods_save_fixture(
        maps::StoredMapSession session) {
    return std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalGoodsRuleVersion,true));
}
std::unique_ptr<SandboxView> SandboxView::create_original_production_save_fixture(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty) {
    return create_original_production(std::move(session),difficulty);
}
#endif

std::unique_ptr<SandboxView> SandboxView::create_original_production(
        maps::StoredMapSession session,std::optional<original::Difficulty> difficulty,bool paid_starter) {
    if (difficulty && static_cast<std::size_t>(*difficulty)>=original::difficulty_count)
        throw std::invalid_argument("Invalid original production difficulty");
    auto result=std::unique_ptr<SandboxView>(new SandboxView(std::move(session),false,
        simulation::RulesProfile::CityV16,simulation::kOriginalProductionRuleVersion,true));
    result->original_requested_difficulty_=difficulty;
    result->original_paid_starter_=paid_starter;
    return result;
}

SandboxView::SandboxView(maps::StoredMapSession session,bool demo,simulation::RulesProfile rules,
                         std::uint32_t rule_version,bool original_save_fixture)
    : geometry_(session.map.declared_map_size),background_(std::move(session.plan)),demo_(demo),
      rules_(rules),requested_rule_version_(rule_version ? rule_version:
          simulation::current_rule_version(rules)),original_save_fixture_(original_save_fixture),
      original_map_(std::move(session.map)),
      expected_map_input_sha256_(std::move(session.input_sha256)) {
    if (!geometry_.supported) throw std::invalid_argument("sandbox requires supported map geometry");
    if (!simulation::rule_version_supported(rules_,requested_rule_version_))
        throw std::invalid_argument("unsupported sandbox rule version");
    if (simulation::original_economy_enabled(rules_,requested_rule_version_) && !original_save_fixture_)
        throw std::invalid_argument(simulation::original_production_enabled(rules_,requested_rule_version_) ?
            "Original economy requires its explicit optional entry" :
            "Rule 7 original economy runtime is not available yet; "
            "use --sandbox-original-economy-check for developer diagnostics");
    if (original_save_fixture_ && (demo_ ||
        !simulation::original_economy_enabled(rules_,requested_rule_version_)))
        throw std::invalid_argument("Original economy save fixture requires explicit rule 7 without a starter");
    if (simulation::production_profile(rules_)) tool_=5;
}
SandboxView::~SandboxView() { shutdown(); }

void SandboxView::configure_save(std::filesystem::path root,std::filesystem::path map,
                                 std::filesystem::path save,
                                 std::optional<persistence::SaveDocument> initial) {
    if (initial && (simulation::original_economy_enabled(initial->world.profile,
            initial->world.rule_version)!=original_save_fixture_ ||
            (original_save_fixture_ && initial->world.rule_version!=requested_rule_version_)))
        throw std::invalid_argument("Original economy saves require the explicit scheduler-only development fixture");
    if(initial && (simulation::source_cell_ramps_enabled(rules_,requested_rule_version_) ||
        simulation::source_cell_ramps_enabled(initial->world.profile,initial->world.rule_version)) &&
        (initial->world.profile!=rules_ || initial->world.rule_version!=requested_rule_version_))
        throw std::invalid_argument("Authored source-cell ramp saves require exact explicit rule20");
    if(initial && (requested_rule_version_==simulation::kAuthoredLandTradeRuleVersion ||
        initial->world.rule_version==simulation::kAuthoredLandTradeRuleVersion) &&
        (initial->world.profile!=rules_ || initial->world.rule_version!=requested_rule_version_))
        throw std::invalid_argument("Authored land trade saves require exact explicit rule21");
    if(initial && requested_rule_version_==simulation::kAuthoredLandTradeRuleVersion && original_requested_difficulty_ &&
        (!initial->world.land_trade || initial->world.land_trade->model_source.difficulty!=*original_requested_difficulty_))
        throw std::invalid_argument("Requested trade model difficulty differs from saved difficulty");
    if (initial && original_production_fixture() && original_requested_difficulty_ &&
        (!initial->world.original_economy || !initial->world.original_economy->model_source ||
         initial->world.original_economy->model_source->difficulty!=*original_requested_difficulty_))
        throw std::invalid_argument("Requested original difficulty differs from saved difficulty");
    data_root_=std::move(root); map_relative_=std::move(map); save_path_=std::move(save);
    initial_save_=std::move(initial);
}

void SandboxView::save_now() {
    if (save_path_.empty()) throw std::runtime_error("No sandbox save path configured");
    const auto document=capture_save_document();
    persistence::write_save(save_path_,document,data_root_,buildable_mask_);
    saved_tick_=world_->ticks(); saved_command_=world_->command_sequence();
    ++save_generation_;
    last_message_="Saved tick "+std::to_string(world_->ticks());
}

persistence::SaveDocument SandboxView::capture_save_document() const {
    performance::ScopedTimer timer(performance::Timing::AutosaveCapture);
    if (!world_ || data_root_.empty() || map_relative_.empty())
        throw std::runtime_error("sandbox has no valid save context");
    return persistence::make_document(data_root_,map_relative_,buildable_mask_,*world_);
}

bool SandboxView::recovery_safe_point() const {
    return (!original_influence_fixture() || original_production_fixture()) && world_ && !budget_warning_ && !pending_demolition_ && !road_start_ && !irrigation_start_ && !bridge_start_ && !ramp_start_ && !map_pressed_ && !ui_pressed_ &&
        !pending_command_ && !pending_road_;
}

void SandboxView::load_now() {
    if (save_path_.empty()) throw std::runtime_error("No sandbox save path configured");
    persistence::validate_save_target(save_path_,data_root_);
    const auto document=persistence::read_save(save_path_);
    if (document.map_relative!=map_relative_ || document.world.profile!=rules_)
        throw std::runtime_error("Save map or rules differ from current sandbox");
    if (simulation::original_economy_enabled(document.world.profile,
            document.world.rule_version)!=original_save_fixture_ ||
            (original_save_fixture_ && document.world.rule_version!=requested_rule_version_))
        throw std::runtime_error("Original economy saves require the explicit scheduler-only development fixture");
    if((world_->source_cell_ramps_supported() ||
        simulation::source_cell_ramps_enabled(document.world.profile,document.world.rule_version)) &&
        document.world.rule_version!=world_->rule_version())
        throw std::runtime_error("Authored source-cell ramp saves require exact running rule20");
    if ((world_->authored_land_trade_enabled() || document.world.rule_version==simulation::kAuthoredLandTradeRuleVersion) &&
        document.world.rule_version!=world_->rule_version())
        throw std::runtime_error("Authored land trade saves require exact running rule21");
    if(world_->authored_land_trade_enabled() && (!document.world.land_trade ||
        document.world.land_trade->model_source!=world_->land_trade_state()->model_source))
        throw std::runtime_error("Saved trade model identity/difficulty differs from this session");
    if (original_production_fixture() &&
        (!document.world.original_economy || !document.world.original_economy->model_source ||
         document.world.original_economy->model_source->difficulty!=world_->original_rules_model()->difficulty() ||
         (original_requested_difficulty_ &&
          document.world.original_economy->model_source->difficulty!=*original_requested_difficulty_)))
        throw std::runtime_error("Saved original difficulty differs from this running session");
    auto replacement=world_->authored_land_trade_enabled() ?
        persistence::restore_authored_land_trade(document,data_root_,buildable_mask_) : world_->source_cell_ramps_supported() ?
        persistence::restore_authored_source_cell_ramps(document,data_root_,buildable_mask_) : hemp_reconfiguration() ?
        persistence::restore_hemp_reconfiguration(document,data_root_,buildable_mask_) : advanced_food_logistics() ?
        persistence::restore_advanced_food_logistics(document,data_root_,buildable_mask_) : salt_spices_meals() ?
        persistence::restore_salt_spices_meals(document,data_root_,buildable_mask_) : complete_agriculture_reconfiguration() ?
        persistence::restore_complete_agriculture_reconfiguration(document,data_root_,buildable_mask_) : quality_aware_food_dispatch() ?
        persistence::restore_quality_aware_food_dispatch(document,data_root_,buildable_mask_) : irrigated_harvest() ?
        persistence::restore_irrigated_harvest(document,data_root_,buildable_mask_) : agriculture_reconfiguration() ?
        persistence::restore_agriculture_reconfiguration(document,data_root_,buildable_mask_) : food_warehouses() ?
        persistence::restore_food_warehouses(document,data_root_,buildable_mask_) : food_processing() ?
        persistence::restore_food_processing(document,data_root_,buildable_mask_) : irrigation_productivity() ?
        persistence::restore_irrigation_productivity(document,data_root_,buildable_mask_) : seasonal_agriculture() ?
        persistence::restore_seasonal_agriculture(document,data_root_,buildable_mask_) : physical_food_growers() ?
        persistence::restore_physical_food_growers(document,data_root_,buildable_mask_) : multi_field_agriculture() ?
        persistence::restore_multi_field_agriculture(document,data_root_,buildable_mask_) : playable_hunting() ?
        persistence::restore_playable_hunting(document,data_root_,buildable_mask_) : playable_fishing() ?
        persistence::restore_playable_fishing(document,data_root_,buildable_mask_) : playable_agriculture() ?
        persistence::restore_playable_agriculture(document,data_root_,buildable_mask_) : original_irrigation() ?
        persistence::restore_original_irrigation(document,data_root_,buildable_mask_) : original_plantations() ?
        persistence::restore_original_plantations(document,data_root_,buildable_mask_) : original_agriculture() ?
        persistence::restore_original_agriculture(document,data_root_,buildable_mask_) : original_venue_house_service() ?
        persistence::restore_original_venue_house_service(document,data_root_,buildable_mask_) : original_music_venues() ?
        persistence::restore_original_music_venues(document,data_root_,buildable_mask_) : original_safe_demolition() ?
        persistence::restore_original_safe_demolition(document,data_root_,buildable_mask_) : original_deadline_food_dispatch() ?
        persistence::restore_original_deadline_food_dispatch(document,data_root_,buildable_mask_) : original_deadline_service_dispatch() ?
        persistence::restore_original_deadline_service_dispatch(document,data_root_,buildable_mask_) : original_deadline_fire_dispatch() ?
        persistence::restore_original_deadline_fire_dispatch(document,data_root_,buildable_mask_) : original_inspector_coordination() ?
        persistence::restore_original_inspector_coordination(document,data_root_,buildable_mask_) : original_cardinal_water() ?
        persistence::restore_original_cardinal_water(document,data_root_,buildable_mask_) : original_market_logistics() ?
        persistence::restore_original_market_logistics(document,data_root_,buildable_mask_) : original_sustainable_economy() ?
        persistence::restore_original_sustainable_economy(document,data_root_,buildable_mask_) : original_fire_protection() ?
        persistence::restore_original_fire_protection(document,data_root_,buildable_mask_) : original_production_fixture() ?
        persistence::restore_original_production_development(document,data_root_,buildable_mask_) : original_goods_fixture() ?
        persistence::restore_original_goods_development(document,data_root_,buildable_mask_) : original_influence_fixture() ?
        persistence::restore_original_influence_development(document,data_root_,buildable_mask_) : original_save_fixture_ ?
        persistence::restore_original_economy_development(document,data_root_,buildable_mask_) :
        persistence::restore_save(document,data_root_,buildable_mask_);
    auto candidate=std::make_unique<simulation::World>(std::move(replacement));
    background_.set_original_road_ground(candidate->map_permissions());
    world_=std::move(candidate);
    if(advanced_food_logistics()) {
        // Transient owner choices and actor IDs belong to the previous World,
        // even when a loaded save happens to reuse its tick and sequence.
        supplement_binding_mill_.reset();production_actions_.reset();processing_placement_.reset();
        clear_visual_selection();
    }
    placement_parents_={};agriculture_placement_.reset();shore_placement_.reset();prepared_tool_preview_.reset();tool_context_world_=nullptr;
    prepare_original_field_order(true);
    prepare_source_cell_ramp_visuals();
    refresh_ramp_visual_topology();
    prepare_original_road_visuals();
    road_connectivity_report_.reset();
    road_connectivity_world_=nullptr;
    road_connectivity_courier_.reset();
    update_window_title();
    supplement_binding_mill_.reset();
    clear_visual_selection(); visual_hits_.clear(); visual_frame_valid_=false;
    saved_tick_=world_->ticks(); saved_command_=world_->command_sequence();
    cancel_gesture();
    if (simulation::water_profile(rules_)) {
        // A loaded branch can have the same revision and different Well positions.
        water_preview_cell_.reset();
        predicted_water_.reset();
        predicted_well_coverage_.reset();
        hover_dirty_=true;
    }
    if (selected_ && !world_->building_owner_at(*selected_)) selected_.reset();
    clock_.pause_and_reset();
    demo_origin_.reset();
    last_message_="Loaded tick "+std::to_string(world_->ticks())+" (paused)"+
        (document.migrated_from_schema1 ?
            (rules_==simulation::RulesProfile::ProductionV2 ?
                "; save schema 1 migrated to rules 2 in memory":
                "; save schema 1 migrated in memory") : "");
    if (original_production_fixture()) ++load_generation_;
}

void SandboxView::initialize(SDL_Window* window,SDL_Renderer* renderer) {
    const bool fresh=!initial_save_;
    window_=window;
    renderer_=renderer;
    update_layout(false);
    background_.set_debug_diagnostics(debug_open_);
    background_.initialize(renderer_);
    background_.set_landscape_mode(LandscapeDebugMode::Regenerated);
    std::vector<std::string> builtin_errors;
    if (!walker_manifest_.empty()) {
        const auto manifest=walker_manifest_; const auto source=walker_source_;
        walker_manifest_.clear();
        try { set_walker_visuals(manifest,source); }
        catch (const std::exception& error) {
            if (source!=VisualProfileSource::Builtin) throw;
            set_walker_visuals({});
            builtin_errors.push_back(std::string("Built-in walker preview could not be loaded; using markers: ")+error.what());
        }
    }
    if (!building_manifest_.empty()) {
        const auto manifest=building_manifest_; const auto source=building_source_;
        building_manifest_.clear();
        try { set_building_visuals(manifest,source); }
        catch (const std::exception& error) {
            if (source!=VisualProfileSource::Builtin) throw;
            set_building_visuals({});
            builtin_errors.push_back(std::string("Built-in building preview could not be loaded; using markers: ")+error.what());
        }
    }
    if (!road_manifest_.empty()) {
        const auto manifest=road_manifest_; const auto source=road_source_;
        road_manifest_.clear();
        try { set_road_visuals(manifest,source); }
        catch (const std::exception& error) {
            if (source!=VisualProfileSource::Builtin) throw;
            set_road_visuals({});
            builtin_errors.push_back(std::string("Built-in road preview could not be loaded; using fallback tiles: ")+error.what());
        }
    }
    if (!fire_manifest_.empty()) {
        const auto manifest=fire_manifest_;const auto source=fire_source_;
        fire_manifest_.clear();
        set_fire_visuals(manifest,source);
    }
    prepare_fire_inspector_extension();
    prepare_market_walker_extension();
    prepare_service_walker_extension();
    prepare_health_walker_extension();
    buildable_mask_=maps::make_sandbox_buildable_mask(background_.plan(),geometry_);
    const auto active_version=initial_save_ ? initial_save_->world.rule_version:
        requested_rule_version_;
    std::shared_ptr<const simulation::MapPermissions> permissions;
    if (maps::map_rules_policy_version(rules_,active_version))
        permissions=maps::load_sandbox_map_permissions(original_map_,background_.plan(),
            geometry_,buildable_mask_,initial_save_ ?
                initial_save_->map_permissions_policy_version:
                maps::map_rules_policy_version(rules_,active_version),expected_map_input_sha256_);
    std::shared_ptr<const simulation::OriginalTerrainFacts> terrain;
    if (original_agriculture()) {
        terrain=playable_hunting() ? persistence::prepare_playable_hunting_terrain_facts(data_root_,map_relative_):
            playable_fishing() ? persistence::prepare_playable_fishing_terrain_facts(data_root_,map_relative_):
            original_irrigation() ? persistence::prepare_original_irrigation_terrain_facts(data_root_,map_relative_):
            persistence::prepare_original_agriculture_terrain_facts(data_root_,map_relative_);
        if (terrain->source_map_sha256()!=expected_map_input_sha256_)
            throw std::runtime_error("Original map changed before Agriculture terrain preparation");
    }
    else if (original_cardinal_water() || original_inspector_coordination() || original_deadline_fire_dispatch() || original_deadline_service_dispatch() || original_deadline_food_dispatch() || original_safe_demolition() || original_music_venues())
        terrain=std::make_shared<const simulation::OriginalTerrainFacts>(
            original_map_.terrain_raw.values,expected_map_input_sha256_);
    std::shared_ptr<const simulation::LandTradeBoundaryFacts> supplement_boundary;
    if (salt_spices_meals()) {
        supplement_boundary=persistence::prepare_land_trade_boundary_facts(data_root_,map_relative_);
        if (!terrain || supplement_boundary->source_map_sha256()!=terrain->source_map_sha256() ||
            supplement_boundary->source_map_sha256()!=expected_map_input_sha256_)
            throw std::runtime_error("Supplement boundary and terrain must bind the exact selected source map");
    }
    original_map_={};
    if (initial_save_) {
        world_=std::make_unique<simulation::World>(active_version==simulation::kAuthoredLandTradeRuleVersion ?
            persistence::restore_authored_land_trade(*initial_save_,data_root_,buildable_mask_,std::move(permissions)) :
            simulation::source_cell_ramps_enabled(rules_,active_version) ?
            persistence::restore_authored_source_cell_ramps(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions)) : hemp_reconfiguration() ?
            persistence::restore_hemp_reconfiguration(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain),std::move(supplement_boundary)) : advanced_food_logistics() ?
            persistence::restore_advanced_food_logistics(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain),std::move(supplement_boundary)) : salt_spices_meals() ?
            persistence::restore_salt_spices_meals(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain),std::move(supplement_boundary)) : complete_agriculture_reconfiguration() ?
            persistence::restore_complete_agriculture_reconfiguration(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : quality_aware_food_dispatch() ?
            persistence::restore_quality_aware_food_dispatch(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : irrigated_harvest() ?
            persistence::restore_irrigated_harvest(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : agriculture_reconfiguration() ?
            persistence::restore_agriculture_reconfiguration(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : food_warehouses() ?
            persistence::restore_food_warehouses(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : food_processing() ?
            persistence::restore_food_processing(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : irrigation_productivity() ?
            persistence::restore_irrigation_productivity(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : seasonal_agriculture() ?
            persistence::restore_seasonal_agriculture(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : physical_food_growers() ?
            persistence::restore_physical_food_growers(*initial_save_,data_root_,buildable_mask_,
                std::move(permissions),nullptr,std::move(terrain)) : multi_field_agriculture() ?
            persistence::restore_multi_field_agriculture(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : playable_hunting() ?
            persistence::restore_playable_hunting(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : playable_fishing() ?
            persistence::restore_playable_fishing(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : playable_agriculture() ?
            persistence::restore_playable_agriculture(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_irrigation() ?
            persistence::restore_original_irrigation(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_plantations() ?
            persistence::restore_original_plantations(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_agriculture() ?
            persistence::restore_original_agriculture(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_venue_house_service() ?
            persistence::restore_original_venue_house_service(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_music_venues() ?
            persistence::restore_original_music_venues(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_safe_demolition() ?
            persistence::restore_original_safe_demolition(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_deadline_food_dispatch() ?
            persistence::restore_original_deadline_food_dispatch(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_deadline_service_dispatch() ?
            persistence::restore_original_deadline_service_dispatch(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_deadline_fire_dispatch() ?
            persistence::restore_original_deadline_fire_dispatch(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_inspector_coordination() ?
            persistence::restore_original_inspector_coordination(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_cardinal_water() ?
            persistence::restore_original_cardinal_water(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions),nullptr,std::move(terrain)) : original_market_logistics() ?
            persistence::restore_original_market_logistics(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)) : original_sustainable_economy() ?
            persistence::restore_original_sustainable_economy(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)) : original_fire_protection() ?
            persistence::restore_original_fire_protection(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)) : original_production_fixture() ?
            persistence::restore_original_production_development(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)) : original_goods_fixture() ?
            persistence::restore_original_goods_development(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)) : original_influence_fixture() ?
            persistence::restore_original_influence_development(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)) : original_save_fixture_ ?
            persistence::restore_original_economy_development(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)) :
            persistence::restore_save(*initial_save_,data_root_,
                buildable_mask_,std::move(permissions)));
        clock_.pause_and_reset();
        last_message_="Loaded tick "+std::to_string(world_->ticks())+" (paused)"+
            (initial_save_->migrated_from_schema1 ? "; save schema 1 migrated in memory":"");
        initial_save_.reset();
    } else if (active_version==simulation::kAuthoredLandTradeRuleVersion) {
        world_=std::make_unique<simulation::World>(simulation::World::create_authored_land_trade(
            std::move(permissions),persistence::prepare_original_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),
            persistence::prepare_land_trade_boundary_facts(data_root_,map_relative_)));
        clock_.pause_and_reset();
        last_message_="Authored finite trade: buy two Warehouses; select city Warehouse; G bind / I import / E export.";
    } else if (hemp_reconfiguration()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_hemp_reconfiguration(
            std::move(permissions),persistence::prepare_advanced_food_logistics_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain),std::move(supplement_boundary)));
        last_message_="Hemp reconfiguration: Drain the field, settle real work and returns, remove children before their empty Farm.";
    } else if (advanced_food_logistics()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_advanced_food_logistics(
            std::move(permissions),persistence::prepare_advanced_food_logistics_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain),std::move(supplement_boundary)));
        last_message_="Food logistics: Shift-L routes the selected Warehouse/Shop; Ctrl-Shift-L cycles back.";
    } else if (salt_spices_meals()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_salt_spices_meals(
            std::move(permissions),persistence::prepare_salt_spices_meals_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain),std::move(supplement_boundary)));
        last_message_="Salt and Spices: Shift-J Mine; select Mill to bind a paid gateway, import Spices and request grade5.";
    } else if (complete_agriculture_reconfiguration()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_complete_agriculture_reconfiguration(
            std::move(permissions),persistence::prepare_food_processing_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Complete reconfiguration: select a paid owner; Drain settles real commitments; remove only when safely empty.";
    } else if (quality_aware_food_dispatch()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_quality_aware_food_dispatch(
            std::move(permissions),persistence::prepare_food_processing_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Quality-aware Food: physical raw Food deliveries consider occupied Houses' quality needs.";
    } else if (irrigated_harvest()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_irrigated_harvest(
            std::move(permissions),persistence::prepare_food_processing_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Irrigated harvest: earned wet growth, physical crop return and paid agriculture reconfiguration.";
    } else if (agriculture_reconfiguration()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_agriculture_reconfiguration(
            std::move(permissions),persistence::prepare_food_processing_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Agriculture reconfiguration: select a paid leaf, Drain, wait for actual settlement, then confirm no-refund removal.";
    } else if (food_warehouses()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_food_warehouses(
            std::move(permissions),persistence::prepare_food_processing_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Food warehouses: paid typed storage and physical redistribution; Goods and materials retain their own compartments.";
    } else if (food_processing()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_food_processing(
            std::move(permissions),persistence::prepare_food_processing_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Food processing: paid Mill ingredients and graded Dinners; physical Food Shop and House deliveries.";
    } else if (irrigation_productivity()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_irrigation_productivity(
            std::move(permissions),persistence::prepare_playable_hunting_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Irrigation productivity: actual eligible wet work earns +25% growth; physical harvest and return still required.";
    } else if (seasonal_agriculture()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_seasonal_agriculture(
            std::move(permissions),persistence::prepare_playable_hunting_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Seasonal Agriculture: authored growing windows, physical harvest and return; plan stored Food reserves.";
    } else if (physical_food_growers()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_physical_food_growers(
            std::move(permissions),persistence::prepare_playable_hunting_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Physical Food Growers: actual field tending, typed harvest cargo and real Farm returns; AUTHORED policy.";
    } else if (multi_field_agriculture()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_multi_field_agriculture(
            std::move(permissions),persistence::prepare_playable_hunting_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Multi-field Agriculture: shared Farm labor across up to eight fields; AUTHORED80 work units per crop portion.";
    } else if (playable_hunting()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_playable_hunting(
            std::move(permissions),persistence::prepare_playable_hunting_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Playable Hunting: seven Foods; AUTHORED finite animal ecology; physical Hunter to Tent to Market to House supply.";
    } else if (playable_fishing()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_playable_fishing(
            std::move(permissions),persistence::prepare_playable_fishing_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Playable Fishing: six Foods; AUTHORED finite fishing grounds; physical Boat to Quay to Market to House supply.";
    } else if (playable_agriculture()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_playable_agriculture(
            std::move(permissions),persistence::prepare_original_irrigation_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Playable Agriculture: five Food crops; AUTHORED80-tick harvests; physical Farm to Market to House supply.";
    } else if (original_irrigation()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_irrigation(
            std::move(permissions),persistence::prepare_original_irrigation_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Irrigation: paid pumps and ditch networks; yield bonuses PARTIAL; Rice/Cabbage/Soy locked.";
    } else if (original_plantations()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_plantations(
            std::move(permissions),persistence::prepare_original_agriculture_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Agriculture: paid plantations and physical Grower harvest; AUTHORED Wheat/Millet80 ticks; Rice/Cabbage/Soy locked.";
    } else if (original_agriculture()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_agriculture(
            std::move(permissions),persistence::prepare_original_agriculture_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_=std::string("Agriculture: paid typed crop construction. ")+agriculture_production_status(original_plantations(),playable_agriculture(),multi_field_agriculture(),physical_food_growers());
    } else if (original_venue_house_service()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_venue_house_service(
            std::move(permissions),persistence::prepare_original_culture_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
        last_message_="Venue House Music: buy School211 and Theatre75; actual performer arrival enables paid physical House visits";
    } else if (original_music_venues()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_music_venues(
            std::move(permissions),persistence::prepare_original_culture_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
    } else if (original_safe_demolition()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_safe_demolition(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
    } else if (original_deadline_food_dispatch()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_deadline_food_dispatch(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
    } else if (original_deadline_service_dispatch()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_deadline_service_dispatch(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
    } else if (original_deadline_fire_dispatch()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_deadline_fire_dispatch(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
    } else if (original_inspector_coordination()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_inspector_coordination(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
    } else if (original_cardinal_water()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_cardinal_water(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal)),std::move(terrain)));
    } else if (original_market_logistics()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_market_logistics(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal))));
    } else if (original_sustainable_economy()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_sustainable_economy(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal))));
    } else if (original_fire_protection()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_fire_protection(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal))));
    } else if (original_production_fixture()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_production_development(
            std::move(permissions),persistence::prepare_original_production_rules_model(data_root_,
                original_requested_difficulty_.value_or(original::Difficulty::Normal))));
    } else if (original_goods_fixture()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_goods_development(
            std::move(permissions),persistence::prepare_original_rules_model(data_root_)));
    } else if (original_influence_fixture()) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_influence_development(
            std::move(permissions),persistence::prepare_original_rules_model(data_root_)));
    } else if (original_save_fixture_) {
        world_=std::make_unique<simulation::World>(simulation::World::create_original_economy_development(
            std::move(permissions),persistence::prepare_original_rules_model(data_root_)));
    } else if (simulation::source_cell_ramps_enabled(rules_,active_version))
        world_=std::make_unique<simulation::World>(simulation::World::create_authored_source_cell_ramps(std::move(permissions)));
    else if (permissions)
        world_=std::make_unique<simulation::World>(std::move(permissions),rules_,active_version);
    else world_=std::make_unique<simulation::World>(maps::stored_grid_width,maps::stored_grid_height,
        buildable_mask_,rules_,active_version);
    if (fresh && original_paid_starter_) {
        const auto receipt=simulation::place_original_economy_starter(*world_);
        last_message_="Paid 4-house starter: "+std::to_string(receipt.construction_spent)+
            " spent; empty stocks; Space to run; manual F5 save";
    }
    if(authored_terrain_sides_enabled_) {
        if(!world_->ramps_supported())throw std::invalid_argument("Authored terrain sides require explicit City-v16 rule6");
        authored_terrain_sides_.prepare(background_.plan(),geometry_,*world_->map_permissions());
    }
    prepare_original_field_order(true);
    prepare_source_cell_ramp_visuals();
    refresh_ramp_visual_topology();
    background_.set_original_road_ground(world_->map_permissions());
    prepare_original_road_visuals();
    prepare_original_house_visuals();
    if (original_house_manifest_.empty() && !original_building_manifest_.empty())
        set_original_building_visuals(original_building_manifest_,original_building_source_,original_building_fallback_reason_);
    if (original_production_fixture() && walker_source_==VisualProfileSource::Builtin &&
        walker_animation_source_==VisualProfileSource::Builtin &&
        !walker_manifest_.empty() && !walker_animation_manifest_.empty()) {
        // Keep the historical Original bodies and independent walker tails at
        // their existing priority. The complete optional replacement is tried
        // only after those eager owners have reserved their session bytes.
        const auto core=walker_manifest_;
        const auto message=last_message_;
        try { set_walker_visuals(core,walker_source_); }
        catch (const std::exception& error) {
            walker_animation_fallback_reason_=std::string("Walker animation replacement failed: ")+error.what();
        }
        last_message_=message;
    }
    reset_camera();
    if (demo_) place_demo();
    prepare_original_field_order();
    if (initial_save_ == std::nullopt && !demo_ && !(fresh && original_paid_starter_)) {
        saved_tick_=world_->ticks(); saved_command_=world_->command_sequence();
    }
    if (!builtin_errors.empty()) last_message_=builtin_errors.front();
    if (original_agriculture()) last_message_+=" | "+std::string(agriculture_production_status(original_plantations(),playable_agriculture(),multi_field_agriculture(),physical_food_growers()));
    if (original_save_fixture_) clock_.pause_and_reset();
    update_window_title();
}
void SandboxView::update_window_title() {
    if (!window_ || !world_) return;
    std::string title="OpenEmperor "+std::string(version::display)+" - "+profile_title(rules_);
    if (world_->map_permissions()) title+=" | rule "+std::to_string(world_->rule_version())+
        " | map policy "+std::to_string(world_->map_permissions()->policy_version());
    if (rules_==simulation::RulesProfile::CityV16 && world_->rule_version()==4) title+=" | save schema 20";
    if(hemp_reconfiguration())title+=" | save schema 58 | Hemp reconfiguration (AUTHORED)";
    else if(advanced_food_logistics())title+=" | save schema 57 | Advanced Food logistics (AUTHORED)";
    else if(salt_spices_meals())title+=" | save schema 56 | Salt, Spices and grade5 meals (AUTHORED)";
    else if(complete_agriculture_reconfiguration())title+=" | save schema 55 | Complete agriculture reconfiguration (AUTHORED)";
    else if(quality_aware_food_dispatch())title+=" | save schema 54 | Quality-aware Food (AUTHORED)";
    else if(irrigated_harvest())title+=" | save schema 53 | Irrigated harvest (AUTHORED)";
    else if(agriculture_reconfiguration())title+=" | save schema 52 | Agriculture reconfiguration (AUTHORED)";
    else if(food_warehouses())title+=" | save schema 51 | Food warehouses (AUTHORED)";
    else if(food_processing())title+=" | save schema 50 | Food processing (AUTHORED)";
    else if(irrigation_productivity())title+=" | save schema 49 | Irrigation Productivity (AUTHORED)";
    else if(seasonal_agriculture())title+=" | save schema 48 | Seasonal Agriculture (AUTHORED)";
    else if(physical_food_growers())title+=" | save schema 47 | Physical Food Growers (AUTHORED)";
    else if(multi_field_agriculture())title+=" | save schema 46 | Multi-field Agriculture (AUTHORED)";
    else if(playable_hunting())title+=" | save schema 45 | Playable Hunting (AUTHORED)";
    else if(playable_fishing())title+=" | save schema 44 | Playable Fishing (AUTHORED)";
    else if(playable_agriculture())title+=" | save schema 43 | Playable Agriculture (AUTHORED)";
    else if(original_irrigation())title+=" | save schema 42 | Agriculture Irrigation";
    else if(original_plantations())title+=" | save schema 41 | Agriculture plantations";
    else if(original_agriculture())title+=" | save schema 40 | Agriculture";
    else if(original_venue_house_service())title+=" | save schema 39 | physical Theatre to House Music";
    else if(original_music_venues())title+=" | save schema 38 | paid Music performer to Theatre";
    else if(world_->authored_land_trade_enabled())title+=" | save schema 37 | authored finite land trade";
    else if(world_->source_cell_ramps_supported())title+=" | save schema 36 | authored source-cell ramps";
    else if(original_safe_demolition())title+=" | save schema 35 | authored safe demolition";
    else if(original_deadline_food_dispatch())title+=" | save schema 34 | authored deadline-aware Food dispatch";
    else if(original_deadline_service_dispatch())title+=" | save schema 33 | authored deadline-aware service dispatch";
    else if(original_deadline_fire_dispatch())title+=" | save schema 32 | authored deadline-aware fire dispatch";
    else if(original_inspector_coordination())title+=" | save schema 31 | authored Inspector coordination";
    else if(original_cardinal_water())title+=" | save schema 30 | cardinal-water desirability";
    else if(original_market_logistics())title+=" | save schema 29 | authored needs-aware market logistics";
    else if(original_sustainable_economy())title+=" | save schema 28 | authored sustainable economy + fire protection";
    else if(original_fire_protection())title+=" | save schema 27 | original economy + authored fire protection";
    else if(original_production_fixture())title+=" | save schema 26 | original economy development "+
        std::to_string(simulation::kOriginalProductionDevelopmentRevision);
    else if(original_goods_fixture())title+=" | save schema 25 | goods accounting development";
    else if(original_influence_fixture())title+=" | save schema 24 | Well72 influence development";
    else if(original_save_fixture_)title+=" | save schema 23 | scheduler-only development fixture";
    else if(world_->ramps_supported())title+=" | save schema 22 | Ramps V1 + Bridges V1";
    else if (world_->bridges_supported())title+=" | save schema 21 | Bridges V1";
    SDL_SetWindowTitle(window_,title.c_str());
}
void SandboxView::shutdown() {
    cancel_gesture();
    pending_demolition_.reset(); demolition_button_pressed_.reset();
    walker_diagnostic_open_=false;
    walker_sprites_.reset();
    walker_profile_.reset();
    walker_animation_active_=false;
    fire_inspector_extension_=market_walker_extension_=service_walker_extension_=health_walker_extension_=false;
    building_sprite_.reset();
    building_profile_.reset();
    building_core_image_count_=0;
    original_house_drawn_instances_.fill(0);original_house_authored_fallbacks_.fill(0);
    original_building_draws_.fill(0);original_building_fallbacks_.fill(0);
    road_sprites_.reset();
    road_profile_.reset();
    ramp_presentation_.clear();
    source_cell_ramp_presentation_.clear();
    fire_sprites_.reset();
    fire_profile_.reset();
    fire_frames_drawn_.fill(false);
    fire_draws_=fire_fallback_draws_=0;
    authored_terrain_sides_.clear();
    background_.shutdown();
    world_.reset();
    window_=nullptr;
    renderer_=nullptr;
}
void SandboxView::set_walker_visuals(const std::filesystem::path& manifest,
                                     VisualProfileSource source) {
    if (manifest.empty()) {
        walker_sprites_.reset(); walker_profile_.reset(); walker_manifest_.clear();
        walker_animation_active_=false;
        visual_hits_.clear(); visual_frame_valid_=false;
        walker_source_=VisualProfileSource::Fallback;
        fire_inspector_extension_=market_walker_extension_=service_walker_extension_=health_walker_extension_=false;
        fire_inspector_fallback_reason_="Core walker sprites unavailable";
        market_walker_fallback_reason_="Core walker sprites unavailable";
        service_walker_fallback_reason_="Core walker sprites unavailable";
        health_walker_fallback_reason_="Core walker sprites unavailable";
        walker_diagnostic_open_=false;
        return;
    }
    if (!renderer_) { walker_manifest_=manifest; walker_source_=source; return; }
    if (!simulation::production_profile(rules_))
        throw std::runtime_error("walker visuals require a production sandbox profile");
    const bool retained_core=walker_profile_ && walker_sprites_ &&
        walker_source_==source && walker_manifest_==manifest;
    bool complete_animation=false;
    std::optional<assets::WalkerVisualProfile> candidate;
    if (source==VisualProfileSource::Builtin &&
        (!original_production_fixture() || world_) &&
        walker_animation_source_==VisualProfileSource::Builtin && !walker_animation_manifest_.empty()) {
        try {
            candidate=assets::load_walker_visual_profile(data_root_,walker_animation_manifest_);
            if (candidate->schema_version!=7 || std::any_of(candidate->roles.begin(),candidate->roles.end(),
                [](const auto& role){ return !role; }))
                throw std::runtime_error("Complete walker animations require all schema-7 roles");
            validate_builtin_walker_animations(data_root_,*candidate);
            complete_animation=true;
        } catch (const std::exception& error) {
            candidate.reset();
            walker_animation_fallback_reason_=std::string("Walker animation preparation failed: ")+error.what();
            if (retained_core) return;
        }
    }
    auto profile=candidate ? std::move(*candidate):assets::load_walker_visual_profile(data_root_,manifest);
    auto textures=std::make_unique<WalkerSpriteSet>();
    auto available=assets::walker_max_rgba_bytes;
    if (profile.schema_version>=3) {
        // Replacing the walker set excludes its old bytes, including when an
        // older profile already exceeded the aggregate session budget.
        const auto headroom=session_texture_headroom(false,true);
        if (!headroom) throw std::runtime_error("Session RGBA texture budget exhausted");
        available=*headroom;
    }
    try { textures->initialize(renderer_,profile,available); }
    catch (const std::exception& error) {
        if (!complete_animation) throw;
        walker_animation_fallback_reason_=std::string("Walker animation upload failed: ")+error.what();
        if (retained_core) return;
        complete_animation=false;
        profile=assets::load_walker_visual_profile(data_root_,manifest);
        textures=std::make_unique<WalkerSpriteSet>();
        textures->initialize(renderer_,profile,available);
    }
    walker_sprites_=std::move(textures);
    walker_profile_=std::move(profile);
    visual_hits_.clear(); visual_frame_valid_=false;
    walker_manifest_=manifest;
    walker_source_=source;
    walker_animation_active_=complete_animation;
    if (complete_animation) walker_animation_fallback_reason_.clear();
    walker_core_schema_=walker_profile_->schema_version;
    fire_inspector_extension_=market_walker_extension_=service_walker_extension_=health_walker_extension_=false;
    fire_inspector_fallback_draws_=0;
    walker_visuals_enabled_=true;
    walker_role_stats_={};
    walker_moving_drawn_.fill(false);
    walker_unmapped_fallbacks_=walker_invalid_edge_fallbacks_=0;
    walker_diagnostic_role_=walker_diagnostic_direction_=walker_diagnostic_step_=0;
    last_message_=complete_animation ? "Walker full cycles active; curated roles remain labeled":"Curated walker previews active";
    enforce_fire_texture_budget();
    if (world_) { prepare_fire_inspector_extension();prepare_market_walker_extension();prepare_service_walker_extension();prepare_health_walker_extension(); }
}
void SandboxView::set_walker_animation_visuals(const std::filesystem::path& manifest,
        VisualProfileSource source,std::string fallback_reason) {
    walker_animation_manifest_=manifest;
    walker_animation_source_=source;
    walker_animation_fallback_reason_=fallback_reason.empty() ?
        "No complete walker animation profile selected":std::move(fallback_reason);
    if (renderer_ && !walker_manifest_.empty()) {
        const auto core=walker_manifest_;const auto core_source=walker_source_;
        set_walker_visuals(core,core_source);
    }
}
SandboxView::LegacyWalkerPreparation SandboxView::prepare_legacy_walker_fallback(
        std::uint64_t available_bytes) const {
    if (walker_source_!=VisualProfileSource::Builtin || walker_manifest_.empty())
        throw std::runtime_error("No historical built-in walker profile is available");
    LegacyWalkerPreparation prepared;
    prepared.profile=assets::load_walker_visual_profile(data_root_,walker_manifest_);
    if (prepared.profile.schema_version>=7)
        throw std::runtime_error("Historical walker fallback must retain its original schema");
    prepared.core_schema=prepared.profile.schema_version;
    prepared.sprites=std::make_unique<WalkerSpriteSet>();
    prepared.sprites->initialize(renderer_,prepared.profile,available_bytes);
    prepared.fallback_reasons={fire_inspector_fallback_reason_,market_walker_fallback_reason_,
        service_walker_fallback_reason_,health_walker_fallback_reason_};
    const std::array manifests{fire_inspector_manifest_,market_walker_manifest_,service_walker_manifest_,health_walker_manifest_};
    const std::array sources{fire_inspector_source_,market_walker_source_,service_walker_source_,health_walker_source_};
    const std::array supported{simulation::fire_profile(rules_),simulation::food_profile(rules_),
        simulation::service_profile(rules_),simulation::health_profile(rules_)};
    using Role=assets::WalkerVisualRole;
    constexpr std::array roles{Role::FireInspector,Role::Supplier,Role::Service,Role::HealthWorker};
    using Append=void (*)(const std::filesystem::path&,const std::filesystem::path&,assets::WalkerVisualProfile&);
    constexpr std::array<Append,4> append{assets::append_fire_inspector_visual_profile,
        assets::append_market_visual_profile,assets::append_service_visual_profile,assets::append_health_visual_profile};
    bool budget_closed=false;
    for (std::size_t i=0;i<roles.size();++i) {
        if (budget_closed) {
            prepared.fallback_reasons[i]="Session RGBA texture budget exhausted";
            continue;
        }
        if (!supported[i] || sources[i]!=VisualProfileSource::Builtin || manifests[i].empty() ||
            prepared.profile.find(roles[i]) || (i==1 && prepared.profile.find(Role::Distributor))) continue;
        const auto images=prepared.profile.unique_images.size();
        const auto schema=prepared.profile.schema_version;
        const auto rollback=[&] {
            prepared.profile.roles[assets::walker_role_index(roles[i])].reset();
            if (i==1) prepared.profile.roles[assets::walker_role_index(Role::Distributor)].reset();
            prepared.profile.unique_images.resize(images);prepared.profile.schema_version=schema;
        };
        try { append[i](data_root_,manifests[i],prepared.profile); }
        catch (const std::exception& error) {
            rollback();prepared.fallback_reasons[i]=std::string("Historical walker preparation failed: ")+error.what();
            continue;
        }
        if (assets::walker_rgba_bytes(prepared.profile)>available_bytes) {
            rollback();budget_closed=true;
            prepared.fallback_reasons[i]="Session RGBA texture budget exhausted";
            continue;
        }
        // GPU failure is a failed replacement transaction, not permission to
        // discard any currently prepared complete-pack or Fire textures.
        prepared.sprites->append(prepared.profile,available_bytes);
        prepared.extensions[i]=true;prepared.fallback_reasons[i].clear();
    }
    return prepared;
}
void SandboxView::publish_legacy_walker_fallback(LegacyWalkerPreparation&& prepared,std::string reason) {
    walker_profile_=std::move(prepared.profile);walker_sprites_=std::move(prepared.sprites);
    walker_core_schema_=prepared.core_schema;walker_animation_active_=false;
    walker_animation_fallback_reason_=std::move(reason);
    fire_inspector_extension_=prepared.extensions[0];market_walker_extension_=prepared.extensions[1];
    service_walker_extension_=prepared.extensions[2];health_walker_extension_=prepared.extensions[3];
    fire_inspector_fallback_reason_=std::move(prepared.fallback_reasons[0]);
    market_walker_fallback_reason_=std::move(prepared.fallback_reasons[1]);
    service_walker_fallback_reason_=std::move(prepared.fallback_reasons[2]);
    health_walker_fallback_reason_=std::move(prepared.fallback_reasons[3]);
    visual_hits_.clear();visual_frame_valid_=false;walker_role_stats_={};
    walker_moving_drawn_.fill(false);walker_unmapped_fallbacks_=walker_invalid_edge_fallbacks_=0;
    walker_diagnostic_role_=walker_diagnostic_direction_=walker_diagnostic_step_=0;
}
void SandboxView::remove_fire_inspector_extension() {
    if (!fire_inspector_extension_) return;
    std::array<bool,assets::walker_visual_role_count> removed{};
    removed[assets::walker_role_index(assets::WalkerVisualRole::FireInspector)]=true;
    remove_walker_roles(removed);fire_inspector_extension_=false;
}
void SandboxView::remove_market_walker_extension() {
    if (!market_walker_extension_) return;
    std::array<bool,assets::walker_visual_role_count> removed{};
    removed[assets::walker_role_index(assets::WalkerVisualRole::Supplier)]=true;
    removed[assets::walker_role_index(assets::WalkerVisualRole::Distributor)]=true;
    remove_walker_roles(removed);market_walker_extension_=false;
}
void SandboxView::remove_service_walker_extension() {
    if (!service_walker_extension_) return;
    std::array<bool,assets::walker_visual_role_count> removed{};
    removed[assets::walker_role_index(assets::WalkerVisualRole::Service)]=true;
    remove_walker_roles(removed);service_walker_extension_=false;
}
void SandboxView::remove_health_walker_extension() {
    if (!health_walker_extension_) return;
    std::array<bool,assets::walker_visual_role_count> removed{};
    removed[assets::walker_role_index(assets::WalkerVisualRole::HealthWorker)]=true;
    remove_walker_roles(removed);health_walker_extension_=false;
}
void SandboxView::remove_walker_roles(
        const std::array<bool,assets::walker_visual_role_count>& removed) {
    const auto old_count=walker_profile_->unique_images.size();
    std::vector<bool> used(old_count,false);
    for (std::size_t role=0;role<removed.size();++role)
        if (!removed[role] && walker_profile_->roles[role])
            for (const auto& frame:walker_profile_->roles[role]->frames) used.at(frame.image_index)=true;
    std::vector<std::size_t> retained,remap(old_count,0);
    std::vector<assets::RgbaImage> images;
    retained.reserve(old_count);images.reserve(old_count);
    for (std::size_t i=0;i<old_count;++i) if (used[i]) {
        remap[i]=retained.size();retained.push_back(i);
    }
    // The texture set validates and allocates before touching its active data.
    // Remaining role images are moved, never copied, decoded or uploaded again.
    walker_sprites_->retain_images(retained);
    for (const auto i:retained) images.push_back(std::move(walker_profile_->unique_images[i]));
    for (std::size_t role=0;role<removed.size();++role) {
        if (removed[role]) walker_profile_->roles[role].reset();
        else if (walker_profile_->roles[role])
            for (auto& frame:walker_profile_->roles[role]->frames) frame.image_index=remap[frame.image_index];
    }
    walker_profile_->unique_images=std::move(images);
    walker_profile_->schema_version=walker_core_schema_;
    if (walker_profile_->find(assets::WalkerVisualRole::FireInspector))
        walker_profile_->schema_version=std::max(walker_profile_->schema_version,3U);
    if (walker_profile_->find(assets::WalkerVisualRole::Supplier) ||
        walker_profile_->find(assets::WalkerVisualRole::Distributor))
        walker_profile_->schema_version=std::max(walker_profile_->schema_version,4U);
    if (walker_profile_->find(assets::WalkerVisualRole::Service))
        walker_profile_->schema_version=std::max(walker_profile_->schema_version,5U);
    if (walker_profile_->find(assets::WalkerVisualRole::HealthWorker))
        walker_profile_->schema_version=std::max(walker_profile_->schema_version,6U);
    std::size_t remaining_aliases=0;
    for (const auto& role:walker_profile_->roles) if (role)
        remaining_aliases+=role->frames.size();
    // Old supplements can join a schema-6 aggregate above the historical bound.
    // Removing Health must not relabel their retained frames as a <=5 profile.
    if (remaining_aliases>assets::walker_legacy_max_frame_aliases)
        walker_profile_->schema_version=std::max(walker_profile_->schema_version,6U);
    visual_hits_.clear();visual_frame_valid_=false;
}
void SandboxView::set_fire_inspector_visuals(const std::filesystem::path& manifest,
        VisualProfileSource source,std::string fallback_reason) {
    remove_fire_inspector_extension();
    fire_inspector_manifest_=manifest;fire_inspector_source_=source;
    fire_inspector_fallback_reason_=fallback_reason.empty() ?
        "No Inspector clip selected":std::move(fallback_reason);
    fire_inspector_fallback_draws_=0;
    if (renderer_) prepare_fire_inspector_extension();
}
void SandboxView::prepare_fire_inspector_extension() {
    if (fire_inspector_manifest_.empty() || fire_inspector_extension_) return;
    if (!simulation::fire_profile(rules_)) {
        fire_inspector_fallback_reason_="Active rules have no FireInspector presentation";return;
    }
    if (!walker_profile_ || !walker_sprites_) {
        fire_inspector_fallback_reason_="Core walker sprites unavailable";return;
    }
    if (walker_profile_->find(assets::WalkerVisualRole::FireInspector)) return;
    if (walker_source_!=VisualProfileSource::Builtin ||
        fire_inspector_source_!=VisualProfileSource::Builtin) {
        fire_inspector_fallback_reason_="Explicit custom walkers are not supplemented";return;
    }
    const auto core_images=walker_profile_->unique_images.size();
    const auto core_schema=walker_profile_->schema_version;
    const auto available=session_texture_headroom(false,true);
    if (!available) {
        fire_inspector_fallback_reason_="Session RGBA texture budget exhausted";return;
    }
    try {
        assets::append_fire_inspector_visual_profile(data_root_,fire_inspector_manifest_,*walker_profile_);
        walker_sprites_->append(*walker_profile_,*available);
        fire_inspector_extension_=true;fire_inspector_fallback_reason_.clear();
        visual_hits_.clear();visual_frame_valid_=false;
    } catch (const std::exception& error) {
        walker_profile_->roles[assets::walker_role_index(assets::WalkerVisualRole::FireInspector)].reset();
        walker_profile_->unique_images.resize(core_images);
        walker_profile_->schema_version=core_schema;
        fire_inspector_fallback_reason_=std::string("Inspector preparation failed: ")+error.what();
    }
}
SandboxView::FireInspectorDisplayStats SandboxView::fire_inspector_display_stats() const {
    FireInspectorDisplayStats stats;
    const auto* visual=walker_profile_ ? walker_profile_->find(assets::WalkerVisualRole::FireInspector):nullptr;
    stats.configured=visual && walker_sprites_;
    stats.active=stats.configured && walker_visuals_enabled_;
    stats.fallback_reason=stats.configured ? (walker_visuals_enabled_ ? "":"F2 marker comparison"):
        walker_source_==VisualProfileSource::Custom ? "Custom profile has no FireInspector role":
        fire_inspector_fallback_reason_;
    if (visual) { stats.clip_id=visual->clip_id;stats.frames=visual->frames.size(); }
    if (fire_inspector_extension_) {
        std::array<bool,assets::walker_visual_role_count> selected{};
        selected[assets::walker_role_index(assets::WalkerVisualRole::FireInspector)]=true;
        const auto [assets,bytes]=exclusive_walker_images(selected);
        stats.additional_assets=assets;stats.additional_bytes=bytes;
    }
    stats.draws=walker_role_stats_[assets::walker_role_index(assets::WalkerVisualRole::FireInspector)].draws;
    stats.fallback_draws=fire_inspector_fallback_draws_;
    return stats;
}
std::pair<std::size_t,std::uint64_t> SandboxView::exclusive_walker_images(
        const std::array<bool,assets::walker_visual_role_count>& selected) const {
    if (!walker_profile_) return {};
    std::vector<bool> owned(walker_profile_->unique_images.size(),false),shared(owned.size(),false);
    for (std::size_t role=0;role<selected.size();++role) if (walker_profile_->roles[role])
        for (const auto& frame:walker_profile_->roles[role]->frames)
            (selected[role] ? owned:shared).at(frame.image_index)=true;
    std::size_t count=0;
    std::uint64_t bytes=0;
    for (std::size_t i=0;i<owned.size();++i) if (owned[i] && !shared[i]) {
        ++count;bytes+=walker_profile_->unique_images[i].pixels.size();
    }
    return {count,bytes};
}
void SandboxView::set_market_walker_visuals(const std::filesystem::path& manifest,
        VisualProfileSource source,std::string fallback_reason) {
    remove_market_walker_extension();
    market_walker_manifest_=manifest;market_walker_source_=source;
    market_walker_fallback_reason_=fallback_reason.empty() ?
        "No Food/Market clips selected":std::move(fallback_reason);
    market_walker_fallback_draws_=0;
    if (renderer_) prepare_market_walker_extension();
}
void SandboxView::prepare_market_walker_extension() {
    if (market_walker_manifest_.empty() || market_walker_extension_) return;
    if (!simulation::food_profile(rules_)) {
        market_walker_fallback_reason_="Active rules have no Food/Market presentation";return;
    }
    if (!walker_profile_ || !walker_sprites_) {
        market_walker_fallback_reason_="Core walker sprites unavailable";return;
    }
    using Role=assets::WalkerVisualRole;
    if (walker_profile_->find(Role::Supplier) || walker_profile_->find(Role::Distributor)) {
        market_walker_fallback_reason_="Food/Market roles are supplied by the selected core profile";
        return;
    }
    if (walker_source_!=VisualProfileSource::Builtin ||
        market_walker_source_!=VisualProfileSource::Builtin) {
        market_walker_fallback_reason_="Explicit custom walkers are not supplemented";return;
    }
    const auto images=walker_profile_->unique_images.size();
    const auto schema=walker_profile_->schema_version;
    const auto available=session_texture_headroom(false,true);
    if (!available) {
        market_walker_fallback_reason_="Session RGBA texture budget exhausted";return;
    }
    try {
        assets::append_market_visual_profile(data_root_,market_walker_manifest_,*walker_profile_);
        walker_sprites_->append(*walker_profile_,*available);
        market_walker_extension_=true;market_walker_fallback_reason_.clear();
        visual_hits_.clear();visual_frame_valid_=false;
    } catch (const std::exception& error) {
        // A failed loader never publishes either role. A failed eager upload
        // releases only its own new tail, preserving all previous textures.
        walker_profile_->roles[assets::walker_role_index(Role::Supplier)].reset();
        walker_profile_->roles[assets::walker_role_index(Role::Distributor)].reset();
        walker_profile_->unique_images.resize(images);
        walker_profile_->schema_version=schema;
        market_walker_fallback_reason_=std::string("Food/Market preparation failed: ")+error.what();
    }
}
SandboxView::MarketWalkerDisplayStats SandboxView::market_walker_display_stats() const {
    MarketWalkerDisplayStats stats;
    using Role=assets::WalkerVisualRole;
    constexpr std::array roles{Role::Supplier,Role::Distributor};
    stats.configured=walker_profile_ && walker_sprites_ &&
        walker_profile_->find(roles[0]) && walker_profile_->find(roles[1]);
    stats.active=stats.configured && walker_visuals_enabled_;
    stats.fallback_reason=stats.configured ? (walker_visuals_enabled_ ? "":"F2 marker comparison"):
        walker_source_==VisualProfileSource::Custom ? "Custom profile has incomplete Food/Market families":
        market_walker_fallback_reason_;
    std::array<bool,assets::walker_visual_role_count> selected{};
    for (std::size_t i=0;i<roles.size();++i) {
        const auto index=assets::walker_role_index(roles[i]);selected[index]=true;
        const auto* visual=walker_profile_ ? walker_profile_->find(roles[i]):nullptr;
        if (visual) { stats.clip_ids[i]=visual->clip_id;stats.frames+=visual->frames.size(); }
        stats.draws+=walker_role_stats_[index].draws;
    }
    if (market_walker_extension_) {
        const auto [assets,bytes]=exclusive_walker_images(selected);
        stats.additional_assets=assets;stats.additional_bytes=bytes;
    }
    stats.fallback_draws=market_walker_fallback_draws_;
    return stats;
}
void SandboxView::set_service_walker_visuals(const std::filesystem::path& manifest,
        VisualProfileSource source,std::string fallback_reason) {
    remove_service_walker_extension();
    service_walker_manifest_=manifest;service_walker_source_=source;
    service_walker_fallback_reason_=fallback_reason.empty() ?
        "No Service clip selected":std::move(fallback_reason);
    service_walker_fallback_draws_=0;
    if (renderer_) prepare_service_walker_extension();
}
void SandboxView::prepare_service_walker_extension() {
    if (service_walker_manifest_.empty() || service_walker_extension_) return;
    if (!simulation::service_profile(rules_)) {
        service_walker_fallback_reason_="Active rules have no Service presentation";return;
    }
    if (!walker_profile_ || !walker_sprites_) {
        service_walker_fallback_reason_="Core walker sprites unavailable";return;
    }
    using Role=assets::WalkerVisualRole;
    if (walker_profile_->find(Role::Service)) return;
    if (walker_source_!=VisualProfileSource::Builtin ||
        service_walker_source_!=VisualProfileSource::Builtin) {
        service_walker_fallback_reason_="Explicit custom walkers are not supplemented";return;
    }
    const auto images=walker_profile_->unique_images.size();
    const auto schema=walker_profile_->schema_version;
    const auto available=session_texture_headroom(false,true);
    if (!available) {
        service_walker_fallback_reason_="Session RGBA texture budget exhausted";return;
    }
    try {
        assets::append_service_visual_profile(data_root_,service_walker_manifest_,*walker_profile_);
        walker_sprites_->append(*walker_profile_,*available);
        service_walker_extension_=true;service_walker_fallback_reason_.clear();
        visual_hits_.clear();visual_frame_valid_=false;
    } catch (const std::exception& error) {
        walker_profile_->roles[assets::walker_role_index(Role::Service)].reset();
        walker_profile_->unique_images.resize(images);walker_profile_->schema_version=schema;
        service_walker_fallback_reason_=std::string("Service preparation failed: ")+error.what();
    }
}
SandboxView::ServiceWalkerDisplayStats SandboxView::service_walker_display_stats() const {
    ServiceWalkerDisplayStats stats;
    const auto* visual=walker_profile_ ? walker_profile_->find(assets::WalkerVisualRole::Service):nullptr;
    stats.configured=visual && walker_sprites_;
    stats.active=stats.configured && walker_visuals_enabled_;
    stats.fallback_reason=stats.configured ? (walker_visuals_enabled_ ? "":"F2 marker comparison"):
        walker_source_==VisualProfileSource::Custom ? "Custom profile has no Service role":
        service_walker_fallback_reason_;
    if (visual) { stats.clip_id=visual->clip_id;stats.frames=visual->frames.size(); }
    if (service_walker_extension_) {
        std::array<bool,assets::walker_visual_role_count> selected{};
        selected[assets::walker_role_index(assets::WalkerVisualRole::Service)]=true;
        const auto [assets,bytes]=exclusive_walker_images(selected);
        stats.additional_assets=assets;stats.additional_bytes=bytes;
    }
    stats.draws=walker_role_stats_[assets::walker_role_index(assets::WalkerVisualRole::Service)].draws;
    stats.fallback_draws=service_walker_fallback_draws_;
    return stats;
}
void SandboxView::set_health_walker_visuals(const std::filesystem::path& manifest,
        VisualProfileSource source,std::string fallback_reason) {
    remove_health_walker_extension();
    health_walker_manifest_=manifest;health_walker_source_=source;
    health_walker_fallback_reason_=fallback_reason.empty() ?
        "No HealthWorker clip selected":std::move(fallback_reason);
    health_walker_fallback_draws_=0;
    if (renderer_) prepare_health_walker_extension();
}
void SandboxView::prepare_health_walker_extension() {
    if (health_walker_manifest_.empty() || health_walker_extension_) return;
    if (!simulation::health_profile(rules_)) {
        health_walker_fallback_reason_="Active rules have no HealthWorker presentation";return;
    }
    if (!walker_profile_ || !walker_sprites_) {
        health_walker_fallback_reason_="Core walker sprites unavailable";return;
    }
    using Role=assets::WalkerVisualRole;
    if (walker_profile_->find(Role::HealthWorker)) return;
    if (walker_source_!=VisualProfileSource::Builtin ||
        health_walker_source_!=VisualProfileSource::Builtin) {
        health_walker_fallback_reason_="Explicit custom walkers are not supplemented";return;
    }
    const auto images=walker_profile_->unique_images.size();
    const auto schema=walker_profile_->schema_version;
    const auto available=session_texture_headroom(false,true);
    if (!available) {
        health_walker_fallback_reason_="Session RGBA texture budget exhausted";return;
    }
    try {
        assets::append_health_visual_profile(data_root_,health_walker_manifest_,*walker_profile_);
        walker_sprites_->append(*walker_profile_,*available);
        health_walker_extension_=true;health_walker_fallback_reason_.clear();
        visual_hits_.clear();visual_frame_valid_=false;
    } catch (const std::exception& error) {
        walker_profile_->roles[assets::walker_role_index(Role::HealthWorker)].reset();
        walker_profile_->unique_images.resize(images);walker_profile_->schema_version=schema;
        health_walker_fallback_reason_=std::string("HealthWorker preparation failed: ")+error.what();
    }
}
SandboxView::HealthWalkerDisplayStats SandboxView::health_walker_display_stats() const {
    HealthWalkerDisplayStats stats;
    const auto* visual=walker_profile_ ? walker_profile_->find(assets::WalkerVisualRole::HealthWorker):nullptr;
    stats.configured=visual && walker_sprites_;
    stats.active=stats.configured && walker_visuals_enabled_;
    stats.fallback_reason=stats.configured ? (walker_visuals_enabled_ ? "":"F2 marker comparison"):
        walker_source_==VisualProfileSource::Custom ? "Custom profile has no HealthWorker role":
        health_walker_fallback_reason_;
    if (visual) { stats.clip_id=visual->clip_id;stats.frames=visual->frames.size(); }
    if (health_walker_extension_) {
        std::array<bool,assets::walker_visual_role_count> selected{};
        selected[assets::walker_role_index(assets::WalkerVisualRole::HealthWorker)]=true;
        const auto [assets,bytes]=exclusive_walker_images(selected);
        stats.additional_assets=assets;stats.additional_bytes=bytes;
    }
    stats.draws=walker_role_stats_[assets::walker_role_index(assets::WalkerVisualRole::HealthWorker)].draws;
    stats.fallback_draws=health_walker_fallback_draws_;
    return stats;
}
SandboxView::WalkerDisplayStats SandboxView::walker_display_stats() const {
    WalkerDisplayStats stats;
    if (walker_profile_) {
        stats.schema_version=walker_profile_->schema_version;
        stats.frame_alias_limit=assets::walker_frame_alias_limit(stats.schema_version);
        stats.logical_rgba_bytes=assets::walker_rgba_bytes(*walker_profile_);
        for (std::size_t role=0;role<assets::walker_visual_role_count;++role) {
            const auto& visual=walker_profile_->roles[role];
            stats.roles[role]=walker_role_stats_[role];
            stats.roles[role].configured=visual.has_value();
            if (visual) stats.frame_aliases+=visual->frames.size();
            if (visual) for (std::size_t direction=0;direction<4;++direction)
                stats.roles[role].directions_configured[direction]=
                    !visual->clips[direction].empty();
        }
        stats.configured=stats.roles[0].directions_configured;
        stats.decoded_assets=walker_profile_->unique_images.size();
        std::vector<bool> seen(stats.decoded_assets,false);
        for (const auto& visual:walker_profile_->roles) if (visual)
            for (const auto& frame:visual->frames)
                if (!seen.at(frame.image_index)) {
                    seen[frame.image_index]=true;
                    stats.decoded_frame_ids.push_back(frame.id);
                }
    }
    stats.texture_uploads=walker_texture_count();
    stats.moving_drawn=stats.roles[0].directions_drawn;
    stats.unmapped_fallbacks=walker_unmapped_fallbacks_;
    stats.invalid_edge_fallbacks=walker_invalid_edge_fallbacks_;
    return stats;
}
void SandboxView::set_building_visuals(const std::filesystem::path& manifest,
                                       VisualProfileSource source) {
    if (manifest.empty()) {
        assets::BuildingVisualProfile profile;
        auto reason=original_house_fallback_reason_;std::string error;
        if (renderer_ && world_) append_requested_original_house_visuals(profile,VisualProfileSource::Fallback,
            original_house_manifest_,original_house_source_,reason,error);
        auto building_reason=original_building_fallback_reason_;std::string building_error;
        if (renderer_ && world_) append_requested_original_building_visuals(profile,VisualProfileSource::Fallback,
            original_building_manifest_,original_building_source_,building_reason,building_error);
        publish_building_visual_profile(std::move(profile));
        original_building_fallback_reason_=std::move(building_reason);
        original_building_preparation_error_=std::move(building_error);
        building_core_image_count_=0;building_manifest_.clear();
        original_house_fallback_reason_=std::move(reason);original_house_preparation_error_=std::move(error);
        visual_hits_.clear(); visual_frame_valid_=false;
        building_source_=VisualProfileSource::Fallback;
        return;
    }
    if (!renderer_) { building_manifest_=manifest;building_source_=source;return; }
    if (!simulation::production_profile(rules_))
        throw std::runtime_error("Pottery visuals require a production sandbox profile");
    auto profile=assets::load_building_visual_profile(data_root_,manifest);
    if (source!=VisualProfileSource::Builtin) {
        const auto version=world_ ? world_->rule_version():initial_save_ ?
            initial_save_->world.rule_version:requested_rule_version_;
        for (const auto [role,kind]:{std::pair{assets::BuildingVisualRole::Well,simulation::Object::Well},
                std::pair{assets::BuildingVisualRole::HealthPost,simulation::Object::HealthPost}})
            if (const auto* entry=profile.find(role); entry && entry->footprint_side!=
                simulation::building_footprint(rules_,version,kind).width)
                throw std::runtime_error(std::string(assets::building_role_name(role))+
                    " visual footprint differs from active rules");
    }
    const auto core_images=profile.unique_images.size();
    auto reason=original_house_fallback_reason_;std::string error;
    if (world_) append_requested_original_house_visuals(profile,source,original_house_manifest_,
        original_house_source_,reason,error);
    auto building_reason=original_building_fallback_reason_;std::string building_error;
    if (world_) append_requested_original_building_visuals(profile,source,original_building_manifest_,
        original_building_source_,building_reason,building_error);
    publish_building_visual_profile(std::move(profile));
    original_building_fallback_reason_=std::move(building_reason);
    original_building_preparation_error_=std::move(building_error);
    building_core_image_count_=core_images;
    original_house_fallback_reason_=std::move(reason);original_house_preparation_error_=std::move(error);
    visual_hits_.clear(); visual_frame_valid_=false;
    building_manifest_=manifest;
    building_source_=source;
    building_enabled_=true;
    building_drawn_instances_.fill(0);building_placeholder_fallbacks_.fill(0);
    last_message_="Curated building preview active";
    enforce_fire_texture_budget();
}
assets::BuildingVisualProfile SandboxView::core_building_visual_profile() const {
    auto result=building_profile_.value_or(assets::BuildingVisualProfile{});
    result.original_house_entries.fill(std::nullopt);
    result.original_house_fallbacks.fill({});result.original_house_prepared=false;
    result.original_building_entries.fill(std::nullopt);
    result.original_building_fallbacks.fill({});result.original_building_prepared=false;
    result.original_field_entries={};result.original_field_prepared=false;
    result.original_rice_entries={};result.original_rice_mask_offsets={};result.original_rice_prepared=false;
    result.plantation_entries={};result.plantation_prepared=false;
    result.irrigation_ditch_entries={};result.irrigation_pump_entries={};result.irrigation_prepared=false;
    result.fishing_quay_entries={};result.fishing_prepared=false;
    result.unique_images.resize(building_core_image_count_);
    return result;
}
bool SandboxView::append_requested_original_house_visuals(assets::BuildingVisualProfile& profile,
        VisualProfileSource core_source,const std::filesystem::path& manifest,
        VisualProfileSource source,std::string& reason,std::string& error) const {
    error.clear();
    if (manifest.empty()) return false;
    if (!original_production_fixture() || !world_) {
        if (source==VisualProfileSource::Custom)
            throw std::runtime_error("Original House visuals require explicit Original production");
        reason="Original House art requires explicit Original production";return false;
    }
    if (source==VisualProfileSource::Fallback) return false;
    if (source==VisualProfileSource::Builtin && core_source==VisualProfileSource::Custom) {
        reason="Custom building profile selected; no built-in House supplement";return false;
    }
    try {
        const auto available=session_texture_headroom(true,true,false);
        if (!available) throw std::runtime_error("Session RGBA texture budget exhausted");
        assets::append_original_house_visual_profile(data_root_,manifest,profile,*available);
        reason.clear();return true;
    } catch (const std::exception& failure) {
        if (source==VisualProfileSource::Custom) throw;
        error=std::string("Original House preparation failed: ")+failure.what();reason=error;
        return false;
    }
}
void SandboxView::publish_building_visual_profile(assets::BuildingVisualProfile profile) {
    const bool core=std::any_of(profile.entries.begin(),profile.entries.end(),[](const auto& entry){return entry.has_value();});
    if (!core && !profile.original_house_prepared && !profile.original_building_prepared) {
        building_sprite_.reset();building_profile_.reset();return;
    }
    auto textures=std::make_unique<BuildingSprite>();
    textures->initialize(renderer_,profile);
    building_sprite_=std::move(textures);building_profile_=std::move(profile);
}
void SandboxView::prepare_original_house_visuals() {
    if (!renderer_ || !world_ || original_house_manifest_.empty()) return;
    set_original_house_visuals(original_house_manifest_,original_house_source_,original_house_fallback_reason_);
}
void SandboxView::set_original_house_visuals(const std::filesystem::path& manifest,
        VisualProfileSource source,std::string fallback_reason) {
    if (!renderer_ || !world_) {
        original_house_manifest_=manifest;original_house_source_=source;
        original_house_fallback_reason_=fallback_reason.empty() ? "No original House profile selected":std::move(fallback_reason);
        original_house_preparation_error_.clear();return;
    }
    auto profile=core_building_visual_profile();
    auto reason=fallback_reason.empty() ? std::string("No original House profile selected"):std::move(fallback_reason);
    std::string error;
    const bool prepared=append_requested_original_house_visuals(profile,building_source_,manifest,source,reason,error);
    if (!error.empty() && building_profile_ && building_profile_->original_house_prepared) {
        // An optional replacement must not destroy already working sprites.
        original_house_preparation_error_=std::move(error);last_message_=original_house_preparation_error_;return;
    }
    auto building_reason=original_building_fallback_reason_;std::string building_error;
    const bool buildings_prepared=append_requested_original_building_visuals(profile,building_source_,
        original_building_manifest_,original_building_source_,building_reason,building_error);
    if (!building_error.empty() && building_profile_ && building_profile_->original_building_prepared) {
        original_building_preparation_error_=std::move(building_error);last_message_=original_building_preparation_error_;return;
    }
    if (prepared || buildings_prepared || (building_profile_ &&
        (building_profile_->original_house_prepared || building_profile_->original_building_prepared))) {
        try {
            const bool unchanged_core=building_profile_ && !building_profile_->original_house_prepared && building_sprite_ &&
                building_sprite_->texture_count()==building_core_image_count_ &&
                building_profile_->unique_images.size()==building_core_image_count_ &&
                profile.unique_images.size()>=building_core_image_count_ &&
                std::equal(building_profile_->unique_images.begin(),building_profile_->unique_images.end(),
                    profile.unique_images.begin(),[](const auto& before,const auto& after) {
                        return before.width==after.width && before.height==after.height && before.pixels==after.pixels;
                    });
            if (unchanged_core) {
                const auto available=session_texture_headroom(true,true,false);
                if (!available) throw std::runtime_error("Session RGBA texture budget exhausted");
                building_sprite_->append(profile,*available);
                building_profile_=std::move(profile);
            } else publish_building_visual_profile(std::move(profile));
        }
        catch (const std::exception& failure) {
            if (source==VisualProfileSource::Custom) throw;
            original_house_preparation_error_=std::string("Original House texture preparation failed: ")+failure.what();
            if (!building_profile_ || !building_profile_->original_house_prepared)
                original_house_fallback_reason_=original_house_preparation_error_;
            last_message_=original_house_preparation_error_;return;
        }
    }
    original_building_fallback_reason_=std::move(building_reason);
    original_building_preparation_error_=std::move(building_error);
    original_house_manifest_=manifest;original_house_source_=manifest.empty() ? VisualProfileSource::Fallback:source;
    original_house_fallback_reason_=std::move(reason);original_house_preparation_error_=std::move(error);
    visual_hits_.clear();visual_frame_valid_=false;
}
bool SandboxView::append_requested_original_building_visuals(assets::BuildingVisualProfile& profile,
        VisualProfileSource core_source,const std::filesystem::path& manifest,
        VisualProfileSource source,std::string& reason,std::string& error) const {
    error.clear();
    if (manifest.empty() || source==VisualProfileSource::Fallback) return false;
    if (!original_production_fixture() || !world_) {
        if (source==VisualProfileSource::Custom) throw std::runtime_error("Original building art requires explicit Original production");
        reason="Original building art requires explicit Original production";return false;
    }
    if (source==VisualProfileSource::Builtin && core_source==VisualProfileSource::Custom) {
        reason="Custom building profile selected; no built-in building supplement";return false;
    }
    try {
        const auto available=session_texture_headroom(true,true,false);
        if (!available) throw std::runtime_error("Session RGBA texture budget exhausted");
        auto selected_manifest=manifest;
        if (original_agriculture() && source==VisualProfileSource::Builtin && manifest.filename()=="original-buildings.json") {
            const auto rice_manifest=manifest.parent_path()/"original-agriculture-rice-buildings.json";
            std::error_code rice_status_error;
            const auto status=std::filesystem::symlink_status(rice_manifest,rice_status_error);
            if (rice_status_error && rice_status_error!=std::errc::no_such_file_or_directory)
                throw std::runtime_error("Cannot inspect optional Rice metadata: "+rice_status_error.message());
            // Only an absent newer supplement falls back to the exact old
            // schema5 file. A present invalid/linked supplement fails atomically.
            selected_manifest=std::filesystem::exists(status) || std::filesystem::is_symlink(status) ?
                rice_manifest:manifest.parent_path()/"original-agriculture-buildings.json";
        }
        assets::append_original_building_visual_profile(data_root_,selected_manifest,profile,*available);
        if (original_plantations() && source==VisualProfileSource::Builtin) {
            try {
                assets::append_plantation_visual_profile(data_root_,manifest.parent_path()/"plantations.json",profile,*available);
            } catch (const std::exception& failure) {
                // This independent optional tail retains every already prepared
                // historical body. No partially decoded plant bank is published.
                error=std::string("Plantation art fallback: ")+failure.what();reason=error;
            }
        }
        if (original_irrigation() && source==VisualProfileSource::Builtin) {
            try { assets::append_irrigation_visual_profile(data_root_,manifest.parent_path()/"irrigation.json",profile,*available); }
            catch (const std::exception& failure) {
                error=std::string("Irrigation art fallback: ")+failure.what();reason=error;
                // Rule28's independently qualified Quay tail can still prepare.
                // Retain the exact historical irrigation-only fallback path.
                if (!playable_fishing()) return true;
            }
        }
        if (playable_fishing() && source==VisualProfileSource::Builtin) {
            try { assets::append_fishing_visual_profile(data_root_,manifest.parent_path()/"fishing.json",profile,*available); }
            catch (const std::exception& failure) {
                error=std::string("Fishing art fallback: ")+failure.what();reason=error;return true;
            }
        }
        if (error.empty()) reason.clear();return true;
    } catch(const std::exception& failure) {
        if (source==VisualProfileSource::Custom) throw;
        error=std::string("Original building preparation failed: ")+failure.what();reason=error;return false;
    }
}
void SandboxView::set_original_building_visuals(const std::filesystem::path& manifest,
        VisualProfileSource source,std::string fallback_reason) {
    if (!renderer_ || !world_) {
        original_building_manifest_=manifest;original_building_source_=source;
        original_building_fallback_reason_=fallback_reason.empty() ? "No original building profile selected":std::move(fallback_reason);
        original_building_preparation_error_.clear();return;
    }
    // Keep the already prepared core/House pixels and physical prefix. Only
    // this independent tail is replaced; a failed optional append uploads none.
    auto profile=building_profile_.value_or(assets::BuildingVisualProfile{});
    const bool had_extension=profile.original_building_prepared;
    profile.original_building_entries.fill(std::nullopt);
    profile.original_building_fallbacks.fill({});profile.original_building_prepared=false;
    profile.original_field_entries={};profile.original_field_prepared=false;
    profile.original_rice_entries={};profile.original_rice_mask_offsets={};profile.original_rice_prepared=false;
    profile.plantation_entries={};profile.plantation_prepared=false;
    profile.irrigation_ditch_entries={};profile.irrigation_pump_entries={};profile.irrigation_prepared=false;
    profile.fishing_quay_entries={};profile.fishing_prepared=false;
    auto prefix=building_core_image_count_;
    for (const auto& entry:profile.original_house_entries) if (entry)
        prefix=std::max(prefix,entry->image_index+1);
    profile.unique_images.resize(prefix);
    auto reason=fallback_reason.empty() ? std::string("No original building profile selected"):std::move(fallback_reason);
    std::string error;
    const bool prepared=append_requested_original_building_visuals(profile,building_source_,manifest,source,reason,error);
    if (!error.empty() && had_extension) {
        original_building_preparation_error_=error;last_message_=error;return;
    }
    if (prepared || had_extension) try {
        const bool unchanged_prefix=building_profile_ && !had_extension && building_sprite_ &&
            building_profile_->unique_images.size()==prefix && building_sprite_->texture_count()==prefix;
        if (unchanged_prefix) {
            const auto available=session_texture_headroom(true,true,false);
            if (!available) throw std::runtime_error("Session RGBA texture budget exhausted");
            building_sprite_->append(profile,*available);building_profile_=std::move(profile);
        } else publish_building_visual_profile(std::move(profile));
    } catch(const std::exception& failure) {
        if (source==VisualProfileSource::Custom) throw;
        original_building_preparation_error_=std::string("Original building texture preparation failed: ")+failure.what();
        if (!building_profile_ || !building_profile_->original_building_prepared)
            original_building_fallback_reason_=original_building_preparation_error_;
        last_message_=original_building_preparation_error_;return;
    }
    original_building_manifest_=manifest;original_building_source_=manifest.empty() ? VisualProfileSource::Fallback:source;
    original_building_fallback_reason_=std::move(reason);original_building_preparation_error_=std::move(error);
    visual_hits_.clear();visual_frame_valid_=false;
}
SandboxView::OriginalBuildingDisplayStats SandboxView::original_building_display_stats() const {
    OriginalBuildingDisplayStats stats;
    stats.configured=building_profile_ && building_profile_->original_building_prepared;
    stats.active=stats.configured && building_visuals_active() && building_sprite_;
    stats.fallback_reason=original_building_fallback_reason_;stats.preparation_error=original_building_preparation_error_;
    if (stats.configured) for (std::size_t i=0;i<assets::original_building_role_count;++i)
        stats.configured_roles[i]=building_profile_->original_building_entries[i].has_value() ||
            building_profile_->find_original_field(assets::original_building_visual_identities[i].role,1,0)!=nullptr ||
            (assets::original_building_visual_identities[i].role==assets::OriginalBuildingVisualRole::RiceField &&
             original_agriculture() && building_profile_->find_original_rice(0)!=nullptr);
    stats.drawn_instances=original_building_draws_;stats.authored_fallbacks=original_building_fallbacks_;return stats;
}
SandboxView::OriginalRiceDisplayStats SandboxView::original_rice_display_stats() const {
    OriginalRiceDisplayStats result;
    if (!world_ || !original_agriculture()) return result;
    result.configured=building_profile_ && building_profile_->original_building_prepared && building_profile_->original_rice_prepared;
    result.active=result.configured && building_visuals_active() && building_sprite_;
    result.prepared_fields=original_rice_visual_count_;
    result.prepared_preview_cells=original_rice_preview_mask_count_;result.revision=original_field_order_revision_;
    if (tool_==43 && original_rice_preview_cell_ && original_rice_preview_revision_==world_->road_revision()) {
        result.preview_cell=original_rice_preview_cell_;result.preview_mask=original_rice_preview_mask_;
        if (building_profile_) if (const auto* entry=building_profile_->find_original_rice(original_rice_preview_mask_))
            result.preview_asset=entry->id;
    }
    return result;
}
SandboxView::OriginalFieldVisualSelection SandboxView::original_field_visual_selection(
        simulation::Cell cell,simulation::Object kind,bool placement_preview) const {
    OriginalFieldVisualSelection result;
    if (!world_ || !original_production_fixture() || !building_profile_) return result;
    const auto role=original_building_visual_role(kind);
    if (!role || !assets::original_field_role_index(*role)) return result;
    if (original_agriculture() && kind!=simulation::Object::OriginalHempField) {
        if (kind==simulation::Object::OriginalRiceField) {
            if (placement_preview) {
                if (original_rice_preview_cell_!=cell || original_rice_preview_revision_!=world_->road_revision()) return result;
                result.rice_neighbor_mask=original_rice_preview_mask_;
                result.entry=building_profile_->find_original_rice(original_rice_preview_mask_);
                return result;
            }
            const auto owner=world_->building_owner_at(cell);
            if (!owner) return result;
            const auto& body=world_->building(*owner);
            if (body.kind!=kind || body.cell!=cell) return result;
            for (std::size_t index=0;index<original_rice_visual_count_;++index) {
                const auto& rice=original_rice_visuals_[index];
                if (rice.id!=*owner || rice.cell!=cell) continue;
                result.farm=rice.farm;result.rice_neighbor_mask=rice.mask;
                result.entry=building_profile_->find_original_rice(rice.mask);break;
            }
            return result;
        }
        if (placement_preview) {
            result.stage=0;result.entry=building_profile_->find_original_field(*role,1,0);return result;
        }
        const auto owner=world_->building_owner_at(cell);
        if (!owner) return result;
        const auto& body=world_->building(*owner);
        if (body.kind!=kind || body.cell!=cell) return result;
        for (const auto& field:world_->agriculture_fields()) if (field.field_id==*owner) {
            if (original_plantations() && (playable_agriculture() || field.crop==simulation::AgricultureCrop::Wheat || field.crop==simulation::AgricultureCrop::Millet)) {
                const auto& farm=world_->building(field.farm_id);
                const auto progress=world_->agriculture_field_progress(field.field_id);
                // Rule36 can retain actual80 during ready/physical harvest.
                // Keep the last qualified image; the separate overlay retains
                // the true80/80 and harvest counters. Historical selectors stay exact.
                const auto stage=assets::authored_farm_progress_stage(
                    agriculture_reconfiguration() ? std::min(progress,79):progress);
                if (!stage || farm.kind!=simulation::Object::OriginalFoodFarm) return result;
                result.farm=field.farm_id;result.progress=progress;result.stage=stage;
                result.entry=building_profile_->find_original_field(*role,1,*stage);return result;
            }
            const auto stage=assets::agriculture_field_quantity_stage(field.quantity);
            if (!stage) return result;
            result.farm=field.farm_id;result.progress=static_cast<int>(field.quantity);result.stage=stage;
            result.entry=building_profile_->find_original_field(*role,1,*stage);break;
        }
        return result;
    }
    if (placement_preview) {
        // A ghost uses the authored cycle's initial image. It grants no paid
        // field, Farm association, progress or original construction semantics.
        result.stage=0;result.entry=building_profile_->find_original_field(*role,1,0);
        return result;
    }
    const auto owner=world_->building_owner_at(cell);
    if (!owner) return result;
    const auto& field=world_->building(*owner);
    if (field.kind!=kind || field.cell!=cell) return result;
    const auto& production=world_->original_production_state();
    if (!production) return result;
    const auto bind=[&](simulation::BuildingId farm_id,simulation::Object expected_kind) {
        const auto& farm=world_->building(farm_id);
        if (farm.kind!=expected_kind) return;
        // Rule36 holds Hemp at actual80 until physical pickup. Keep its last
        // qualified image while preserving the real progress in the descriptor.
        const auto stage=assets::authored_farm_progress_stage(
            agriculture_reconfiguration() ? std::min(farm.progress,79):farm.progress);
        if (!stage) return;
        result.farm=farm_id;result.progress=farm.progress;result.stage=stage;
        result.entry=building_profile_->find_original_field(*role,1,*stage);
    };
    // These are the existing bounded ownership records (at most two Hemp and
    // three Food Farms), never proximity, stock or a reconstructed crop clock.
    if (kind==simulation::Object::OriginalHempField) {
        for (const auto& farm:production->hemp_farms) if (farm.field_id==owner) {
            bind(farm.farm_id,simulation::Object::OriginalHempFarm);break;
        }
    } else for (const auto& farm:production->food.farms) if (farm.field_id==owner) {
        const auto expected=kind==simulation::Object::OriginalWheatField ?
            simulation::OriginalFoodCrop::Wheat:simulation::OriginalFoodCrop::Millet;
        if (farm.crop==expected) bind(farm.farm_id,simulation::Object::OriginalFoodFarm);
        break;
    }
    return result;
}
const assets::BuildingVisualEntry* SandboxView::original_building_entry(simulation::Cell cell,
        simulation::Object kind,bool placement_preview) const {
    if (!world_ || !original_production_fixture() || !building_profile_) return nullptr;
    if (playable_fishing() && kind==simulation::Object::OriginalFishingQuay) {
        auto orientation=fishing_orientation_;
        if (!placement_preview) {
            const auto owner=world_->building_owner_at(cell);if (!owner || !world_->fishing_state()) return nullptr;
            const auto& quays=world_->fishing_state()->quays;
            const auto quay=std::find_if(quays.begin(),quays.end(),[&](const auto& row){return row.quay_id==*owner;});
            if (quay==quays.end()) return nullptr;orientation=quay->orientation;
        }
        return building_profile_->find_fishing_quay(orientation);
    }
    if (original_irrigation() && kind==simulation::Object::OriginalIrrigationPump) {
        auto orientation=irrigation_orientation_;
        if (!placement_preview) {
            const auto id=world_->building_owner_at(cell);if (!id || !world_->irrigation_state()) return nullptr;
            const auto& pumps=world_->irrigation_state()->pumps;
            const auto row=std::lower_bound(pumps.begin(),pumps.end(),*id,[](const auto& pump,auto wanted){return pump.building_id<wanted;});
            if (row==pumps.end() || row->building_id!=*id) return nullptr;
            orientation=row->orientation;
        }
        return assets::find_irrigation_pump_visual(*building_profile_,orientation);
    }
    if (original_plantations() && simulation::original_industry_plant(kind)) {
        const auto model=static_cast<std::uint16_t>(26U+static_cast<unsigned>(kind)-static_cast<unsigned>(simulation::Object::OriginalTeaBush26));
        if (placement_preview) return assets::find_plantation_visual(*building_profile_,model,0);
        const auto id=world_->building_owner_at(cell);
        if (!id || !world_->plantations_state()) return nullptr;
        for (const auto& plant:world_->plantations_state()->plants) if (plant.plant_id==*id)
            return assets::find_plantation_visual(*building_profile_,model,plant.growth);
        return nullptr;
    }
    const auto role=original_building_visual_role(kind);
    if (role && assets::original_field_role_index(*role))
        return original_field_visual_selection(cell,kind,placement_preview).entry;
    return role ? building_profile_->find_original_building(*role,
        static_cast<std::uint8_t>(simulation::building_footprint(rules_,world_->rule_version(),kind).width)):nullptr;
}
std::uint8_t SandboxView::original_rice_neighbor_mask(simulation::Cell cell) const {
    const auto begin=original_rice_preview_masks_.begin();
    const auto end=begin+static_cast<std::ptrdiff_t>(original_rice_preview_mask_count_);
    const auto found=std::lower_bound(begin,end,cell,[](const auto& row,simulation::Cell key) {
        return std::tie(row.cell.y,row.cell.x)<std::tie(key.y,key.x);
    });
    return found!=end && found->cell==cell ? found->mask:0;
}
void SandboxView::prepare_original_rice_preview() {
    if (!world_ || !original_agriculture() || !input_focused_ || tool_!=43 || !hovered_ ||
        help_open_ || budget_warning_ || pending_demolition_ || road_start_ || bridge_start_ || ramp_start_) {
        original_rice_preview_cell_.reset();original_rice_preview_revision_=UINT64_MAX;return;
    }
    if (original_rice_preview_cell_==hovered_ && original_rice_preview_revision_==world_->road_revision()) return;
    original_rice_preview_mask_=original_rice_neighbor_mask(*hovered_);
    original_rice_preview_cell_=hovered_;original_rice_preview_revision_=world_->road_revision();
}
bool SandboxView::draw_irrigation_overlay() {
    if (!original_irrigation() || !irrigation_overlay_) return true;
    for (const auto& ditch:irrigation_visuals_) {
        const auto ground=world_for({double(ditch.cell.x),double(ditch.cell.y)});
        const bool wet=world_->irrigation_ditch_wet(ditch.cell);
        if (!draw_diamond({ground.x,ground.y-20},wet ? 55:160,wet ? 175:115,wet ? 245:70,true,.38F)) return false;
    }
    for (const auto& body:world_->buildings()) {
        const auto kind=body.kind;
        const bool field=kind==simulation::Object::OriginalWheatField || kind==simulation::Object::OriginalMilletField ||
            kind==simulation::Object::OriginalRiceField || kind==simulation::Object::OriginalCabbageField ||
            kind==simulation::Object::OriginalSoybeanField || (irrigation_productivity() && kind==simulation::Object::OriginalHempField) || simulation::original_industry_plant(kind);
        if (!body.placed || !field) continue;
        const auto status=world_->irrigation_field_status(body.cell);
        const auto ground=world_for({double(body.cell.x),double(body.cell.y)});
        if (!draw_diamond({ground.x,ground.y-20},status.water_available ? 55:180,
            status.water_available ? 210:130,status.water_available ? 245:70,false)) return false;
    }
    const int scale=layout_.scale;
    const int width=std::max(0,layout_.map.w-16*scale);
    if (width<160*scale || layout_.map.h<48*scale) return true;
    const SDL_FRect box{float(layout_.map.x+4*scale),float(layout_.map.y+4*scale),float(width+8*scale),float(40*scale)};
    if (!SDL_SetRenderDrawColor(renderer_,19,29,43,235) || !SDL_RenderFillRect(renderer_,&box) ||
        !SDL_SetRenderDrawColor(renderer_,235,240,245,255)) return false;
    // Both text origins and their bounded widths fit the map. draw_text changes
    // render scale for glyphs, so retaining the unscaled map clip would crop
    // the first line. Restore the caller's exact clip after this local legend.
    const bool clipped=SDL_RenderClipEnabled(renderer_);
    SDL_Rect clip{};
    if ((clipped && !SDL_GetRenderClipRect(renderer_,&clip)) ||
        !SDL_SetRenderClipRect(renderer_,nullptr)) return false;
    struct RestoreLegendClip {
        SDL_Renderer* renderer;
        bool enabled;
        SDL_Rect clip;
        ~RestoreLegendClip() { (void)SDL_SetRenderClipRect(renderer,enabled ? &clip:nullptr); }
    } restore_clip{renderer_,clipped,clip};
    return
        draw_text(layout_.map.x+8*scale,layout_.map.y+8*scale,"Irrigation: blue supplied / brown dry",width) &&
        draw_text(layout_.map.x+8*scale,layout_.map.y+25*scale,irrigation_productivity() ?
            "AUTHORED wet work: +1 progress per4 eligible wet ticks":playable_agriculture() ?
            "AUTHORED base yields; no irrigation bonus":"Yield bonuses PARTIAL; locked crops remain locked",width);
}

void SandboxView::prepare_irrigation_visuals(bool force) {
    if (!world_ || !original_irrigation() || !world_->irrigation_state()) {
        irrigation_visuals_.clear();irrigation_visual_mask_.clear();irrigation_pump_display_.clear();return;
    }
    // Status includes staffing allocation. Prepare once after an actual World
    // tick/command/publication, never from sprite selection or inspector drawing.
    if (force || irrigation_display_tick_!=world_->ticks() || irrigation_display_sequence_!=world_->command_sequence()) {
        irrigation_pump_display_.clear();irrigation_pump_display_.reserve(world_->irrigation_state()->pumps.size());
        for (const auto& pump:world_->irrigation_state()->pumps)
            if (world_->building(pump.building_id).placed)
                irrigation_pump_display_.emplace_back(pump.building_id,world_->irrigation_pump_status(pump.building_id));
        irrigation_display_tick_=world_->ticks();irrigation_display_sequence_=world_->command_sequence();
    }
    if (!force && irrigation_visual_sequence_==world_->command_sequence() && irrigation_visual_road_revision_==world_->road_revision()) return;
    irrigation_visual_mask_.assign(static_cast<std::size_t>(world_->width())*static_cast<std::size_t>(world_->height()),0);
    irrigation_visuals_.clear();const auto& ditches=world_->irrigation_state()->ditches;
    irrigation_visuals_.reserve(ditches.size());
    for (const auto& ditch:ditches) {
        irrigation_visual_mask_[static_cast<std::size_t>(ditch.cell.y)*static_cast<std::size_t>(world_->width())+static_cast<std::size_t>(ditch.cell.x)]=1;
        irrigation_visuals_.push_back({ditch.cell,sandbox_ui::irrigation_visual_variant(*world_,ditch.cell)});
    }
    irrigation_visual_sequence_=world_->command_sequence();irrigation_visual_road_revision_=world_->road_revision();
}

void SandboxView::prepare_fishing_visuals(bool force) {
    if (!world_ || !playable_fishing() || !world_->fishing_state()) {
        fishing_visuals_.clear();fishing_visual_tick_=fishing_visual_sequence_=UINT64_MAX;return;
    }
    if (!force && fishing_visual_tick_==world_->ticks() && fishing_visual_sequence_==world_->command_sequence()) return;
    fishing_visuals_.clear();const auto& state=*world_->fishing_state();
    for (const auto& quay:state.quays) {
        const auto& body=world_->building(quay.quay_id);
        const auto shape=original::fishing_quay_geometry(body.cell,quay.orientation);
        FishingVisual display;display.quay_id=quay.quay_id;display.occupied=shape.occupied;display.dock=shape.dock;
        display.road_connected=!world_->building_entrances(quay.quay_id).empty();
        const auto boat=std::find_if(state.boats.begin(),state.boats.end(),[&](const auto& row){return quay.boat && row.id==*quay.boat;});
        if (boat!=state.boats.end()) {
            if (boat->site_index<state.sites.size()) display.ground=state.sites[boat->site_index].cell;
            // Retain real consecutive route edges only; this is a bounded UI overlay,
            // never a new path query or a shortcut across unshown water/land.
            if (boat->path_vertex<boat->path.size()) {
                display.route_total_edges=boat->path.size()-boat->path_vertex-1;
                const auto shown=std::min<std::size_t>(256,display.route_total_edges);display.route.reserve(shown);
                for (std::size_t i=0;i<shown;++i) {
                    const auto a=boat->path[boat->path_vertex+i],b=boat->path[boat->path_vertex+i+1];
                    display.route.emplace_back(world_for({double(a.x),double(a.y)}),world_for({double(b.x),double(b.y)}));
                }
            }
        }
        fishing_visuals_.push_back(std::move(display));
    }
    fishing_visual_tick_=world_->ticks();fishing_visual_sequence_=world_->command_sequence();
}

void SandboxView::prepare_hunting_visuals(bool force) {
    if (!world_ || !playable_hunting() || !world_->hunting_state()) {
        hunting_visuals_.clear();hunting_visual_tick_=hunting_visual_sequence_=UINT64_MAX;return;
    }
    if (!force && hunting_visual_tick_==world_->ticks() && hunting_visual_sequence_==world_->command_sequence()) return;
    hunting_visuals_.clear();const auto& state=*world_->hunting_state();
    for (const auto& tent:state.tents) {
        HuntingVisual visual;visual.tent_id=tent.tent_id;visual.road_connected=!world_->building_entrances(tent.tent_id).empty();
        const auto hunter=std::find_if(state.hunters.begin(),state.hunters.end(),[&](const auto& row){return tent.hunter && row.id==*tent.hunter;});
        if (hunter!=state.hunters.end()) {
            if (hunter->habitat_index<state.habitats.size()) visual.habitat=state.habitats[hunter->habitat_index].centre;
            const auto animal=std::find_if(state.animals.begin(),state.animals.end(),[&](const auto& row){return hunter->target && row.id==*hunter->target;});
            if (animal!=state.animals.end()) visual.target=animal->current;
            if (hunter->path_vertex<hunter->path.size()) {
                visual.route_total_edges=hunter->path.size()-hunter->path_vertex-1;
                const auto shown=std::min<std::size_t>(256,visual.route_total_edges);visual.route.reserve(shown);
                for (std::size_t i=0;i<shown;++i) {
                    const auto a=hunter->path[hunter->path_vertex+i],b=hunter->path[hunter->path_vertex+i+1];
                    visual.route.emplace_back(world_for({double(a.x),double(a.y)}),world_for({double(b.x),double(b.y)}));
                }
            }
        }
        hunting_visuals_.push_back(std::move(visual));
    }
    hunting_visual_tick_=world_->ticks();hunting_visual_sequence_=world_->command_sequence();
}

void SandboxView::prepare_original_field_order(bool force) {
    prepare_irrigation_visuals(force);
    prepare_fishing_visuals(force);
    prepare_hunting_visuals(force);
    prepare_agriculture_inspection(force);
    prepare_agriculture_visuals(force);
    prepare_demolition_inspections();
    prepare_city_start_guidance(force);
    prepare_production_inspection(force);
    prepare_tool_context(force);
    if (!force && world_ && original_field_order_revision_==world_->road_revision()) return;
    original_field_order_count_=0;
    original_rice_visual_count_=0;
    original_rice_preview_mask_count_=0;
    original_rice_preview_cell_.reset();original_rice_preview_revision_=UINT64_MAX;
    original_field_order_revision_=world_ ? world_->road_revision():UINT64_MAX;
    if (!world_ || !original_production_fixture() || !world_->original_production_state()) return;
    if (original_agriculture()) {
        const auto& fields=world_->agriculture_fields();
        // Reverse each actual Rice neighbor contribution into at most256
        // candidate cells. No full-grid pass and no hover/frame neighbor read.
        for (const auto& field:fields) {
            const auto& body=world_->building(field.field_id);
            if (!body.placed || body.kind!=simulation::Object::OriginalRiceField) continue;
            for (std::size_t bit=0;bit<original_rice_neighbor_offsets.size();++bit) {
                const auto offset=original_rice_neighbor_offsets[bit];
                const simulation::Cell candidate{body.cell.x-offset.x,body.cell.y-offset.y};
                if (!world_->in_bounds(candidate)) continue;
                const auto begin=original_rice_preview_masks_.begin();
                const auto end=begin+static_cast<std::ptrdiff_t>(original_rice_preview_mask_count_);
                const auto row=std::lower_bound(begin,end,candidate,[](const auto& item,simulation::Cell key) {
                    return std::tie(item.cell.y,item.cell.x)<std::tie(key.y,key.x);
                });
                if (row!=end && row->cell==candidate) row->mask=static_cast<std::uint8_t>(row->mask | (1U<<bit));
                else {
                    if (original_rice_preview_mask_count_==original_rice_preview_masks_.size())
                        throw std::logic_error("Rice preview topology exceeds its bounded field neighborhood");
                    std::move_backward(row,end,end+1);
                    *row={candidate,static_cast<std::uint8_t>(1U<<bit)};++original_rice_preview_mask_count_;
                }
            }
        }
        for (const auto& field:fields) {
            if (field.crop!=simulation::AgricultureCrop::Rice || field.quantity!=0 ||
                original_rice_visual_count_==original_rice_visuals_.size()) continue;
            const auto& body=world_->building(field.field_id);
            if (!body.placed || body.kind!=simulation::Object::OriginalRiceField) continue;
            original_rice_visuals_[original_rice_visual_count_++]={field.field_id,field.farm_id,body.cell,
                original_rice_neighbor_mask(body.cell)};
        }
    }
    prepare_original_rice_preview();
    const auto flat_key=[&](const simulation::BuildingState& body) {
        const auto front=simulation::building_front_cell(rules_,world_->rule_version(),body.kind,body.cell);
        const double u=double(front.x)-geometry_.border,v=double(front.y)-geometry_.border;
        return scene::WorldDrawKey{(u+v)*20+20,(u-v)*40,scene::WorldVisualLayer::SandboxBuilding,
            static_cast<unsigned>(body.id)};
    };
    const auto append=[&](std::optional<simulation::BuildingId> id) {
        if (!id || original_field_order_count_==original_field_order_.size()) return;
        const auto& field=world_->building(*id);
        if (!field.placed) return;
        const auto role=original_building_visual_role(field.kind);
        if ((!role || !assets::original_field_role_index(*role)) &&
            !(original_plantations() && simulation::original_industry_plant(field.kind))) return;
        std::array<FieldVisualNeighbor,4> neighbors{};std::size_t count=0;
        constexpr std::array<simulation::Cell,4> directions{{{-1,0},{0,-1},{1,0},{0,1}}};
        for (const auto offset:directions) {
            const auto owner=world_->building_owner_at({field.cell.x+offset.x,field.cell.y+offset.y});
            if (!owner || *owner==field.id) continue;
            const auto& neighbor=world_->building(*owner);
            const auto neighbor_role=original_building_visual_role(neighbor.kind);
            neighbors[count++]={neighbor.cell,
                simulation::building_footprint(rules_,world_->rule_version(),neighbor.kind),flat_key(neighbor),
                (neighbor_role && assets::original_field_role_index(*neighbor_role).has_value()) ||
                (original_plantations() && simulation::original_industry_plant(neighbor.kind))};
        }
        const auto order=authored_field_visual_order(field.cell,flat_key(field),
            std::span<const FieldVisualNeighbor>{neighbors.data(),count});
        original_field_order_[original_field_order_count_++]={field.id,order.key,order.adjusted,order.ambiguous};
    };
    // The existing ownership rows are the complete bounded field set. Progress,
    // crops and resources remain authority of World, not of this painter cache.
    const auto& production=*world_->original_production_state();
    for (const auto& farm:production.hemp_farms) append(farm.field_id);
    for (const auto& farm:production.food.farms) append(farm.field_id);
    if (original_agriculture())
        for (const auto& field:world_->agriculture_fields()) append(field.field_id);
    if (original_plantations() && world_->plantations_state())
        for (const auto& plant:world_->plantations_state()->plants) append(plant.plant_id);
}
void SandboxView::apply_original_field_order(DrawInstance& instance) const {
    if (instance.placement_preview || !unified_depth_ ||
        background_.landscape_mode()==LandscapeDebugMode::Snapshot ||
        !building_visuals_active() || !building_sprite_) return;
    const auto role=original_building_visual_role(instance.object);
    if (((!role || !assets::original_field_role_index(*role)) &&
        !(original_plantations() && simulation::original_industry_plant(instance.object))) ||
        !original_building_entry(instance.cell,instance.object)) return;
    for (std::size_t i=0;i<original_field_order_count_;++i) {
        const auto& order=original_field_order_[i];
        if (order.adjusted && instance.key.stable_id==static_cast<unsigned>(order.id)) {
            instance.key=order.key;break;
        }
    }
}
const assets::BuildingVisualEntry* SandboxView::resolved_building_entry(simulation::Cell cell,
        simulation::Object kind,bool placement_preview) const {
    const auto house=original_house_visual_selection(cell,kind,placement_preview);
    if (house.entry) return house.entry;
    if (const auto* entry=original_building_entry(cell,kind,placement_preview)) return entry;
    const auto role=visual_role(cell,kind,placement_preview);
    return role ? building_entry(*role):nullptr;
}
SandboxView::OriginalBuildingVisualDiagnostic SandboxView::original_building_visual_diagnostic(simulation::BuildingId id) const {
    OriginalBuildingVisualDiagnostic result;
    if (!world_ || !original_production_fixture()) return result;
    const auto& bodies=world_->buildings();
    const auto body=std::find_if(bodies.begin(),bodies.end(),[&](const auto& b){return b.id==id;});
    if (body==bodies.end()) return result;
    const auto role=original_building_visual_role(body->kind);if (!role) return result;
    result.applicable=true;result.role=*role;result.model_type=assets::original_building_visual_identity(*role)->model_type;
    result.actual_side=static_cast<std::uint8_t>(simulation::building_footprint(rules_,world_->rule_version(),body->kind).width);
    result.ground=building_visual_ground(body->cell,body->kind);
    const auto field=original_field_visual_selection(body->cell,body->kind);
    const auto* entry=field.entry ? field.entry:original_building_entry(body->cell,body->kind);
    result.configured=entry!=nullptr;result.active=result.configured && building_visuals_active() && building_sprite_;
    if (entry) {
        const auto& image=building_profile_->unique_images.at(entry->image_index);
        result.asset=entry->id;result.image_width=image.width;result.image_height=image.height;
        result.ground_x=entry->ground_x;result.ground_y=entry->ground_y;
        result.image_origin={result.ground.x-entry->ground_x,result.ground.y-entry->ground_y};
        if (field.entry) {
            result.field_farm=field.farm;result.field_stage=field.stage;result.field_farm_progress=field.progress;
            result.rice_neighbor_mask=field.rice_neighbor_mask;
            result.selection=field.rice_neighbor_mask ?
                multi_field_agriculture() ? "Original static Rice paddy topology; AUTHORED80 field work units per portion; canonical variation0":
                playable_agriculture() ? "Original static Rice paddy topology; AUTHORED80-tick production; canonical variation0":
                "Original Rice inactive paddy topology; Original work/season bank unavailable; canonical variation0; production locked":
                original_agriculture() && !playable_agriculture() && body->kind!=simulation::Object::OriginalHempField &&
                !(original_plantations() && (body->kind==simulation::Object::OriginalWheatField || body->kind==simulation::Object::OriginalMilletField)) ?
                "Original crop images; source quantity selector; production locked; canonical variation0 and authored anchor":
                multi_field_agriculture() ? "Original crop images; authored six-stage field work mapping; canonical variation0 and authored anchor":
                "Original crop images; authored six-stage Farm progress mapping; canonical variation0 and authored anchor";
            if (result.active && unified_depth_ && background_.landscape_mode()!=LandscapeDebugMode::Snapshot)
                for (std::size_t i=0;i<original_field_order_count_;++i) if (original_field_order_[i].id==id) {
                    const auto& order=original_field_order_[i];
                    result.field_order_adjusted=order.adjusted;result.field_order_ambiguous=order.ambiguous;
                    result.field_painter_key=order.key;break;
                }
        } else result.selection="canonical static representative; authored front-cell anchor";
        result.evidence=entry->evidence;
        if (!result.active) result.fallback_reason="F4 historical comparison";
    } else {
        if (building_profile_ && building_profile_->original_building_prepared)
            result.fallback_reason=building_profile_->fallback_original_building(*role,result.actual_side);
        if (building_profile_ && building_profile_->find_original_field(*role,result.actual_side,0))
            result.fallback_reason="No paid Field/Farm progress binding; authored fallback";
        if (result.fallback_reason.empty()) result.fallback_reason=original_building_fallback_reason_;
    }
    return result;
}
SandboxView::PlantationVisualDiagnostic SandboxView::plantation_visual_diagnostic(simulation::BuildingId id) const {
    PlantationVisualDiagnostic result;
    if (!world_ || !original_plantations() || !world_->plantations_state()) return result;
    for (const auto& plant:world_->plantations_state()->plants) if (plant.plant_id==id) {
        const auto& body=world_->building(id);
        if (!simulation::original_industry_plant(body.kind)) return result;
        result.applicable=true;result.model_type=static_cast<std::uint16_t>(26U+
            static_cast<unsigned>(body.kind)-static_cast<unsigned>(simulation::Object::OriginalTeaBush26));
        result.growth=plant.growth;result.source=plant.source_id;
        result.stage=assets::plantation_growth_visual_stage(result.model_type,plant.growth);
        result.ground=building_visual_ground(body.cell,body.kind);
        const auto* entry=original_building_entry(body.cell,body.kind);
        result.configured=entry!=nullptr;result.active=result.configured && building_visuals_active() && building_sprite_;
        result.selection="Original plant images; authored80-tick quantity projection; canonical variation0, harvest flag false; authored anchor";
        if (entry) {
            const auto& image=building_profile_->unique_images.at(entry->image_index);
            result.asset=entry->id;result.image_width=image.width;result.image_height=image.height;
            result.image_origin={result.ground.x-entry->ground_x,result.ground.y-entry->ground_y};
            if (!result.active) result.fallback_reason="F4 historical comparison";
        } else result.fallback_reason="Authored plant marker; complete verified plantation visual supplement unavailable";
        break;
    }
    return result;
}
bool SandboxView::append_original_building_visual_diagnostic(std::vector<std::string>& lines,
        simulation::BuildingId id) const {
    const auto art=original_building_visual_diagnostic(id);
    if (!art.applicable) return false;
    const bool agriculture_field=original_agriculture() && !playable_agriculture() && art.model_type>=195 && art.model_type<=199 &&
        !(original_plantations() && (art.model_type==195 || art.model_type==196));
    const auto append_field_details=[&] {
        if (art.rice_neighbor_mask && art.field_farm) {
            lines.push_back(playable_agriculture() ? "Static Rice paddy art; AUTHORED growth and harvest active":
                "Inactive Rice paddy; growth and harvest remain locked");
            if (playable_agriculture())
                lines.push_back(std::string(multi_field_agriculture() ? "Actual field growth ":"Actual Farm growth ")+
                    std::to_string(world_->agriculture_field_progress(id))+"/80 (AUTHORED)");
            lines.push_back("Farm #"+std::to_string(static_cast<unsigned>(*art.field_farm)));
            if (debug_open_) lines.push_back("Rice8-neighbor mask "+std::to_string(*art.rice_neighbor_mask)+"; variation0");
            return;
        }
        if (!art.field_stage || !art.field_farm) return;
        lines.push_back("Field visual stage "+std::to_string(*art.field_stage+1)+
            (agriculture_field ? "/6 (quantity selector)":"/6 (authored)"));
        lines.push_back(std::string(multi_field_agriculture() ? "Field #":"Farm #")+
            std::to_string(static_cast<unsigned>(multi_field_agriculture() ? id:*art.field_farm))+" progress "+
            std::to_string(art.field_farm_progress)+(agriculture_field ? "/10000 quantity":"/80"));
        lines.push_back(agriculture_field ? agriculture_production_status(original_plantations(),playable_agriculture(),multi_field_agriculture(),physical_food_growers()):
            "Original crop images; authored growth and anchor");
        lines.push_back(agriculture_field ? "Canonical variation0; actual stored field quantity":
            "Canonical variation0; original calendar not reproduced");
        if (art.field_order_ambiguous)
            lines.push_back("Complex adjacent ordering; historical painter retained");
    };
    if (!debug_open_) {
        lines.push_back(art.active ? art.rice_neighbor_mask ? "Art: original inactive Rice paddy":art.field_stage ? agriculture_field ?
            "Art: original crop image; quantity selector":"Art: original crop image; authored growth":
            "Art: original static image":"Art: authored fallback");
        append_field_details();
        return true;
    }
    lines.push_back(std::string("Building visuals ")+(building_enabled_ ? "ON":"OFF"));
    lines.push_back(std::string("Visual role ")+assets::original_building_role_name(art.role));
    lines.push_back(std::string("Visual configured ")+(art.configured ? "yes":"no"));
    if (art.asset) {
        lines.push_back("SG3 "+art.asset->archive_relative_path.generic_string()+" #"+std::to_string(art.asset->image_index));
        lines.push_back("Image "+std::to_string(art.image_width)+"x"+std::to_string(art.image_height));
        lines.push_back("Anchor "+std::to_string(art.ground_x)+","+std::to_string(art.ground_y));
        if ((art.field_stage || art.rice_neighbor_mask) && art.field_farm) {
            append_field_details();
        } else lines.push_back("Evidence: registered static base; authored anchor");
    }
    if (!art.fallback_reason.empty()) lines.push_back(art.fallback_reason);
    return true;
}
SandboxView::OriginalHouseDisplayStats SandboxView::original_house_display_stats() const {
    OriginalHouseDisplayStats stats;
    stats.source=original_house_source_;stats.fallback_reason=original_house_fallback_reason_;
    stats.preparation_error=original_house_preparation_error_;
    stats.configured=building_profile_ && building_profile_->original_house_prepared;
    if (stats.configured) {
        for (std::size_t index=0;index<stats.configured_types.size();++index)
            stats.configured_types[index]=building_profile_->original_house_entries[index].has_value();
        stats.active=building_visuals_active() && building_sprite_ &&
            std::any_of(stats.configured_types.begin(),stats.configured_types.end(),[](bool value){return value;});
        std::vector<bool> seen(building_profile_->unique_images.size(),false);
        for (const auto& entry:building_profile_->original_house_entries) if (entry &&
            entry->image_index>=building_core_image_count_ && !seen.at(entry->image_index)) {
            seen[entry->image_index]=true;++stats.additional_assets;
            stats.additional_bytes+=building_profile_->unique_images[entry->image_index].pixels.size();
        }
    }
    stats.drawn_instances=original_house_drawn_instances_;stats.authored_fallbacks=original_house_authored_fallbacks_;
    return stats;
}
SandboxView::OriginalHouseVisualSelection SandboxView::original_house_visual_selection(simulation::Cell cell,
        simulation::Object kind,bool placement_preview) const {
    OriginalHouseVisualSelection result;
    if (!world_ || !original_production_fixture() || !simulation::original_house_kind(kind)) return result;
    result.applicable=true;
    result.actual_side=static_cast<std::uint8_t>(simulation::building_footprint(rules_,world_->rule_version(),kind).width);
    if (placement_preview) result.house_type=static_cast<std::uint16_t>(
        simulation::original_elite_house_kind(kind) ? original::HouseType::EliteUnoccupied:original::HouseType::Vacant);
    else if (const auto owner=world_->building_owner_at(cell)) {
        const auto& houses=world_->original_economy_state()->houses;
        const auto found=std::find_if(houses.begin(),houses.end(),[&](const auto& house){return house.building_id==*owner;});
        if (found!=houses.end()) {
            result.house_type=static_cast<std::uint16_t>(found->house.type);
            if (found->house.type==original::HouseType::Vacant) {
                // The special paid Type2 purchase publishes group0x47a. A
                // generic setter/previously occupied empty House is a different
                // original context. Reconstruct this choice from the existing
                // validated, persisted first-admission history on every query.
                const auto& history=world_->original_production_state()->housing.houses;
                const auto row=std::find_if(history.begin(),history.end(),
                    [&](const auto& h){return h.building_id==*owner;});
                const original::HouseState empty{.type=original::HouseType::Vacant};
                if (kind!=simulation::Object::Household || found->house!=empty ||
                    row==history.end() || row->first_admission_tick) return result;
            }
        }
    }
    if (building_profile_) result.entry=building_profile_->find_original_house(result.house_type,result.actual_side);
    return result;
}
SandboxView::OriginalHouseVisualDiagnostic SandboxView::original_house_visual_diagnostic(simulation::BuildingId id) const {
    OriginalHouseVisualDiagnostic result;
    if (!world_ || !original_production_fixture()) return result;
    const auto& buildings=world_->buildings();
    const auto found=std::find_if(buildings.begin(),buildings.end(),[&](const auto& body){return body.id==id;});
    if (found==buildings.end() || !simulation::original_house_kind(found->kind)) return result;
    const auto selected=original_house_visual_selection(found->cell,found->kind);
    result.applicable=selected.applicable;result.house_type=selected.house_type;result.actual_side=selected.actual_side;
    result.ground=building_visual_ground(found->cell,found->kind);
    result.configured=selected.entry!=nullptr;
    result.active=result.configured && building_visuals_active() && building_sprite_;
    result.authored_vacant_foundation=selected.applicable && selected.house_type==2 && selected.actual_side==2 && !result.active;
    if (selected.entry) {
        const auto& entry=*selected.entry;const auto& image=building_profile_->unique_images.at(entry.image_index);
        result.asset=entry.id;result.image_width=image.width;result.image_height=image.height;
        result.ground_x=entry.ground_x;result.ground_y=entry.ground_y;
        result.image_origin={result.ground.x-entry.ground_x,result.ground.y-entry.ground_y};
        result.selection=original_house_source_==VisualProfileSource::Custom ?
            "custom static representative":"canonical static representative";
        result.evidence=entry.evidence;
        if (!result.active) result.fallback_reason="F4 authored comparison";
    } else {
        if (building_profile_ && building_profile_->original_house_prepared)
            result.fallback_reason=building_profile_->fallback_original_house(selected.house_type,selected.actual_side);
        if (result.fallback_reason.empty()) result.fallback_reason=original_house_fallback_reason_;
        if (result.fallback_reason.empty()) result.fallback_reason="No proven original sprite for this House type/body";
    }
    return result;
}
SandboxView::BuildingDisplayStats SandboxView::building_display_stats() const {
    BuildingDisplayStats stats;
    stats.configured=building_profile_.has_value();
    stats.decoded_assets=building_profile_ ? building_profile_->unique_images.size():0;
    stats.texture_uploads=building_texture_count();
    stats.drawn_instances=building_drawn_instances_;
    stats.placeholder_fallbacks=building_placeholder_fallbacks_;
    if (building_profile_)
        for (const auto role:assets::building_roles)
            stats.configured_roles[assets::role_index(role)]=building_entry(role)!=nullptr;
    return stats;
}
const assets::BuildingVisualEntry* SandboxView::building_entry(assets::BuildingVisualRole role) const {
    const auto* entry=building_profile_ ? building_profile_->find(role):nullptr;
    if (!entry || !world_) return entry;
    if (role==assets::BuildingVisualRole::Well || role==assets::BuildingVisualRole::HealthPost) {
        const auto kind=role==assets::BuildingVisualRole::Well ? simulation::Object::Well:
            simulation::Object::HealthPost;
        if (entry->footprint_side!=simulation::building_footprint(rules_,world_->rule_version(),kind).width)
            return nullptr;
    }
    return entry;
}
std::optional<assets::BuildingVisualRole> SandboxView::visual_role(simulation::Cell cell,
    simulation::Object object,bool placement_preview) const {
    if ((original_save_fixture_ && object==simulation::Object::Household) ||
        simulation::original_elite_house_kind(object)) return std::nullopt;
    if (original_influence_fixture() && object==simulation::Object::OriginalInfluenceSource)
        return assets::BuildingVisualRole::Well; // Presentation only; no legacy Well authority.
    const auto role=building_visual_role(object);
    if (role==assets::BuildingVisualRole::Household && building_profile_ &&
        simulation::desirability_profile(rules_)) {
        const auto owner=placement_preview ? std::nullopt:world_->building_owner_at(cell);
        const auto level=owner ? static_cast<unsigned>(world_->household_level(*owner)):0U;
        return building_profile_->household_role(level);
    }
    return role;
}
void SandboxView::set_road_visuals(const std::filesystem::path& manifest,
                                   VisualProfileSource source) {
    if (manifest.empty()) {
        road_sprites_.reset();road_profile_.reset();road_manifest_.clear();
        ramp_presentation_.clear();
        prepare_original_road_visuals();
        road_source_=VisualProfileSource::Fallback;return;
    }
    if (!renderer_) { road_manifest_=manifest;road_source_=source;return; }
    auto profile=assets::load_road_visual_profile(data_root_,manifest);
    auto sprites=std::make_unique<RoadSpriteSet>();
    sprites->initialize(renderer_,profile);
    RampPresentation ramps;
    ramps.prepare(&profile);
    road_sprites_=std::move(sprites);
    road_profile_=std::move(profile);
    ramp_presentation_=std::move(ramps);
    road_manifest_=manifest;
    road_source_=source;
    road_enabled_=true;
    road_masks_seen_.fill(false);road_draws_=road_fallbacks_current_=0;
    last_message_="Curated road preview active";
    enforce_fire_texture_budget();
    prepare_original_road_visuals();
}
std::optional<std::size_t> SandboxView::original_road_visual_index(simulation::Cell cell) const {
    const auto key=[](simulation::Cell p){return std::pair{p.y,p.x};};
    const auto found=std::lower_bound(original_road_visuals_.begin(),original_road_visuals_.end(),cell,
        [&](const OriginalRoadVisual& a,simulation::Cell b){return key(a.cell)<key(b);});
    if(found==original_road_visuals_.end() || found->cell!=cell) return std::nullopt;
    return static_cast<std::size_t>(found-original_road_visuals_.begin());
}
void SandboxView::prepare_original_road_visuals() {
    original_road_visuals_.clear();preview_original_roads_.clear();
    original_road_visual_revision_=original_road_preview_build_=UINT64_MAX;
    original_road_preview_valid_=false;
    if(!world_) return;
    const auto& plan=background_.plan();const auto& items=background_.draw_items();
    for(std::size_t i=0;i<items.size();++i) {
        if(!background_.original_road_ground_item(i) || !items[i].footprint) continue;
        const auto& footprint=plan.footprints[items[i].plan_index];
        OriginalRoadVisual road;road.cell={int(footprint.origin.x),int(footprint.origin.y)};road.renderer_index=i;
        // The existing prepared profile is the only family table. Unknown,
        // ambiguous, additive or unprepared styles keep their historical image.
        if(road_profile_ && road_profile_->replaces_ground &&
            plan.assets[footprint.asset_index].status==maps::StoredStatus::Rendered) {
            const auto& record=plan.assets[footprint.asset_index].record;const auto& id=record.id;
            if(road_source_==VisualProfileSource::Builtin && plan.regenerated && plan.regenerated->historical_ground_family) {
                const auto& ground=*plan.regenerated->historical_ground_family;
                road.stale_ground=id.archive_relative_path==ground.first.archive_relative_path &&
                    id.image_index>=ground.first.image_index && id.image_index-ground.first.image_index<ground.count &&
                    record.image_type==30 && record.width==78 && record.height>=40 && record.isometric_size_flag==1 &&
                    record.uncompressed_length==3200 && record.horizontal_mirror_offset==0 && record.animation_sprites==0;
            }
            unsigned matches=0;
            for(std::uint8_t mask=0;mask<16;++mask)if(const auto* entry=road_profile_->find(mask);entry && entry->id==id) {
                road.historical_mask=mask;++matches;
            }
            if(matches!=1)road.historical_mask.reset();
        }
        original_road_visuals_.push_back(road);
    }
    std::sort(original_road_visuals_.begin(),original_road_visuals_.end(),[](const auto& a,const auto& b) {
        return std::pair{a.cell.y,a.cell.x}<std::pair{b.cell.y,b.cell.x};
    });
    if(agriculture_reconfiguration())agriculture_road_replacement_cells_.reserve(
        agriculture_world_objects_.size()+original_road_visuals_.size()+256U);
    refresh_original_road_visuals();
}
void SandboxView::refresh_original_road_visuals(std::span<const simulation::Cell> changed) {
    if(!world_)return;
    const auto refresh=[&](OriginalRoadVisual& road) {
        road.mask=sandbox_ui::road_neighbor_mask(*world_,road.cell);
        road.entrance=sandbox_ui::entrance_mask(*world_,road.cell);
    };
    if(changed.empty()) for(auto& road:original_road_visuals_)refresh(road);
    else for(const auto cell:changed)for(const simulation::Cell offset:
        {simulation::Cell{0,0},{0,-1},{1,0},{0,1},{-1,0}})
        if(const auto index=original_road_visual_index({cell.x+offset.x,cell.y+offset.y}))refresh(original_road_visuals_[*index]);
    original_road_visual_revision_=world_->road_revision();
    original_road_preview_build_=UINT64_MAX;
}
void SandboxView::refresh_original_road_preview() {
    if(original_road_visual_revision_!=world_->road_revision())refresh_original_road_visuals();
    const bool valid=road_start_.has_value() && road_preview_.valid;
    if(original_road_preview_build_==road_plan_build_count_ && original_road_preview_valid_==valid)return;
    preview_original_roads_.clear();
    if(valid)for(const auto cell:road_preview_.cells)for(const simulation::Cell offset:
        {simulation::Cell{0,0},{0,-1},{1,0},{0,1},{-1,0}})
        if(const auto index=original_road_visual_index({cell.x+offset.x,cell.y+offset.y}))preview_original_roads_.push_back(*index);
    std::sort(preview_original_roads_.begin(),preview_original_roads_.end());
    preview_original_roads_.erase(std::unique(preview_original_roads_.begin(),preview_original_roads_.end()),preview_original_roads_.end());
    for(const auto index:preview_original_roads_) {
        auto& road=original_road_visuals_[index];
        road.preview_mask=sandbox_ui::road_neighbor_mask_for_preview(*world_,road_preview_.cells,road.cell);
    }
    original_road_preview_valid_=valid;original_road_preview_build_=road_plan_build_count_;
}
bool SandboxView::original_road_dynamic(const OriginalRoadVisual& road) const {
    if((!road.historical_mask && !road.stale_ground) || !unified_depth_ || background_.landscape_mode()==LandscapeDebugMode::Snapshot ||
        !road_visuals_active() || !road_sprites_ || !road_profile_->replaces_ground)return false;
    const auto index=static_cast<std::size_t>(&road-original_road_visuals_.data());
    const auto mask=std::binary_search(preview_original_roads_.begin(),preview_original_roads_.end(),index)?road.preview_mask:road.mask;
    return (road.stale_ground || (road.historical_mask && mask!=*road.historical_mask)) && road_profile_->find(mask);
}
SandboxView::RoadVisualDiagnostic SandboxView::road_visual_diagnostic(simulation::Cell cell) const {
    RoadVisualDiagnostic result;result.cell=cell;if(!world_ || !world_->in_bounds(cell))return result;
    result.original=world_->original_road(cell);result.road=world_->road_cell(cell);
    result.mode=result.road ? "Sandbox Road":"no supported transport Road";
    result.mask=sandbox_ui::road_neighbor_mask(*world_,cell);result.entrance=sandbox_ui::entrance_mask(*world_,cell);
    const auto index=original_road_visual_index(cell);
    if(index) {
        const auto& road=original_road_visuals_[*index];const auto& plan=background_.plan();
        const auto& footprint=plan.footprints[background_.draw_items()[road.renderer_index].plan_index];
        result.historical_asset=plan.assets[footprint.asset_index].record.id;
        if(plan.regenerated && footprint.id<plan.regenerated->footprint_assets.size())
            if(const auto asset=plan.regenerated->footprint_assets[footprint.id])result.regenerated_ground=plan.assets[*asset].record.id;
        result.actual_asset=result.historical_asset;result.historical_mask=road.historical_mask;result.supported=road.historical_mask.has_value() || road.stale_ground;
        result.stale_ground=road.stale_ground;
        result.image_origin=footprint.image_origin;
        if(background_.elevated())result.image_origin.y-=maps::landscape_height(plan,footprint.draw_cell_candidate.value_or(footprint.origin))*maps::landscape_height_step;
        result.dynamic=original_road_dynamic(road);
        if(result.dynamic && std::binary_search(preview_original_roads_.begin(),preview_original_roads_.end(),*index))result.mask=road.preview_mask;
        result.mode="historical original Road ground";
        if(!road_visuals_active())result.fallback="historical: Road profile unavailable or disabled";
        else if(background_.landscape_mode()==LandscapeDebugMode::Snapshot || !unified_depth_)result.fallback="historical comparison";
        else if(!result.supported)result.fallback="historical: style absent or ambiguous in prepared replacement profile";
        else if(!road_profile_->find(result.mask))result.fallback="historical: required mask not prepared";
    } else result.dynamic=world_->object_at(cell)==simulation::Object::Road;
    result.preview=road_start_ && road_preview_.valid && !result.road &&
        std::find(road_preview_.cells.begin(),road_preview_.cells.end(),cell)!=road_preview_.cells.end();
    if(result.preview) {result.dynamic=true;result.mask=sandbox_ui::road_neighbor_mask_for_preview(*world_,road_preview_.cells,cell);}
    if(result.dynamic && road_visuals_active() && road_sprites_) {
        if(const auto* entry=road_profile_->find(result.mask)) {
            result.actual_asset=entry->id;const auto ground=world_for({double(cell.x),double(cell.y)});
            result.image_origin={ground.x-entry->ground_x,ground.y-entry->ground_y};
            result.replacement=road_profile_->replaces_ground ? (result.preview?2:1):0;
            result.mode=result.original?(result.stale_ground?"ordinary original Road surface (61b snapshot Ground)":"dynamic original Road connection"):"Sandbox Road";
        } else result.fallback="prepared profile missing mask; historical original or Sandbox diagnostic retained";
    }
    return result;
}
std::optional<std::uint64_t> SandboxView::session_texture_headroom(
        bool include_walkers,bool include_fire,bool include_buildings) const {
    constexpr auto limit=maps::stored_max_texture_bytes;
    auto used=background_.plan().logical_texture_bytes;
    if (used>limit) return std::nullopt;
    const auto add=[&](const auto& images) {
        for (const auto& image:images) {
            const auto bytes=static_cast<std::uint64_t>(image.pixels.size());
            if (bytes>limit-used) return false;
            used+=bytes;
        }
        return true;
    };
    if ((include_walkers && walker_profile_ && !add(walker_profile_->unique_images)) ||
        (include_buildings && building_profile_ && !add(building_profile_->unique_images)) ||
        (road_profile_ && !add(road_profile_->unique_images))) return std::nullopt;
    if (include_fire && fire_sprites_) {
        const auto bytes=fire_sprites_->logical_bytes();
        if (bytes>limit-used) return std::nullopt;
        used+=bytes;
    }
    return limit-used;
}
void SandboxView::enforce_fire_texture_budget() {
    const auto exhausted=[&] { return !session_texture_headroom(true,true); };
    if (walker_animation_active_ && exhausted()) {
        try {
            const auto available=session_texture_headroom(false,true);
            if (!available) throw std::runtime_error("No session budget remains for historical walkers");
            auto prepared=prepare_legacy_walker_fallback(*available);
            publish_legacy_walker_fallback(std::move(prepared),"Complete walker animations yielded to the session RGBA budget");
        } catch (const std::exception& error) {
            // An already valid Fire remains prepared. With no admissible old
            // core, retire the whole optional pack together and use markers.
            walker_animation_fallback_reason_=std::string("Historical walker fallback unavailable: ")+error.what();
            walker_sprites_.reset();walker_profile_.reset();walker_animation_active_=false;
            fire_inspector_extension_=market_walker_extension_=service_walker_extension_=health_walker_extension_=false;
            visual_hits_.clear();visual_frame_valid_=false;walker_role_stats_={};
        }
    }
    if (health_walker_extension_ && exhausted()) {
        remove_health_walker_extension();
        health_walker_fallback_reason_="Session RGBA texture budget exhausted";
    }
    if (service_walker_extension_ && exhausted()) {
        remove_service_walker_extension();
        service_walker_fallback_reason_="Session RGBA texture budget exhausted";
    }
    if (market_walker_extension_ && exhausted()) {
        remove_market_walker_extension();
        market_walker_fallback_reason_="Session RGBA texture budget exhausted";
    }
    if (fire_inspector_extension_ && exhausted()) {
        remove_fire_inspector_extension();
        fire_inspector_fallback_reason_="Session RGBA texture budget exhausted";
    }
    if (fire_sprites_ && exhausted())
        set_fire_visuals({},VisualProfileSource::Fallback,"Session RGBA texture budget exhausted");
}
void SandboxView::set_fire_visuals(const std::filesystem::path& manifest,
                                  VisualProfileSource source,std::string fallback_reason) {
    if (manifest.empty()) {
        fire_sprites_.reset();fire_profile_.reset();fire_manifest_.clear();
        fire_source_=VisualProfileSource::Fallback;
        fire_fallback_reason_=fallback_reason.empty() ? "No fire clip selected":std::move(fallback_reason);
        fire_frames_drawn_.fill(false);
        fire_draws_=fire_fallback_draws_=0;
        return;
    }
    if (!renderer_) { fire_manifest_=manifest;fire_source_=source;return; }
    if (!simulation::fire_profile(rules_)) {
        set_fire_visuals({},VisualProfileSource::Fallback,"Active rules have no fire presentation");
        return;
    }
    try {
        auto profile=assets::load_fire_visual_profile(data_root_,manifest);
        const auto bytes=assets::fire_rgba_bytes(profile);
        const auto base=session_texture_headroom(false,false);
        const auto walker_bytes=walker_profile_ ? assets::walker_rgba_bytes(*walker_profile_):0;
        std::array<bool,assets::walker_visual_role_count> removed{};
        const auto available_for=[&]() -> std::optional<std::uint64_t> {
            if (!base) return std::nullopt;
            const auto retained=walker_bytes-exclusive_walker_images(removed).second;
            if (retained>*base) return std::nullopt;
            return *base-retained;
        };
        auto available=available_for();
        if ((!available || bytes>*available) && walker_animation_active_) {
            if (!base || bytes>*base)
                throw std::runtime_error("fire clip exceeds remaining session RGBA budget");
            auto legacy=prepare_legacy_walker_fallback(*base-bytes);
            auto sprites=std::make_unique<FireSpriteSet>();
            sprites->initialize(renderer_,profile,*base-legacy.sprites->logical_bytes());
            // The two candidate owners are ready before the complete pack or
            // any previously valid Fire is released. No partial schema7 pack.
            publish_legacy_walker_fallback(std::move(legacy),"Complete walker animations yielded to Fire within the session RGBA budget");
            fire_sprites_=std::move(sprites);fire_profile_=std::move(profile);
            fire_manifest_=manifest;fire_source_=source;fire_fallback_reason_.clear();
            fire_frames_drawn_.fill(false);fire_draws_=fire_fallback_draws_=0;
            return;
        }
        using Role=assets::WalkerVisualRole;
        // Preserve the fire-priority policy only on genuine aggregate pressure.
        // Plan optional eviction without changing any existing pixels/textures.
        if ((!available || bytes>*available) && health_walker_extension_) {
            removed[assets::walker_role_index(Role::HealthWorker)]=true;
            available=available_for();
        }
        if ((!available || bytes>*available) && service_walker_extension_) {
            removed[assets::walker_role_index(Role::Service)]=true;
            available=available_for();
        }
        if ((!available || bytes>*available) && market_walker_extension_) {
            removed[assets::walker_role_index(Role::Supplier)]=true;
            removed[assets::walker_role_index(Role::Distributor)]=true;
            available=available_for();
        }
        if ((!available || bytes>*available) && fire_inspector_extension_) {
            removed[assets::walker_role_index(Role::FireInspector)]=true;
            available=available_for();
        }
        if (!available || bytes>*available)
            throw std::runtime_error("fire clip exceeds remaining session RGBA budget");
        auto sprites=std::make_unique<FireSpriteSet>();
        sprites->initialize(renderer_,profile,*available);
        // Metadata, allocation and eager upload all succeed before foreign
        // optional textures may be released. Surviving roles need no source I/O.
        if (std::any_of(removed.begin(),removed.end(),[](bool value) { return value; })) {
            remove_walker_roles(removed);
            if (removed[assets::walker_role_index(Role::HealthWorker)]) {
                health_walker_extension_=false;
                health_walker_fallback_reason_="Session RGBA texture budget exhausted";
            }
            if (removed[assets::walker_role_index(Role::Service)]) {
                service_walker_extension_=false;
                service_walker_fallback_reason_="Session RGBA texture budget exhausted";
            }
            if (removed[assets::walker_role_index(Role::Supplier)]) {
                market_walker_extension_=false;
                market_walker_fallback_reason_="Session RGBA texture budget exhausted";
            }
            if (removed[assets::walker_role_index(Role::FireInspector)]) {
                fire_inspector_extension_=false;
                fire_inspector_fallback_reason_="Session RGBA texture budget exhausted";
            }
        }
        fire_sprites_=std::move(sprites);fire_profile_=std::move(profile);
        fire_manifest_=manifest;fire_source_=source;fire_fallback_reason_.clear();
        fire_frames_drawn_.fill(false);
        fire_draws_=fire_fallback_draws_=0;
    } catch (const std::exception& error) {
        if (walker_animation_active_) {
            fire_fallback_reason_=std::string("Fire candidate retained complete walker assets: ")+error.what();
            return;
        }
        set_fire_visuals({},VisualProfileSource::Fallback,std::string("Fire clip preparation failed: ")+error.what());
    }
}
SandboxView::FireDisplayStats SandboxView::fire_display_stats() const {
    FireDisplayStats stats;
    stats.animated=fire_profile_.has_value() && bool(fire_sprites_);
    stats.fallback_reason=fire_fallback_reason_;stats.draws=fire_draws_;
    stats.fallback_draws=fire_fallback_draws_;stats.frames_drawn=fire_frames_drawn_;
    if (fire_profile_) {
        stats.clip_id=fire_profile_->clip_id;stats.frames=fire_profile_->frames.size();
        stats.unique_assets=fire_profile_->unique_images.size();
    }
    if (fire_sprites_) {
        stats.texture_uploads=fire_sprites_->texture_count();
        stats.logical_bytes=fire_sprites_->logical_bytes();
    }
    return stats;
}
std::optional<std::size_t> SandboxView::fire_frame_for(simulation::BuildingId id) const {
    return world_ && fire_profile_ ? assets::fire_frame_index(*fire_profile_,world_->ticks(),
        static_cast<std::uint64_t>(id)):std::nullopt;
}
SandboxView::RoadDisplayStats SandboxView::road_display_stats() const {
    RoadDisplayStats stats;
    stats.configured=road_profile_.has_value();
    if (road_profile_) {
        for (std::size_t i=0;i<16;++i) stats.configured_masks[i]=road_profile_->tiles[i].has_value();
        stats.unique_assets=road_profile_->unique_images.size();
    }
    stats.texture_uploads=road_sprites_ ? road_sprites_->texture_count():0;
    stats.draws=road_draws_;stats.fallback_draws=road_fallbacks_current_;
    stats.masks_seen=road_masks_seen_;
    return stats;
}
void SandboxView::reset_camera() {
    fit_stored_camera(background_.plan(),camera_);
    camera_.offset.x+=layout_.map.x;
    camera_.offset.y+=layout_.map.y;
    if (demo_origin_) {
        const auto center=maps::terrain_world({static_cast<std::uint32_t>(demo_origin_->x+
            (simulation::industry_profile(rules_) ? 6 :
             rules_==simulation::RulesProfile::SettlementV4 ? 6 :
             rules_==simulation::RulesProfile::HouseholdV3 ? 5 :
             rules_==simulation::RulesProfile::ProductionV2 ? 3 : 2)),
            static_cast<std::uint32_t>(demo_origin_->y)},geometry_.border);
        camera_.zoom=std::clamp(camera_.zoom,1.0,4.0);
        camera_.center_on({center.x,center.y+20.0});
        camera_.offset.y+=layout_.map.y+std::min(75,layout_.map.h/5);
    }
    if(world_->bridges_supported() && (!world_->bridges().empty() || !world_->buildings().empty())) {
        simulation::Position focus{};
        if(world_->ramps_supported() && !world_->ramps().empty()) {
            const auto& r=world_->ramps().front();focus={(r.endpoint_a.x+r.endpoint_b.x)*.5,(r.endpoint_a.y+r.endpoint_b.y)*.5};
        } else if(!world_->bridges().empty()) {
            const auto& bridge=world_->bridges().front();
            focus={(bridge.bank_a.x+bridge.bank_b.x)*.5,(bridge.bank_a.y+bridge.bank_b.y)*.5};
        } else {
            double x=0,y=0;for(const auto& building:world_->buildings()) {
                const auto front=simulation::building_front_cell(rules_,world_->rule_version(),building.kind,building.cell);
                x+=front.x;y+=front.y;
            }
            focus={x/double(world_->buildings().size()),y/double(world_->buildings().size())};
        }
        camera_.zoom=1;camera_.center_on(world_for(focus));
        camera_.offset.x+=layout_.map.x;camera_.offset.y+=layout_.map.y;
    }
    refresh_hover();
}
void SandboxView::resize_camera(bool prepare_hover) {
    update_layout(true,prepare_hover);
}
void SandboxView::update_layout(bool preserve_center,bool prepare_hover) {
    int width=0,height=0,window_width=0,window_height=0;
    if (!SDL_GetCurrentRenderOutputSize(renderer_,&width,&height))
        throw std::runtime_error(SDL_GetError());
    if (!SDL_GetWindowSize(window_,&window_width,&window_height))
        throw std::runtime_error(SDL_GetError());
    const auto next=sandbox_ui::make_layout(width,height,window_width,window_height,panel_open_,
        simulation::fire_profile(rules_),simulation::desirability_profile(rules_),
        simulation::water_profile(rules_),simulation::health_profile(rules_),
        simulation::market_profile(rules_),simulation::service_profile(rules_),
        world_ ? world_->bridges_supported():simulation::bridges_rule_enabled(rules_,requested_rule_version_),
        world_ ? world_->ramps_supported():simulation::ramps_rule_enabled(rules_,requested_rule_version_),
        original_production_fixture(),industry_page_,original_fire_protection(),original_music_venues(),original_agriculture(),original_irrigation(),playable_fishing(),playable_hunting(),food_processing(),salt_spices_meals(),advanced_food_logistics(),tool_group_,tool_page_);
    if (preserve_center && next.map.x==layout_.map.x && next.map.y==layout_.map.y &&
        next.map.w==layout_.map.w && next.map.h==layout_.map.h) {layout_=next;return;}
    // Panel toggles and resize change the clipped viewport before another
    // frame is submitted. Its previous visible-pixel cache is then invalid.
    visual_frame_valid_=false;
    scene::Point center{};
    if (preserve_center && layout_.map.w>0 && layout_.map.h>0)
        center=camera_.screen_to_world({layout_.map.x+layout_.map.w*0.5,
                                       layout_.map.y+layout_.map.h*0.5});
    layout_=next;
    camera_.viewport_width=layout_.map.w;
    camera_.viewport_height=layout_.map.h;
    if (preserve_center && layout_.map.w>0 && layout_.map.h>0) {
        camera_.center_on(center);
        camera_.offset.x+=layout_.map.x;
        camera_.offset.y+=layout_.map.y;
    }
    panel_scroll_=0;
    inspector_hint_scroll_=0;
    income_scroll_=0;
    original_house_scroll_=0;
    if (preserve_center) {
        float mouse_x=0,mouse_y=0;
        (void)SDL_GetMouseState(&mouse_x,&mouse_y);
        pointer_=render_point(mouse_x,mouse_y);
    }
    if(prepare_hover)refresh_hover();
    else {
        // A draw may discover a resize before the queued window event/update.
        // Invalidate the old pick; prepare its paid validation outside drawing.
        cancel_gesture();
        hover_dirty_=true;hovered_.reset();prepared_tool_preview_.reset();agriculture_placement_.reset();shore_placement_.reset();
    }
}
void SandboxView::place_demo() {
    if (simulation::market_profile(rules_)) {
        for (int y=0;y+4<world_->height();++y) for (int x=0;x+14<world_->width();++x) {
            std::vector<simulation::Command> commands{
                {simulation::CommandType::PlaceClaySource,{x,y}},
                {simulation::CommandType::PlacePottery,{x,y+3}},
                {simulation::CommandType::PlaceWarehouse,{x+3,y}},
                {simulation::CommandType::PlaceFarm,{x+4,y+3}},
                {simulation::CommandType::PlaceMarket,{x+3,y+3}},
                {simulation::CommandType::PlaceServicePost,{x+5,y+3}}};
            for (int dx=0;dx<=14;++dx)
                commands.push_back({simulation::CommandType::PlaceRoad,{x+dx,y+2}});
            commands.insert(commands.end(),{
                {simulation::CommandType::PlaceHousehold,{x+6,y}},
                {simulation::CommandType::PlaceHousehold,{x+6,y+3}},
                {simulation::CommandType::PlaceHousehold,{x+9,y}},
                {simulation::CommandType::PlaceHousehold,{x+9,y+3}}});
            if (simulation::fire_profile(rules_))
                commands.push_back({simulation::CommandType::PlaceFireWatch,{x+14,y+3}});
            bool valid=true;
            for (const auto& command:commands) {
                const auto kind=command.type==simulation::CommandType::PlaceClaySource ?
                    simulation::Object::ClaySource:
                    command.type==simulation::CommandType::PlacePottery ? simulation::Object::Pottery:
                    command.type==simulation::CommandType::PlaceWarehouse ? simulation::Object::Warehouse:
                    command.type==simulation::CommandType::PlaceMarket ? simulation::Object::Market:
                    command.type==simulation::CommandType::PlaceFarm ? simulation::Object::Farm:
                    command.type==simulation::CommandType::PlaceServicePost ? simulation::Object::ServicePost:
                    command.type==simulation::CommandType::PlaceFireWatch ? simulation::Object::FireWatch:
                    command.type==simulation::CommandType::PlaceHousehold ? simulation::Object::Household:
                    simulation::Object::Road;
                const auto cells=kind==simulation::Object::Road ?
                    std::vector<simulation::Cell>{command.cell}:
                    simulation::building_footprint_cells(rules_,world_->rule_version(),kind,command.cell);
                valid=std::all_of(cells.begin(),cells.end(),[&](simulation::Cell cell) {
                    return world_->buildable(cell) && world_->object_at(cell)==simulation::Object::Empty;
                });
                if (!valid) break;
            }
            if (!valid) continue;
            for (const auto& command:commands) {
                if (!world_->execute(command).accepted)
                    throw std::logic_error("City starter command failed");
            }
            demo_origin_=simulation::Cell{x,y};
            reset_camera();
            last_message_=std::string(profile_title(rules_))+" v"+
                std::to_string(world_->rule_version())+" tick-0 starter placed: "+
                std::to_string(world_->construction_spent_total())+" spent, "+
                std::to_string(world_->treasury())+" funds remain";
            return;
        }
        throw std::runtime_error("no suitable 15x5 sandbox-buildable city starter pattern");
    }
    if (rules_==simulation::RulesProfile::CityV10) {
        for (int y=0;y+3<world_->height();++y) for (int x=0;x+16<world_->width();++x) {
            std::vector<simulation::Command> commands{
                {simulation::CommandType::PlaceClaySource,{x,y}},
                {simulation::CommandType::PlacePottery,{x+3,y}},
                {simulation::CommandType::PlaceWarehouse,{x+6,y}},
                {simulation::CommandType::PlaceHousehold,{x+9,y}},
                {simulation::CommandType::PlaceHousehold,{x+12,y}},
                {simulation::CommandType::PlaceHousehold,{x+15,y}},
                {simulation::CommandType::PlaceFarm,{x+6,y+3}},
                {simulation::CommandType::PlaceServicePost,{x+8,y+3}}};
            for (int dx=1;dx<=15;++dx)
                commands.push_back({simulation::CommandType::PlaceRoad,{x+dx,y+2}});
            bool valid=true;
            for (const auto& command:commands) {
                const auto result=world_->validate(command);
                if (!result.accepted) { valid=false; break; }
            }
            if (!valid) continue;
            for (const auto& command:commands)
                if (!world_->execute(command).accepted)
                    throw std::logic_error("City-v10 footprint demo command failed");
            demo_origin_=simulation::Cell{x,y};
            reset_camera();
            last_message_="City v10 2x2 starter placed: 980 spent, 20 funds remain";
            return;
        }
        throw std::runtime_error("no suitable 17x4 sandbox-buildable City-v10 starter pattern");
    }
    if (simulation::service_profile(rules_)) {
        for (int y=0;y+4<world_->height();++y) for (int x=0;x+12<=world_->width();++x) {
            const std::array cells{
                simulation::Cell{x+0,y+2},simulation::Cell{x+1,y+2},
                simulation::Cell{x+2,y+2},simulation::Cell{x+3,y+2},
                simulation::Cell{x+4,y+2},simulation::Cell{x+5,y+2},
                simulation::Cell{x+6,y+2},simulation::Cell{x+7,y+2},
                simulation::Cell{x+8,y+2},simulation::Cell{x+9,y+2},
                simulation::Cell{x+10,y+2},simulation::Cell{x+7,y+1},
                simulation::Cell{x+8,y+1},simulation::Cell{x+9,y+1},
                simulation::Cell{x+6,y+4},simulation::Cell{x+7,y+4},
                simulation::Cell{x+8,y+4},simulation::Cell{x+8,y+3},
                simulation::Cell{x+9,y+3},simulation::Cell{x+10,y+3},
                simulation::Cell{x+9,y+4},simulation::Cell{x+10,y+4},
                simulation::Cell{x+11,y+4}};
            if (!std::all_of(cells.begin(),cells.end(),[&](simulation::Cell cell) {
                    return world_->buildable(cell); })) continue;
            const auto run=[&](simulation::CommandType type,int dx,int dy) {
                if (!world_->execute({type,{x+dx,y+dy}}).accepted)
                    throw std::logic_error("City service demo command failed");
            };
            run(simulation::CommandType::PlaceClaySource,0,2);
            run(simulation::CommandType::PlaceRoad,1,2);
            run(simulation::CommandType::PlaceRoad,2,2);
            run(simulation::CommandType::PlacePottery,3,2);
            run(simulation::CommandType::PlaceRoad,4,2);
            run(simulation::CommandType::PlaceRoad,5,2);
            run(simulation::CommandType::PlaceWarehouse,6,2);
            for (int dx=7;dx<=9;++dx) run(simulation::CommandType::PlaceRoad,dx,2);
            run(simulation::CommandType::PlaceHousehold,10,2);
            run(simulation::CommandType::PlaceRoad,7,1);
            run(simulation::CommandType::PlaceRoad,8,1);
            run(simulation::CommandType::PlaceHousehold,9,1);
            run(simulation::CommandType::PlaceFarm,6,4);
            run(simulation::CommandType::PlaceRoad,7,4);
            run(simulation::CommandType::PlaceRoad,8,4);
            run(simulation::CommandType::PlaceRoad,8,3);
            run(simulation::CommandType::PlaceRoad,9,3);
            run(simulation::CommandType::PlaceHousehold,10,3);
            run(simulation::CommandType::PlaceRoad,9,4);
            run(simulation::CommandType::PlaceRoad,10,4);
            run(simulation::CommandType::PlaceServicePost,11,4);
            demo_origin_=simulation::Cell{x,y+2};
            reset_camera();
            last_message_=std::string(profile_title(rules_))+
                " service starter placed: 980 spent, 20 funds remain";
            return;
        }
        throw std::runtime_error("no suitable 12x5 sandbox-buildable City service starter pattern");
    }
    if (simulation::food_profile(rules_)) {
        for (int y=0;y+4<world_->height();++y) for (int x=0;x+11<=world_->width();++x) {
            bool valid=true;
            for (int dx=0;dx<11;++dx) valid=valid && world_->buildable({x+dx,y+2});
            for (int dx : {7,8,9}) valid=valid && world_->buildable({x+dx,y+1});
            for (const auto cell:{simulation::Cell{x+6,y+4},simulation::Cell{x+7,y+4},
                                  simulation::Cell{x+8,y+4},simulation::Cell{x+8,y+3}})
                valid=valid && world_->buildable(cell);
            if (!valid) continue;
            const auto run=[&](simulation::CommandType type,int dx,int dy) {
                if (!world_->execute({type,{x+dx,y+dy}}).accepted)
                    throw std::logic_error("City v7 demo command failed");
            };
            run(simulation::CommandType::PlaceClaySource,0,2);
            run(simulation::CommandType::PlaceRoad,1,2);
            run(simulation::CommandType::PlaceRoad,2,2);
            run(simulation::CommandType::PlacePottery,3,2);
            run(simulation::CommandType::PlaceRoad,4,2);
            run(simulation::CommandType::PlaceRoad,5,2);
            run(simulation::CommandType::PlaceWarehouse,6,2);
            for (int dx=7;dx<=9;++dx) run(simulation::CommandType::PlaceRoad,dx,2);
            run(simulation::CommandType::PlaceHousehold,10,2);
            run(simulation::CommandType::PlaceRoad,7,1);
            run(simulation::CommandType::PlaceRoad,8,1);
            run(simulation::CommandType::PlaceHousehold,9,1);
            run(simulation::CommandType::PlaceFarm,6,4);
            run(simulation::CommandType::PlaceRoad,7,4);
            run(simulation::CommandType::PlaceRoad,8,4);
            run(simulation::CommandType::PlaceRoad,8,3);
            demo_origin_=simulation::Cell{x,y+2};
            reset_camera();
            last_message_="City v7 starter placed through paid commands";
            return;
        }
        throw std::runtime_error("no suitable 11x5 sandbox-buildable City v7 starter pattern");
    }
    if (rules_==simulation::RulesProfile::CityV6) {
        for (int y=0;y+2<world_->height();++y) for (int x=0;x+11<=world_->width();++x) {
            bool valid=true;
            for (int dx=0;dx<11;++dx) valid=valid && world_->buildable({x+dx,y+1});
            for (int dx : {7,8,9}) valid=valid && world_->buildable({x+dx,y});
            if (!valid) continue;
            const auto run=[&](simulation::CommandType type,int dx,int dy) {
                if (!world_->execute({type,{x+dx,y+dy}}).accepted)
                    throw std::logic_error("city demo command failed");
            };
            run(simulation::CommandType::PlaceClaySource,0,1);
            run(simulation::CommandType::PlaceRoad,1,1);
            run(simulation::CommandType::PlaceRoad,2,1);
            run(simulation::CommandType::PlacePottery,3,1);
            run(simulation::CommandType::PlaceRoad,4,1);
            run(simulation::CommandType::PlaceRoad,5,1);
            run(simulation::CommandType::PlaceWarehouse,6,1);
            for (int dx=7;dx<=9;++dx) run(simulation::CommandType::PlaceRoad,dx,1);
            run(simulation::CommandType::PlaceHousehold,10,1);
            run(simulation::CommandType::PlaceRoad,7,0);
            run(simulation::CommandType::PlaceRoad,8,0);
            run(simulation::CommandType::PlaceHousehold,9,0);
            demo_origin_=simulation::Cell{x,y+1};
            reset_camera();
            last_message_="City starter placed through paid commands";
            return;
        }
        throw std::runtime_error("no suitable 11x3 sandbox-buildable city starter pattern");
    }
    if (rules_==simulation::RulesProfile::IndustryV5) {
        for (int y=0;y+4<world_->height();++y) for (int x=0;x+11<=world_->width();++x) {
            bool valid=true;
            for (int dx=0;dx<11;++dx) valid=valid && world_->buildable({x+dx,y+2});
            for (int dy : {1,3}) for (int dx : {7,8,9})
                valid=valid && world_->buildable({x+dx,y+dy});
            for (int dx=0;dx<=6;++dx) valid=valid && world_->buildable({x+dx,y+4});
            valid=valid && world_->buildable({x+2,y+3}) && world_->buildable({x+6,y+3});
            if (!valid) continue;
            const auto run=[&](simulation::CommandType type,int dx,int dy) {
                if (!world_->execute({type,{x+dx,y+dy}}).accepted)
                    throw std::logic_error("industry demo command failed");
            };
            run(simulation::CommandType::PlaceClaySource,0,2);
            run(simulation::CommandType::PlaceRoad,1,2);
            run(simulation::CommandType::PlaceRoad,2,2);
            run(simulation::CommandType::PlacePottery,3,2);
            run(simulation::CommandType::PlaceRoad,4,2);
            run(simulation::CommandType::PlaceRoad,5,2);
            run(simulation::CommandType::PlaceWarehouse,6,2);
            for (int dx=7;dx<=9;++dx) run(simulation::CommandType::PlaceRoad,dx,2);
            run(simulation::CommandType::PlaceHousehold,10,2);
            for (int dy : {1,3}) {
                run(simulation::CommandType::PlaceRoad,7,dy);
                run(simulation::CommandType::PlaceRoad,8,dy);
                run(simulation::CommandType::PlaceHousehold,9,dy);
            }
            run(simulation::CommandType::PlaceClaySource,0,4);
            run(simulation::CommandType::PlacePottery,3,4);
            run(simulation::CommandType::PlaceRoad,1,4);
            run(simulation::CommandType::PlaceRoad,2,4);
            run(simulation::CommandType::PlaceRoad,2,3);
            for (int dx=4;dx<=6;++dx) run(simulation::CommandType::PlaceRoad,dx,4);
            run(simulation::CommandType::PlaceRoad,6,3);
            demo_origin_=simulation::Cell{x,y+2};
            reset_camera();
            last_message_="Two-source, two-pottery industry demo placed";
            return;
        }
        throw std::runtime_error("no suitable 11x5 sandbox-buildable industry branch pattern");
    }
    if (rules_==simulation::RulesProfile::SettlementV4) {
        // A fixed three-branch pattern, searched only in the actual buildability mask.
        for (int y=0;y+2<world_->height();++y) for (int x=0;x+11<=world_->width();++x) {
            bool valid=true;
            for (int i=0;i<11;++i) valid=valid && world_->buildable({x+i,y+1});
            for (int dy : {0,2}) for (int dx : {7,8})
                valid=valid && world_->buildable({x+dx,y+dy});
            if (!valid) continue;
            const auto run=[&](simulation::CommandType type,int dx,int dy) {
                if (!world_->execute({type,{x+dx,y+dy}}).accepted)
                    throw std::logic_error("settlement demo command failed");
            };
            run(simulation::CommandType::PlaceClaySource,0,1);
            run(simulation::CommandType::PlaceRoad,1,1);
            run(simulation::CommandType::PlaceRoad,2,1);
            run(simulation::CommandType::PlacePottery,3,1);
            run(simulation::CommandType::PlaceRoad,4,1);
            run(simulation::CommandType::PlaceRoad,5,1);
            run(simulation::CommandType::PlaceWarehouse,6,1);
            for (int dx=7;dx<=9;++dx) run(simulation::CommandType::PlaceRoad,dx,1);
            run(simulation::CommandType::PlaceHousehold,10,1);
            for (int dy : {0,2}) {
                run(simulation::CommandType::PlaceRoad,7,dy);
                run(simulation::CommandType::PlaceRoad,8,dy);
                run(simulation::CommandType::PlaceHousehold,9,dy);
            }
            demo_origin_=simulation::Cell{x,y+1};
            reset_camera();
            last_message_="Three-house settlement demo placed through normal commands";
            return;
        }
        throw std::runtime_error("no suitable 11x3 sandbox-buildable branch pattern for settlement demo");
    }
    const int length=rules_==simulation::RulesProfile::HouseholdV3 ? 10 :
        rules_==simulation::RulesProfile::ProductionV2 ? 7 : 6;
    for (int y=0;y<world_->height();++y) for (int x=0;x+length<=world_->width();++x) {
        bool valid=true;
        for (int i=0;i<length;++i) valid=valid && world_->buildable({x+i,y});
        if (!valid) continue;
        demo_origin_=simulation::Cell{x,y};
        if (simulation::production_profile(rules_)) {
            const auto run=[&](simulation::CommandType type,int at) {
                if (!world_->execute({type,{at,y}}).accepted)
                    throw std::logic_error("production demo command failed");
            };
            run(simulation::CommandType::PlaceClaySource,x);
            for (int i=1;i<3;++i) run(simulation::CommandType::PlaceRoad,x+i);
            run(simulation::CommandType::PlacePottery,x+3);
            for (int i=4;i<6;++i) run(simulation::CommandType::PlaceRoad,x+i);
            run(simulation::CommandType::PlaceWarehouse,x+6);
            if (rules_==simulation::RulesProfile::HouseholdV3) {
                run(simulation::CommandType::PlaceRoad,x+7);
                run(simulation::CommandType::PlaceRoad,x+8);
                run(simulation::CommandType::PlaceHousehold,x+9);
            }
            reset_camera();
            last_message_="Production demo placed through normal commands";
            return;
        }
        if (!world_->execute({simulation::CommandType::PlaceWorkshop,{x,y}}).accepted)
            throw std::logic_error("demo workshop placement failed");
        for (int i=1;i<length-1;++i)
            if (!world_->execute({simulation::CommandType::PlaceRoad,{x+i,y}}).accepted)
                throw std::logic_error("demo road placement failed");
        if (!world_->execute({simulation::CommandType::PlaceWarehouse,{x+length-1,y}}).accepted)
            throw std::logic_error("demo warehouse placement failed");
        reset_camera();
        last_message_="Demo placed through normal commands";
        return;
    }
    throw std::runtime_error("no suitable straight sandbox-buildable row for demo");
}
std::optional<simulation::Cell> SandboxView::pick(scene::Point screen) const {
    if (!layout_.map.contains(screen.x,screen.y)) return std::nullopt;
    const auto mode=background_.landscape_mode();
    if(mode==LandscapeDebugMode::Regenerated || mode==LandscapeDebugMode::Snapshot || mode==LandscapeDebugMode::WallsMonuments) {
        const auto point=camera_.screen_to_world(screen);
        for(auto it=world_->source_cell_ramps().rbegin();it!=world_->source_cell_ramps().rend();++it)
            if(source_cell_ramp_presentation_.hit_part(point,source_cell_ramp_ground(*it),it->id,true,background_.elevated()) ||
               source_cell_ramp_presentation_.hit_part(point,source_cell_ramp_ground(*it),it->id,false,background_.elevated()))return it->source_cell;
        for(const auto& bridge:world_->bridges())for(auto it=bridge.water_cells.rbegin();it!=bridge.water_cells.rend();++it)
            if(hit_bridge_cell(point,world_for({double(it->x),double(it->y)}),bridge,*it))return *it;
    }
    const auto cell=maps::pick_landscape_ground(background_.plan(),camera_.screen_to_world(screen),geometry_,background_.elevated());
    if (!cell) return std::nullopt;
    return simulation::Cell{static_cast<int>(cell->x),static_cast<int>(cell->y)};
}
simulation::CommandResult SandboxView::preview(simulation::Cell cell) const {
    if(tool_==15)return {false,false,world_->source_cell_ramps_supported()?
        "Authored source-cell ramp: drag LOW source road toward its HIGH neighbor; three roads required":
        "Ramp: drag between neighboring land roads, exactly one signed height level",world_->command_sequence(),world_->ticks()};
    if(tool_==14)return {false,false,"Bridge: drag between existing roads on equal-height banks (1..8 water cells)",world_->command_sequence(),world_->ticks()};
    if (tool_==(simulation::production_profile(rules_) ? 5 : 4))
        return {false,false,"Select tool",world_->command_sequence()+1,world_->ticks()};
    if (tool_==1 && world_->object_at(cell)==simulation::Object::Road)
        return {true,false,"Existing road",world_->command_sequence()+1,world_->ticks()};
    return world_->validate(placement_command(cell));
}
simulation::Command SandboxView::placement_command(simulation::Cell cell) const {
    simulation::Command command{command_type(rules_,tool_,original_influence_fixture()),cell};
    if (tool_==47) command.orientation=irrigation_orientation_;
    if (tool_==49) command.orientation=fishing_orientation_;
    if(advanced_food_logistics()&&placement_family(tool_)) {
        command.building_id=active_placement_parent().value_or(simulation::BuildingId{});
        // Plant construction has always used a concrete resolved source operand.
        // Resolve only the unbound UI mode through the same World selector.
        if(tool_>=38&&tool_<=40&&!active_placement_parent()) {
            const auto plant=*simulation::placed_object(command.type);
            command.building_id=world_->plantation_source_for_plant(plant,cell).value_or(simulation::BuildingId{});
        }
        return command;
    }
    if (tool_==17 || (!original_agriculture() && (tool_==19 || tool_==20))) command.building_id=selected_building().value_or(simulation::BuildingId{});
    if (multi_field_agriculture() && (tool_==19 || tool_==20 || tool_==43 || tool_==44 || tool_==45)) {
        if (const auto selected=selected_building()) {
            if (world_->building(*selected).kind==simulation::Object::OriginalFoodFarm) command.building_id=*selected;
            else for (const auto& field:world_->agriculture_fields()) if (field.field_id==*selected) {
                command.building_id=field.farm_id;break;
            }
        }
    }
    if (original_production_fixture() && tool_>=38 && tool_<=40) {
        if (original_plantations()) {
            const auto plant=static_cast<simulation::Object>(static_cast<unsigned>(simulation::Object::OriginalTeaBush26)+static_cast<unsigned>(tool_-38));
            command.building_id=world_->plantation_source_for_plant(plant,cell,selected_building()).value_or(simulation::BuildingId{});
            return command;
        }
        const auto wanted=static_cast<simulation::Object>(static_cast<unsigned>(simulation::Object::OriginalTeaCuringShed237)+static_cast<unsigned>(tool_-38));
        std::optional<simulation::BuildingId> candidate;
        for (const auto& row:world_->original_production_state()->industry.sources) {
            const auto& body=world_->building(row.building_id);
            const std::int64_t x=body.cell.x,y=body.cell.y,px=cell.x,py=cell.y;
            if (body.kind!=wanted || row.plant_id ||
                std::max({x-px,std::int64_t{0},px-(x+1)})+std::max({y-py,std::int64_t{0},py-(y+1)})!=1) continue;
            if (candidate) {candidate.reset();break;} // Ambiguous ownership grants nothing.
            candidate=row.building_id;
        }
        command.building_id=candidate.value_or(simulation::BuildingId{});
    }
    return command;
}
void SandboxView::set_tool(int tool) {
    cancel_gesture();
    if (const auto* industry=industry_tool(tool)) {
        if (advanced_food_logistics() || action_enabled(industry->action)) perform_action(industry->action);
        return;
    }
    sandbox_ui::Action action;
    switch (tool) {
    case 0: action=sandbox_ui::Action::Market; break;
    case 1: action=sandbox_ui::Action::Road; break;
    case 2: action=sandbox_ui::Action::Clay; break;
    case 3: action=simulation::production_profile(rules_) ? sandbox_ui::Action::Pottery :
        sandbox_ui::Action::Warehouse; break;
    case 4: action=simulation::production_profile(rules_) ? sandbox_ui::Action::Warehouse :
        sandbox_ui::Action::Select; break;
    case 5: action=sandbox_ui::Action::Select; break;
    case 6: action=sandbox_ui::Action::RemoveRoad; break;
    case 7: action=sandbox_ui::Action::Household; break;
    case 8: action=sandbox_ui::Action::Farm; break;
    case 9: action=sandbox_ui::Action::ServicePost; break;
    case 11: action=sandbox_ui::Action::FireWatch; break;
    case 12: action=sandbox_ui::Action::Well; break;
    case 13: action=sandbox_ui::Action::HealthPost; break;
    case 15: action=sandbox_ui::Action::Ramp; break;
    case 14: action=sandbox_ui::Action::Bridge; break;
    case 16: action=sandbox_ui::Action::OriginalHempFarm; break;
    case 17: action=sandbox_ui::Action::OriginalHempField; break;
    case 18: action=sandbox_ui::Action::OriginalFoodFarm; break;
    case 19: action=sandbox_ui::Action::OriginalWheatField; break;
    case 20: action=sandbox_ui::Action::OriginalMilletField; break;
    case 43: action=sandbox_ui::Action::OriginalRiceField; break;
    case 44: action=sandbox_ui::Action::OriginalCabbageField; break;
    case 45: action=sandbox_ui::Action::OriginalSoybeanField; break;
    case 46: action=sandbox_ui::Action::IrrigationDitch; break;
    case 47: action=sandbox_ui::Action::IrrigationPump; break;
    case 48: action=sandbox_ui::Action::RemoveIrrigationDitch; break;
    case 49: action=sandbox_ui::Action::OriginalFishingQuay; break;
    case 50: action=sandbox_ui::Action::OriginalHuntersTent; break;
    case 51: action=sandbox_ui::Action::OriginalMill; break;
    case 52: action=sandbox_ui::Action::OriginalFoodShop; break;
    case 53: action=sandbox_ui::Action::OriginalSaltMine; break;
    case 21: action=sandbox_ui::Action::OriginalAncestorShrine; break;
    case 22: action=sandbox_ui::Action::OriginalWaterWell; break;
    case 23: action=sandbox_ui::Action::OriginalDaoistShrine; break;
    case 24: action=sandbox_ui::Action::OriginalBuddhistShrine; break;
    case 25: action=sandbox_ui::Action::OriginalConfucianAcademy; break;
    case 26: action=sandbox_ui::Action::OriginalMusicSchool; break;
    case 27: action=sandbox_ui::Action::OriginalAcrobatSchool; break;
    case 28: action=sandbox_ui::Action::OriginalDramaSchool; break;
    case 41: action=sandbox_ui::Action::OriginalElitePlot; break;
    case 42: action=sandbox_ui::Action::OriginalTheatre; break;

    default: return;
    }
    if (advanced_food_logistics() || action_enabled(action)) perform_action(action);
}
bool SandboxView::action_enabled(sandbox_ui::Action action) const {
    using IA=sandbox_ui::Action;
    if(action==IA::ToolGroupCity||action==IA::ToolGroupAgriculture||action==IA::ToolGroupFood||action==IA::ToolGroupMaterials)
        return advanced_food_logistics();
    if(action==IA::ToolPagePrevious)return advanced_food_logistics()&&tool_page_>0;
    if(action==IA::ToolPageNext)return advanced_food_logistics()&&
        (tool_page_+1)*sandbox_ui::tool_page_size<sandbox_ui::tool_group_actions(tool_group_).size();
    if(advanced_food_logistics()&&action==IA::RotateIrrigationPump)return !walker_diagnostic_open_&&tool_==47;
    if (action==IA::CycleFoodRoute || action==IA::PreviousFoodRoute) {
        const auto id=selected_building();
        if (!world_ || !advanced_food_logistics() || walker_diagnostic_open_ || !id) return false;
        const auto& body=world_->building(*id);
        return body.placed && (body.kind==simulation::Object::Warehouse || body.kind==simulation::Object::OriginalFoodShop66);
    }
    if (action==IA::OriginalSaltMine) {
        if(advanced_food_logistics()&&processing_purchase_facts_[2]) {const auto& p=*processing_purchase_facts_[2];return !walker_diagnostic_open_&&p.lifetime_purchases<p.purchase_limit&&p.lifetime_bodies<p.body_limit&&p.lifetime_channels<p.channel_limit&&p.cost<=p.funds;}
        return world_ && salt_spices_meals() && !walker_diagnostic_open_ &&
            world_->salt_spices_meals_state() && world_->salt_spices_meals_state()->mines.size()<simulation::salt_mine_limit &&
            world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalSaltMine);
    }
    if (action==IA::ConfigureSupplementImport || action==IA::ImportSpices) {
        if(advanced_food_logistics()) {
            for(const auto& control:production_controls())if(control.action==(action==IA::ImportSpices?ProductionAction::ImportSpices:ProductionAction::ChooseGateway))return control.enabled;
            if(action==IA::ConfigureSupplementImport)for(const auto& control:production_controls())if(control.action==ProductionAction::BindGateway)return control.enabled;
            return false;
        }
        const auto id=selected_building();
        if (!world_ || !salt_spices_meals() || walker_diagnostic_open_ || !id) return false;
        const auto& body=world_->building(*id);
        if (!body.placed) return false;
        if (action==IA::ImportSpices) return body.kind==simulation::Object::OriginalMill53;
        return body.kind==simulation::Object::OriginalMill53 ||
            (supplement_binding_mill_ && body.kind==simulation::Object::Warehouse);
    }
    if (action==IA::OriginalMill || action==IA::OriginalFoodShop) {
        if(advanced_food_logistics())if(const auto& facts=processing_purchase_facts_[action==IA::OriginalMill?0:1]) {const auto& p=*facts;return !walker_diagnostic_open_&&p.lifetime_purchases<p.purchase_limit&&p.lifetime_bodies<p.body_limit&&p.lifetime_channels<p.channel_limit&&p.cost<=p.funds;}
        if (!food_processing() || walker_diagnostic_open_) return false;
        const bool mill=action==IA::OriginalMill;
        const auto kind=mill ? simulation::Object::OriginalMill53:simulation::Object::OriginalFoodShop66;
        const auto command=mill ? simulation::CommandType::PlaceOriginalMill:simulation::CommandType::PlaceOriginalFoodShop;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[&](const auto& body){return body.kind==kind;})<2 &&
            world_->buildings().size()<simulation::Rules::original_production_building_limit &&
            world_->couriers().size()<simulation::Rules::original_production_courier_limit &&
            world_->treasury()>=world_->construction_cost(command);
    }
    if (action==IA::CycleMillRecipe) {
        const auto id=selected_building();
        return food_processing() && !walker_diagnostic_open_ && id &&
            world_->building(*id).kind==simulation::Object::OriginalMill53;
    }
    if (action==IA::OriginalHuntersTent) {
        return world_ && playable_hunting() && !walker_diagnostic_open_ && world_->hunting_state() &&
            world_->hunting_state()->tents.size()<simulation::hunting_tent_limit &&
            world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalHuntersTent);
    }
    if (action==IA::OriginalFishingQuay || action==IA::RotateFishingQuay) {
        if (!world_ || !playable_fishing() || walker_diagnostic_open_) return false;
        if (action==IA::RotateFishingQuay) return tool_==49;
        return world_->fishing_state() && world_->fishing_state()->quays.size()<simulation::fishing_quay_limit &&
            world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalFishingQuay);
    }
    if (action==IA::IrrigationDitch || action==IA::IrrigationPump || action==IA::RemoveIrrigationDitch ||
        action==IA::RotateIrrigationPump || action==IA::IrrigationOverlay)
        return world_ && original_irrigation() && !walker_diagnostic_open_;

    if (action==sandbox_ui::Action::OriginalTheatre) {
        if (!original_music_venues() || walker_diagnostic_open_) return false;
        const auto count=std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b){
            return b.kind==simulation::Object::OriginalTheatre75;
        });
        return count<static_cast<std::ptrdiff_t>(simulation::original_culture_venue_limit) &&
            world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalTheatre);
    }
    if (original_production_fixture() && (action==sandbox_ui::Action::OriginalElitePlot ||
        action==sandbox_ui::Action::Household))
        return world_ && world_->original_economy_state()->houses.size()<simulation::Rules::city_v10_household_limit &&
            world_->treasury()>=world_->construction_cost(action==sandbox_ui::Action::OriginalElitePlot ?
                simulation::CommandType::PlaceOriginalElitePlot:simulation::CommandType::PlaceHousehold);
    if (action==sandbox_ui::Action::OriginalElitePlot) return false;
    if (action==sandbox_ui::Action::ToggleIndustryPage)
        return original_production_fixture() && !walker_diagnostic_open_;
    if (const auto* industry=industry_action(action)) {
        if (!original_production_fixture() || walker_diagnostic_open_ ||
            world_->treasury()<world_->construction_cost(industry->command) ||
            world_->buildings().size()>=simulation::Rules::original_production_building_limit) return false;
        if (industry->kind>=simulation::Object::OriginalTeaBush26) {
            if (original_plantations()) {
                if (!world_->plantations_state() || world_->plantations_state()->plants.size()>=simulation::plantation_plant_limit) return false;
                const auto wanted=static_cast<simulation::Object>(static_cast<unsigned>(simulation::Object::OriginalTeaCuringShed237)+
                    static_cast<unsigned>(industry->kind)-static_cast<unsigned>(simulation::Object::OriginalTeaBush26));
                for (const auto& source:world_->plantations_state()->sources)
                    if (world_->building(source.building_id).kind==wanted) return true;
                return false;
            }
            const auto wanted=static_cast<simulation::Object>(static_cast<unsigned>(simulation::Object::OriginalTeaCuringShed237)+
                static_cast<unsigned>(industry->kind)-static_cast<unsigned>(simulation::Object::OriginalTeaBush26));
            for (const auto& source:world_->original_production_state()->industry.sources)
                if (!source.plant_id && world_->building(source.building_id).kind==wanted) return true;
            return false;
        }
        return world_->couriers().size()<simulation::Rules::original_production_courier_limit &&
            std::count_if(world_->buildings().begin(),world_->buildings().end(),[&](const auto& body){return body.kind==industry->kind;})<2;
    }
    if (action==sandbox_ui::Action::OriginalMusicSchool) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalMusicSchool211;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalMusicSchool);
    }
    if (action==sandbox_ui::Action::OriginalAcrobatSchool) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalAcrobatSchool212;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalAcrobatSchool);
    }
    if (action==sandbox_ui::Action::OriginalDramaSchool) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalDramaSchool213;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalDramaSchool);
    }
    if (action==sandbox_ui::Action::OriginalDaoistShrine) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalDaoistShrine215;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalDaoistShrine);
    }
    if (action==sandbox_ui::Action::OriginalBuddhistShrine) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalBuddhistShrine217;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalBuddhistShrine);
    }
    if (action==sandbox_ui::Action::OriginalConfucianAcademy) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalConfucianAcademy219;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalConfucianAcademy);
    }

    if (action==sandbox_ui::Action::OriginalWaterWell) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalWaterWell72;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalWaterWell);
    }
    if (action==sandbox_ui::Action::OriginalAncestorShrine) {
        if (!original_production_fixture() || walker_diagnostic_open_) return false;
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b) {
            return b.kind==simulation::Object::OriginalAncestorShrine214;
        })<2 && world_->treasury()>=world_->construction_cost(simulation::CommandType::PlaceOriginalAncestorShrine);
    }
    if (original_production_fixture()) {
        using A=sandbox_ui::Action;
        if (action==A::Farm || (action==A::FireWatch && !original_fire_protection()) ||
            action==A::Health || action==A::ServiceOverlay ||
            action==A::Water || action==A::Reset) return false;
    } else if (original_influence_fixture()) {
        using A=sandbox_ui::Action;
        if (action==A::Clay || action==A::Pottery || action==A::Warehouse || action==A::Farm ||
            action==A::ServicePost || action==A::Market || action==A::FireWatch ||
            action==A::HealthPost || action==A::Health || action==A::ServiceOverlay ||
            action==A::Water || action==A::Reset) return false;
        if (action==A::Well)
            return world_->original_influence_state() &&
                world_->original_influence_state()->sources.size()<4 && world_->treasury()>=60;
    }
    if (original_save_fixture_ && action==sandbox_ui::Action::Reset) return false;
    if(action==sandbox_ui::Action::Ramp)return world_->ramps_supported();
    if(action==sandbox_ui::Action::Bridge)return world_->bridges_supported();
    if (action==sandbox_ui::Action::ToggleIncome) return simulation::market_profile(rules_);
    const auto count_kind=[&](simulation::Object kind) {
        return std::count_if(world_->buildings().begin(),world_->buildings().end(),
            [&](const simulation::BuildingState& b) { return b.placed && b.kind==kind; });
    };
    if (original_agriculture() && (action==sandbox_ui::Action::OriginalFoodFarm ||
        action==sandbox_ui::Action::OriginalWheatField || action==sandbox_ui::Action::OriginalMilletField ||
        action==sandbox_ui::Action::OriginalRiceField || action==sandbox_ui::Action::OriginalCabbageField ||
        action==sandbox_ui::Action::OriginalSoybeanField)) {
        if (walker_diagnostic_open_) return false;
        const auto command=action==sandbox_ui::Action::OriginalFoodFarm ? simulation::CommandType::PlaceOriginalFoodFarm:
            action==sandbox_ui::Action::OriginalWheatField ? simulation::CommandType::PlaceOriginalWheatField:
            action==sandbox_ui::Action::OriginalMilletField ? simulation::CommandType::PlaceOriginalMilletField:
            action==sandbox_ui::Action::OriginalRiceField ? simulation::CommandType::PlaceOriginalRiceField:
            action==sandbox_ui::Action::OriginalCabbageField ? simulation::CommandType::PlaceOriginalCabbageField:
                simulation::CommandType::PlaceOriginalSoybeanField;
        if (world_->treasury()<world_->construction_cost(command)) return false;
        const auto fields=world_->agriculture_fields();const auto farms=world_->agriculture_farms();
        if (multi_field_agriculture() && action!=sandbox_ui::Action::OriginalFoodFarm) {
            if (fields.size()>=simulation::agriculture_field_limit) return false;
            return std::any_of(farms.begin(),farms.end(),[&](const auto& farm) {
                return std::count_if(fields.begin(),fields.end(),[&](const auto& field) {
                    return field.farm_id==farm.farm_id && world_->building(field.field_id).placed;
                })<static_cast<std::ptrdiff_t>(simulation::multi_field_per_farm_limit);
            });
        }
        if (original_plantations() && action!=sandbox_ui::Action::OriginalFoodFarm && (playable_agriculture() || action==sandbox_ui::Action::OriginalWheatField || action==sandbox_ui::Action::OriginalMilletField)) {
            if (fields.size()>=simulation::agriculture_field_limit) return false;
            return std::any_of(farms.begin(),farms.end(),[&](const auto& farm) {
                return std::none_of(fields.begin(),fields.end(),[&](const auto& field) {
                    return field.farm_id==farm.farm_id && (playable_agriculture() || field.crop==simulation::AgricultureCrop::Wheat || field.crop==simulation::AgricultureCrop::Millet);
                });
            });
        }
        return action==sandbox_ui::Action::OriginalFoodFarm ? farms.size()<simulation::original_food_farm_limit(rules_,world_->rule_version()):
            !farms.empty() && fields.size()<simulation::agriculture_field_limit;
    }
    if (action==sandbox_ui::Action::OriginalRiceField || action==sandbox_ui::Action::OriginalCabbageField ||
        action==sandbox_ui::Action::OriginalSoybeanField) return false;
    if (action==sandbox_ui::Action::OriginalFoodFarm || action==sandbox_ui::Action::OriginalWheatField || action==sandbox_ui::Action::OriginalMilletField) {
        if (!original_production_fixture()) return false;
        const bool field=action!=sandbox_ui::Action::OriginalFoodFarm;
        const auto command=!field ? simulation::CommandType::PlaceOriginalFoodFarm:
            action==sandbox_ui::Action::OriginalWheatField ? simulation::CommandType::PlaceOriginalWheatField:simulation::CommandType::PlaceOriginalMilletField;
        if (world_->treasury()<world_->construction_cost(command)) return false;
        const auto& farms=world_->original_production_state()->food.farms;
        if (!field) return farms.size()<simulation::original_food_farm_limit(rules_,world_->rule_version());
        const auto selected=selected_building();
        if (!selected || world_->building(*selected).kind!=simulation::Object::OriginalFoodFarm) return false;
        const auto farm=std::find_if(farms.begin(),farms.end(),[&](const auto& row){return row.farm_id==*selected;});
        return farm!=farms.end() && !farm->field_id;
    }
    if (action==sandbox_ui::Action::OriginalHempFarm || action==sandbox_ui::Action::OriginalHempField) {
        if (!original_production_fixture()) return false;
        const bool field=action==sandbox_ui::Action::OriginalHempField;
        const auto kind=field ? simulation::Object::OriginalHempField:simulation::Object::OriginalHempFarm;
        const auto command=field ? simulation::CommandType::PlaceOriginalHempField:simulation::CommandType::PlaceOriginalHempFarm;
        if(hemp_reconfiguration()) {
            if(world_->treasury()<world_->construction_cost(command))return false;
            if(!field)return hemp_field_purchase_facts_&&world_->original_production_state()->hemp_farms.size()<2&&
                world_->buildings().size()<simulation::Rules::original_production_building_limit&&
                hemp_field_purchase_facts_->channel_limit>=2&&hemp_field_purchase_facts_->lifetime_channels<=hemp_field_purchase_facts_->channel_limit-2;
            if(!hemp_field_purchase_facts_)return false;
            const auto& facts=*hemp_field_purchase_facts_;const auto selected=placement_parents_[2];
            if(!selected||facts.lifetime_children>=facts.global_children_limit||facts.lifetime_bodies>=facts.body_limit)return false;
            for(std::size_t n=0;n<facts.parent_count;++n)if(facts.parents[n].id==*selected)return facts.parents[n].active&&facts.parents[n].has_capacity;
            return false;
        }
        if (count_kind(kind)>=2 || world_->treasury()<world_->construction_cost(command)) return false;
        if (field) {
            const auto selected=advanced_food_logistics()?placement_parents_[2]:selected_building();
            if (!selected || world_->building(*selected).kind!=simulation::Object::OriginalHempFarm) return false;
            const auto& farms=world_->original_production_state()->hemp_farms;
            const auto farm=std::find_if(farms.begin(),farms.end(),[&](const auto& row){return row.farm_id==*selected;});
            return farm!=farms.end() && !farm->field_id;
        }
        return true;
    }
    if (action==sandbox_ui::Action::Save || action==sandbox_ui::Action::Load)
        return !save_path_.empty();
    if (simulation::city_profile(rules_)) {
        std::optional<simulation::CommandType> command;
        if (action==sandbox_ui::Action::Road) command=simulation::CommandType::PlaceRoad;
        else if (action==sandbox_ui::Action::Clay) command=simulation::CommandType::PlaceClaySource;
        else if (action==sandbox_ui::Action::Pottery) command=simulation::CommandType::PlacePottery;
        else if (action==sandbox_ui::Action::Warehouse) command=simulation::CommandType::PlaceWarehouse;
        else if (action==sandbox_ui::Action::Household) command=simulation::CommandType::PlaceHousehold;
        else if (action==sandbox_ui::Action::Farm) command=simulation::CommandType::PlaceFarm;
        else if (action==sandbox_ui::Action::ServicePost)
            command=simulation::CommandType::PlaceServicePost;
        else if (action==sandbox_ui::Action::Market)
            command=simulation::CommandType::PlaceMarket;
        else if (action==sandbox_ui::Action::FireWatch)
            command=simulation::CommandType::PlaceFireWatch;
        else if (action==sandbox_ui::Action::Well) command=simulation::CommandType::PlaceWell;
        else if (action==sandbox_ui::Action::HealthPost) command=simulation::CommandType::PlaceHealthPost;
        if (command && world_->treasury()<world_->construction_cost(*command)) return false;
    }
    if (action==sandbox_ui::Action::Health) return simulation::health_profile(rules_);
    if (action==sandbox_ui::Action::ServiceOverlay) return simulation::service_profile(rules_);
    if (action==sandbox_ui::Action::HealthPost)
        return simulation::health_profile(rules_) && count_kind(simulation::Object::HealthPost)<
            static_cast<std::ptrdiff_t>(simulation::Rules::health_post_limit);
    if (action==sandbox_ui::Action::Water) return simulation::water_profile(rules_);
    if (action==sandbox_ui::Action::Well)
        return simulation::water_profile(rules_) && count_kind(simulation::Object::Well)<
            static_cast<std::ptrdiff_t>(simulation::Rules::well_limit);
    if (action==sandbox_ui::Action::Desirability) return simulation::desirability_profile(rules_);
    if (action==sandbox_ui::Action::RemoveRoad)
        return simulation::production_profile(rules_);
    if (action==sandbox_ui::Action::Household)
        return simulation::household_profile(rules_) && count_kind(simulation::Object::Household)<
            ((simulation::scalable_profile(rules_)) ? 20:4);
    if (action==sandbox_ui::Action::Farm)
        return simulation::food_profile(rules_) &&
            count_kind(simulation::Object::Farm)<
                ((simulation::scalable_profile(rules_)) ? 2:1);
    if (action==sandbox_ui::Action::ServicePost)
        return simulation::service_profile(rules_) &&
            count_kind(simulation::Object::ServicePost)<
                ((simulation::scalable_profile(rules_)) ? 2:1);
    if (action==sandbox_ui::Action::FireWatch)
        return simulation::fire_profile(rules_) &&
            (!original_production_fixture() || original_fire_protection()) &&
            count_kind(simulation::Object::FireWatch)<static_cast<std::ptrdiff_t>(simulation::Rules::fire_watch_limit) &&
            (!original_fire_protection() ||
             (world_->buildings().size()<simulation::Rules::original_production_building_limit &&
              world_->couriers().size()<simulation::Rules::original_production_courier_limit));
    if (action==sandbox_ui::Action::Market)
        return simulation::market_profile(rules_) &&
            count_kind(simulation::Object::Market)<
                static_cast<std::ptrdiff_t>(simulation::Rules::city_v11_market_limit);
    if (action==sandbox_ui::Action::Clay || action==sandbox_ui::Action::Pottery ||
        action==sandbox_ui::Action::Warehouse) {
        const auto wanted=action==sandbox_ui::Action::Clay ?
            (simulation::production_profile(rules_) ? simulation::Object::ClaySource :
                simulation::Object::Workshop) :
            action==sandbox_ui::Action::Pottery ? simulation::Object::Pottery :
                simulation::Object::Warehouse;
        if (action==sandbox_ui::Action::Pottery && !simulation::production_profile(rules_)) return false;
        int count=0;
        count=static_cast<int>(count_kind(wanted));
        const int limit=(simulation::scalable_profile(rules_)) ?
            (wanted==simulation::Object::ClaySource || wanted==simulation::Object::Pottery ? 4:
             wanted==simulation::Object::Warehouse ? 2:1):
            (simulation::industry_profile(rules_) &&
            (wanted==simulation::Object::ClaySource || wanted==simulation::Object::Pottery)) ? 2:1;
        return count<limit;
    }
    return true;
}
std::string SandboxView::tool_action_detail(sandbox_ui::Action action) const {
    using A=sandbox_ui::Action;
    const auto tool=grouped_tool_id(action);
    if(!world_)return "No active city";
    if(!tool) {
        if(action==A::ImportSpices)return "$12 / 2 Spices";
        if(action==A::ConfigureSupplementImport)return "License $40";
        if(action==A::CycleMillRecipe)return "Select a Mill";
        if(action==A::CycleFoodRoute||action==A::PreviousFoodRoute)return "Select Store/Shop";
        return "View / selection";
    }
    if(*tool==5)return "5 / inspect";
    if(*tool==6||*tool==48)return "Paid overlay only";
    if(*tool==1||*tool==46)return "$"+std::to_string(world_->construction_cost(command_type(rules_,*tool,original_influence_fixture())))+" / cell";
    if(*tool==14||*tool==15)return "Drag road endpoints";
    const auto command=command_type(rules_,*tool,original_influence_fixture());
    const auto kind=simulation::placed_object(command);
    std::string result="$"+std::to_string(world_->construction_cost(command));
    if(advanced_food_logistics()&&*tool==47)return result+" | no courier channel";
    if(!kind)return result;
    std::size_t count=0,limit=simulation::Rules::original_production_building_limit;
    if(*tool==19||*tool==20||(*tool>=43&&*tool<=45)) {
        count=world_->agriculture_fields().size();limit=simulation::agriculture_field_limit;
    } else if(simulation::original_industry_plant(*kind)) {
        count=world_->plantations_state()->plants.size();limit=simulation::plantation_plant_limit;
    } else {
        for(const auto& body:world_->buildings())if(body.kind==*kind)++count;
        if(*tool==18)limit=simulation::original_food_farm_limit(rules_,world_->rule_version());
        else if(*tool==7||*tool==41) {count=world_->original_economy_state()->houses.size();limit=simulation::Rules::city_v10_household_limit;}
        else if(*tool==0)limit=simulation::Rules::city_v11_market_limit;
        else if(*tool==2||*tool==3)limit=4;
        else if(*tool==12)limit=simulation::original_influence_source_limit;
        else if(*tool==11)limit=simulation::Rules::fire_watch_limit;
        else if(*tool==13)limit=simulation::Rules::health_post_limit;
        else limit=2;
    }
    return result+" | "+std::to_string(count)+"/"+std::to_string(limit);
}
std::string SandboxView::action_disabled_reason(sandbox_ui::Action action) const {
    using A=sandbox_ui::Action;
    if(action_enabled(action))return {};
    if(!world_)return "No active city";
    if(action==A::ToolPagePrevious)return "First tools page";
    if(action==A::ToolPageNext)return "Last tools page";
    const auto tool=grouped_tool_id(action);
    const bool diagnostic_gated=industry_action(action)||(tool&&((*tool>=18&&*tool<=28)||(*tool>=43&&*tool<=53)))||
        action==A::CycleMillRecipe||action==A::CycleFoodRoute||action==A::PreviousFoodRoute||
        action==A::ConfigureSupplementImport||action==A::ImportSpices||action==A::RotateFishingQuay||
        action==A::RotateIrrigationPump||action==A::IrrigationOverlay;
    if(walker_diagnostic_open_&&diagnostic_gated)return "Close walker diagnostics (F3) to use construction/owner controls";
    if(action==A::Save||action==A::Load)return "No writable sandbox save path configured";
    if(action==A::CycleMillRecipe)return "Select an existing paid Mill to choose its recipe";
    if(action==A::CycleFoodRoute||action==A::PreviousFoodRoute)return "Select a paid Warehouse or Food Shop to change its future route";
    if(advanced_food_logistics()&&(action==A::ConfigureSupplementImport||action==A::ImportSpices)) {
        for(const auto& control:production_controls())if(control.action==(action==A::ImportSpices?ProductionAction::ImportSpices:ProductionAction::BindGateway)&&!control.reason.empty())return control.reason;
    }
    if(advanced_food_logistics()&&(action==A::OriginalSaltMine||action==A::OriginalMill||action==A::OriginalFoodShop)) {
        const auto& facts=processing_purchase_facts_[action==A::OriginalMill?0:action==A::OriginalFoodShop?1:2];
        if(facts) {const auto& p=*facts;const std::string name=action==A::OriginalMill?"Mill":action==A::OriginalFoodShop?"FoodShop":"Salt Mine";
            if(p.lifetime_purchases>=p.purchase_limit)return name+" lifetime purchase quota reached ("+std::to_string(p.lifetime_purchases)+"/"+std::to_string(p.purchase_limit)+")";
            if(p.lifetime_bodies>=p.body_limit)return name+" paid body capacity reached ("+std::to_string(p.lifetime_bodies)+"/"+std::to_string(p.body_limit)+")";
            if(p.lifetime_channels>=p.channel_limit)return name+" movement channel capacity reached ("+std::to_string(p.lifetime_channels)+"/"+std::to_string(p.channel_limit)+")";
            if(p.cost>p.funds)return "Insufficient Funds for paid "+name+": requires "+std::to_string(p.cost)+", available "+std::to_string(p.funds);
        }
    }
    if(action==A::ConfigureSupplementImport)return supplement_binding_mill_?
        "Select a paid Warehouse for the selected Mill's gateway, then Bind again":"Select a paid Mill before binding its gateway Warehouse";
    if(action==A::ImportSpices)return "Select a paid Mill; Spices require its licensed gateway";
    if(action==A::RotateFishingQuay)return "Choose the Fishing Quay tool before rotating it";
    if(action==A::RotateIrrigationPump)return "Choose the Pump tool before rotating it";
    if(action==A::Bridge||action==A::Ramp)return "This saved contract does not enable that terrain-link tool";
    if(action==A::Reset)return "Reset is unavailable in this contract; pan or zoom to navigate";
    if(hemp_reconfiguration()&&action==A::OriginalHempFarm&&hemp_field_purchase_facts_&&
        (hemp_field_purchase_facts_->channel_limit<2||hemp_field_purchase_facts_->lifetime_channels>hemp_field_purchase_facts_->channel_limit-2))
        return "Hemp Farm requires two free lifetime movement channels; shared "+std::to_string(hemp_field_purchase_facts_->lifetime_channels)+"/"+std::to_string(hemp_field_purchase_facts_->channel_limit);
    if(hemp_reconfiguration()&&action==A::OriginalHempField) {
        if(!hemp_field_purchase_facts_)return "Hemp placement facts are awaiting World publication";
        const auto& facts=*hemp_field_purchase_facts_;
        if(facts.lifetime_children>=facts.global_children_limit)return "Lifetime Hemp Field quota reached (2/2); removal does not reset purchases";
        if(!placement_parents_[2])return "Select an existing paid Hemp Farm before choosing Hemp Field";
        for(std::size_t n=0;n<facts.parent_count;++n)if(facts.parents[n].id==*placement_parents_[2]) {
            const auto& parent=facts.parents[n];
            if(!parent.active)return "Selected Hemp Farm is closed or draining";
            if(!parent.has_capacity)return "Selected Hemp Farm retains an active Field or has exhausted lifetime capacity";
        }
    } else if(action==A::OriginalHempField) {
        if(std::count_if(world_->buildings().begin(),world_->buildings().end(),[](const auto& b){return b.placed&&b.kind==simulation::Object::OriginalHempField;})>=2)
            return "Hemp Field quota reached (2/2); no additional active field is supported";
        const auto id=advanced_food_logistics()?placement_parents_[2]:selected_building();
        if(!id||world_->building(*id).kind!=simulation::Object::OriginalHempFarm)return "Select an existing paid Hemp Farm before choosing Hemp Field";
        for(const auto& farm:world_->original_production_state()->hemp_farms)if(farm.farm_id==*id&&farm.field_id)
            return "Selected Hemp Farm already has its field";
    }
    if(tool&&(*tool==19||*tool==20||(*tool>=43&&*tool<=45))) {
        if(world_->agriculture_farms().empty())return "Buy a paid Food Farm before placing its fields";
        if(world_->agriculture_fields().size()>=simulation::agriculture_field_limit)return "Lifetime Food Field quota reached (32/32)";
        bool free=false;for(const auto& farm:world_->agriculture_farms()) {
            const auto used=std::count_if(world_->agriculture_fields().begin(),world_->agriculture_fields().end(),[&](const auto& field){return field.farm_id==farm.farm_id&&world_->building(field.field_id).placed;});
            free=free||used<static_cast<std::ptrdiff_t>(simulation::multi_field_per_farm_limit);
        }
        if(!free)return "All existing Food Farms have eight active fields; choose another supported source";
    }
    if(const auto* industry=industry_action(action);industry&&simulation::original_industry_plant(industry->kind)) {
        if(world_->plantations_state()->plants.size()>=simulation::plantation_plant_limit)return "Lifetime plantation plant quota reached (32/32)";
        const auto source=static_cast<simulation::Object>(static_cast<unsigned>(simulation::Object::OriginalTeaCuringShed237)+
            static_cast<unsigned>(industry->kind)-static_cast<unsigned>(simulation::Object::OriginalTeaBush26));
        if(std::none_of(world_->plantations_state()->sources.begin(),world_->plantations_state()->sources.end(),[&](const auto& row){return world_->building(row.building_id).kind==source;}))
            return std::string("Buy a matching paid ")+object_name(source)+" before placing this plant";
    }
    if(tool&&*tool!=5&&*tool!=6&&*tool!=14&&*tool!=15&&*tool!=48) {
        const auto cost=world_->construction_cost(command_type(rules_,*tool,original_influence_fixture()));
        if(world_->treasury()<cost)return "Need "+std::to_string(cost)+" Funds; available "+std::to_string(world_->treasury());
        if(world_->buildings().size()>=simulation::Rules::original_production_building_limit)return "Lifetime paid-body budget reached (82/82)";
        if(world_->couriers().size()>=simulation::Rules::original_production_courier_limit)return "Shared movement-channel budget reached (58/58)";
        return std::string(grouped_action_name(action))+" quota reached: "+tool_action_detail(action);
    }
    return "Action unavailable in the selected contract or current owner context";
}
void SandboxView::reveal_tool_action(sandbox_ui::Action action) {
    if(!advanced_food_logistics())return;
    if(const auto group=sandbox_ui::tool_group_for_action(action)) {
        const auto actions=sandbox_ui::tool_group_actions(*group);
        const auto at=static_cast<std::size_t>(std::find(actions.begin(),actions.end(),action)-actions.begin());
        const auto page=at/sandbox_ui::tool_page_size;
        if(tool_group_!=*group||tool_page_!=page) {tool_group_=*group;tool_page_=page;industry_page_=*group==sandbox_ui::ToolGroup::Materials;update_layout(true);}
    }
}
std::size_t SandboxView::placement_family(int tool) {
    if(tool==19||tool==20||(tool>=43&&tool<=45))return 1;
    if(tool==17)return 2;
    if(tool>=38&&tool<=40)return static_cast<std::size_t>(tool-35);
    return 0;
}
std::optional<simulation::BuildingId> SandboxView::active_placement_parent() const {
    return advanced_food_logistics()&&placement_family(tool_)?placement_parents_[placement_family(tool_)]:std::nullopt;
}
void SandboxView::bind_placement_parent_from_selection() {
    if(!advanced_food_logistics()||!world_||selected_walker_||selected_hunting_animal_||selected_agriculture_actor_||selected_landscape_)return;
    const auto id=selected_building();if(!id)return;
    const auto& body=world_->building(*id);if(!body.placed)return;
    if(body.kind==simulation::Object::OriginalFoodFarm)placement_parents_[1]=*id;
    else if(body.kind==simulation::Object::OriginalHempFarm)placement_parents_[2]=*id;
    else if(body.kind>=simulation::Object::OriginalTeaCuringShed237&&body.kind<=simulation::Object::OriginalSilkwormShed239)
        placement_parents_[3+static_cast<std::size_t>(body.kind)-static_cast<std::size_t>(simulation::Object::OriginalTeaCuringShed237)]=*id;
    else {
        for(const auto& field:world_->agriculture_fields())if(field.field_id==*id)placement_parents_[1]=field.farm_id;
        for(const auto& farm:world_->original_production_state()->hemp_farms)if(farm.field_id==id)placement_parents_[2]=farm.farm_id;
        for(const auto& plant:world_->plantations_state()->plants)if(plant.plant_id==*id) {
            const auto kind=world_->building(plant.source_id).kind;
            placement_parents_[3+static_cast<std::size_t>(kind)-static_cast<std::size_t>(simulation::Object::OriginalTeaCuringShed237)]=plant.source_id;
        }
    }
    tool_context_tick_=UINT64_MAX;hover_dirty_=true;
}
sandbox_ui::Rect SandboxView::placement_parent_cycle_rect() const {
    if(!advanced_food_logistics()||!placement_family(tool_))return {};
    const auto& r=layout_.tool_context;const auto scale=layout_.scale;
    const int clear=std::min(r.w,128*scale),width=std::min(128*scale,std::max(0,r.w-clear-4*scale));
    return {r.x+r.w-clear-4*scale-width,r.y,width,std::min(r.h,24*scale)};
}
sandbox_ui::Rect SandboxView::placement_parent_clear_rect() const {
    if(!advanced_food_logistics()||!placement_family(tool_))return {};
    const auto& r=layout_.tool_context;const auto scale=layout_.scale;
    const int width=std::min(r.w,128*scale);
    return {r.x+r.w-width,r.y,width,std::min(r.h,24*scale)};
}
void SandboxView::cycle_placement_parent() {
    const auto family=placement_family(tool_);
    if(!advanced_food_logistics()||!family||!world_||!input_focused_||walker_diagnostic_open_)return;
    constexpr std::array kinds{simulation::Object::Empty,simulation::Object::OriginalFoodFarm,simulation::Object::OriginalHempFarm,
        simulation::Object::OriginalTeaCuringShed237,simulation::Object::OriginalLacquerRefinery238,simulation::Object::OriginalSilkwormShed239};
    const auto current=active_placement_parent();std::optional<simulation::BuildingId> first,next;
    for(const auto& body:world_->buildings())if(body.placed&&body.kind==kinds[family]) {
        if(!first)first=body.id;
        if(!next&&(!current||body.id>*current))next=body.id;
    }
    if(!next)next=first;
    cancel_gesture();
    if(!next){last_message_="No matching paid parent; buy its source first";return;}
    clear_visual_selection();selected_=world_->building(*next).cell;income_open_=false;described_tool_action_.reset();
    panel_scroll_=inspector_hint_scroll_=original_house_scroll_=0;
    bind_placement_parent_from_selection();refresh_hover(true);
    last_message_="Explicit parent #"+std::to_string(static_cast<unsigned>(*next))+"; Auto / clear removes only this tool family's binding";
}
void SandboxView::clear_placement_parent() {
    if(!advanced_food_logistics()||!placement_family(tool_)||!input_focused_||walker_diagnostic_open_)return;
    cancel_gesture();placement_parents_[placement_family(tool_)].reset();described_tool_action_.reset();
    tool_context_tick_=UINT64_MAX;refresh_hover(true);
    last_message_=tool_==17?"Hemp parent cleared; select or cycle a paid Hemp Farm":
        "Automatic parent selection restored; the preview identifies its actual choice";
}
const simulation::AgriculturePlacementInspection* SandboxView::agriculture_placement_inspection() const {
    if(!advanced_food_logistics()||!placement_family(tool_)||!agriculture_placement_||!prepared_tool_context_current())return nullptr;
    return &*agriculture_placement_;
}
const simulation::ShorePlacementInspection* SandboxView::shore_placement_inspection() const {
    if(!advanced_food_logistics()||(tool_!=47&&tool_!=49)||!shore_placement_||!prepared_tool_context_current())return nullptr;
    return &*shore_placement_;
}
const simulation::ProcessingPlacementInspection* SandboxView::processing_placement_inspection() const {
    if(!advanced_food_logistics()||(tool_!=51&&tool_!=52&&tool_!=53)||!processing_placement_||!prepared_tool_context_current())return nullptr;
    return &*processing_placement_;
}
bool SandboxView::prepared_tool_context_current() const {
    const auto cell=hovered_?hovered_:tool_preview_cell_;
    const auto parent=placement_family(tool_)?active_placement_parent():selected_building();
    const auto orientation=tool_==47?irrigation_orientation_:tool_==49?fishing_orientation_:std::uint8_t{0};
    return world_&&cell&&prepared_tool_preview_&&tool_context_world_==world_.get()&&prepared_tool_==tool_&&prepared_tool_cell_==cell&&
        prepared_tool_parent_==parent&&prepared_tool_orientation_==orientation&&tool_context_tick_==world_->ticks()&&
        tool_context_sequence_==world_->command_sequence()&&tool_context_road_revision_==world_->road_revision();
}
simulation::CommandResult SandboxView::displayed_placement_preview(simulation::Cell cell) const {
    if(!advanced_food_logistics())return preview(cell);
    if(prepared_tool_preview_&&prepared_tool_context_current()&&prepared_tool_cell_==cell)
        return *prepared_tool_preview_;
    return {false,false,"Placement preview pending; move the pointer to refresh",world_->command_sequence(),world_->ticks()};
}
void SandboxView::prepare_tool_context(bool force) {
    if(!advanced_food_logistics()||!world_)return;
    if(!tool_preview_cell_||tool_==5) {
        tool_preview_reason_.clear();prepared_tool_preview_.reset();agriculture_placement_.reset();shore_placement_.reset();processing_placement_.reset();
        // A cleared payload cannot retain a reusable cache key. Returning
        // from Select to the same tool/cell still needs one fresh preparation.
        tool_context_world_=nullptr;prepared_tool_=-1;prepared_tool_cell_.reset();prepared_tool_parent_.reset();
        prepared_tool_orientation_=UINT8_MAX;tool_context_tick_=tool_context_sequence_=tool_context_road_revision_=UINT64_MAX;
        return;
    }
    const auto parent=placement_family(tool_)?active_placement_parent():selected_building();
    const auto orientation=tool_==47?irrigation_orientation_:tool_==49?fishing_orientation_:std::uint8_t{0};
    if(!force&&prepared_tool_preview_&&tool_context_world_==world_.get()&&tool_context_tick_==world_->ticks()&&tool_context_sequence_==world_->command_sequence()&&
        tool_context_road_revision_==world_->road_revision()&&
        prepared_tool_==tool_&&prepared_tool_cell_==tool_preview_cell_&&prepared_tool_parent_==parent&&
        prepared_tool_orientation_==orientation)return;
    agriculture_placement_.reset();shore_placement_.reset();processing_placement_.reset();
    if(placement_family(tool_)) {
        agriculture_placement_=world_->inspect_agriculture_placement(placement_command(*tool_preview_cell_));
        prepared_tool_preview_=agriculture_placement_->validation;
        tool_preview_reason_=agriculture_placement_->explanation;
    } else if(tool_==47||tool_==49) {
        shore_placement_=world_->inspect_shore_placement(placement_command(*tool_preview_cell_));
        prepared_tool_preview_=shore_placement_->validation;tool_preview_reason_=shore_placement_->explanation;
    } else if(tool_==51||tool_==52||tool_==53) {
        std::optional<simulation::BuildingId> market;
        if(const auto id=selected_building();id&&world_->building(*id).kind==simulation::Object::Market)market=id;
        processing_placement_=world_->inspect_processing_placement(placement_command(*tool_preview_cell_),market);
        prepared_tool_preview_=processing_placement_->validation;tool_preview_reason_=processing_placement_->explanation;
    } else {prepared_tool_preview_=preview(*tool_preview_cell_);tool_preview_reason_=prepared_tool_preview_->reason;}
    tool_context_tick_=world_->ticks();tool_context_sequence_=world_->command_sequence();
    tool_context_road_revision_=world_->road_revision();tool_context_world_=world_.get();
    prepared_tool_=tool_;prepared_tool_cell_=tool_preview_cell_;prepared_tool_parent_=parent;prepared_tool_orientation_=orientation;
}
std::vector<std::string> SandboxView::tool_context_lines() const {
    if(!advanced_food_logistics()||!world_)return {};
    std::string name="Select";
    for(const auto group:{sandbox_ui::ToolGroup::City,sandbox_ui::ToolGroup::Agriculture,sandbox_ui::ToolGroup::FoodLogistics,sandbox_ui::ToolGroup::Materials})
        for(const auto action:sandbox_ui::tool_group_actions(group))if(grouped_tool_id(action)==tool_)name=grouped_action_name(action);
    std::string parent="No parent required";
    if(tool_==17)parent="Select a paid Hemp Farm";
    if(tool_==19||tool_==20||(tool_>=43&&tool_<=45))parent="Food Farm: automatic unless explicitly selected";
    if(tool_>=38&&tool_<=40)parent="Matching plantation source: selected or automatic at location";
    if(tool_==52)parent="Earlier cardinal-adjacent unbound paid Market required";
    const auto* placement=agriculture_placement_inspection();const auto* shore=shore_placement_inspection();const auto* processing=processing_placement_inspection();
    if(tool_==52&&processing)parent=processing->chosen_parent?"Actual Market #"+std::to_string(static_cast<unsigned>(*processing->chosen_parent))+" (confirmed again on click)":"No unique eligible adjacent Market at this cell";
    if(placement_family(tool_)) {
        if(const auto explicit_parent=active_placement_parent())parent="Explicit #"+std::to_string(static_cast<unsigned>(*explicit_parent))+" (retained)";
        else if(tool_==17)parent="Explicit Hemp Farm required; Ctrl-N or Cycle parent";
        else if(placement&&placement->chosen_parent)parent="Automatic -> #"+std::to_string(static_cast<unsigned>(*placement->chosen_parent))+" (not bound)";
        else parent="Automatic; no eligible parent at the current cell";
    }
    std::string reason=prepared_tool_context_current()&&!tool_preview_reason_.empty()?tool_preview_reason_:
        "Point at a map cell for a fresh placement result; H opens full Help";
    if(prepared_tool_context_current()&&prepared_tool_cell_)reason="Cell "+std::to_string(prepared_tool_cell_->x)+","+std::to_string(prepared_tool_cell_->y)+": "+reason;
    if(described_tool_action_) {const auto disabled=action_disabled_reason(*described_tool_action_);if(!disabled.empty())reason=std::string(grouped_action_name(*described_tool_action_))+": "+disabled;}
    std::vector<std::string> rows{"Tool: "+name+" | wheel here for full details","Parent: "+parent,"Reason: "+reason};
    if(processing) {
        rows.push_back("Lifetime purchases "+std::to_string(processing->lifetime_purchases)+"/"+std::to_string(processing->purchase_limit)+
            " | bodies "+std::to_string(processing->lifetime_bodies)+"/"+std::to_string(processing->body_limit)+" | channels "+std::to_string(processing->lifetime_channels)+"/"+std::to_string(processing->channel_limit));
        rows.push_back("Price "+std::to_string(processing->cost)+" Funds | available "+std::to_string(processing->funds));
        if(tool_==53)rows.push_back("Each Mine has a finite "+std::to_string(processing->salt_deposit)+"-portion deposit; this is separate from the lifetime two-Mine purchase quota");
        if(tool_==52) {
            rows.push_back("Blue outlines show "+std::to_string(processing->adjacent_count)+" in-bounds cardinal origin positions around the focused Market, not construction permission");
            for(std::size_t n=0;n<processing->market_count;++n) {const auto& market=processing->markets[n];rows.push_back("Market #"+std::to_string(static_cast<unsigned>(market.id))+std::string(market.bound?" already has a Food Shop":market.adjacent?" adjacent and unbound":" not adjacent to candidate"));}
        }
    }
    if(tool_==47||tool_==49)rows[1]="Orientation: "+std::to_string(unsigned(tool_==47?irrigation_orientation_:fishing_orientation_))+"/3 | R: rotate | B body W water L land D dock S outflow";
    if(placement) {
        for(std::size_t n=0;n<placement->parent_count;++n) {
            const auto& p=placement->parents[n];
            if(placement->requested_parent!=p.id&&placement->chosen_parent!=p.id)continue;
            rows.push_back("Parent children: active "+std::to_string(p.active_children)+"/"+std::to_string(p.active_limit)+
                "; lifetime "+std::to_string(p.lifetime_children));break;
        }
        rows.push_back("Lifetime child purchases "+std::to_string(placement->lifetime_children)+"/"+std::to_string(placement->global_children_limit));
        rows.push_back("Lifetime bodies "+std::to_string(placement->lifetime_bodies)+"/"+std::to_string(placement->body_limit)+
            " | channels "+std::to_string(placement->lifetime_channels)+"/"+std::to_string(placement->channel_limit));
        rows.push_back("Price "+std::to_string(placement->cost)+" Funds | available "+std::to_string(placement->funds));
        if(tool_==43)rows.push_back("Rice: source fertility "+(placement->source_fertility?std::to_string(*placement->source_fertility):"unknown")+
            "; requires 100, independently of Pump/water");
        rows.push_back("Blue range is geometry only; occupied cells remain blocked. Candidate color uses the full World check.");
        rows.push_back("Cycle parent selects a paid source; Auto / clear removes this binding. Ctrl-Backspace also clears.");
    }
    if(shore) {
        rows.push_back("B body / W water / L land / D dock / S outflow seed; ! failed / ? not evaluated / + local checks passed.");
        rows.push_back("Seeds are neutral outlet positions, not extra construction claims. Local checks do not replace the complete paid command.");
        if(shore->first_failure_cell)rows.push_back("First failed cell "+std::to_string(shore->first_failure_cell->x)+","+std::to_string(shore->first_failure_cell->y));
        rows.push_back("Lifetime bodies "+std::to_string(shore->lifetime_bodies)+"/"+std::to_string(shore->body_limit)+
            " | channels "+std::to_string(shore->lifetime_channels)+"/"+std::to_string(shore->channel_limit));
        rows.push_back("Price "+std::to_string(shore->cost)+" Funds | available "+std::to_string(shore->funds));
        for(std::size_t n=0;n<shore->cell_count;++n) {
            const auto& cell=shore->cells[n];
            if(!cell.failed&&!cell.unknown_checks()&&!debug_open_)continue;
            std::string text=std::to_string(cell.cell.x)+","+std::to_string(cell.cell.y)+" "+shore_roles_label(cell);
            if(cell.failed)text+=" ! "+shore_checks_label(cell.failed);
            if(cell.unknown_checks())text+=" ? UNKNOWN: "+shore_checks_label(cell.unknown_checks());
            if(debug_open_) {
                if(cell.raw)text+=" | raw "+std::to_string(*cell.raw);
                if(cell.height)text+=" | height "+std::to_string(int(*cell.height));
                if(cell.owner)text+=" | owner #"+std::to_string(static_cast<unsigned>(*cell.owner));
            }
            rows.push_back(std::move(text));
        }
    }
    rows.push_back("Wheel here for full details; H opens Help");
    const int width=placement_family(tool_)?std::max(0,placement_parent_cycle_rect().x-layout_.tool_context.x-8*layout_.scale):layout_.tool_context.w;
    const auto columns=static_cast<std::size_t>(std::max(1,width/(10*layout_.scale)));
    return sandbox_ui::wrap_text(rows,columns);
}
scene::Point SandboxView::source_cell_ramp_ground(const simulation::SourceCellRamp& ramp) const {
    const double u=ramp.source_cell.x-double(geometry_.border),v=ramp.source_cell.y-double(geometry_.border);
    return {(u-v)*40,(u+v)*20+20-(background_.elevated()?double(ramp.low_height)*40:0)};
}
void SandboxView::prepare_source_cell_ramp_visuals() {
    if(world_ && world_->source_cell_ramps_supported()) {
        source_cell_ramp_presentation_.prepare(*world_);
        std::size_t bridge_parts=0;for(const auto& bridge:world_->bridges())bridge_parts+=2*(bridge.water_cells.size()+2);
        const auto hit_bound=3*(world_->buildings().size()+world_->couriers().size()+2)+
            2*world_->source_cell_ramps().size()+4*world_->ramps().size()+bridge_parts;
        if(visual_hits_.capacity()<hit_bound)visual_hits_.reserve(hit_bound);
        if(ramp_geometry_bytes()>8U*1024U*1024U)throw std::runtime_error("Combined ramp geometry exceeds 8 MiB");
    } else source_cell_ramp_presentation_.clear();
}
void SandboxView::refresh_ramp_visual_topology() {
    // Existing World links supply identity; immutable source permissions and
    // current normal endpoint roads only qualify their visual grouping. A
    // broken road never deletes a link or creates a replacement transport edge.
    std::array<simulation::RampLink,simulation::ramp_max_links> eligible{};
    std::size_t count=0;
    const auto valid=[&](const simulation::RampLink& r) {
        if(!world_ || !world_->ramps_supported() || !ramp_canonical_slope(r))return false;
        const auto& permissions=world_->map_permissions();
        if(!permissions || permissions->policy_version()!=simulation::kBridgesMapPermissionsPolicyVersion)return false;
        const auto endpoint=[&](simulation::Cell cell,int height) {
            const auto* p=permissions->cell_permission(cell);
            return p && p->road_allowed && !p->protected_original && !p->bridge_water &&
                !permissions->fixed_gate_at(cell) && int(p->height)==height &&
                world_->road_cell(cell) && !world_->fixed_passage(cell) && !world_->bridge_at(cell);
        };
        return endpoint(r.endpoint_a,int(r.height_a)) && endpoint(r.endpoint_b,int(r.height_b));
    };
    if(world_)for(const auto& r:world_->ramps())if(valid(r))eligible[count++]=r;
    const auto preview=ramp_start_ && ramp_preview_.accepted && valid(ramp_preview_.link)?
        std::optional<simulation::RampLink>(ramp_preview_.link):std::nullopt;
    const auto links=std::span<const simulation::RampLink>(eligible.data(),count);
    ramp_topology_.prepare(links,preview);
    if(authored_terrain_sides_enabled_) {
        authored_terrain_sides_.set_ramps(links);
        authored_terrain_sides_.set_preview(preview);
    }
    visual_frame_valid_=false;
}
void SandboxView::cancel_gesture() {
    original_rice_preview_cell_.reset();original_rice_preview_revision_=UINT64_MAX;
    pressed_button_.reset();
    pressed_building_.reset();
    pressed_field_link_.reset();
    pressed_production_action_.reset();pressed_production_owner_.reset();
    pressed_agriculture_placement_.reset();pressed_placement_parent_action_.reset();
    pressed_land_trade_action_.reset();
    pressed_operation_action_.reset();
    pressed_demolition_=false;pressed_demolition_focus_.reset();pressed_fire_focus_.reset();
    pressed_original_house_section_.reset();
    pressed_original_house_overlay_=false;
    original_house_panel_pressed_=false;
    ui_pressed_=false;
    map_pressed_=false;
    road_start_.reset();irrigation_start_.reset();irrigation_preview_={};
    // Only rebuild (and invalidate the submitted frame) when ramp visuals exist to clear;
    // otherwise every click would discard the hit-test frame before the next render.
    const bool had_ramp_state=ramp_start_.has_value()||ramp_topology_.has_preview();
    ramp_start_.reset();ramp_preview_={};source_cell_ramp_preview_={};
    if(had_ramp_state)refresh_ramp_visual_topology();
    bridge_start_.reset();bridge_preview_={};
    road_preview_={};
    invalidate_road_preview_cache();
    menu_pressed_=false;
    budget_button_pressed_.reset();
}

sandbox_ui::InspectorLayout SandboxView::inspector_layout() const {
    if (!layout_.panel_open || income_open_ || !world_) return {};
    if (original_house_inspector_active()) {
        if (!original_safe_demolition()) return {};
        // Keep House tabs and its document; share the existing fixed footer.
        return sandbox_ui::make_inspector_layout(layout_.panel,layout_.scale,0,0,
            demolition_hint_lines().size(),false,false,true,0,inspector_hint_scroll_);
    }
    const auto id=selected_building();
    const bool operations=id && world_->operation_controls_supported() &&
        world_->operation_controllable_for_rules(world_->building(*id).kind);
    // A refused kind has no demolition action to reserve beneath the Rule30
    // inspector. Reuse World's diagnostic; historical layouts remain exact.
    const bool demolition=id && world_->demolition_supported() &&
        (!multi_field_agriculture() || agriculture_reconfiguration() || inspection_demolition_status(*id).blocker!=simulation::DemolitionBlocker::UnsupportedKind);
    return sandbox_ui::make_inspector_layout(layout_.panel,layout_.scale,placed_buildings().size(),
        inspection_lines().size(),land_trade_selected() ? land_trade_hint_lines().size():demolition ? demolition_hint_lines().size():0,
        status_first_selected(),operations,demolition || land_trade_selected(),panel_scroll_,inspector_hint_scroll_,agriculture_reconfiguration());
}

bool SandboxView::land_trade_selected() const {
    const auto id=selected_building();
    return world_ && world_->authored_land_trade_enabled() && id &&
        world_->building(*id).kind==simulation::Object::Warehouse;
}
sandbox_ui::Rect SandboxView::land_trade_button_rect(int index) const {
    if(!land_trade_selected() || index<0 || index>3)return {};
    const auto row=inspector_layout().demolition;
    const int gap=4*layout_.scale,w=std::max(0,(row.w-3*gap)/4);
    return {row.x+index*(w+gap),row.y,w,row.h};
}
std::optional<SandboxView::LandTradeAction> SandboxView::land_trade_action_at(double x,double y) const {
    if(income_open_ || !layout_.panel_open || !input_focused_ || walker_diagnostic_open_ || !land_trade_selected())return {};
    for(int i=0;i<4;++i)if(land_trade_button_rect(i).contains(x,y))return static_cast<LandTradeAction>(i);
    return {};
}
void SandboxView::perform_land_trade_action(LandTradeAction action) {
    if(!land_trade_selected() || !input_focused_ || walker_diagnostic_open_)return;
    cancel_gesture();
    if(action==LandTradeAction::Demolish) {request_demolition();return;}
    if(action==LandTradeAction::Bind) {
        const auto selected=*selected_building();std::optional<simulation::BuildingId> other;
        for(const auto& body:world_->buildings())if(body.kind==simulation::Object::Warehouse && body.id!=selected) {
            if(other){last_message_="Bind requires exactly two paid Warehouses; select the city Warehouse.";return;}
            other=body.id;
        }
        if(!other){last_message_="Buy a second paid Warehouse at the source geometry boundary, then connect roads.";return;}
        (void)request_execute(simulation::configure_land_trade(selected,*other));
    } else (void)request_execute(action==LandTradeAction::Import ? simulation::import_pottery():simulation::export_pottery());
}
std::vector<std::string> SandboxView::land_trade_hint_lines() const {
    return wrap_panel_lines({"Authored Pottery: 4 units/order; import $24, export $12.",
        "G binds selected city Warehouse to the other boundary Warehouse ($40). No reassignment/refund."});
}

sandbox_ui::Rect SandboxView::operation_toggle_rect() const {
    return inspector_layout().operation_toggle;
}

sandbox_ui::Rect SandboxView::operation_priority_rect(int index) const {
    return inspector_layout().operation_priorities.at(static_cast<std::size_t>(index));
}

std::optional<SandboxView::OperationAction> SandboxView::operation_action_at(double x,double y) const {
    if (income_open_ || !layout_.panel_open || !world_ || !world_->operation_controls_supported())
        return std::nullopt;
    const auto id=selected_building();
    if (!id || !world_->operation_controllable_for_rules(world_->building(*id).kind))
        return std::nullopt;
    if (operation_toggle_rect().contains(x,y)) return OperationAction::Toggle;
    for (int i=0;i<3;++i) if (operation_priority_rect(i).contains(x,y))
        return static_cast<OperationAction>(static_cast<int>(OperationAction::PriorityHigh)+i);
    return std::nullopt;
}

void SandboxView::perform_operation_action(OperationAction action) {
    const auto id=selected_building();
    if (!id) return;
    const auto& building=world_->building(*id);
    simulation::Command command=action==OperationAction::Toggle ?
        simulation::set_building_operation(*id,!building.operating_enabled):
        simulation::set_building_workforce_priority(*id,
            action==OperationAction::PriorityHigh ? simulation::WorkforcePriority::High:
            action==OperationAction::PriorityNormal ? simulation::WorkforcePriority::Normal:
            simulation::WorkforcePriority::Low);
    (void)request_execute(command);
}

sandbox_ui::Rect SandboxView::demolition_button_rect() const {
    return inspector_layout().demolition;
}
void SandboxView::request_demolition() {
    const auto id=selected_building();
    if (!id || !world_->demolition_supported()) return;
    const auto status=inspection_demolition_status(*id);
    last_message_=status.reason;
    if (agriculture_reconfiguration() && !status.allowed && status.drain_supported && !status.draining) {
        (void)execute(simulation::begin_agriculture_drain(*id));
        return;
    }
    if (!status.allowed && !agriculture_reconfiguration() && original_irrigation() &&
        world_->building(*id).kind==simulation::Object::OriginalIrrigationPump)
        last_message_="Pump demolition is unavailable in this irrigation version. Pause operation to stop supply.";
    if (!status.allowed) return;
    cancel_gesture(); pending_demolition_=id;
    demolition_button_pressed_.reset();
}
bool SandboxView::resolve_demolition(bool confirm) {
    if (!pending_demolition_) return false;
    const auto id=*pending_demolition_;
    pending_demolition_.reset(); demolition_button_pressed_.reset();
    cancel_gesture();
    if (!confirm) { last_message_="Demolition cancelled."; return false; }
    // Execute performs the single authoritative revalidation at approval.
    const auto result=execute(simulation::demolish_building(id));
    refresh_hover(true);
    return result.accepted && result.changed;
}

sandbox_ui::Rect SandboxView::budget_build_rect() const {
    const int w=std::min(540*layout_.scale,std::max(0,layout_.map.w-24*layout_.scale));
    const int x=layout_.map.x+(layout_.map.w-w)/2;
    const auto panel=budget_panel_rect();
    const int y=panel.y+panel.h-58*layout_.scale;
    return {x+12*layout_.scale,y,std::min(250*layout_.scale,std::max(0,(w-36*layout_.scale)/2)),34*layout_.scale};
}

sandbox_ui::Rect SandboxView::budget_cancel_rect() const {
    auto rect=budget_build_rect();
    rect.x+=rect.w+16*layout_.scale;
    return rect;
}
sandbox_ui::Rect SandboxView::budget_panel_rect() const {
    const int scale=layout_.scale;
    const int width=std::min(540*scale,std::max(0,layout_.map.w-24*scale));
    const int rows=budget_warning_ ? static_cast<int>(budget_warning_lines().size()):0;
    const int height=budget_warning_ ? std::max(260*scale,(98+rows*17)*scale):260*scale;
    return {layout_.map.x+(layout_.map.w-width)/2,
        layout_.map.y+(layout_.map.h-height)/2,width,height};
}
sandbox_ui::Rect SandboxView::menu_button_rect() const {
    return {std::max(0,layout_.top.w-96*layout_.scale),
        (simulation::market_profile(rules_) ? 44:8)*layout_.scale,88*layout_.scale,28*layout_.scale};
}
void SandboxView::select_supplement_building(simulation::Object kind) {
    if (!salt_spices_meals() || !world_ || !input_focused_ || walker_diagnostic_open_) return;
    const auto current=selected_building();
    std::optional<simulation::BuildingId> first,next;
    for (const auto& body:world_->buildings()) if (body.placed && body.kind==kind) {
        if (!first) first=body.id;
        if (!next && (!current || body.id>*current)) next=body.id;
    }
    if (!next) next=first;
    if (!next) {last_message_=std::string("No paid ")+object_name(kind)+" to inspect";return;}
    cancel_gesture();clear_visual_selection();
    const auto& body=world_->building(*next);selected_=body.cell;tool_=5;income_open_=false;
    bind_placement_parent_from_selection();
    panel_scroll_=inspector_hint_scroll_=original_house_scroll_=0;
    panel_open_=true;update_layout(true);
    camera_.center_on(world_for({double(body.cell.x),double(body.cell.y)}));
    camera_.offset.x+=layout_.map.x;camera_.offset.y+=layout_.map.y;
    visual_frame_valid_=false;refresh_hover(true);
    last_message_=std::string("Inspecting ")+object_name(kind)+" #"+std::to_string(static_cast<unsigned>(*next))+
        " at "+std::to_string(body.cell.x)+","+std::to_string(body.cell.y);
}
void SandboxView::cycle_food_route(bool backwards) {
    if (!advanced_food_logistics() || !world_ || !input_focused_ || walker_diagnostic_open_) return;
    const auto id=selected_building();if (!id) return;
    cancel_gesture();
    const auto& body=world_->building(*id);
    const auto status=world_->advanced_food_logistics_status(*id);
    if (body.kind==simulation::Object::Warehouse) {
        const auto next=static_cast<simulation::WarehouseFoodRouteMode>((static_cast<unsigned>(status.warehouse_route)+(backwards ? 3U:1U))%4U);
        simulation::BuildingId target{};
        if (next==simulation::WarehouseFoodRouteMode::Relay) {
            for (const auto& other:world_->buildings()) if (other.placed && other.kind==simulation::Object::Warehouse && other.id!=*id) {
                target=other.id;break;
            }
            if (!static_cast<unsigned>(target)) {last_message_="Relay needs another live paid Warehouse; Ctrl-Shift-L selects the previous mode.";return;}
        }
        (void)execute(simulation::set_warehouse_food_route(*id,next,target));
    } else if (body.kind==simulation::Object::OriginalFoodShop66) {
        const auto next=status.shop_route==simulation::ShopMealRouteMode::DirectHouse ?
            simulation::ShopMealRouteMode::ParentMarket:simulation::ShopMealRouteMode::DirectHouse;
        (void)execute(simulation::set_shop_meal_route(*id,next));
    }
}

void SandboxView::perform_action(sandbox_ui::Action action) {
    using A=sandbox_ui::Action;
    if(advanced_food_logistics()) {
        tool_context_scroll_=0;
        std::optional<sandbox_ui::ToolGroup> group;
        if(action==A::ToolGroupCity)group=sandbox_ui::ToolGroup::City;
        else if(action==A::ToolGroupAgriculture)group=sandbox_ui::ToolGroup::Agriculture;
        else if(action==A::ToolGroupFood)group=sandbox_ui::ToolGroup::FoodLogistics;
        else if(action==A::ToolGroupMaterials)group=sandbox_ui::ToolGroup::Materials;
        else if(action==A::ToggleIndustryPage)group=industry_page_?sandbox_ui::ToolGroup::City:sandbox_ui::ToolGroup::Materials;
        if(group) {
            cancel_gesture();described_tool_action_.reset();tool_group_=*group;tool_page_=0;
            industry_page_=*group==sandbox_ui::ToolGroup::Materials;update_layout(true);
            last_message_=std::string(sandbox_ui::tool_group_name(*group))+" tools; < tools / tools > changes page";
            return;
        }
        if(action==A::ToolPagePrevious||action==A::ToolPageNext) {
            const auto reason=action_disabled_reason(action);cancel_gesture();
            if(!reason.empty()) {last_message_=reason;return;}
            described_tool_action_.reset();if(action==A::ToolPagePrevious)--tool_page_;else ++tool_page_;
            update_layout(true);last_message_=std::string(sandbox_ui::tool_group_name(tool_group_))+" page "+
                std::to_string(tool_page_+1)+"/"+std::to_string(layout_.tool_pages);return;
        }
        if(!action_enabled(action)) {
            const auto reason=action_disabled_reason(action);cancel_gesture();
            described_tool_action_=action;last_message_=reason;return;
        }
        described_tool_action_.reset();
        if(const auto next=grouped_tool_id(action);next&&*next!=tool_) {tool_preview_cell_.reset();tool_preview_reason_.clear();}
        reveal_tool_action(action);
    }
    if (action==A::Save || action==A::Load) cancel_gesture();
    if (action==A::CycleFoodRoute || action==A::PreviousFoodRoute) {
        if (action_enabled(action)) cycle_food_route(action==A::PreviousFoodRoute);
        return;
    }
    if (action==A::OriginalSaltMine && action_enabled(action)) {
        cancel_gesture();tool_=53;
        last_message_="Salt Mine: paid authored2x2 flat land; finite16 Salt,80 fully staffed ticks per portion";
        refresh_hover();return;
    }
    if (action==A::ConfigureSupplementImport && action_enabled(action)) {
        const auto id=*selected_building();
        cancel_gesture();
        if (world_->building(id).kind==simulation::Object::OriginalMill53) {
            supplement_binding_mill_=id;
            last_message_="Select the paid boundary Warehouse, then Bind gateway to confirm the40-Funds license for Mill #"+
                std::to_string(static_cast<unsigned>(id));
            if(advanced_food_logistics()){prepare_production_inspection(true);refresh_hover(true);}
        } else if (supplement_binding_mill_) {
            const auto result=request_execute(simulation::configure_supplement_import(*supplement_binding_mill_,id));
            if (result.accepted) supplement_binding_mill_.reset();
        }
        return;
    }
    if (action==A::ImportSpices && action_enabled(action)) {
        cancel_gesture();
        (void)request_execute(simulation::import_spices(*selected_building()));return;
    }
    if ((action==A::OriginalMill || action==A::OriginalFoodShop) && action_enabled(action)) {
        cancel_gesture();tool_=action==A::OriginalMill ? 51:52;
        last_message_=tool_==51 ? "Mill53: paid ingredients, staffed processing and graded Dinners":
            "Food Shop66: place cardinal-adjacent to one paid Market; physical Dinners supply";
        refresh_hover();return;
    }
    if (action==A::CycleMillRecipe && action_enabled(action)) {
        const auto id=*selected_building();
        const auto& mills=world_->food_processing_state()->mills;
        const auto mill=std::find_if(mills.begin(),mills.end(),[&](const auto& row){return row.mill_id==id;});
        if (mill==mills.end()) throw std::logic_error("Selected Mill lost its processing identity");
        const auto next=static_cast<std::uint8_t>(mill->requested_grade%(salt_spices_meals() ? 5U:4U)+1U);
        const auto result=execute(simulation::set_mill_recipe(id,next));
        if (result.accepted) last_message_="Requested Dinners grade "+std::to_string(next)+"; active paid recipe remains exact";
        return;
    }
    if (action==A::OriginalHuntersTent && action_enabled(action)) {
        cancel_gesture();tool_=50;last_message_="Hunters Tent: paid2x2 source, staffed physical hunting and real Meat returns";refresh_hover();return;
    }
    if (playable_fishing() && action_enabled(action)) {
        if (action==A::OriginalFishingQuay) {
            cancel_gesture();tool_=49;last_message_="Fishing Quay: paid oriented2x2 body plus dock; R rotates";refresh_hover();return;
        }
        if (action==A::RotateFishingQuay) {
            cancel_gesture();fishing_orientation_=static_cast<std::uint8_t>((fishing_orientation_+1U)%4U);
            last_message_="Fishing Quay orientation "+std::to_string(fishing_orientation_)+"; dock shown in blue";refresh_hover();return;
        }
    }
    if (original_irrigation() && action_enabled(action)) {
        if (action==A::IrrigationDitch || action==A::IrrigationPump || action==A::RemoveIrrigationDitch) {
            cancel_gesture();tool_=action==A::IrrigationDitch ? 46:action==A::IrrigationPump ? 47:48;
            last_message_=tool_name(rules_,tool_);refresh_hover();return;
        }
        if (action==A::RotateIrrigationPump) {
            cancel_gesture();irrigation_orientation_=static_cast<std::uint8_t>((irrigation_orientation_+1U)%4U);
            last_message_="Pump orientation "+std::to_string(irrigation_orientation_)+" (water: low-y/high-x/high-y/low-x)";
            refresh_hover();return;
        }
        if (action==A::IrrigationOverlay) {
            cancel_gesture();irrigation_overlay_=!irrigation_overlay_;
            last_message_=irrigation_overlay_ ? irrigation_productivity() ?
                "Irrigation overlay: blue supplied, brown dry; actual eligible wet work earns extra progress":playable_agriculture() ?
                "Irrigation overlay: blue supplied, brown dry; AUTHORED base yields; no water bonus":
                "Irrigation overlay: blue supplied, brown dry; yield bonus PARTIAL":"Irrigation overlay off";return;
        }
    }

    if (!action_enabled(action)) {
        std::optional<simulation::CommandType> command;
        if (action==A::Road) command=simulation::CommandType::PlaceRoad;
        else if (action==A::Clay) command=simulation::CommandType::PlaceClaySource;
        else if (action==A::Pottery) command=simulation::CommandType::PlacePottery;
        else if (action==A::Warehouse) command=simulation::CommandType::PlaceWarehouse;
        else if (action==A::Household) command=simulation::CommandType::PlaceHousehold;
        else if (action==A::OriginalElitePlot) command=simulation::CommandType::PlaceOriginalElitePlot;
        else if (action==A::Farm) command=simulation::CommandType::PlaceFarm;
        else if (action==A::OriginalHempFarm) command=simulation::CommandType::PlaceOriginalHempFarm;
        else if (action==A::OriginalHempField) command=simulation::CommandType::PlaceOriginalHempField;
        else if (action==A::OriginalFoodFarm) command=simulation::CommandType::PlaceOriginalFoodFarm;
        else if (action==A::OriginalWheatField) command=simulation::CommandType::PlaceOriginalWheatField;
        else if (action==A::OriginalMilletField) command=simulation::CommandType::PlaceOriginalMilletField;
        else if (action==A::OriginalRiceField) command=simulation::CommandType::PlaceOriginalRiceField;
        else if (action==A::OriginalCabbageField) command=simulation::CommandType::PlaceOriginalCabbageField;
        else if (action==A::OriginalSoybeanField) command=simulation::CommandType::PlaceOriginalSoybeanField;
        else if (action==A::OriginalAncestorShrine) command=simulation::CommandType::PlaceOriginalAncestorShrine;
        else if (action==A::OriginalWaterWell) command=simulation::CommandType::PlaceOriginalWaterWell;
        else if (action==A::OriginalDaoistShrine) command=simulation::CommandType::PlaceOriginalDaoistShrine;
        else if (action==A::OriginalBuddhistShrine) command=simulation::CommandType::PlaceOriginalBuddhistShrine;
        else if (action==A::OriginalConfucianAcademy) command=simulation::CommandType::PlaceOriginalConfucianAcademy;
        else if (action==A::OriginalMusicSchool) command=simulation::CommandType::PlaceOriginalMusicSchool;
        else if (action==A::OriginalAcrobatSchool) command=simulation::CommandType::PlaceOriginalAcrobatSchool;
        else if (action==A::OriginalDramaSchool) command=simulation::CommandType::PlaceOriginalDramaSchool;
        else if (action==A::OriginalTheatre) command=simulation::CommandType::PlaceOriginalTheatre;
        else if (action==A::OriginalSaltMine) command=simulation::CommandType::PlaceOriginalSaltMine;
        else if (action==A::OriginalMill) command=simulation::CommandType::PlaceOriginalMill;
        else if (action==A::OriginalFoodShop) command=simulation::CommandType::PlaceOriginalFoodShop;
        else if (const auto* industry=industry_action(action)) command=industry->command;

        else if (action==A::ServicePost) command=simulation::CommandType::PlaceServicePost;
        else if (action==A::Market) command=simulation::CommandType::PlaceMarket;
        else if (action==A::FireWatch) command=simulation::CommandType::PlaceFireWatch;
        else if (action==A::Well) command=simulation::CommandType::PlaceWell;
        else if (action==A::HealthPost) command=simulation::CommandType::PlaceHealthPost;
        if (simulation::city_profile(rules_) && command &&
            world_->treasury()<world_->construction_cost(*command))
            last_message_="Need "+std::to_string(world_->construction_cost(*command))+
                " funds; treasury "+std::to_string(world_->treasury());
        else last_message_=save_path_.empty() && (action==A::Save || action==A::Load) ?
            "No sandbox save path configured" : "Tool unavailable or building limit reached";
        return;
    }
    if (action==A::ToggleIndustryPage) {
        cancel_gesture();industry_page_=!industry_page_;tool_=5;update_layout(true);
        last_message_=industry_page_ ? original_plantations() ?
            "Plantations: paid plants, authored80-tick growth; physical Grower pick and return":"Industry: authored80-tick recipes; original art pending":"Construction tools";
        refresh_hover();return;
    }
    if (action==A::OriginalTheatre) {
        cancel_gesture();tool_=42;
        last_message_=original_venue_house_service() ?
            "Theatre75: paid4x4; current Music enables physical House visits; authored roundtrip":
            "Theatre75: paid4x4; actual Music performer arrival only; no House effect";
        refresh_hover();return;
    }
    if (action==A::OriginalElitePlot) {
        cancel_gesture();tool_=41;
        last_message_="Elite plot $80;2x2 now,4x4 growth space unreserved; no residents granted";
        refresh_hover();return;
    }
    if (const auto* industry=industry_action(action)) {
        cancel_gesture();tool_=29+static_cast<int>(industry-industry_tools.data());
        if (!industry_page_) {industry_page_=true;update_layout(true);}
        last_message_=original_plantations() && industry->kind>=simulation::Object::OriginalTeaBush26 ?
            "Paid matching plantation plant; select source or use unambiguous work area -3..+4; authored80-tick growth":
            std::string(industry->recipe)+"; authored80 ticks; static original body or labelled fallback";
        refresh_hover();return;
    }
    if (action==A::Select || action==A::Road || action==A::Clay || action==A::Pottery ||
        action==A::Warehouse || action==A::RemoveRoad || action==A::Household ||
        action==A::Farm || action==A::OriginalHempFarm || action==A::OriginalHempField || action==A::OriginalFoodFarm ||
        action==A::OriginalWheatField || action==A::OriginalMilletField || action==A::OriginalRiceField || action==A::OriginalCabbageField || action==A::OriginalSoybeanField || action==A::OriginalAncestorShrine || action==A::OriginalWaterWell ||
        action==A::OriginalDaoistShrine || action==A::OriginalBuddhistShrine || action==A::OriginalConfucianAcademy ||
        action==A::OriginalMusicSchool || action==A::OriginalAcrobatSchool || action==A::OriginalDramaSchool || action==A::ServicePost || action==A::Market || action==A::FireWatch || action==A::Well || action==A::HealthPost || (action==A::Bridge || action==A::Ramp)) {
        cancel_gesture();
        tool_=action==A::Select ? (simulation::production_profile(rules_) ? 5:4) :
            action==A::Road ? 1 : action==A::Clay ? 2 : action==A::Pottery ? 3 :
            action==A::Warehouse ? (simulation::production_profile(rules_) ? 4:3) :
            action==A::RemoveRoad ? 6:action==A::Household ? 7:action==A::Farm ? 8:
            action==A::ServicePost ? 9:action==A::FireWatch ? 11:action==A::Well ? 12:action==A::HealthPost ? 13:action==A::Bridge ? 14:action==A::Ramp ? 15:action==A::OriginalHempFarm ? 16:action==A::OriginalHempField ? 17:
            action==A::OriginalFoodFarm ? 18:action==A::OriginalWheatField ? 19:action==A::OriginalMilletField ? 20:action==A::OriginalRiceField ? 43:action==A::OriginalCabbageField ? 44:action==A::OriginalSoybeanField ? 45:action==A::OriginalAncestorShrine ? 21:action==A::OriginalWaterWell ? 22:action==A::OriginalDaoistShrine ? 23:action==A::OriginalBuddhistShrine ? 24:action==A::OriginalConfucianAcademy ? 25:action==A::OriginalMusicSchool ? 26:action==A::OriginalAcrobatSchool ? 27:action==A::OriginalDramaSchool ? 28:0;
        last_message_=original_agriculture() && (tool_==18 || tool_==19 || tool_==20 || (tool_>=43 && tool_<=45)) ?
            std::string(agriculture_production_status(original_plantations(),playable_agriculture(),multi_field_agriculture(),physical_food_growers()))+" | Paid field work area -3..+5; Rice requires source fertility100"+
                (multi_field_agriculture() ? "; selected Farm binds new fields":""):
            original_venue_house_service() && tool_==26 ? "Music School: paid2x2; actual performer supplies Theatre; no direct House grant":
            original_music_venues() && tool_==26 ? "Music School: paid2x2; real performer to Theatre75; no House effect":
            original_influence_fixture() && tool_==12 ? "Well72 influence source: 2x2, $60, no water":
            tool_==15 ? "Ramp: neighboring roads, one signed level, $40":tool_==14 ? "Bridge: drag from one land road to the opposite bank; 1..8 water cells":tool_name(rules_,tool_);
    } else if (action==A::ServiceOverlay) {
        cancel_gesture();
        service_overlay_=!service_overlay_;
        last_message_=service_overlay_ ?
            "Service ON: C covered; ! expires by demand; X missing. Future visits unknown.":"Service OFF";
    } else if (action==A::Health) {
        cancel_gesture();
        health_overlay_=!health_overlay_;
        last_message_=health_overlay_ ? "Health ON: green protected, amber at risk, red sick":"Health OFF";
    } else if (action==A::Water) {
        cancel_gesture();
        water_overlay_=!water_overlay_;
        last_message_=water_overlay_ ? "Water ON: cyan covered, amber without water":"Water OFF";
    } else if (action==A::Desirability) {
        cancel_gesture();
        desirability_overlay_=!desirability_overlay_;
        last_message_=desirability_overlay_ ? "Desirability ON: green Good, amber Neutral, red Poor":
            "Desirability OFF";
    } else if (action==A::Pause) clock_.toggle_pause();
    else if (action==A::Step) {
        try { clock_.step_once(*world_); }
        catch (const std::overflow_error& error) { if (!pause_for_original_fire_limit(error.what())) throw; }
        prepare_original_field_order();
        clear_hidden_walker_selection();
    }
    else if (action==A::Speed1) clock_.set_speed(1);
    else if (action==A::Speed2) clock_.set_speed(2);
    else if (action==A::Speed4) clock_.set_speed(4);
    else if (action==A::Reset) { cancel_gesture(); reset_camera(); }
    else if (action==A::Save || action==A::Load) {
        cancel_gesture();
        ++io_generation_;
        try { if (action==A::Save) save_now(); else load_now(); }
        catch (const std::exception& error) {
            last_message_=(action==A::Save ? "Save failed: ":"Load failed: ")+
                std::string(error.what());
        }
    } else if (action==A::TogglePanel) {
        cancel_gesture();
        panel_open_=!panel_open_;
        update_layout(true);
    } else if (action==A::ToggleHelp) {
        cancel_gesture(); help_open_=!help_open_;
        if (help_open_ && agriculture_reconfiguration()) prepare_agriculture_help(true);
        last_message_=help_open_ ? "Help opened; press H or ? to close":"Help closed";
    } else if (action==A::HelpPrevious || action==A::HelpNext) {
        if (!help_open_ || !agriculture_reconfiguration()) return;
        cancel_gesture();
        if (action==A::HelpPrevious) agriculture_help_.previous_page();
        else agriculture_help_.next_page();
    } else if (action==A::ToggleIncome) {
        cancel_gesture();
        income_open_=!(income_open_ && layout_.panel_open);
        income_scroll_=0;
        if (income_open_) { panel_open_=true; update_layout(true); }
        last_message_=income_open_ ? "Income details opened; T returns to the Inspector":"Income details closed";
    }
    refresh_hover();
}
std::optional<scene::Point> SandboxView::render_point(float x,float y) const {
    int width=0,height=0;
    if (!std::isfinite(x) || !std::isfinite(y) ||
        !SDL_GetWindowSize(window_,&width,&height) || x<0 || y<0 ||
        x>=static_cast<float>(width) || y>=static_cast<float>(height))
        return std::nullopt;
    float rx=0,ry=0;
    if (!SDL_RenderCoordinatesFromWindow(renderer_,x,y,&rx,&ry) ||
        !std::isfinite(rx) || !std::isfinite(ry)) return std::nullopt;
    return scene::Point{rx,ry};
}
SandboxView::InputDiagnosticState SandboxView::input_diagnostic_state(
    std::optional<scene::Point> raw_window_position) const {
    InputDiagnosticState state;
    state.map_pressed=map_pressed_;
    state.ui_pressed=ui_pressed_ || pressed_button_.has_value() || menu_pressed_ ||
        budget_button_pressed_.has_value() || demolition_button_pressed_.has_value();
    state.road_drag=road_start_.has_value();
    state.input_focused=input_focused_;
    state.selected_cell=selected_;
    state.selected_landscape=selected_landscape_;
    state.selected_walker=selected_walker_ ? static_cast<std::uint32_t>(*selected_walker_):0;
    if (selected_agriculture_actor_ && agriculture_reconfiguration()) {
        const auto [domain,id]=*selected_agriculture_actor_;
        // Read the already prepared bounded actor cache. Channel reuse must
        // never make a retired selection describe its successor lifetime.
        for (const auto& selected:agriculture_actor_state_.entries()) {
            const bool matches=domain==AgricultureVisualDiagnostic::Domain::Courier ?
                selected.domain==AgricultureActorDomain::Courier:
                domain==AgricultureVisualDiagnostic::Domain::Boat ? selected.domain==AgricultureActorDomain::Boat:
                domain==AgricultureVisualDiagnostic::Domain::Hunter ? selected.domain==AgricultureActorDomain::Hunter:
                domain==AgricultureVisualDiagnostic::Domain::Animal && selected.domain==AgricultureActorDomain::Animal;
            if (!matches || selected.id!=id || selected.lifetime_id!=selected_agriculture_lifetime_) continue;
            InputDiagnostics::ActorSelection actor;
            switch (selected.domain) {
            case AgricultureActorDomain::Courier: actor.domain=InputDiagnostics::ActorDomain::Courier;break;
            case AgricultureActorDomain::Boat: actor.domain=InputDiagnostics::ActorDomain::Boat;break;
            case AgricultureActorDomain::Hunter: actor.domain=InputDiagnostics::ActorDomain::Hunter;break;
            case AgricultureActorDomain::Animal: actor.domain=InputDiagnostics::ActorDomain::Animal;break;
            }
            actor.id=selected.id;actor.lifetime_id=selected.lifetime_id;
            if (const auto source=static_cast<std::uint32_t>(selected.owner)) actor.source=source;
            if (selected.target) actor.target=static_cast<std::uint32_t>(*selected.target);
            state.selected_actor=actor;
            break;
        }
    }
    if (raw_window_position && std::isfinite(raw_window_position->x) &&
        std::isfinite(raw_window_position->y))
        state.render_position=render_point(static_cast<float>(raw_window_position->x),
                                           static_cast<float>(raw_window_position->y));
    if (state.render_position) {
        state.ui=layout_.ui_at(state.render_position->x,state.render_position->y) ||
            help_open_ || budget_warning_.has_value() || pending_demolition_.has_value();
        state.ui_action=help_open_ ? help_action_at(*state.render_position):
            layout_.button_at(state.render_position->x,state.render_position->y);
        state.ground_cell=pick(*state.render_position);
    }
    return state;
}
void SandboxView::invalidate_road_preview_cache() {
    planned_start_.reset(); planned_end_.reset();
    planned_road_revision_=UINT64_MAX; planned_command_sequence_=UINT64_MAX;
    planned_treasury_=INT64_MIN;
}
void SandboxView::refresh_hover(bool force_road_plan) {
    performance::ScopedTimer timer(performance::Timing::HoverPicking);
    hovered_=pointer_ ? pick(*pointer_) : std::nullopt;
    if(advanced_food_logistics()) {
        if(hovered_)tool_preview_cell_=hovered_;
        else if(!pointer_||!layout_.ui_at(pointer_->x,pointer_->y))tool_preview_cell_.reset();
        prepare_tool_context();
        prepare_production_inspection();
    }
    fishing_preview_geometry_=playable_fishing() && tool_==49 && hovered_ ?
        std::optional{original::fishing_quay_geometry(*hovered_,fishing_orientation_)}:std::nullopt;
    hover_dirty_=false;
    prepare_original_rice_preview();
    if (irrigation_start_) {
        if (!hovered_) {irrigation_preview_={};return;}
        const bool stale=force_road_plan || planned_start_!=irrigation_start_ || planned_end_!=hovered_ ||
            planned_road_revision_!=world_->road_revision() || planned_command_sequence_!=world_->command_sequence() ||
            planned_treasury_!=world_->treasury();
        if (stale) {
            irrigation_preview_=sandbox_ui::plan_irrigation(*world_,*irrigation_start_,*hovered_);
            planned_start_=irrigation_start_;planned_end_=hovered_;planned_road_revision_=world_->road_revision();
            planned_command_sequence_=world_->command_sequence();planned_treasury_=world_->treasury();
            last_message_=irrigation_preview_.validation.reason+" | $"+std::to_string(irrigation_preview_.validation.total_cost);
        }
        return;
    }
    if(ramp_start_) {
        if(!hovered_) {
            const bool clear_preview=ramp_topology_.has_preview();
            ramp_preview_={};source_cell_ramp_preview_={};
                    if(clear_preview)refresh_ramp_visual_topology();
            return;
        }
        const bool stale=force_road_plan || planned_start_!=ramp_start_ || planned_end_!=hovered_ ||
            planned_road_revision_!=world_->road_revision() || planned_command_sequence_!=world_->command_sequence() ||
            planned_treasury_!=world_->treasury();
        if(stale) {
            if(world_->source_cell_ramps_supported()) {
                source_cell_ramp_preview_=world_->validate_source_cell_ramp(*ramp_start_,*hovered_);
            } else ramp_preview_=world_->validate_ramp(*ramp_start_,*hovered_);
            refresh_ramp_visual_topology();
            planned_start_=ramp_start_;planned_end_=hovered_;planned_road_revision_=world_->road_revision();
            planned_command_sequence_=world_->command_sequence();planned_treasury_=world_->treasury();
            last_message_=(world_->source_cell_ramps_supported()?source_cell_ramp_preview_.reason:ramp_preview_.reason)+" | height "+std::to_string(world_->transport_height(*ramp_start_))+" -> "+
                std::to_string(world_->transport_height(*hovered_))+" | delta "+
                std::to_string(int(world_->transport_height(*hovered_))-int(world_->transport_height(*ramp_start_)))+" | $40";
        }return;
    }
    if(bridge_start_) {
        if(!hovered_) {bridge_preview_={};return;}
        const bool stale=force_road_plan || planned_start_!=bridge_start_ || planned_end_!=hovered_ ||
            planned_road_revision_!=world_->road_revision() || planned_command_sequence_!=world_->command_sequence() ||
            planned_treasury_!=world_->treasury();
        if(stale) {
            bridge_preview_=world_->validate_bridge(*bridge_start_,*hovered_);
            planned_start_=bridge_start_;planned_end_=hovered_;planned_road_revision_=world_->road_revision();
            planned_command_sequence_=world_->command_sequence();planned_treasury_=world_->treasury();
            last_message_=bridge_preview_.reason;
            if(bridge_preview_.geometry_valid)last_message_+=" | cost $"+std::to_string(bridge_preview_.span.paid_cost);
        }
        return;
    }
    if (simulation::desirability_profile(rules_) && tool_==7 && hovered_) {
        if (desirability_preview_cell_!=hovered_ ||
            desirability_preview_revision_!=world_->road_revision()) {
            predicted_desirability_=world_->household_desirability_at(*hovered_);
            desirability_preview_cell_=hovered_;
            desirability_preview_revision_=world_->road_revision();
            ++desirability_preview_build_count_;
        }
    } else {
        predicted_desirability_.reset(); desirability_preview_cell_.reset();
    }
    if (!original_influence_fixture() && simulation::water_profile(rules_) && (tool_==7 || tool_==12) && hovered_) {
        if (water_preview_cell_!=hovered_ || water_preview_tool_!=tool_ ||
            water_preview_revision_!=world_->road_revision()) {
            predicted_water_.reset(); predicted_well_coverage_.reset();
            if (tool_==7) predicted_water_=world_->household_has_water_at(*hovered_);
            else predicted_well_coverage_=world_->well_coverage_at(*hovered_);
            water_preview_cell_=hovered_; water_preview_tool_=tool_;
            water_preview_revision_=world_->road_revision();
            ++water_preview_build_count_;
        }
    } else {
        predicted_water_.reset(); predicted_well_coverage_.reset(); water_preview_cell_.reset();
    }
    if (!road_start_ || !hovered_) {
        if (road_start_) road_preview_={};
        return;
    }
    const bool stale=force_road_plan || planned_start_!=road_start_ || planned_end_!=hovered_ ||
        planned_road_revision_!=world_->road_revision() ||
        planned_command_sequence_!=world_->command_sequence() ||
        planned_treasury_!=world_->treasury();
    if (!stale) return;
    road_preview_=sandbox_ui::plan_road(*world_,*road_start_,*hovered_);
    ++road_plan_build_count_;
    planned_start_=road_start_; planned_end_=hovered_;
    planned_road_revision_=world_->road_revision();
    planned_command_sequence_=world_->command_sequence();
    planned_treasury_=world_->treasury();
}
void SandboxView::handle_event(const SDL_Event& event,bool& running) {
    if (event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
        if (pending_demolition_) (void)resolve_demolition(false);
        cancel_gesture(); if (managed_) menu_requested_=true; else running=false; return;
    }
    // Window boundaries must disarm presses before any modal's early return.
    // Rendering also refreshes layout, but a queued release may precede it.
    if (event.type==SDL_EVENT_WINDOW_FOCUS_LOST || event.type==SDL_EVENT_WINDOW_MINIMIZED ||
        event.type==SDL_EVENT_WINDOW_HIDDEN) {
        input_focused_=false;
        cancel_gesture(); budget_button_pressed_.reset(); demolition_button_pressed_.reset();
        if (pending_demolition_) (void)resolve_demolition(false);
        pointer_.reset(); refresh_hover(); visual_frame_valid_=false; return;
    }
    if (event.type==SDL_EVENT_WINDOW_FOCUS_GAINED) { input_focused_=true; return; }
    if (event.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || event.type==SDL_EVENT_WINDOW_RESIZED ||
        event.type==SDL_EVENT_WINDOW_DISPLAY_CHANGED || event.type==SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED ||
        event.type==SDL_EVENT_WINDOW_RESTORED) {
        cancel_gesture(); budget_button_pressed_.reset(); demolition_button_pressed_.reset();
        if (pending_demolition_) (void)resolve_demolition(false);
        visual_frame_valid_=false;
        resize_camera();
        if (help_open_ && agriculture_reconfiguration()) prepare_agriculture_help(false);
        return;
    }
    if (pending_demolition_) {
        if (event.type==SDL_EVENT_KEY_DOWN && !event.key.repeat) {
            if (event.key.key==SDLK_ESCAPE) { (void)resolve_demolition(false); return; }
            if (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER) {
                (void)resolve_demolition(true); return;
            }
        }
        if (event.type==SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button==SDL_BUTTON_LEFT) {
            demolition_button_pressed_.reset();
            const auto point=render_point(event.button.x,event.button.y);
            if (point && budget_build_rect().contains(point->x,point->y)) demolition_button_pressed_=true;
            else if (point && budget_cancel_rect().contains(point->x,point->y)) demolition_button_pressed_=false;
        } else if (event.type==SDL_EVENT_MOUSE_BUTTON_UP && event.button.button==SDL_BUTTON_LEFT) {
            const auto point=render_point(event.button.x,event.button.y);
            const auto pressed=demolition_button_pressed_;
            demolition_button_pressed_.reset();
            if (point && pressed && ((*pressed && budget_build_rect().contains(point->x,point->y)) ||
                (!*pressed && budget_cancel_rect().contains(point->x,point->y))))
                (void)resolve_demolition(*pressed);
        }
        return;
    }
    if (budget_warning_) {
        if (event.type==SDL_EVENT_KEY_DOWN && !event.key.repeat) {
            if (event.key.key==SDLK_ESCAPE || event.key.key==SDLK_N ||
                event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER) {
                (void)resolve_budget_warning(false); return;
            }
            if (event.key.key==SDLK_Y) {
                (void)resolve_budget_warning(true); return;
            }
        }
        if (event.type==SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button==SDL_BUTTON_LEFT) {
            budget_button_pressed_.reset();
            const auto point=render_point(event.button.x,event.button.y);
            if (point && budget_build_rect().contains(point->x,point->y))
                budget_button_pressed_=true;
            else if (point && budget_cancel_rect().contains(point->x,point->y))
                budget_button_pressed_=false;
            return;
        }
        if (event.type==SDL_EVENT_MOUSE_BUTTON_UP && event.button.button==SDL_BUTTON_LEFT) {
            const auto point=render_point(event.button.x,event.button.y);
            const auto pressed=budget_button_pressed_;
            budget_button_pressed_.reset();
            if (point && pressed && *pressed && budget_build_rect().contains(point->x,point->y))
                (void)resolve_budget_warning(true);
            else if (point && pressed && !*pressed && budget_cancel_rect().contains(point->x,point->y))
                (void)resolve_budget_warning(false);
            return;
        }
        return;
    }
    if (event.type==SDL_EVENT_KEY_DOWN && !event.key.repeat) {
        if (playable_hunting() && !help_open_ && !walker_diagnostic_open_ && event.key.key==SDLK_H && (event.key.mod&SDL_KMOD_SHIFT)) {
            perform_action(sandbox_ui::Action::OriginalHuntersTent);return;
        }
        if (event.key.key==SDLK_H || event.key.key==SDLK_QUESTION) {
            perform_action(sandbox_ui::Action::ToggleHelp);
            return;
        }
        if (event.key.key==SDLK_ESCAPE) {
            if (help_open_) { perform_action(sandbox_ui::Action::ToggleHelp); return; }
            if (map_pressed_ || road_start_ || irrigation_start_ || bridge_start_ || ramp_start_ || pressed_button_ || ui_pressed_ || menu_pressed_)
                cancel_gesture();
            else if (managed_) menu_requested_=true;
            else running=false;
            return;
        }
        if (help_open_) {
            if (agriculture_reconfiguration() && (event.key.key==SDLK_PAGEUP || event.key.key==SDLK_PAGEDOWN))
                perform_action(event.key.key==SDLK_PAGEUP ? sandbox_ui::Action::HelpPrevious:sandbox_ui::Action::HelpNext);
            return;
        }
        if (advanced_food_logistics() && !walker_diagnostic_open_) {
            if((event.key.mod&SDL_KMOD_CTRL)&&event.key.key==SDLK_BACKSPACE) {clear_placement_parent();return;}
            if ((event.key.mod&SDL_KMOD_SHIFT) && event.key.key==SDLK_L) {
                perform_action((event.key.mod&SDL_KMOD_CTRL) ? sandbox_ui::Action::PreviousFoodRoute:sandbox_ui::Action::CycleFoodRoute);return;
            }
            if ((event.key.mod&SDL_KMOD_CTRL) && event.key.key==SDLK_K) {select_supplement_building(simulation::Object::OriginalFoodShop66);return;}
        }
        if (salt_spices_meals() && !walker_diagnostic_open_ && (event.key.mod&SDL_KMOD_CTRL)) {
            if(advanced_food_logistics()&&event.key.key==SDLK_O) {select_supplement_building(simulation::Object::OriginalFoodFarm);return;}
            if(advanced_food_logistics()&&event.key.key==SDLK_N) {select_supplement_building(simulation::Object::OriginalHempFarm);return;}
            if (event.key.key==SDLK_M) {select_supplement_building(simulation::Object::OriginalMill53);return;}
            if (event.key.key==SDLK_W) {select_supplement_building(simulation::Object::Warehouse);return;}
            if (event.key.key==SDLK_J) {select_supplement_building(simulation::Object::OriginalSaltMine37);return;}
        }
        if (salt_spices_meals() && !walker_diagnostic_open_ && (event.key.mod&SDL_KMOD_SHIFT)) {
            if (event.key.key==SDLK_J) {perform_action(sandbox_ui::Action::OriginalSaltMine);return;}
            if (event.key.key==SDLK_B) {perform_action(sandbox_ui::Action::ConfigureSupplementImport);return;}
            if (event.key.key==SDLK_I) {perform_action(sandbox_ui::Action::ImportSpices);return;}
        }
        if (food_processing() && !walker_diagnostic_open_ && (event.key.mod&SDL_KMOD_SHIFT)) {
            if (event.key.key==SDLK_M) {perform_action(sandbox_ui::Action::OriginalMill);return;}
            if (event.key.key==SDLK_K) {perform_action(sandbox_ui::Action::OriginalFoodShop);return;}
            if (event.key.key==SDLK_G) {perform_action(sandbox_ui::Action::CycleMillRecipe);return;}
        }
        if (original_production_fixture() && input_focused_ && !walker_diagnostic_open_) {
            if (event.key.key==SDLK_F10) { cycle_original_house_overlay();return; }
            if (original_house_inspector_active() &&
                (event.key.key==SDLK_PAGEUP || event.key.key==SDLK_PAGEDOWN)) {
                const auto offset=event.key.key==SDLK_PAGEDOWN ? 1U:3U;
                select_original_house_section(static_cast<OriginalHouseSection>(
                    (static_cast<unsigned>(original_house_section_)+offset)%4U));
                return;
            }
        }
        if (playable_fishing() && !walker_diagnostic_open_ &&
            (((event.key.mod&SDL_KMOD_SHIFT) && event.key.key==SDLK_F) || (event.key.key==SDLK_R && tool_==49))) {
            perform_action(event.key.key==SDLK_R ? sandbox_ui::Action::RotateFishingQuay:sandbox_ui::Action::OriginalFishingQuay);return;
        }
        if (original_irrigation() && !walker_diagnostic_open_) {
            std::optional<sandbox_ui::Action> irrigation_action;
            if (event.key.mod&SDL_KMOD_SHIFT) {
                if (event.key.key==SDLK_D) irrigation_action=sandbox_ui::Action::IrrigationDitch;
                else if (event.key.key==SDLK_P) irrigation_action=sandbox_ui::Action::IrrigationPump;
                else if (event.key.key==SDLK_X) irrigation_action=sandbox_ui::Action::RemoveIrrigationDitch;
                else if (event.key.key==SDLK_V) irrigation_action=sandbox_ui::Action::IrrigationOverlay;
            } else if (event.key.key==SDLK_R && tool_==47) irrigation_action=sandbox_ui::Action::RotateIrrigationPump;
            if (irrigation_action) {perform_action(*irrigation_action);return;}
        }
        if (event.key.key==SDLK_T && simulation::market_profile(rules_)) {
            perform_action(sandbox_ui::Action::ToggleIncome); return;
        }
        if (world_->authored_land_trade_enabled() && land_trade_selected() && !walker_diagnostic_open_ &&
            (event.key.key==SDLK_G || event.key.key==SDLK_I || event.key.key==SDLK_E)) {
            perform_land_trade_action(event.key.key==SDLK_G ? LandTradeAction::Bind:
                event.key.key==SDLK_I ? LandTradeAction::Import:LandTradeAction::Export);
            return;
        }
        if (event.key.key>=SDLK_1 && event.key.key<=
            (simulation::service_profile(rules_) ? SDLK_9 :
             rules_==simulation::RulesProfile::CityV7 ? SDLK_8 :
             simulation::household_profile(rules_) ? SDLK_7 :
             rules_==simulation::RulesProfile::ProductionV2 ? SDLK_6 : SDLK_4))
            set_tool(static_cast<int>(event.key.key-SDLK_1)+1);
        else if (event.key.key==SDLK_0 && simulation::market_profile(rules_))
            set_tool(0);
        else if (original_agriculture() && (event.key.mod&SDL_KMOD_SHIFT) && event.key.key==SDLK_R) set_tool(43);
        else if (original_agriculture() && (event.key.mod&SDL_KMOD_SHIFT) && event.key.key==SDLK_C) set_tool(44);
        else if (original_agriculture() && (event.key.mod&SDL_KMOD_SHIFT) && event.key.key==SDLK_S) set_tool(45);
        else if (event.key.key==SDLK_F && simulation::fire_profile(rules_)) set_tool(11);
        else if (event.key.key==SDLK_J && simulation::health_profile(rules_)) set_tool(13);
        else if (event.key.key==SDLK_N && original_production_fixture()) set_tool(16);
        else if (event.key.key==SDLK_M && original_production_fixture()) set_tool(17);
        else if (event.key.key==SDLK_O && original_production_fixture()) set_tool(18);
        else if (event.key.key==SDLK_W && original_production_fixture()) set_tool(19);
        else if (event.key.key==SDLK_L && original_production_fixture()) set_tool(20);
        else if (event.key.key==SDLK_Q && original_production_fixture() && !walker_diagnostic_open_) set_tool(22);
        else if (event.key.key==SDLK_Y && original_production_fixture() && !walker_diagnostic_open_) set_tool(21);
        else if (event.key.key==SDLK_U && original_production_fixture() && !walker_diagnostic_open_) set_tool(23);
        else if (event.key.key==SDLK_K && original_production_fixture() && !walker_diagnostic_open_) set_tool(24);
        else if (event.key.key==SDLK_V && original_production_fixture() && !walker_diagnostic_open_) set_tool(25);
        else if (event.key.key==SDLK_G && original_music_venues() && !walker_diagnostic_open_) set_tool(42);
        else if (event.key.key==SDLK_E && original_production_fixture() && !walker_diagnostic_open_) set_tool(26);
        else if (event.key.key==SDLK_C && original_production_fixture() && !walker_diagnostic_open_) set_tool(27);
        else if (event.key.key==SDLK_A && original_production_fixture() && !walker_diagnostic_open_) set_tool(28);

        else if(event.key.key==SDLK_P && world_->ramps_supported() && !walker_diagnostic_open_)set_tool(15);
        else if(event.key.key==SDLK_B && world_->bridges_supported() && !walker_diagnostic_open_)set_tool(14);
        else if (event.key.key==SDLK_K && simulation::health_profile(rules_))
            perform_action(sandbox_ui::Action::Health);
        else if (event.key.key==SDLK_V && simulation::service_profile(rules_) && !walker_diagnostic_open_)
            perform_action(sandbox_ui::Action::ServiceOverlay);
        else if (event.key.key==SDLK_I && simulation::water_profile(rules_)) set_tool(12);
        else if (event.key.key==SDLK_U && simulation::water_profile(rules_))
            perform_action(sandbox_ui::Action::Water);
        else if (event.key.key==SDLK_D && simulation::desirability_profile(rules_))
            perform_action(sandbox_ui::Action::Desirability);
        else if (event.key.key==SDLK_SPACE) perform_action(sandbox_ui::Action::Pause);
        else if (event.key.key==SDLK_PERIOD) perform_action(sandbox_ui::Action::Step);
        else if (event.key.key==SDLK_PLUS || event.key.key==SDLK_EQUALS || event.key.key==SDLK_KP_PLUS)
            perform_action(clock_.speed()==1 ? sandbox_ui::Action::Speed2 : sandbox_ui::Action::Speed4);
        else if (event.key.key==SDLK_MINUS || event.key.key==SDLK_KP_MINUS)
            perform_action(clock_.speed()==4 ? sandbox_ui::Action::Speed2 : sandbox_ui::Action::Speed1);
        else if (event.key.key==SDLK_R) perform_action(sandbox_ui::Action::Reset);
        else if (event.key.key==SDLK_F5) perform_action(sandbox_ui::Action::Save);
        else if (event.key.key==SDLK_F9) perform_action(sandbox_ui::Action::Load);
        else if (event.key.key==SDLK_Z) {
            if(pressed_agriculture_placement_)cancel_gesture();
            const double target=camera_.zoom<1.5 ? 2.0:camera_.zoom<3.0 ? 4.0:1.0;
            camera_.zoom_at({static_cast<double>(layout_.map.x+layout_.map.w/2),
                             static_cast<double>(layout_.map.y+layout_.map.h/2)},
                            target/camera_.zoom);
            refresh_hover();
        }
        else if (event.key.key==SDLK_TAB) perform_action(sandbox_ui::Action::TogglePanel);
        else if (event.key.key==SDLK_F1) {
            if(advanced_food_logistics()) {cancel_gesture();panel_scroll_=inspector_hint_scroll_=0;}
            debug_open_=!debug_open_;
            visual_hits_.clear(); visual_frame_valid_=false;
            background_.set_debug_diagnostics(debug_open_);
            last_message_=debug_open_ ? "Debug diagnostics ON":"Debug diagnostics OFF";
        }
        else if (event.key.key==SDLK_G && debug_open_ && input_focused_) {
            cancel_gesture();
            request_road_connectivity_diagnosis();
        }
        else if (event.key.key==SDLK_F2 && walker_profile_) {
            walker_visuals_enabled_=!walker_visuals_enabled_;
            visual_hits_.clear(); visual_frame_valid_=false;
            last_message_=walker_visuals_enabled_ ? "Walker visuals ON" : "Walker visuals OFF";
        }
        else if (event.key.key==SDLK_F3 && walker_profile_) {
            walker_diagnostic_open_=!walker_diagnostic_open_;
            visual_hits_.clear();visual_frame_valid_=false;
            last_message_=walker_diagnostic_open_ ? "Walker clip inspection ON":"Walker clip inspection OFF";
        }
        else if (event.key.key==SDLK_F4) {
            if (building_profile_) {
                building_enabled_=!building_enabled_;
                visual_hits_.clear(); visual_frame_valid_=false;
                last_message_=building_enabled_ ? "Building visuals ON":"Building visuals OFF";
            } else last_message_="No building visuals loaded";
        }
        else if (event.key.key==SDLK_F6) {
            if (road_profile_) {
                road_enabled_=!road_enabled_;
                visual_hits_.clear(); visual_frame_valid_=false;
                last_message_=road_enabled_ ? "Road visuals ON":"Road visuals OFF";
            } else last_message_="No road visuals loaded";
        }
        else if (event.key.key==SDLK_F8 && debug_open_) {
            const auto mode=static_cast<LandscapeDebugMode>((static_cast<int>(background_.landscape_mode())+1)%8);
            background_.set_landscape_mode(mode);
            visual_hits_.clear(); visual_frame_valid_=false;
            last_message_=landscape_debug_mode_name(background_.landscape_mode());
            refresh_hover();
        }
        else if (event.key.key==SDLK_F7) {
            unified_depth_=!unified_depth_;
            visual_hits_.clear(); visual_frame_valid_=false;
            last_message_=unified_depth_ ?
                (background_.landscape_mode()==LandscapeDebugMode::Snapshot ?
                    "Depth painter: unified snapshot":"Depth painter: ground roads + spatial"):
                "Depth painter: legacy";
        }
        else if (walker_diagnostic_open_ && walker_profile_) {
            if (event.key.key==SDLK_V) {
                walker_diagnostic_role_=(walker_diagnostic_role_+1)%assets::walker_visual_role_count;
                walker_diagnostic_step_=0;
            } else if (event.key.key==SDLK_Q || event.key.key==SDLK_BACKSLASH) {
                walker_diagnostic_direction_=(walker_diagnostic_direction_+1)%4;
                walker_diagnostic_step_=0;
            } else if (event.key.key==SDLK_E || event.key.key==SDLK_RIGHTBRACKET)
                ++walker_diagnostic_step_;
            else if (event.key.key==SDLK_C || event.key.key==SDLK_LEFTBRACKET) {
                const auto& role=walker_profile_->roles[walker_diagnostic_role_];
                if (role) {
                    const auto& clip=role->clips[walker_diagnostic_direction_];
                    if (!clip.empty())
                        walker_diagnostic_step_=(walker_diagnostic_step_+clip.size()-1)%clip.size();
                }
            } else if (event.key.key==SDLK_X) walker_diagnostic_zoom4_=!walker_diagnostic_zoom4_;
            else if (event.key.key==SDLK_B) walker_diagnostic_light_=!walker_diagnostic_light_;
        }
    }
    if (help_open_) {
        if (event.type==SDL_EVENT_MOUSE_WHEEL && agriculture_reconfiguration()) {
            cancel_gesture();
            const auto point=render_point(event.wheel.mouse_x,event.wheel.mouse_y);
            if (std::isfinite(event.wheel.y) && event.wheel.y!=0 && point &&
                agriculture_help_.panel().contains(point->x,point->y))
                perform_action(event.wheel.y>0 ? sandbox_ui::Action::HelpPrevious:sandbox_ui::Action::HelpNext);
        } else if (event.type==SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button==SDL_BUTTON_LEFT) {
            pressed_button_.reset();
            const auto point=render_point(event.button.x,event.button.y);
            if (point) pressed_button_=help_action_at(*point);
        } else if (event.type==SDL_EVENT_MOUSE_BUTTON_UP && event.button.button==SDL_BUTTON_LEFT) {
            const auto point=render_point(event.button.x,event.button.y);
            const auto action=pressed_button_;
            const bool matching=action && point && help_action_at(*point)==action;
            cancel_gesture();
            if (matching) perform_action(*action);
        }
        return;
    }
    if (event.type==SDL_EVENT_MOUSE_WHEEL) {
        if (!std::isfinite(event.wheel.y)) return;
        if(pressed_agriculture_placement_)cancel_gesture();
        const auto point=render_point(event.wheel.mouse_x,event.wheel.mouse_y);
        if (point) {
            pointer_=point;
            if(advanced_food_logistics()&&layout_.tool_context.contains(point->x,point->y)) {
                const auto rows=tool_context_lines();
                const int limit=rows.size()>3?static_cast<int>(rows.size()-3):0;
                tool_context_scroll_=std::clamp(tool_context_scroll_+(event.wheel.y>0?-1:1),0,limit);
                cancel_gesture();return;
            }
            if (layout_.panel.contains(point->x,point->y)) {
                if (original_house_inspector_active()) {
                    cancel_gesture();
                    if (input_focused_ && !walker_diagnostic_open_) {
                        const auto footer=inspector_layout();
                        if (original_safe_demolition() && footer.hints.contains(point->x,point->y)) {
                            const double next=footer.hint_scroll-std::trunc(double(event.wheel.y))*24*layout_.scale;
                            inspector_hint_scroll_=static_cast<int>(std::clamp(next,0.0,double(footer.hint_scroll_limit)));
                        } else if (!original_safe_demolition() || original_house_content_rect().contains(point->x,point->y)) {
                            const double next=original_house_scroll_-std::trunc(double(event.wheel.y))*24*layout_.scale;
                            original_house_scroll_=static_cast<int>(std::clamp(next,0.0,double(original_house_scroll_limit())));
                        }
                    }
                    refresh_hover();
                    return;
                }
                // A scroll is a layout boundary for an armed inspector press.
                cancel_gesture();
                if (income_open_) {
                    const int total=56*layout_.scale+static_cast<int>(income_lines().size())*18*layout_.scale;
                    const int limit=std::max(0,total-layout_.panel.h);
                    const double next=income_scroll_-std::trunc(double(event.wheel.y))*24*layout_.scale;
                    income_scroll_=static_cast<int>(std::clamp(next,0.0,double(limit)));
                } else {
                    const auto panel=inspector_layout();
                    const bool hints=panel.hints.h>0 && point->y>=panel.hints.y && point->y<panel.hints.y+panel.hints.h;
                    if (hints || (point->y>=panel.content.y && point->y<panel.content.y+panel.content.h)) {
                        auto& scroll=hints ? inspector_hint_scroll_:panel_scroll_;
                        const int current=hints ? panel.hint_scroll:panel.scroll;
                        const int limit=hints ? panel.hint_scroll_limit:panel.scroll_limit;
                        // Rule30's complete inherited toolbar can leave a one-row
                        // inspector at minimum size. Step by its actual text row
                        // so ordinary wheel input cannot skip an entire field row.
                        const int stride=multi_field_agriculture() && !hints ? 17:24;
                        const double next=current-std::trunc(double(event.wheel.y))*stride*layout_.scale;
                        scroll=static_cast<int>(std::clamp(next,0.0,double(limit)));
                    }
                }
            }
            else if (layout_.map.contains(point->x,point->y) && !road_start_ && !bridge_start_ && !ramp_start_)
                camera_.zoom_at(*point,std::pow(1.15,event.wheel.y));
            refresh_hover();
        }
    }
    if (event.type==SDL_EVENT_MOUSE_MOTION) {
        pointer_=render_point(event.motion.x,event.motion.y);
        {
            performance::ScopedTimer timer(performance::Timing::HoverPicking);
            hovered_=pointer_ ? pick(*pointer_) : std::nullopt;
        }
        hover_dirty_=true;
    }
    if (event.type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (event.button.button==SDL_BUTTON_RIGHT) {
            cancel_gesture(); return;
        }
        if (event.button.button!=SDL_BUTTON_LEFT) return;
        pointer_=render_point(event.button.x,event.button.y);
        if (managed_ && pointer_ && menu_button_rect().contains(pointer_->x,pointer_->y)) { menu_pressed_=true; return; }
        refresh_hover();
        // An invalid new press cannot leave an older map/UI press armed for
        // a later valid release. Coordinates stay unmodified and rejected.
        if (!pointer_) { cancel_gesture();return; }
        if(placement_parent_cycle_rect().contains(pointer_->x,pointer_->y)) {
            pressed_placement_parent_action_=PlacementParentAction::Cycle;ui_pressed_=true;return;
        }
        if(placement_parent_clear_rect().contains(pointer_->x,pointer_->y)) {
            pressed_placement_parent_action_=PlacementParentAction::Clear;ui_pressed_=true;return;
        }
        if(const auto action=land_trade_action_at(pointer_->x,pointer_->y)) {
            pressed_land_trade_action_=action;ui_pressed_=true;return;
        }
        for(const auto& control:demolition_focus_controls())if(control.rect.contains(pointer_->x,pointer_->y)) {
            pressed_demolition_focus_=control;ui_pressed_=true;return;
        }
        for(const auto& control:fire_focus_controls())if(control.rect.contains(pointer_->x,pointer_->y)) {
            pressed_fire_focus_=control;ui_pressed_=true;return;
        }
        if (!income_open_ && layout_.panel_open && !land_trade_selected() && world_->demolition_supported() && selected_building() &&
            (!original_house_inspector_active() || (input_focused_ && !walker_diagnostic_open_)) &&
            demolition_button_rect().contains(pointer_->x,pointer_->y)) {
            pressed_demolition_=true; ui_pressed_=true; return;
        }
        if (original_house_inspector_active() && layout_.panel.contains(pointer_->x,pointer_->y)) {
            original_house_panel_pressed_=true;ui_pressed_=true;
            if (input_focused_ && !walker_diagnostic_open_) {
                for (unsigned index=0;index<4;++index) {
                    const auto section=static_cast<OriginalHouseSection>(index);
                    if (original_house_section_rect(section).contains(pointer_->x,pointer_->y))
                        pressed_original_house_section_=section;
                }
                pressed_original_house_overlay_=original_house_overlay_rect().contains(pointer_->x,pointer_->y);
            }
            return;
        }
        if (const auto action=operation_action_at(pointer_->x,pointer_->y)) {
            pressed_operation_action_=action; ui_pressed_=true; return;
        }
        if (const auto button=layout_.button_at(pointer_->x,pointer_->y)) {
            pressed_button_=button; return;
        }
        if (layout_.ui_at(pointer_->x,pointer_->y)) {
            ui_pressed_=true;
            if (!income_open_ && layout_.panel.contains(pointer_->x,pointer_->y)) {
                if(const auto action=production_action_at(pointer_->x,pointer_->y)) {pressed_production_action_=action;pressed_production_owner_=selected_building();return;}
                if(const auto field=field_link_at(pointer_->x,pointer_->y)) {pressed_field_link_=field;return;}
                if (const auto index=inspector_layout().list_row_at(pointer_->x,pointer_->y)) {
                    const auto entries=placed_buildings();
                    if (*index<entries.size()) pressed_building_=entries[*index];
                }
            }
            return;
        }
        const auto cell=pick(*pointer_);
        const bool landscape_hit=debug_open_ &&
            tool_==(simulation::production_profile(rules_) ? 5:4) &&
            background_.hit_test(*pointer_,camera_).has_value();
        if (!cell && !landscape_hit && !(debug_open_ &&
            tool_==(simulation::production_profile(rules_) ? 5:4))) return;
        map_pressed_=true;
        if(const auto* placement=agriculture_placement_inspection();placement&&cell)
            pressed_agriculture_placement_=PressedAgriculturePlacement{*cell,tool_,placement->chosen_parent};
        else if(const auto* shore=shore_placement_inspection();shore&&cell)
            pressed_agriculture_placement_=PressedAgriculturePlacement{*cell,tool_,{},shore->orientation};
        else if(const auto* processing=processing_placement_inspection();processing&&cell)
            pressed_agriculture_placement_=PressedAgriculturePlacement{*cell,tool_,processing->chosen_parent};
        if(tool_==15 && cell) {ramp_start_=cell;refresh_hover(true);}
        if(tool_==14 && cell) {bridge_start_=cell;refresh_hover(true);}
        if (tool_==46 && cell) {irrigation_start_=cell;refresh_hover(true);}
        if (tool_==1) {
            road_start_=cell;
            road_preview_=sandbox_ui::plan_road(*world_,*cell,*cell);
            ++road_plan_build_count_;
            planned_start_=cell; planned_end_=cell;
            planned_road_revision_=world_->road_revision();
            planned_command_sequence_=world_->command_sequence();
            planned_treasury_=world_->treasury();
        }
    }
    if (event.type==SDL_EVENT_MOUSE_BUTTON_UP && event.button.button==SDL_BUTTON_LEFT) {
        pointer_=render_point(event.button.x,event.button.y);
        if (menu_pressed_) {
            const bool hit=pointer_ && menu_button_rect().contains(pointer_->x,pointer_->y);
            cancel_gesture(); if (hit) menu_requested_=true; return;
        }
        refresh_hover(true);
        if (pressed_button_) {
            const auto action=*pressed_button_;
            const bool matching=pointer_ && layout_.button_at(pointer_->x,pointer_->y)==action;
            cancel_gesture();
            if (matching) perform_action(action);
            return;
        }
        if (ui_pressed_) {
            if(pressed_fire_focus_) {
                const auto pressed=*pressed_fire_focus_;std::optional<FireFocusControl> matching;
                if(pointer_)for(const auto& current:fire_focus_controls())if(current.rect.contains(pointer_->x,pointer_->y)&&current.same_target(pressed))matching=current;
                cancel_gesture();if(matching)focus_fire_control(*matching);return;
            }
            if(pressed_demolition_focus_) {
                const auto pressed=*pressed_demolition_focus_;std::optional<DemolitionFocusControl> matching;
                if(pointer_)for(const auto& current:demolition_focus_controls())if(current.rect.contains(pointer_->x,pointer_->y)&&
                    current.same_actor(pressed))matching=current;
                cancel_gesture();if(matching)focus_demolition_obligation(*matching);return;
            }
            if(pressed_production_action_) {
                const auto action=*pressed_production_action_;const auto owner=pressed_production_owner_;
                const auto current=pointer_?production_action_at(pointer_->x,pointer_->y):std::nullopt;
                const bool match=current&&owner==selected_building()&&current->action==action.action&&current->target==action.target;
                cancel_gesture();if(match)perform_production_action(*current);return;
            }
            if(pressed_placement_parent_action_) {
                const auto action=*pressed_placement_parent_action_;
                const auto rect=action==PlacementParentAction::Cycle?placement_parent_cycle_rect():placement_parent_clear_rect();
                const bool match=pointer_&&rect.contains(pointer_->x,pointer_->y);
                cancel_gesture();if(match) {if(action==PlacementParentAction::Cycle)cycle_placement_parent();else clear_placement_parent();}return;
            }
            if(pressed_field_link_) {
                const auto field=*pressed_field_link_;const bool match=pointer_&&field_link_at(pointer_->x,pointer_->y)==field;
                cancel_gesture();if(match)select_inspected_field(field);return;
            }
            if (original_house_panel_pressed_) {
                const auto section=pressed_original_house_section_;
                const bool matching_section=section && input_focused_ && !walker_diagnostic_open_ && pointer_ &&
                    original_house_section_rect(*section).contains(pointer_->x,pointer_->y);
                const bool matching_overlay=pressed_original_house_overlay_ && input_focused_ &&
                    !walker_diagnostic_open_ && pointer_ && original_house_overlay_rect().contains(pointer_->x,pointer_->y);
                cancel_gesture();
                if (matching_section) select_original_house_section(*section);
                else if (matching_overlay) cycle_original_house_overlay();
                return;
            }
            if(pressed_land_trade_action_) {
                const auto action=*pressed_land_trade_action_;
                const bool matching=pointer_ && land_trade_action_at(pointer_->x,pointer_->y)==action;
                cancel_gesture();if(matching)perform_land_trade_action(action);return;
            }
            if (pressed_demolition_) {
                const bool matching=pointer_ && demolition_button_rect().contains(pointer_->x,pointer_->y);
                cancel_gesture();
                if (matching) request_demolition();
                return;
            }
            if (pressed_operation_action_) {
                const auto action=*pressed_operation_action_;
                const bool matching=pointer_ && operation_action_at(pointer_->x,pointer_->y)==action;
                cancel_gesture();
                if (matching) perform_operation_action(action);
                return;
            }
            if (pressed_building_ && pointer_ && layout_.panel.contains(pointer_->x,pointer_->y)) {
                const auto index=inspector_layout().list_row_at(pointer_->x,pointer_->y);
                const auto entries=placed_buildings();
                if (index && *index<entries.size() && entries[*index]==*pressed_building_) {
                    clear_visual_selection(); selected_=world_->building(*pressed_building_).cell; income_open_=false;
                    bind_placement_parent_from_selection();
                    panel_scroll_=0;
                    inspector_hint_scroll_=0;
                    original_house_scroll_=0;
                }
            }
            cancel_gesture(); return;
        }
        if (!map_pressed_) return;
        if(!pointer_ || !layout_.map.contains(pointer_->x,pointer_->y)) {cancel_gesture();return;}
        auto cell=pointer_ ? pick(*pointer_) : std::nullopt;
        const bool selecting=tool_==(simulation::production_profile(rules_) ? 5:4);
        if (selecting && pointer_ && layout_.map.contains(pointer_->x,pointer_->y)) income_open_=false;
        bool boat_pixel=false;
        if (selecting && playable_fishing() && pointer_ && visual_frame_valid_) {
            const auto point=visual_hit_camera_.screen_to_world(*pointer_);
            boat_pixel=std::any_of(visual_hits_.begin(),visual_hits_.end(),[&](const auto& hit) {
                return ((agriculture_reconfiguration() && (hit.agriculture_mesh || hit.image || hit.mesh!=simulation::Object::Empty)) ||
                    hit.boat || hit.hunter || hit.animal || hit.mesh==simulation::Object::OriginalHuntersTent ||
                    (food_processing() && hit.walker && processing_food_courier(world_->courier(*hit.walker).role)) ||
                    (agriculture_reconfiguration() && hit.walker && world_->courier(*hit.walker).role==simulation::CourierRole::OriginalPlantationGrower) ||
                    (physical_food_growers() && hit.walker && (world_->courier(*hit.walker).role==simulation::CourierRole::OriginalFoodGrower ||
                        world_->courier(*hit.walker).role==simulation::CourierRole::OriginalSeasonalHempGrower))) && point.x>=hit.origin.x && point.y>=hit.origin.y &&
                    point.x<hit.origin.x+hit.width && point.y<hit.origin.y+hit.height;
            });
        }
        if (selecting && (debug_open_ || boat_pixel) && pointer_ && select_visual(*pointer_)) {
            cancel_gesture(); refresh_hover(); return;
        }
        if(selecting&&advanced_food_logistics()&&cell) {
            // These prepared bodies are selected from visible submitted
            // triangles above, never recovered from an invisible paid tile.
            // This also refuses a ground-only hit before a fresh frame exists.
            // Other ground cells and construction tools retain their own rules.
            const auto owner=world_->building_owner_at(*cell);
            if(owner&&agriculture_building_preview(world_->building(*owner).kind)) {
                clear_visual_selection();selected_.reset();cancel_gesture();
                last_message_="Point at a visible part of the building to select it";
                refresh_hover();return;
            }
        }
        if(cell && ramp_start_ && tool_==15) {
            (void)execute(world_->source_cell_ramps_supported() ? simulation::place_source_cell_ramp(*ramp_start_,*cell):
                simulation::place_ramp(*ramp_start_,*cell));
            clear_visual_selection();selected_=cell;
        } else if(cell && bridge_start_ && tool_==14) {
            (void)execute(simulation::place_bridge(*bridge_start_,*cell));
            clear_visual_selection();selected_=cell;
        } else if (cell && irrigation_start_ && tool_==46) {
            const auto result=world_->execute_irrigation_batch(irrigation_preview_.cells);
            last_message_=result.reason;prepare_irrigation_visuals();
            clear_visual_selection();selected_=cell;
        } else if (cell && road_start_ && tool_==1) {
            const auto plan=road_preview_;
            (void)request_road(plan);
            clear_visual_selection();
            selected_=cell;
        } else if (cell) {
            if (tool_==(simulation::production_profile(rules_) ? 5:4)) {
                if (selected_!=cell) { panel_scroll_=0;inspector_hint_scroll_=0;original_house_scroll_=0; }
                clear_visual_selection();
                selected_=cell;
                bind_placement_parent_from_selection();
            }
            else if(advanced_food_logistics()&&(placement_family(tool_)||tool_==47||tool_==49||tool_==51||tool_==52||tool_==53)) {
                const auto orientation=tool_==47?irrigation_orientation_:tool_==49?fishing_orientation_:std::uint8_t{0};
                if(!pressed_agriculture_placement_||pressed_agriculture_placement_->cell!=*cell||pressed_agriculture_placement_->tool!=tool_||
                    pressed_agriculture_placement_->orientation!=orientation)
                    last_message_="Placement gesture changed; point at the intended cell and click again";
                else if(tool_==47||tool_==49) {
                    // This is a new complete command check, never a reservation
                    // or permission inherited from the earlier green preview.
                    (void)request_execute(placement_command(*cell));
                }
                else if(tool_==51||tool_==52||tool_==53) {
                    const auto command=placement_command(*cell);const auto current=world_->inspect_processing_placement(command);
                    if(current.chosen_parent!=pressed_agriculture_placement_->parent)last_message_="Market choice changed since press; review the new preview and click again";
                    else (void)request_execute(command);
                }
                else {
                    auto command=placement_command(*cell);
                    const auto current=world_->inspect_agriculture_placement(command);
                    if(current.chosen_parent!=pressed_agriculture_placement_->parent)
                        last_message_="Parent choice changed since press; review the new preview and click again";
                    else {
                        if(current.chosen_parent)command.building_id=*current.chosen_parent;
                        (void)request_execute(command);
                    }
                }
            } else (void)request_execute(placement_command(*cell));
        }
        cancel_gesture();
        refresh_hover();
    }
}
void SandboxView::update(double seconds) {
    const bool* keys=SDL_GetKeyboardState(nullptr);
    update(seconds,{keys[SDL_SCANCODE_LEFT],keys[SDL_SCANCODE_RIGHT],
        keys[SDL_SCANCODE_UP],keys[SDL_SCANCODE_DOWN],keys[SDL_SCANCODE_A],
        keys[SDL_SCANCODE_D],keys[SDL_SCANCODE_W],keys[SDL_SCANCODE_S]});
}
void SandboxView::update(double seconds,PanKeyState keys) {
    performance::ScopedTimer timer(performance::Timing::SimulationUpdate);
    if (budget_warning_ || pending_demolition_) return;
    const double movement=400.0*std::clamp(seconds,0.0,0.05);
    if(pressed_agriculture_placement_&&movement>0&&(keys.a||keys.left||keys.d||keys.right||keys.w||keys.up||keys.s||keys.down))cancel_gesture();
    if (input_focused_ && !road_start_ && !irrigation_start_ && !bridge_start_ && !ramp_start_) {
        if (keys.a || keys.left) camera_.offset.x+=movement;
        if ((!simulation::desirability_profile(rules_) && keys.d) || keys.right) camera_.offset.x-=movement;
        if (keys.w || keys.up) camera_.offset.y+=movement;
        if (keys.s || keys.down) camera_.offset.y-=movement;
        hover_dirty_=true;
    }
    if (hover_dirty_ || road_start_ || irrigation_start_ || bridge_start_ || ramp_start_) refresh_hover();
    try { clock_.update(seconds,*world_); }
    catch (const std::overflow_error& error) { if (!pause_for_original_fire_limit(error.what())) throw; }
    prepare_original_field_order();
    clear_hidden_walker_selection();
}
bool SandboxView::pause_for_original_fire_limit(const char* reason) {
    // World performs this particular finite-proof check before any tick mutation.
    // Other failures and all historical exception behavior remain unchanged.
    if (!original_fire_protection() || std::string_view(reason)!=
        "Rule11 bounded fire/tax provenance exhausted before tick") return false;
    clock_.pause_and_reset();last_message_=reason;
    return true;
}
void SandboxView::tick_once() {
    if (!budget_warning_ && !pending_demolition_) {
        try { world_->tick(); }
        catch (const std::overflow_error& error) { if (!pause_for_original_fire_limit(error.what())) throw; }
    }
    prepare_original_field_order();
    clear_hidden_walker_selection();
}
simulation::CommandResult SandboxView::execute(simulation::Command command) {
    std::vector<simulation::Cell> changed{command.cell};
    if(command.type==simulation::CommandType::DemolishBuilding) {
        const auto& buildings=world_->buildings();
        const auto found=std::find_if(buildings.begin(),buildings.end(),[&](const auto& b){return b.id==command.building_id;});
        if(found!=buildings.end())changed=simulation::building_footprint_cells(rules_,world_->rule_version(),found->kind,found->cell);
    }
    const auto result=world_->execute(command);
    if(result.accepted && result.changed) {
        prepare_original_field_order();
        if(command.type==simulation::CommandType::PlaceSourceCellRamp)prepare_source_cell_ramp_visuals();
        if(command.type==simulation::CommandType::PlaceSourceCellRamp || command.type==simulation::CommandType::PlaceRamp || command.type==simulation::CommandType::PlaceRoad ||
           command.type==simulation::CommandType::RemoveRoad)refresh_ramp_visual_topology();
        if(world_->bridges_supported())visual_frame_valid_=false;
        if(command.type!=simulation::CommandType::DemolishBuilding)
            if(const auto owner=world_->building_owner_at(command.cell)) {
                const auto& b=world_->building(*owner);
                changed=simulation::building_footprint_cells(rules_,world_->rule_version(),b.kind,b.cell);
            }
        refresh_original_road_visuals(changed);
    }
    last_message_=result.reason;
    if (command.type==simulation::CommandType::DemolishBuilding) {
        if (result.changed) {
            clear_visual_selection(); selected_.reset(); cancel_gesture(); refresh_hover(true);
            if (original_safe_demolition() || agriculture_reconfiguration()) {
                panel_scroll_=0;inspector_hint_scroll_=0;original_house_scroll_=0;
            }
        }
    } else if (command.type!=simulation::CommandType::SetBuildingOperation &&
        command.type!=simulation::CommandType::SetBuildingWorkforcePriority &&
        command.type!=simulation::CommandType::SetMillRecipe &&
        command.type!=simulation::CommandType::SetWarehouseFoodRoute &&
        command.type!=simulation::CommandType::SetShopMealRoute &&
        command.type!=simulation::CommandType::ConfigureSupplementImport &&
        command.type!=simulation::CommandType::ImportSpices &&
        command.type!=simulation::CommandType::BeginAgricultureDrain &&
        command.type!=simulation::CommandType::ConfigureLandTrade &&
        command.type!=simulation::CommandType::ImportPottery &&
        command.type!=simulation::CommandType::ExportPottery) {
        if (selected_!=command.cell) { panel_scroll_=0;inspector_hint_scroll_=0;original_house_scroll_=0; }
        clear_visual_selection();
        selected_=command.cell;
    }
    return result;
}

simulation::CommandResult SandboxView::request_execute(simulation::Command command) {
    const auto validated=world_->validate(command);
    if (!validated.accepted || !validated.changed) return execute(command);
    std::optional<simulation::StarterBudgetWarning> warning;
    try {
        performance::ScopedTimer timer(performance::Timing::BudgetCheck);
        if (!original_influence_fixture()) warning=simulation::starter_budget_warning(*world_,command);
    } catch (const std::exception& error) {
        // This read-only preflight has not executed a source command. Reject
        // the purchase here; mutation/commit failures stay outside this guard.
        cancel_gesture();
        budget_warning_.reset(); pending_command_.reset(); pending_road_.reset();
        budget_button_pressed_.reset();
        last_message_=std::string("Purchase check failed: ")+error.what();
        return {false,false,last_message_,world_->command_sequence()+1,world_->ticks()};
    }
    if (warning) {
        cancel_gesture();
        budget_warning_=std::move(warning);
        pending_command_=command;
        pending_road_.reset();
        last_message_="Starter budget confirmation required.";
        return {false,false,"Budget confirmation required",world_->command_sequence()+1,
                world_->ticks()};
    }
    return execute(command);
}

bool SandboxView::request_road(const sandbox_ui::RoadPlan& plan) {
    std::optional<simulation::StarterBudgetWarning> warning;
    {
        performance::ScopedTimer timer(performance::Timing::BudgetCheck);
        if (plan.valid && !original_influence_fixture()) warning=simulation::starter_budget_warning_for_road_purchase(
            *world_,plan.total_cost);
    }
    if (warning) {
        cancel_gesture();
        budget_warning_=std::move(warning);
        pending_road_=plan;
        pending_command_.reset();
        last_message_="Starter budget confirmation required.";
        return false;
    }
    std::string reason;
    const bool okay=sandbox_ui::commit_road(*world_,plan,reason);
    if(okay){refresh_original_road_visuals(plan.cells);refresh_ramp_visual_topology();}
    last_message_=reason;
    return okay;
}

bool SandboxView::resolve_budget_warning(bool build_anyway) {
    if (!budget_warning_) return false;
    const auto command=pending_command_;
    const auto road=pending_road_;
    budget_warning_.reset(); pending_command_.reset(); pending_road_.reset();
    budget_button_pressed_.reset();
    if (!build_anyway) {
        last_message_="Purchase cancelled";
        return true;
    }
    if (command) {
        const auto result=execute(*command); // World::execute revalidates against current state.
        return result.accepted;
    }
    if (road) {
        std::string reason;
        const bool okay=sandbox_ui::commit_road(*world_,*road,reason);
        if(okay){refresh_original_road_visuals(road->cells);refresh_ramp_visual_topology();}
        last_message_=reason;
        return okay;
    }
    return false;
}
scene::Point SandboxView::world_for(simulation::Position cell) const {
    const double u=cell.x-static_cast<double>(geometry_.border);
    const double v=cell.y-static_cast<double>(geometry_.border);
    double height=0;
    if (background_.elevated()) {
        const int x=static_cast<int>(std::floor(cell.x)), y=static_cast<int>(std::floor(cell.y));
        const double fx=cell.x-x, fy=cell.y-y;
        const auto h=[&](int px,int py) {
            if (px<0 || py<0) return 0.0;
            if(world_->bridge_at({px,py}))return double(world_->transport_height({px,py}));
            return static_cast<double>(maps::landscape_height(background_.plan(),
                {static_cast<unsigned>(px),static_cast<unsigned>(py)}));
        };
        height=(h(x,y)*(1-fx)+h(x+1,y)*fx)*(1-fy)+(h(x,y+1)*(1-fx)+h(x+1,y+1)*fx)*fy;
    }
    if(background_.elevated()) {
        if(const auto ramp_height=world_->ramp_surface_height(cell))height=*ramp_height;
        if(const auto source_height=world_->source_cell_ramp_surface_height(cell))height=*source_height;
    }
    return {(u-v)*40.0,(u+v)*20.0+20.0-height*maps::landscape_height_step};
}
scene::Point SandboxView::building_visual_ground(simulation::Cell origin,
                                                  simulation::Object kind) const {
    const auto front=simulation::building_front_cell(rules_,world_->rule_version(),kind,origin);
    return world_for({static_cast<double>(front.x),static_cast<double>(front.y)});
}
std::optional<scene::Point> SandboxView::courier_ground_position(simulation::CourierId id) const {
    const auto position=world_->courier_position(id);
    return position ? std::optional(world_for(*position)):std::nullopt;
}
int SandboxView::walker_marker_shift(simulation::Position position,simulation::CourierId id) const {
    if (world_->courier(id).role==simulation::CourierRole::OriginalMusicPerformer ||
        world_->courier(id).role==simulation::CourierRole::OriginalVenueMusic ||
        world_->courier(id).role==simulation::CourierRole::OriginalFoodGrower ||
        world_->courier(id).role==simulation::CourierRole::OriginalSeasonalHempGrower ||
        authored_food_cart(world_->courier(id).role)) return 0;
    const simulation::Cell cell{int(std::floor(position.x)),int(std::floor(position.y))};
    if(world_->bridge_at(cell)||world_->bridge_bank_at(cell)||world_->ramp_surface_height(position)||world_->source_cell_ramp_surface_height(position))return 0;
    const auto value=static_cast<unsigned>(id);
    return value==1?-5:value==2?5:value==3?0:value==4?-10:value==5?10:14;
}
void SandboxView::clear_visual_selection() {
    selected_landscape_=false; selected_walker_.reset();selected_hunting_animal_.reset();
    selected_agriculture_actor_.reset();
    selected_agriculture_lifetime_=0;
}
void SandboxView::clear_hidden_walker_selection() {
    if (selected_agriculture_lifetime_ && !selected_agriculture_actor()) {
        clear_visual_selection();selected_.reset();panel_scroll_=0;inspector_hint_scroll_=0;
    }
    if (selected_hunting_animal_) {
        const auto* state=world_->hunting_state() ? &*world_->hunting_state():nullptr;
        const auto animal=state ? std::find_if(state->animals.begin(),state->animals.end(),
            [&](const auto& row){return row.id==*selected_hunting_animal_;}):std::vector<simulation::HuntingAnimal>::const_iterator{};
        if (!state || animal==state->animals.end()) {
            clear_visual_selection();selected_.reset();panel_scroll_=0;inspector_hint_scroll_=0;
        } else selected_=animal->current;
    }
    if (simulation::production_profile(rules_) && selected_walker_ &&
        !walker_live_visible(world_->courier(*selected_walker_))) {
        clear_visual_selection(); selected_.reset(); panel_scroll_=0;inspector_hint_scroll_=0;original_house_scroll_=0;
    }
}
void SandboxView::record_visual_hit(const DrawInstance& instance) {
    if (instance.irrigation_ditch) return;
    if (instance.placement_preview || instance.object==simulation::Object::Road) return;
    const auto append=[&](VisualHit next) {
        if(next.agriculture_mesh) {
            // Same subpixel boundary policy as the prepared-triangle query.
            const auto pixel=1./camera_.zoom;next.origin.x-=pixel;next.origin.y-=pixel;
            next.width+=2*pixel;next.height+=2*pixel;
        }
        const auto top=camera_.world_to_screen(next.origin);
        if (top.x+next.width*camera_.zoom<=layout_.map.x ||
            top.y+next.height*camera_.zoom<=layout_.map.y ||
            top.x>=layout_.map.x+layout_.map.w || top.y>=layout_.map.y+layout_.map.h) return;
        visual_hits_.push_back(std::move(next));
    };
    VisualHit hit; hit.key=instance.key; hit.cell=instance.cell;
    if(instance.source_cell_ramp) {
        hit.source_cell_ramp=instance.source_cell_ramp->id;hit.ramp_front=instance.ramp_front;
        hit.mesh_ground=source_cell_ramp_ground(*instance.source_cell_ramp);
        hit.origin={hit.mesh_ground.x-64,hit.mesh_ground.y-96};hit.width=128;hit.height=192;
        append(hit);return;
    }
    if(instance.ramp) {
        hit.ramp=instance.ramp->id;hit.ramp_half=instance.ramp_half;hit.ramp_front=instance.ramp_front;
        hit.ramp_adjacency=instance.ramp_adjacency;
        hit.mesh_ground=world_for({double(instance.ramp->endpoint_a.x),double(instance.ramp->endpoint_a.y)});
        hit.origin={hit.mesh_ground.x-64,hit.mesh_ground.y-64};hit.width=192;hit.height=192;
        append(hit);return;
    }
    if(instance.bridge) {
        hit.bridge=instance.bridge->id;
        hit.bridge_front_rail=instance.bridge_front_rail;
        hit.mesh_ground=world_for({double(instance.cell.x),double(instance.cell.y)});
        hit.origin={hit.mesh_ground.x-40,hit.mesh_ground.y-40};hit.width=80;hit.height=80;
        append(hit);return;
    }
    if(agriculture_reconfiguration() && (instance.hunter || instance.animal || instance.boat)) {
        const auto domain=instance.hunter ? AgricultureActorDomain::Hunter:instance.animal ?
            AgricultureActorDomain::Animal:AgricultureActorDomain::Boat;
        const auto id=instance.hunter ? instance.hunter->value:instance.animal ? instance.animal->value:instance.boat->value;
        if(auto mesh=agriculture_actor_mesh_owner(domain,id)) {
            hit.hunter=instance.hunter;hit.animal=instance.animal;hit.boat=instance.boat;
            hit.mesh_ground=world_for(instance.position);hit.agriculture_mesh=std::move(mesh);
            hit.origin={hit.mesh_ground.x+hit.agriculture_mesh->left,hit.mesh_ground.y+hit.agriculture_mesh->top};
            hit.width=hit.agriculture_mesh->width;hit.height=hit.agriculture_mesh->height;append(hit);return;
        }
    }
    if (instance.hunter || instance.animal) {
        hit.hunter=instance.hunter;hit.animal=instance.animal;const auto ground=world_for(instance.position);
        hit.origin={ground.x-8,ground.y-12};hit.width=17;hit.height=20;append(hit);return;
    }
    if (instance.boat) {
        hit.boat=instance.boat;const auto ground=world_for(instance.position);
        hit.origin={ground.x-16,ground.y-18};hit.width=33;hit.height=25;append(hit);return;
    }
    if (instance.key.layer==scene::WorldVisualLayer::SandboxWalker) {
        hit.walker=instance.courier;
        hit.cell={static_cast<int>(std::floor(instance.position.x)),
                  static_cast<int>(std::floor(instance.position.y))};
        const auto ground=world_for(instance.position);
        hit.mesh_ground=ground;
        if(agriculture_reconfiguration())if(const auto* actor=agriculture_actor_state_.find_courier(instance.courier))
            hit.agriculture_lifetime=actor->lifetime_id;
        if (simulation::production_profile(rules_)) {
            const auto& courier=world_->courier(instance.courier);
            const auto role=walker_visual_role(courier.role);
            const auto* visual=role && walker_profile_ ? walker_profile_->find(*role):nullptr;
            if (walker_visuals_active() && walker_sprites_ && visual) {
                const auto pose=resolved_walker_pose(*world_,courier,*visual);
                if (pose.frame) {
                    const auto& frame=visual->frames[*pose.frame];
                    const auto& image=walker_profile_->unique_images[frame.image_index];
                    const auto transform=assets::walker_frame_transform(frame,image.width,pose.clip_flip_x);
                    hit.image=frame.image_index; hit.origin={ground.x-transform.foot_x,ground.y-transform.foot_y};
                    hit.flip_x=transform.flip_x;
                    hit.width=image.width; hit.height=image.height;
                    append(hit);
                    if (pose.loaded && debug_open_) {
                        const double size=std::max(5.0,8.0*camera_.zoom)/camera_.zoom;
                        hit.image.reset();hit.origin={ground.x+size*.3,ground.y-size*1.5};
                        hit.width=hit.height=size*.6;append(hit);
                    }
                    return;
                }
            }
        }
        if(agriculture_reconfiguration())if(auto mesh=agriculture_actor_mesh_owner(
            AgricultureActorDomain::Courier,static_cast<std::uint64_t>(instance.courier))) {
            hit.mesh_ground=ground;hit.agriculture_mesh=std::move(mesh);
            hit.origin={ground.x+hit.agriculture_mesh->left,ground.y+hit.agriculture_mesh->top};
            hit.width=hit.agriculture_mesh->width;hit.height=hit.agriculture_mesh->height;append(hit);return;
        }
        const int shift=walker_marker_shift(instance.position,instance.courier);
        const double size=std::max(debug_open_ ? 5.0:4.0,(debug_open_ ? 10.0:7.0)*camera_.zoom)/camera_.zoom;
        hit.origin={ground.x-size/2+(simulation::production_profile(rules_) ? shift/camera_.zoom:0),ground.y-size/2};
        hit.width=hit.height=size; append(hit);
        if(physical_food_growers() && (world_->courier(instance.courier).role==simulation::CourierRole::OriginalFoodGrower ||
            world_->courier(instance.courier).role==simulation::CourierRole::OriginalSeasonalHempGrower)) {
            // The explicit authored text is part of the submitted worker marker.
            // Its fixed screen-size hit bounds use the same camera transform.
            auto label=hit;label.origin={ground.x+6/camera_.zoom,ground.y-18/camera_.zoom};
            label.width=(world_->courier(instance.courier).role==simulation::CourierRole::OriginalSeasonalHempGrower ? 88:56)/camera_.zoom;
            label.height=8/camera_.zoom;append(label);
        }
        if (authored_food_cart(world_->courier(instance.courier).role)) {
            auto label=hit;label.origin={ground.x+6/camera_.zoom,ground.y-18/camera_.zoom};
            label.width=(world_->courier(instance.courier).role==simulation::CourierRole::OriginalWarehouseFood ? 80:48)/camera_.zoom;
            label.height=8/camera_.zoom;append(label);
        }
        const auto cargo=simulation::production_profile(rules_) ?
            displayed_courier_cargo(*world_,world_->courier(instance.courier)):world_->courier_cargo();
        if (cargo>0) {
            hit.origin={hit.origin.x+size*.5,hit.origin.y-size*.5};
            hit.width=hit.height=size*.5;append(hit);
        }
        return;
    }
    const auto ground=building_visual_ground(instance.cell,instance.object);
    hit.mesh_ground=ground;
    if(agriculture_reconfiguration())hit.agriculture_building=world_->building_owner_at(instance.cell);
    const auto* selected=resolved_building_entry(instance.cell,instance.object);
    if (selected && building_visuals_active() && building_sprite_) {
        const auto& entry=*selected;const auto& image=building_profile_->unique_images[entry.image_index];
        hit.image=entry.image_index;hit.origin={ground.x-entry.ground_x,ground.y-entry.ground_y};
        hit.width=image.width;hit.height=image.height;append(hit);return;
    }
    if(agriculture_reconfiguration())if(const auto owner=world_->building_owner_at(instance.cell))
        if(auto mesh=agriculture_building_mesh(*owner)) {
            hit.mesh_ground=ground;hit.agriculture_mesh=std::move(mesh);
            hit.origin={ground.x+hit.agriculture_mesh->left,ground.y+hit.agriculture_mesh->top};
            hit.width=hit.agriculture_mesh->width;hit.height=hit.agriculture_mesh->height;append(hit);return;
        }
    const auto house=original_house_visual_selection(instance.cell,instance.object);
    if (instance.object==simulation::Object::OriginalHuntersTent) {
        hit.mesh=simulation::Object::OriginalHuntersTent;hit.mesh_ground=ground;
        hit.origin={ground.x-72,ground.y-94};hit.width=144;hit.height=112;append(hit);return;
    }
    if(house.applicable && house.house_type==2 && house.actual_side==2) {
        hit.mesh=simulation::Object::Household;hit.mesh_ground=ground;
        hit.origin={ground.x-vacant_foundation_half_width,ground.y-20-vacant_foundation_half_height};
        hit.width=2*vacant_foundation_half_width;hit.height=2*vacant_foundation_half_height;
        append(hit);return;
    }
    if (instance.object==simulation::Object::OriginalTheatre75) {
        // The authored fallback draws these exact sixteen cell diamonds.
        // Cache their matching hit geometry in the ordinary submitted frame.
        for (const auto offset:theatre_ground_offsets) {
            const auto point=world_for({double(instance.cell.x+offset.x),double(instance.cell.y+offset.y)});
            hit.origin={point.x-40,point.y-20};hit.width=80;hit.height=40;hit.diamond=true;
            append(hit);
        }
        return;
    }
    if (instance.object==simulation::Object::OriginalMill53 || instance.object==simulation::Object::OriginalFoodShop66 || instance.object==simulation::Object::OriginalSaltMine37) {
        const auto footprint=simulation::building_footprint(rules_,world_->rule_version(),instance.object);
        for (int y=0;y<footprint.height;++y) for (int x=0;x<footprint.width;++x) {
            const auto point=world_for({double(instance.cell.x+x),double(instance.cell.y+y)});
            hit.origin={point.x-40,point.y-20};hit.width=80;hit.height=40;hit.diamond=true;
            append(hit);
        }
        return;
    }
    if (instance.object==simulation::Object::OriginalEliteHouse) {
        hit.mesh=instance.object;hit.mesh_ground=ground;hit.footprint_side=4;
        hit.origin={ground.x-160,ground.y-140};hit.width=320;hit.height=160;
        append(hit);return;
    }
    const auto role=visual_role(instance.cell,instance.object);
    const auto* entry=role && building_profile_ ? building_entry(*role):nullptr;
    if (entry && building_visuals_active() && building_sprite_) {
        const auto& image=building_profile_->unique_images[entry->image_index];
        hit.image=entry->image_index; hit.origin={ground.x-entry->ground_x,ground.y-entry->ground_y};
        hit.width=image.width; hit.height=image.height;
        append(hit); return;
    }
    if (instance.object==simulation::Object::Well || instance.object==simulation::Object::HealthPost ||
        instance.object==simulation::Object::OriginalInfluenceSource) {
        const int side=simulation::building_footprint(rules_,world_->rule_version(),instance.object).width;
        hit.mesh=instance.object==simulation::Object::OriginalInfluenceSource ? simulation::Object::Well:instance.object;
        hit.mesh_ground=ground;hit.footprint_side=side;
        hit.origin={ground.x-30*side,ground.y-48*side-20*(side-1)};
        hit.width=60*side;hit.height=62*side;append(hit);return;
    }
    hit.origin={ground.x-40,ground.y-20}; hit.width=80;hit.height=40;hit.diamond=true;
    append(hit);
    const double size=std::max(5.0,11.0*camera_.zoom)/camera_.zoom;
    hit.origin={ground.x-size/2,ground.y-size*1.5}; hit.width=hit.height=size;hit.diamond=false;
    append(hit);
}
bool SandboxView::select_visual(scene::Point screen) {
    // A map press can be released over UI. Clipped sprite pixels cannot be
    // inspected through the panel or toolbar that covers them.
    if (!layout_.map.contains(screen.x,screen.y)) return true;
    // Input inspects the submitted frame, including between a camera/update
    // event and the next draw. Mode/profile switches invalidate its descriptors.
    if (!visual_frame_valid_ || visual_hit_mode_!=background_.landscape_mode()) return true;
    const auto world=visual_hit_camera_.screen_to_world(screen);
    const VisualHit* dynamic=nullptr;
    for (auto it=visual_hits_.rbegin();it!=visual_hits_.rend();++it) {
        if(agriculture_reconfiguration() && it->agriculture_building) {
            const auto body=std::find_if(world_->buildings().begin(),world_->buildings().end(),[&](const auto& row){
                return row.id==*it->agriculture_building;
            });
            if(body==world_->buildings().end() || !body->placed || body->cell!=it->cell)continue;
        }
        if (it->hunter && (!world_->hunting_state() || std::none_of(world_->hunting_state()->hunters.begin(),world_->hunting_state()->hunters.end(),
            [&](const auto& hunter){return hunter.id==*it->hunter;}))) continue;
        if (it->animal && (!world_->hunting_state() || std::none_of(world_->hunting_state()->animals.begin(),world_->hunting_state()->animals.end(),
            [&](const auto& animal){return animal.id==*it->animal;}))) continue;
        if (it->boat && (!world_->fishing_state() || std::none_of(world_->fishing_state()->boats.begin(),world_->fishing_state()->boats.end(),
                [&](const auto& boat){return boat.id==*it->boat;}))) continue;
        // A submitted frame can precede the tick that returns an Inspector home.
        if (simulation::production_profile(rules_) && it->walker) {
            const auto& couriers=world_->couriers();
            const auto current=std::lower_bound(couriers.begin(),couriers.end(),*it->walker,
                [](const simulation::CourierState& courier,simulation::CourierId id) {
                    return courier.id<id;
                });
            if (current==couriers.end() || current->id!=*it->walker ||
                !walker_live_visible(*current)) continue;
            if(agriculture_reconfiguration() && it->agriculture_lifetime) {
                const auto* actor=agriculture_actor_state_.find_courier(*it->walker);
                if(!actor || actor->lifetime_id!=it->agriculture_lifetime)continue;
            }
        }
        const double x=world.x-it->origin.x,y=world.y-it->origin.y;
        if (x<0 || y<0 || x>=it->width || y>=it->height) continue;
        if (it->diamond && std::abs(x-40)/40+std::abs(y-20)/20>1) continue;
        if(it->agriculture_mesh && !hit_agriculture_mesh(*it->agriculture_mesh,
            {world.x-it->mesh_ground.x,world.y-it->mesh_ground.y},1./visual_hit_camera_.zoom))continue;
        if(it->source_cell_ramp && !source_cell_ramp_presentation_.hit_part(world,it->mesh_ground,
                *it->source_cell_ramp,it->ramp_front,background_.elevated()))continue;
        if(it->ramp) {
            const auto links=world_->ramps();
            const auto r=std::find_if(links.begin(),links.end(),[&](const auto& v){return v.id==*it->ramp;});
            if(r==links.end()||!ramp_presentation_.hit_part(world,it->mesh_ground,*r,it->ramp_half,it->ramp_front,
                background_.elevated(),it->ramp_adjacency))continue;
        }
        if(it->bridge) {
            const auto spans=world_->bridges();
            const auto span=std::find_if(spans.begin(),spans.end(),[&](const auto& value){return value.id==*it->bridge;});
            if(span==spans.end() || !hit_bridge_part(world,it->mesh_ground,*span,it->cell,
                it->bridge_front_rail?BridgePart::FrontRail:BridgePart::DeckAndBackRail,.6/visual_hit_camera_.zoom))continue;
        }
        if (it->mesh!=simulation::Object::Empty) {
            const auto ground=visual_hit_camera_.world_to_screen(it->mesh_ground);
            const bool hit=it->mesh==simulation::Object::OriginalEliteHouse ?
                hit_original_elite_house_fallback(screen,ground,visual_hit_camera_.zoom):
                it->mesh==simulation::Object::Household ?
                hit_vacant_foundation(screen,ground,visual_hit_camera_.zoom):
                it->mesh==simulation::Object::OriginalHuntersTent ?
                hit_hunting_tent_fallback(screen,ground,visual_hit_camera_.zoom):
                it->mesh==simulation::Object::Well ?
                hit_well_fallback(screen,ground,visual_hit_camera_.zoom,it->footprint_side):
                hit_health_post_fallback(screen,ground,visual_hit_camera_.zoom,it->footprint_side);
            if (!hit) continue;
        }
        if (it->image) {
            const auto* images=it->walker ? (walker_profile_ ? &walker_profile_->unique_images:nullptr):
                (building_profile_ ? &building_profile_->unique_images:nullptr);
            if (!images || *it->image>=images->size()) continue;
            const auto& image=(*images)[*it->image];
            const auto display_x=std::size_t(std::floor(x));
            const auto source_x=it->flip_x ? image.width-1-display_x:display_x;
            const auto offset=(std::size_t(std::floor(y))*image.width+source_x)*4+3;
            if (offset>=image.pixels.size() || image.pixels[offset]==0) continue;
        }
        dynamic=&*it;break;
    }
    const auto stored=background_.hit_test_item(screen,visual_hit_camera_,
        road_ground_replacements_,static_cast<std::size_t>(world_->width()));
    if (!dynamic && !stored) return false;
    clear_visual_selection(); panel_scroll_=0;inspector_hint_scroll_=0;original_house_scroll_=0;
    if (dynamic && (!stored || !visual_hit_unified_ || stored->key<dynamic->key)) {
        selected_=dynamic->cell; selected_walker_=dynamic->walker;selected_hunting_animal_=dynamic->animal;
        if(agriculture_reconfiguration()) {
            if(dynamic->walker) {
                if(const auto* actor=agriculture_actor_state_.find_courier(*dynamic->walker)) {
                    selected_agriculture_actor_={{AgricultureVisualDiagnostic::Domain::Courier,actor->id}};
                    selected_agriculture_lifetime_=actor->lifetime_id;
                }
            } else if(dynamic->boat) {
                selected_agriculture_actor_={{AgricultureVisualDiagnostic::Domain::Boat,dynamic->boat->value}};
                selected_agriculture_lifetime_=dynamic->boat->value;
            } else if(dynamic->hunter) {
                selected_agriculture_actor_={{AgricultureVisualDiagnostic::Domain::Hunter,dynamic->hunter->value}};
                selected_agriculture_lifetime_=dynamic->hunter->value;
            } else if(dynamic->animal) {
                selected_agriculture_actor_={{AgricultureVisualDiagnostic::Domain::Animal,dynamic->animal->value}};
                selected_agriculture_lifetime_=dynamic->animal->value;
            }
        }
    } else {
        selected_=simulation::Cell{static_cast<int>(stored->cell.x),static_cast<int>(stored->cell.y)};
        selected_landscape_=true;
    }
    bind_placement_parent_from_selection();
    return true;
}
bool SandboxView::draw_diamond(scene::Point world,std::uint8_t r,std::uint8_t g,std::uint8_t b,bool fill,float alpha) {
    const auto p=camera_.world_to_screen(world);
    const float x=static_cast<float>(p.x),y=static_cast<float>(p.y);
    const float w=static_cast<float>(40*camera_.zoom),h=static_cast<float>(20*camera_.zoom);
    const SDL_FPoint points[]={{x,y},{x+w,y+h},{x,y+2*h},{x-w,y+h}};
    if (fill) {
        const SDL_FColor color{r/255.0F,g/255.0F,b/255.0F,alpha};
        const SDL_Vertex vertices[]={{points[0],color,{}},{points[1],color,{}},
                                     {points[2],color,{}},{points[3],color,{}}};
        const int indices[]={0,1,2,0,2,3};
        if (!SDL_RenderGeometry(renderer_,nullptr,vertices,4,indices,6)) return false;
    }
    if (!SDL_SetRenderDrawColor(renderer_,r,g,b,255)) return false;
    for (int i=0;i<4;++i)
        if (!SDL_RenderLine(renderer_,points[i].x,points[i].y,
                            points[(i+1)%4].x,points[(i+1)%4].y)) return false;
    return true;
}
bool SandboxView::draw_shore_placement() {
    const auto* shore=shore_placement_inspection();if(!hovered_||!shore)return true;
    using R=simulation::ShoreCellRole;
    for(std::size_t n=0;n<shore->cell_count;++n) {
        const auto& cell=shore->cells[n];
        // Outlet seeds are not construction claims and can lie beyond the map.
        // Clip presentation only; never turn that into another admission rule.
        if(!world_->in_bounds(cell.cell))continue;
        const auto ground=world_for({double(cell.cell.x),double(cell.cell.y)});
        SDL_Color color=cell.has_role(R::Dock)?SDL_Color{215,120,235,255}:
            cell.has_role(R::Land)?SDL_Color{230,195,90,255}:cell.has_role(R::Water)?SDL_Color{70,160,240,255}:
            cell.has_role(R::Body)?SDL_Color{205,220,235,255}:SDL_Color{110,180,185,255};
        if(cell.failed)color={240,75,75,255};else if(cell.unknown_checks())color={230,165,65,255};
        if(!draw_diamond({ground.x,ground.y-20},color.r,color.g,color.b,false))return false;
        auto symbols=shore_roles_label(cell);
        if(cell.failed)symbols+='!';else if(cell.unknown_checks())symbols+='?';else if(cell.required)symbols+='+';
        const auto screen=camera_.world_to_screen(ground);const auto scale=layout_.scale;
        const int width=static_cast<int>(symbols.size())*10*scale+4*scale;
        const SDL_FRect label{float(screen.x-width*.5),float(screen.y-7*scale),float(width),float(16*scale)};
        if(!layout_.map.contains(label.x,label.y)||!layout_.map.contains(label.x+label.w-1,label.y+label.h-1))continue;
        const bool clipped=SDL_RenderClipEnabled(renderer_);SDL_Rect clip{};
        if((clipped&&!SDL_GetRenderClipRect(renderer_,&clip))||!SDL_SetRenderClipRect(renderer_,nullptr))return false;
        const bool drawn=SDL_SetRenderDrawColor(renderer_,18,28,40,255)&&SDL_RenderFillRect(renderer_,&label)&&
            SDL_SetRenderDrawColor(renderer_,245,247,250,255)&&draw_text(double(label.x)+2.0*scale,double(label.y)+2.0*scale,symbols,width-4*scale);
        const bool restored=SDL_SetRenderClipRect(renderer_,clipped?&clip:nullptr);
        if(!drawn||!restored)return false;
    }
    return true;
}
bool SandboxView::draw_world(const scene::Camera2D& render_camera) {
    refresh_original_road_preview();
    clear_hidden_walker_selection();
    last_courier_draws_=0;
    fire_draws_=fire_fallback_draws_=0;
    road_fallbacks_current_=0;
    auto& instances=draw_instances_;
    instances.clear();
    visual_hits_.clear(); visual_frame_valid_=false;
    visual_hit_camera_=camera_;visual_hit_mode_=background_.landscape_mode();visual_hit_unified_=unified_depth_;
    const auto hit_capacity=3U*(world_->buildings().size()+world_->couriers().size()+2U);
    if (visual_hits_.capacity()<hit_capacity) visual_hits_.reserve(hit_capacity);
    const auto maximum=static_cast<std::size_t>(world_->width())*
        static_cast<std::size_t>(world_->height())+road_preview_.cells.size()+6U;
    if (instances.capacity()<maximum) instances.reserve(maximum);
    if(agriculture_reconfiguration())for(const auto& row:agriculture_world_objects_) {
        const auto cell=row.cell;
        if(row.kind==simulation::Object::Road && !irrigation_visual_mask_.empty() &&
            irrigation_visual_mask_[static_cast<std::size_t>(cell.y)*static_cast<std::size_t>(world_->width())+static_cast<std::size_t>(cell.x)])continue;
        const auto ground=row.kind==simulation::Object::Road ? world_for({double(cell.x),double(cell.y)}):
            building_visual_ground(cell,row.kind);
        instances.push_back({{ground.y,ground.x,row.kind==simulation::Object::Road ?
            scene::WorldVisualLayer::SandboxRoad:scene::WorldVisualLayer::SandboxBuilding,row.id},cell,row.kind});
        if(!background_.elevated())apply_original_field_order(instances.back());
    }
    else for (int y=0;y<world_->height();++y) for (int x=0;x<world_->width();++x) {
        const simulation::Cell cell{x,y};
        const auto object=world_->object_at(cell);
        if (object==simulation::Object::Empty) continue;
        if(object==simulation::Object::Road && world_->source_cell_ramp_source_at(cell))continue;
        if(object==simulation::Object::Road && !irrigation_visual_mask_.empty() &&
            irrigation_visual_mask_[static_cast<std::size_t>(y)*static_cast<std::size_t>(world_->width())+static_cast<std::size_t>(x)]) continue;
        const auto owner=world_->building_owner_at(cell);
        simulation::Cell visual_cell=cell;
        if (object!=simulation::Object::Road && owner) {
            const auto& building=world_->building(*owner);
            if (cell!=building.cell) continue;
            visual_cell=simulation::building_front_cell(rules_,world_->rule_version(),building.kind,building.cell);
        }
        const auto ground=object==simulation::Object::Road ?
            world_for({static_cast<double>(visual_cell.x),static_cast<double>(visual_cell.y)}):
            building_visual_ground(cell,object);
        const auto id=owner ? static_cast<unsigned>(*owner):
            static_cast<unsigned>(y*world_->width()+x);
        instances.push_back({{ground.y,ground.x,object==simulation::Object::Road ?
            scene::WorldVisualLayer::SandboxRoad:scene::WorldVisualLayer::SandboxBuilding,id},
            cell,object});
        if (!background_.elevated()) apply_original_field_order(instances.back());
    }
    for (const auto& ditch:irrigation_visuals_) {
        const auto ground=world_for({double(ditch.cell.x),double(ditch.cell.y)});
        DrawInstance instance{{ground.y,ground.x,scene::WorldVisualLayer::SandboxRoad,
            (std::uint64_t{1}<<32U)+static_cast<unsigned>(ditch.cell.y*world_->width()+ditch.cell.x)},ditch.cell,simulation::Object::Road};
        instance.irrigation_ditch=true;instance.irrigation_variant=ditch.variant;instances.push_back(instance);
    }
    for(const auto& road:original_road_visuals_)if(original_road_dynamic(road)) {
        if (!irrigation_visual_mask_.empty() && irrigation_visual_mask_[static_cast<std::size_t>(road.cell.y)*static_cast<std::size_t>(world_->width())+static_cast<std::size_t>(road.cell.x)]) continue;
        const auto ground=world_for({double(road.cell.x),double(road.cell.y)});
        const auto id=static_cast<unsigned>(road.cell.y*world_->width()+road.cell.x);
        instances.push_back({{ground.y,ground.x,scene::WorldVisualLayer::SandboxRoad,id},road.cell,simulation::Object::Road});
    }
    const auto bridge_mode=background_.landscape_mode();
    const bool bridges_visible=bridge_mode==LandscapeDebugMode::Regenerated || bridge_mode==LandscapeDebugMode::Snapshot ||
        bridge_mode==LandscapeDebugMode::WallsMonuments;
    const auto append_bridge=[&](const simulation::BridgeSpan& bridge,bool preview) {
        const auto append=[&](simulation::Cell cell) {
            const double u=cell.x-double(geometry_.border),v=cell.y-double(geometry_.border);
            const scene::Point ground{(u-v)*40,(u+v)*20+20-(background_.elevated()?bridge.deck_height*40:0)};
            for(const bool front:{false,true}) {
                DrawInstance instance{{ground.y,ground.x,front?scene::WorldVisualLayer::SandboxBridgeFrontRail:
                    scene::WorldVisualLayer::SandboxBuilding,bridge.id.value},cell};
                instance.bridge=&bridge;instance.bridge_front_rail=front;instance.placement_preview=preview;
                instances.push_back(instance);
            }
        };
        append(bridge.bank_a);for(const auto cell:bridge.water_cells)append(cell);append(bridge.bank_b);
    };
    const auto append_ramp=[&](const simulation::RampLink& r,bool preview) {
        for(int half=0;half<2;++half)for(const bool front:{false,true}) {
            // Each half surface precedes its actors; its near bank follows them.
            // Existing global front-cell ordering and all original items stay exact.
            const double t=(half+(front?1:0))*.5;
            const double x=r.endpoint_a.x+(r.endpoint_b.x-r.endpoint_a.x)*t;
            const double y=r.endpoint_a.y+(r.endpoint_b.y-r.endpoint_a.y)*t;
            const double depth=(x+y-2.0*geometry_.border)*20+20;
            DrawInstance instance{{depth,(x-y)*40,front?scene::WorldVisualLayer::SandboxBridgeFrontRail:
                scene::WorldVisualLayer::SandboxBuilding,r.id.value},half==0?r.endpoint_a:r.endpoint_b};
            instance.ramp=&r;instance.ramp_half=half;instance.ramp_front=front;instance.placement_preview=preview;
            instance.ramp_adjacency=preview?ramp_topology_.preview_mask():ramp_topology_.effective_mask(r.id);
            instances.push_back(instance);
        }
    };
    const auto append_source_ramp=[&](const simulation::SourceCellRamp& ramp,bool preview) {
        for(const bool front:{false,true}) {
            const double depth=(double(ramp.source_cell.x)+ramp.source_cell.y-2.0*geometry_.border)*20+20;
            DrawInstance instance{{depth+(front?20:-20),(double(ramp.source_cell.x)-ramp.source_cell.y)*40,front?
                scene::WorldVisualLayer::SandboxBridgeFrontRail:scene::WorldVisualLayer::SandboxBuilding,
                ramp.id.value},ramp.source_cell};
            instance.source_cell_ramp=&ramp;instance.ramp_front=front;instance.placement_preview=preview;
            instances.push_back(instance);
        }
    };
    if(bridges_visible)for(const auto& ramp:world_->source_cell_ramps())append_source_ramp(ramp,false);
    if(bridges_visible&&ramp_start_&&source_cell_ramp_preview_.geometry_valid)
        append_source_ramp(source_cell_ramp_preview_.ramp,true);
    if(bridges_visible)for(const auto& r:world_->ramps())append_ramp(r,false);
    if(bridges_visible&&ramp_start_&&ramp_preview_.geometry_valid)append_ramp(ramp_preview_.link,true);
    if(bridges_visible)for(const auto& bridge:world_->bridges())append_bridge(bridge,false);
    if(bridge_start_ && bridge_preview_.geometry_valid)append_bridge(bridge_preview_.span,true);
    if (road_start_ && road_preview_.valid) {
        for (const auto cell:road_preview_.cells) {
            if (world_->road_cell(cell) || world_->fixed_passage(cell)) continue;
            const auto ground=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
            const auto id=static_cast<unsigned>(cell.y*world_->width()+cell.x);
            instances.push_back({{ground.y,ground.x,scene::WorldVisualLayer::SandboxRoad,id},cell,
                                 simulation::Object::Road});
        }
    }
    road_ground_replacements_.resize(static_cast<std::size_t>(world_->width())*
                                     static_cast<std::size_t>(world_->height()));
    if(agriculture_reconfiguration()) {
        for(const auto index:agriculture_road_replacement_cells_)road_ground_replacements_[index]=0;
        agriculture_road_replacement_cells_.clear();
    } else std::fill(road_ground_replacements_.begin(),road_ground_replacements_.end(),0);
    if (road_visuals_active() && road_sprites_ && road_profile_->replaces_ground) {
        for (const auto& instance:instances) if (instance.object==simulation::Object::Road) {
            const auto cell=instance.cell;
            const auto mask=road_start_ && road_preview_.valid ?
                sandbox_ui::road_neighbor_mask_for_preview(*world_,road_preview_.cells,cell):
                agriculture_reconfiguration() ? agriculture_road_mask(cell):sandbox_ui::road_neighbor_mask(*world_,cell);
            if (road_profile_->find(mask)) {
                const auto index=static_cast<std::size_t>(cell.y)*static_cast<std::size_t>(world_->width())+static_cast<std::size_t>(cell.x);
                road_ground_replacements_[index]=
                    world_->road_cell(cell) ? 1:2;
                if(agriculture_reconfiguration())agriculture_road_replacement_cells_.push_back(index);
            }
        }
    }
    const auto draw_fire_overlay=[&](simulation::Cell cell,scene::Point center,
                                     bool placement_preview)->bool {
        if (placement_preview || !simulation::fire_profile(rules_)) return true;
        const auto owner=world_->building_owner_at(cell);
        if (!owner || !simulation::fire_eligible(world_->building(*owner).kind,rules_,world_->rule_version())) return true;
        const bool burning=world_->building_on_fire(*owner);
        if (burning && fire_profile_ && fire_sprites_) {
            const auto frame=fire_frame_for(*owner);
            if (!frame) return false; // Complete preparation guarantees a valid selection.
            const auto& building=world_->building(*owner);
            const auto side=simulation::building_footprint(rules_,world_->rule_version(),building.kind).width;
            const auto* entry=resolved_building_entry(cell,building.kind);
            // Curated roof attachment, independent of F4. Original timing/pivots
            // are not claimed: center the footprint and lift into its visible body.
            const double rise=entry ? std::clamp(entry->ground_y*0.3,12.0,36.0):12.0;
            const scene::Point attachment{center.x,center.y-(20.0*(side-1)+rise)*camera_.zoom};
            const double scale=camera_.zoom*(side==1 ? 0.75:1.0);
            const scene::Point clip_min{static_cast<double>(layout_.map.x),static_cast<double>(layout_.map.y)};
            const scene::Point clip_max{static_cast<double>(layout_.map.x+layout_.map.w),
                static_cast<double>(layout_.map.y+layout_.map.h)};
            // Owner centers are never a culling oracle for a protruding flame.
            const auto bounds=fire_sprites_->clip_bounds(attachment,scale);
            if (bounds && bounds->max.x>clip_min.x && bounds->max.y>clip_min.y &&
                bounds->min.x<clip_max.x && bounds->min.y<clip_max.y) {
                const auto selected=FireSpriteSet::bounds(*frame,attachment,scale,*fire_profile_);
                if (!selected) return false;
                if (selected->max.x>clip_min.x && selected->max.y>clip_min.y &&
                    selected->min.x<clip_max.x && selected->min.y<clip_max.y) {
                    if (!fire_sprites_->draw(*frame,attachment,scale,*fire_profile_,clip_min,clip_max)) return false;
                    ++fire_draws_;fire_frames_drawn_[*frame]=true;
                }
            }
        } else if (burning) {
            ++fire_fallback_draws_;
            const float size=static_cast<float>(std::max(7.0,14.0*camera_.zoom));
            const float flicker=static_cast<float>((world_->ticks()/4U)%3U)*size*0.15F;
            const float x=static_cast<float>(center.x),y=static_cast<float>(center.y)-size;
            const SDL_Vertex flame[]={{{x-size,y},{220.F/255.F,75.F/255.F,30.F/255.F,235.F/255.F},{}},
                {{x+size,y},{245.F/255.F,125.F/255.F,35.F/255.F,235.F/255.F},{}},
                {{x,y-size*2.5F-flicker},{1.F,205.F/255.F,65.F/255.F,245.F/255.F},{}}};
            SDL_BlendMode previous;
            if (!SDL_GetRenderDrawBlendMode(renderer_,&previous)) return false;
            const bool drawn=SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND) &&
                SDL_RenderGeometry(renderer_,nullptr,flame,3,nullptr,0);
            const bool restored=SDL_SetRenderDrawBlendMode(renderer_,previous);
            if (!drawn || !restored) return false;
        }
        if (debug_open_) {
            const auto text=std::string(burning ? "FIRE ":"Risk ")+
                std::to_string(world_->building(*owner).fire_risk);
            if (!SDL_SetRenderDrawColor(renderer_,burning ? 255:220,burning ? 170:230,95,255) ||
                !SDL_RenderDebugText(renderer_,static_cast<float>(center.x)+8,
                    static_cast<float>(center.y)-38,text.c_str())) return false;
        }
        return true;
    };
    const auto draw_sickness=[&](simulation::Cell cell,scene::Point center,bool preview)->bool {
        if (preview || !simulation::health_profile(rules_)) return true;
        const auto owner=world_->building_owner_at(cell);
        if (!owner || !world_->household_sick(*owner)) return true;
        const float z=static_cast<float>(camera_.zoom);
        const SDL_FRect marker{static_cast<float>(center.x)+22*z,
            static_cast<float>(center.y)-17*z,4*z,6*z};
        return SDL_SetRenderDrawColor(renderer_,166,141,72,255) &&
            SDL_RenderFillRect(renderer_,&marker) && SDL_SetRenderDrawColor(renderer_,62,59,44,255) &&
            SDL_RenderLine(renderer_,marker.x+2*z,marker.y+z,marker.x+2*z,marker.y+5*z);
    };
    const auto draw_object=[&](simulation::Cell cell,simulation::Object object,
                               bool placement_preview)->bool {
        const int x=cell.x,y=cell.y;
        const auto visual_cell=object==simulation::Object::Road ? cell:
            simulation::building_front_cell(rules_,world_->rule_version(),object,cell);
        const auto top=object==simulation::Object::Road ?
            world_for({static_cast<double>(visual_cell.x),static_cast<double>(visual_cell.y)}):
            building_visual_ground(cell,object);
        const auto center=camera_.world_to_screen(top);
        if (object==simulation::Object::Road) {
            const bool new_preview=road_start_ && road_preview_.valid &&
                !world_->road_cell(cell);
            const auto mask=road_start_ && road_preview_.valid ?
                sandbox_ui::road_neighbor_mask_for_preview(*world_,road_preview_.cells,cell):
                agriculture_reconfiguration() ? agriculture_road_mask(cell):sandbox_ui::road_neighbor_mask(*world_,cell);
            road_masks_seen_[mask]=true;
            const auto* entry=road_profile_ ? road_profile_->find(mask):nullptr;
            if (entry && road_visuals_active() && road_sprites_) {
                if (!road_sprites_->draw(center,camera_.zoom,*road_profile_,*entry,new_preview))
                    return false;
                if (!new_preview) ++road_draws_;
                return true;
            }
            if (!new_preview) ++road_fallbacks_current_;
            if (new_preview) return draw_diamond({top.x,top.y-20},45,180,100,true);
            const SDL_Color road_color=debug_open_ ? SDL_Color{225,174,65,255}:
                SDL_Color{137,109,72,255};
            if (!draw_diamond({top.x,top.y-20},road_color.r,road_color.g,road_color.b,true)) return false;
            for (const simulation::Cell next : {simulation::Cell{x+1,y},simulation::Cell{x,y+1},
                                                simulation::Cell{x-1,y},simulation::Cell{x,y-1}}) {
                const auto other=world_->object_at(next);
                if ((other==simulation::Object::Empty && !world_->transport_cell(next)) ||
                    (world_->map_permissions() && world_->transport_edge_blocker(cell,next)!=simulation::BuildBlocker::None) ||
                    (other==simulation::Object::Road && (next.x<x || next.y<y))) continue;
                const auto screen=camera_.world_to_screen(world_for({static_cast<double>(next.x),
                    static_cast<double>(next.y)}));
                const SDL_Color line=debug_open_ ? SDL_Color{255,215,94,255}:
                    SDL_Color{161,132,88,255};
                if (!SDL_SetRenderDrawColor(renderer_,line.r,line.g,line.b,255) ||
                    !SDL_RenderLine(renderer_,static_cast<float>(center.x),static_cast<float>(center.y),
                        static_cast<float>(screen.x),static_cast<float>(screen.y))) return false;
            }
        } else {
            if (debug_open_) for (const auto footprint_cell:
                simulation::building_footprint_cells(rules_,world_->rule_version(),object,cell)) {
                const auto logical=world_for({static_cast<double>(footprint_cell.x),
                                              static_cast<double>(footprint_cell.y)});
                if (!draw_diamond({logical.x,logical.y-20},80,210,245,false)) return false;
            }
            const auto original_house=original_house_visual_selection(cell,object,placement_preview);
            if (original_house.entry && building_visuals_active() && building_sprite_) {
                if (!building_sprite_->draw(center,camera_.zoom,*building_profile_,*original_house.entry,placement_preview)) return false;
                if (!placement_preview) ++original_house_drawn_instances_[original_house.house_type-2U];
                return draw_fire_overlay(cell,center,placement_preview) && draw_sickness(cell,center,placement_preview);
            }
            if (original_house.applicable && original_house.house_type>=2 && original_house.house_type<=17 && !placement_preview)
                ++original_house_authored_fallbacks_[original_house.house_type-2U];
            if(original_house.applicable && original_house.house_type==2 && original_house.actual_side==2)
                return draw_vacant_foundation(renderer_,center,camera_.zoom,placement_preview) &&
                    draw_fire_overlay(cell,center,placement_preview) && draw_sickness(cell,center,placement_preview);
            const auto original_role=original_production_fixture() ? original_building_visual_role(object):std::nullopt;
            if (const auto* entry=original_building_entry(cell,object,placement_preview);entry && building_visuals_active() && building_sprite_) {
                if (!building_sprite_->draw(center,camera_.zoom,*building_profile_,*entry,placement_preview)) return false;
                if (!placement_preview && original_role) ++original_building_draws_[static_cast<std::size_t>(*original_role)];
                return draw_fire_overlay(cell,center,placement_preview) && draw_sickness(cell,center,placement_preview);
            }
            if (original_role && !placement_preview) ++original_building_fallbacks_[static_cast<std::size_t>(*original_role)];
            const auto role=visual_role(cell,object,placement_preview);
            if (role && building_profile_) {
                const auto* entry=building_entry(*role);
                if (entry && building_visuals_active() && building_sprite_) {
                    if (!building_sprite_->draw(center,camera_.zoom,*building_profile_,*entry,
                                                placement_preview))
                        return false;
                    if (!placement_preview) ++building_drawn_instances_[assets::role_index(*role)];
                    return draw_fire_overlay(cell,center,placement_preview) && draw_sickness(cell,center,placement_preview);
                }
                if (placement_preview && object!=simulation::Object::Well && object!=simulation::Object::HealthPost &&
                    object!=simulation::Object::OriginalInfluenceSource) return true;

            }
            if (role && !placement_preview) ++building_placeholder_fallbacks_[assets::role_index(*role)];
            const auto side=simulation::building_footprint(rules_,world_->rule_version(),object).width;
            if(placement_preview)if(const auto mesh=agriculture_building_preview(object))
                return draw_agriculture_mesh(renderer_,*mesh,center,camera_.zoom,true);
            if(agriculture_reconfiguration() && !placement_preview)
                if(const auto owner=world_->building_owner_at(cell))if(const auto mesh=agriculture_building_mesh(*owner))
                    return draw_agriculture_mesh(renderer_,*mesh,center,camera_.zoom) &&
                        draw_fire_overlay(cell,center,false) && draw_sickness(cell,center,false);
            if (object==simulation::Object::OriginalTheatre75) {
                // Authored ground-stage fallback; no original Theatre sprite is claimed.
                for (const auto offset:theatre_ground_offsets) {
                    const auto point=world_for({double(cell.x+offset.x),double(cell.y+offset.y)});
                    if (!draw_diamond({point.x,point.y-20},placement_preview ? 85:146,
                            placement_preview ? 165:111,placement_preview ? 205:168,true,placement_preview ? .45F:1.F)) return false;
                }
                const auto middle=camera_.world_to_screen(world_for({double(x)+1.5,double(y)+1.5}));
                if (!SDL_SetRenderDrawColor(renderer_,255,255,255,255) ||
                    !SDL_RenderDebugText(renderer_,static_cast<float>(middle.x)-28,
                        static_cast<float>(middle.y)-4,"Theatre75")) return false;
                return draw_fire_overlay(cell,center,placement_preview);
            }
            if (object==simulation::Object::OriginalMill53 || object==simulation::Object::OriginalFoodShop66 || object==simulation::Object::OriginalSaltMine37) {
                const auto footprint=simulation::building_footprint(rules_,world_->rule_version(),object);
                const bool mill=object==simulation::Object::OriginalMill53;
                for (int dy=0;dy<footprint.height;++dy) for (int dx=0;dx<footprint.width;++dx) {
                    const auto point=world_for({double(cell.x+dx),double(cell.y+dy)});
                    if (!draw_diamond({point.x,point.y-20},mill ? 152:105,mill ? 127:154,mill ? 83:124,true,
                        placement_preview ? .45F:1.F)) return false;
                }
                const auto middle=camera_.world_to_screen(world_for({double(cell.x)+(footprint.width-1)*.5,
                    double(cell.y)+(footprint.height-1)*.5}));
                if (!SDL_SetRenderDrawColor(renderer_,255,255,255,255) ||
                    !SDL_RenderDebugText(renderer_,static_cast<float>(middle.x)-32,
                        static_cast<float>(middle.y)-24,mill ? "Mill53*":object==simulation::Object::OriginalSaltMine37 ? "SaltMine37*":"FoodShop66*")) return false;
                return draw_fire_overlay(cell,center,placement_preview);
            }
            if (object==simulation::Object::OriginalEliteHouse)
                return draw_original_elite_house_fallback(renderer_,center,camera_.zoom) &&
                    draw_fire_overlay(cell,center,placement_preview) && draw_sickness(cell,center,placement_preview);
            if (object==simulation::Object::OriginalHuntersTent)
                return draw_hunting_tent_fallback(renderer_,center,camera_.zoom,placement_preview) &&
                    draw_fire_overlay(cell,center,placement_preview);
            if (object==simulation::Object::Well || object==simulation::Object::OriginalInfluenceSource)
                return draw_well_fallback(renderer_,center,camera_.zoom,placement_preview,side);
            if (object==simulation::Object::HealthPost)
                return draw_health_post_fallback(renderer_,center,camera_.zoom,placement_preview,side) &&
                    draw_fire_overlay(cell,center,placement_preview);
            SDL_Color color=debug_open_ ? SDL_Color{255,105,100,255}:SDL_Color{137,101,85,255};
            if (object==simulation::Object::Workshop || object==simulation::Object::ClaySource)
                color=debug_open_ ? SDL_Color{50,210,245,255}:SDL_Color{104,124,120,255};
            if (object==simulation::Object::Pottery)
                color=debug_open_ ? SDL_Color{220,95,245,255}:SDL_Color{135,101,125,255};
            if (object==simulation::Object::Household)
                color=debug_open_ ? SDL_Color{90,245,125,255}:SDL_Color{101,128,100,255};
            if (object==simulation::Object::OriginalElitePlot) color=SDL_Color{135,112,170,255};
            if (object==simulation::Object::Farm)
                color=debug_open_ ? SDL_Color{220,190,55,255}:SDL_Color{126,119,70,255};
            if (object==simulation::Object::OriginalHempFarm || object==simulation::Object::OriginalHempField ||
                object==simulation::Object::OriginalFoodFarm || object==simulation::Object::OriginalWheatField || object==simulation::Object::OriginalMilletField ||
                object==simulation::Object::OriginalRiceField || object==simulation::Object::OriginalCabbageField || object==simulation::Object::OriginalSoybeanField)
                color=debug_open_ ? SDL_Color{105,220,90,255}:SDL_Color{89,126,68,255};
            if (object==simulation::Object::ServicePost)
                color=debug_open_ ? SDL_Color{80,205,255,255}:SDL_Color{91,119,132,255};
            if (object==simulation::Object::OriginalWaterWell72) color=SDL_Color{66,145,164,255};
            if (object==simulation::Object::OriginalDaoistShrine215) color=SDL_Color{78,154,120,255};
            if (object==simulation::Object::OriginalBuddhistShrine217) color=SDL_Color{175,146,67,255};
            if (object==simulation::Object::OriginalConfucianAcademy219) color=SDL_Color{156,96,103,255};
            if (object==simulation::Object::OriginalMusicSchool211) color=SDL_Color{118,104,184,255};
            if (object==simulation::Object::OriginalAcrobatSchool212) color=SDL_Color{181,105,81,255};
            if (object==simulation::Object::OriginalDramaSchool213) color=SDL_Color{170,88,138,255};
            if (industry_kind(object)) color=SDL_Color{157,132,73,255};
            if (object==simulation::Object::OriginalAncestorShrine214)
                color=SDL_Color{164,116,71,255};
            if (object==simulation::Object::FireWatch)
                color=debug_open_ ? SDL_Color{215,140,80,255}:SDL_Color{124,104,84,255};
            if (object==simulation::Object::Market)
                color=debug_open_ ? SDL_Color{225,170,65,255}:SDL_Color{133,104,65,255};
            if (!draw_diamond({top.x,top.y-20},color.r,color.g,color.b,true)) return false;
            const float size=static_cast<float>(std::max(5.0,11.0*camera_.zoom));
            const SDL_FRect rect{static_cast<float>(center.x)-size/2,
                static_cast<float>(center.y)-size*1.5F,size,size};
            if (!SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,255) ||
                !SDL_RenderFillRect(renderer_,&rect)) return false;
            if (debug_open_ && (object==simulation::Object::Household || object==simulation::Object::Farm ||
                object==simulation::Object::ServicePost || object==simulation::Object::Market ||
                object==simulation::Object::OriginalAncestorShrine214 ||
                object==simulation::Object::OriginalMusicSchool211 || object==simulation::Object::OriginalAcrobatSchool212 ||
                object==simulation::Object::OriginalDramaSchool213 ||
                object==simulation::Object::FireWatch ||
                (simulation::industry_profile(rules_) &&
                 (object==simulation::Object::ClaySource || object==simulation::Object::Pottery)))) {
                const auto id=world_->building_owner_at({x,y});
                const char prefix=object==simulation::Object::Household ? 'H':
                    object==simulation::Object::Farm ? 'F':
                    object==simulation::Object::ServicePost ? 'S':
                    object==simulation::Object::Market ? 'M':
                    object==simulation::Object::ClaySource ? 'C':'P';
                const std::string label=(object==simulation::Object::OriginalAncestorShrine214 ?
                    std::string("AS"):object==simulation::Object::OriginalMusicSchool211 ? std::string("Mu"):
                    object==simulation::Object::OriginalAcrobatSchool212 ? std::string("Ac"):
                    object==simulation::Object::OriginalDramaSchool213 ? std::string("Dr"):
                    object==simulation::Object::FireWatch ? std::string("FW"):std::string(1,prefix))+
                    std::to_string(static_cast<unsigned>(*id));
                if (!SDL_SetRenderDrawColor(renderer_,255,255,255,255) ||
                    !SDL_RenderDebugText(renderer_,static_cast<float>(center.x)+7,
                        static_cast<float>(center.y)-16,label.c_str())) return false;
            }
        }
        return draw_fire_overlay(cell,center,placement_preview) && draw_sickness(cell,center,placement_preview);
    };
    const auto draw_agent=[&](simulation::Position position,SDL_Color body,SDL_Color cargo_color,
                              int cargo,int shift)->bool {
        const auto screen=camera_.world_to_screen(world_for(position));
        const double base=debug_open_ ? 10.0:7.0;
        const float size=static_cast<float>(std::max(debug_open_ ? 5.0:4.0,base*camera_.zoom));
        const SDL_FRect marker{static_cast<float>(screen.x)-size/2+shift,
            static_cast<float>(screen.y)-size/2,size,size};
        if (!SDL_SetRenderDrawColor(renderer_,body.r,body.g,body.b,255) ||
            !SDL_RenderFillRect(renderer_,&marker)) return false;
        if (cargo>0) {
            const SDL_FRect cargo_rect{marker.x+size*.5F,marker.y-size*.5F,size*.5F,size*.5F};
            if (!SDL_SetRenderDrawColor(renderer_,cargo_color.r,cargo_color.g,cargo_color.b,255) ||
                !SDL_RenderFillRect(renderer_,&cargo_rect)) return false;
        }
        ++last_courier_draws_;
        return true;
    };
    const auto draw_courier=[&](simulation::CourierId id,simulation::Position position,
                               SDL_Color marker_color,SDL_Color cargo_color,
                               int marker_shift)->bool {
        const auto& courier=world_->courier(id);
        const auto visual_role=walker_visual_role(courier.role);
        const auto* visual=visual_role && walker_profile_ ?
            walker_profile_->find(*visual_role):nullptr;
        if (walker_visuals_active() && walker_sprites_ && visual) {
            const auto role_index=assets::walker_role_index(*visual_role);
            const auto pose=resolved_walker_pose(*world_,courier,*visual);
            const auto ground=camera_.world_to_screen(world_for(position));
            if (pose.frame) {
                if (!walker_sprites_->draw(*pose.frame,ground,camera_.zoom,*visual,*walker_profile_,
                    {static_cast<double>(layout_.map.x),static_cast<double>(layout_.map.y)},
                    {static_cast<double>(layout_.map.x+layout_.map.w),
                     static_cast<double>(layout_.map.y+layout_.map.h)},pose.clip_flip_x)) return false;
                const auto& frame=visual->frames[*pose.frame];
                const auto& image=walker_profile_->unique_images[frame.image_index];
                const auto transform=assets::walker_frame_transform(frame,image.width,pose.clip_flip_x);
                const double left=ground.x-transform.foot_x*camera_.zoom;
                const double top=ground.y-transform.foot_y*camera_.zoom;
                const bool visible=left+image.width*camera_.zoom>layout_.map.x &&
                    top+image.height*camera_.zoom>layout_.map.y &&
                    left<layout_.map.x+layout_.map.w &&
                    top<layout_.map.y+layout_.map.h;
                if (visible) {
                    ++walker_role_stats_[role_index].draws;
                    if (pose.moving && pose.direction)
                        walker_role_stats_[role_index].directions_drawn[
                            assets::direction_index(*pose.direction)]=true;
                }
                if (pose.loaded && debug_open_) {
                    const float size=static_cast<float>(std::max(5.0,8.0*camera_.zoom));
                    const SDL_FRect cargo{static_cast<float>(ground.x)+size*.3F,
                        static_cast<float>(ground.y)-size*1.5F,size*.6F,size*.6F};
                    if (!SDL_SetRenderDrawColor(renderer_,cargo_color.r,cargo_color.g,
                                                cargo_color.b,255) ||
                        !SDL_RenderFillRect(renderer_,&cargo)) return false;
                }
                ++last_courier_draws_;
                return true;
            }
            if (pose.fallback==WalkerFallback::UnmappedDirection) {
                ++walker_unmapped_fallbacks_;
                ++walker_role_stats_[role_index].fallback_unmapped;
            } else if (pose.fallback==WalkerFallback::InvalidEdge) {
                ++walker_invalid_edge_fallbacks_;
                ++walker_role_stats_[role_index].fallback_invalid_edge;
            }
            const SDL_Color missing=debug_open_ ? SDL_Color{255,90,60,255}:
                SDL_Color{126,126,116,255};
            if (courier.role==simulation::CourierRole::FireInspector) ++fire_inspector_fallback_draws_;
            if (food_market_visual(visual_role)) ++market_walker_fallback_draws_;
            if (visual_role==assets::WalkerVisualRole::Service) ++service_walker_fallback_draws_;
            if (visual_role==assets::WalkerVisualRole::HealthWorker) ++health_walker_fallback_draws_;
            if(agriculture_reconfiguration())if(const auto* mesh=agriculture_actor_mesh(
                AgricultureActorDomain::Courier,static_cast<std::uint64_t>(id))) {
                ++last_courier_draws_;
                return draw_agriculture_mesh(renderer_,*mesh,ground,camera_.zoom);
            }
            if (!draw_agent(position,missing,cargo_color,displayed_courier_cargo(*world_,courier),
                            marker_shift)) return false;
            return !debug_open_ || SDL_RenderDebugText(renderer_,static_cast<float>(ground.x)+5,
                static_cast<float>(ground.y)-20,"W?");
        }
        if(agriculture_reconfiguration())if(const auto* mesh=agriculture_actor_mesh(
            AgricultureActorDomain::Courier,static_cast<std::uint64_t>(id))) {
            ++last_courier_draws_;
            return draw_agriculture_mesh(renderer_,*mesh,camera_.world_to_screen(world_for(position)),camera_.zoom);
        }
        if(courier.role==simulation::CourierRole::OriginalFoodGrower || courier.role==simulation::CourierRole::OriginalSeasonalHempGrower) {
            if(!draw_agent(position,{102,196,132,255},cargo_color,displayed_courier_cargo(*world_,courier),marker_shift)) return false;
            const auto point=camera_.world_to_screen(world_for(position));
            return SDL_SetRenderDrawColor(renderer_,228,244,230,255) &&
                SDL_RenderDebugText(renderer_,static_cast<float>(point.x)+6,static_cast<float>(point.y)-18,
                    courier.role==simulation::CourierRole::OriginalSeasonalHempGrower ? "HempGrower*":"Grower*");
        }
        if (courier.role==simulation::CourierRole::SaltMineCourier || courier.role==simulation::CourierRole::SupplementCaravan) {
            if (!draw_agent(position,{194,181,152,255},cargo_color,displayed_courier_cargo(*world_,courier),0)) return false;
            const auto point=camera_.world_to_screen(world_for(position));
            return SDL_SetRenderDrawColor(renderer_,255,244,212,255) &&
                SDL_RenderDebugText(renderer_,static_cast<float>(point.x)+6,static_cast<float>(point.y)-18,
                    courier.role==simulation::CourierRole::SaltMineCourier ? "Salt*":"Spices*");
        }
        if (authored_food_cart(courier.role)) {
            if (!draw_agent(position,{235,188,110,255},cargo_color,displayed_courier_cargo(*world_,courier),0)) return false;
            const auto point=camera_.world_to_screen(world_for(position));
            return SDL_SetRenderDrawColor(renderer_,255,235,202,255) &&
                SDL_RenderDebugText(renderer_,static_cast<float>(point.x)+6,static_cast<float>(point.y)-18,
                    courier.role==simulation::CourierRole::OriginalWarehouseFood ? "FoodStore*":"Meals*");
        }
        if (courier.role==simulation::CourierRole::FireInspector) ++fire_inspector_fallback_draws_;
        if (food_market_visual(visual_role)) ++market_walker_fallback_draws_;
        if (visual_role==assets::WalkerVisualRole::Service) ++service_walker_fallback_draws_;
        if (visual_role==assets::WalkerVisualRole::HealthWorker) ++health_walker_fallback_draws_;
        if (!draw_agent(position,marker_color,cargo_color,displayed_courier_cargo(*world_,courier),marker_shift)) return false;
        if (debug_open_ && (courier.role==simulation::CourierRole::Food ||
                            courier.role==simulation::CourierRole::Service ||
                            courier.role==simulation::CourierRole::OriginalMusic ||
                            courier.role==simulation::CourierRole::OriginalAcrobat ||
                            courier.role==simulation::CourierRole::OriginalDrama ||
                            courier.role==simulation::CourierRole::FireInspector ||
                            courier.role==simulation::CourierRole::MarketPotteryInbound ||
                            courier.role==simulation::CourierRole::MarketFoodInbound ||
                            courier.role==simulation::CourierRole::MarketPotteryDistribution ||
                            courier.role==simulation::CourierRole::MarketFoodDistribution)) {
            const auto ground=camera_.world_to_screen(world_for(position));
            const char* label=courier.role==simulation::CourierRole::Food ? "F":
                courier.role==simulation::CourierRole::Service ? "S":
                courier.role==simulation::CourierRole::OriginalMusic ? "Mu":
                courier.role==simulation::CourierRole::OriginalAcrobat ? "Ac":
                courier.role==simulation::CourierRole::OriginalDrama ? "Dr":
                courier.role==simulation::CourierRole::FireInspector ? "FI":
                courier.role==simulation::CourierRole::MarketPotteryInbound ? "WP":
                courier.role==simulation::CourierRole::MarketFoodInbound ? "FF":
                courier.role==simulation::CourierRole::MarketPotteryDistribution ? "MP":"MF";
            return SDL_RenderDebugText(renderer_,static_cast<float>(ground.x)+5,
                                       static_cast<float>(ground.y)-20,label);
        }
        return true;
    };
    if (!simulation::production_profile(rules_)) {
        const auto position=world_->courier_position();
        if (position) {
            const auto ground=world_for(*position);
            instances.push_back({{ground.y,ground.x,scene::WorldVisualLayer::SandboxWalker,1},{},
                                 simulation::Object::Empty,simulation::CourierId::Clay,*position});
        }
    } else for (const auto& state:world_->couriers()) {
        if (!walker_live_visible(state)) continue;
        const auto position=world_->courier_position(state.id);
        if (!position) continue;
        const auto ground=world_for(*position);
        instances.push_back({{ground.y,ground.x,scene::WorldVisualLayer::SandboxWalker,
                              static_cast<std::uint32_t>(state.id)},{},
                             simulation::Object::Empty,state.id,*position});
    }
    if (playable_fishing() && world_->fishing_state()) for (const auto& boat:world_->fishing_state()->boats) {
        const auto position=world_->fishing_boat_position(boat.id);const auto ground=world_for(position);
        // A quay owns a bounded movement channel; boat lifetime identity stays distinct.
        DrawInstance instance{{ground.y,ground.x,scene::WorldVisualLayer::SandboxWalker,
            (UINT64_C(1)<<32)|static_cast<std::uint32_t>(boat.quay_id)},world_->building(boat.quay_id).cell,
            simulation::Object::Empty,simulation::CourierId::Clay,position};
        instance.boat=boat.id;instances.push_back(instance);
    }
    if (playable_hunting() && world_->hunting_state()) {
        const auto& state=*world_->hunting_state();
        for (const auto& hunter:state.hunters) {
            const auto position=world_->hunting_hunter_position(hunter.id);const auto ground=world_for(position);
            DrawInstance instance{{ground.y,ground.x,scene::WorldVisualLayer::SandboxWalker,
                (UINT64_C(2)<<32)|static_cast<std::uint32_t>(hunter.tent_id)},world_->building(hunter.tent_id).cell,
                simulation::Object::Empty,simulation::CourierId::Clay,position};
            instance.hunter=hunter.id;instance.hunting_cargo=hunter.cargo;instances.push_back(instance);
        }
        for (std::size_t i=0;i<state.animals.size();++i) {
            const auto& animal=state.animals[i];const auto position=world_->hunting_animal_position(animal.id);const auto ground=world_for(position);
            DrawInstance instance{{ground.y,ground.x,scene::WorldVisualLayer::SandboxWalker,
                (UINT64_C(3)<<32)|i},animal.current,simulation::Object::Empty,simulation::CourierId::Clay,position};
            instance.animal=animal.id;instance.hunting_species=animal.species;instances.push_back(instance);
        }
    }
    if (!road_start_ && !irrigation_start_ && !bridge_start_ && !ramp_start_ && hovered_ && tool_!=14 && tool_!=15 && tool_!=46 && tool_!=48 && tool_!=(simulation::production_profile(rules_) ? 5:4)) {
        const auto result=displayed_placement_preview(*hovered_);
        const auto object=tool_==2 ? simulation::Object::ClaySource:
            tool_==3 ? simulation::Object::Pottery:
            tool_==4 ? simulation::Object::Warehouse:
            tool_==7 ? simulation::Object::Household:
            tool_==8 ? simulation::Object::Farm:
            tool_==9 ? simulation::Object::ServicePost:
            tool_==16 ? simulation::Object::OriginalHempFarm:
            tool_==17 ? simulation::Object::OriginalHempField:
            tool_==18 ? simulation::Object::OriginalFoodFarm:
            tool_==19 ? simulation::Object::OriginalWheatField:
            tool_==20 ? simulation::Object::OriginalMilletField:
            tool_==43 ? simulation::Object::OriginalRiceField:
            tool_==44 ? simulation::Object::OriginalCabbageField:
            tool_==45 ? simulation::Object::OriginalSoybeanField:
            tool_==47 ? simulation::Object::OriginalIrrigationPump:
            tool_==49 ? simulation::Object::OriginalFishingQuay:
            tool_==50 ? simulation::Object::OriginalHuntersTent:
            tool_==51 ? simulation::Object::OriginalMill53:
            tool_==52 ? simulation::Object::OriginalFoodShop66:
            tool_==53 ? simulation::Object::OriginalSaltMine37:
            tool_==21 ? simulation::Object::OriginalAncestorShrine214:
            tool_==22 ? simulation::Object::OriginalWaterWell72:
            tool_==23 ? simulation::Object::OriginalDaoistShrine215:
            tool_==24 ? simulation::Object::OriginalBuddhistShrine217:
            tool_==25 ? simulation::Object::OriginalConfucianAcademy219:
            tool_==26 ? simulation::Object::OriginalMusicSchool211:
            tool_==27 ? simulation::Object::OriginalAcrobatSchool212:
            tool_==28 ? simulation::Object::OriginalDramaSchool213:
            tool_==42 ? simulation::Object::OriginalTheatre75:
            tool_==41 ? simulation::Object::OriginalElitePlot:
            industry_tool(tool_) ? industry_tool(tool_)->kind:

            tool_==13 ? simulation::Object::HealthPost:
            tool_==12 ? (original_influence_fixture() ? simulation::Object::OriginalInfluenceSource:simulation::Object::Well):
            tool_==11 ? simulation::Object::FireWatch:
            tool_==0 ? simulation::Object::Market:simulation::Object::Empty;
        const auto role=simulation::production_profile(rules_) ?
            visual_role(*hovered_,object,true):std::nullopt;
        const bool vacant_foundation=original_production_fixture() && object==simulation::Object::Household;
        if (result.accepted && (vacant_foundation || object==simulation::Object::Well || object==simulation::Object::OriginalInfluenceSource || object==simulation::Object::HealthPost ||
            agriculture_building_preview(object) ||
            (resolved_building_entry(*hovered_,object,true) && building_visuals_active() && building_sprite_) ||
            (role && building_visuals_active() && building_sprite_ &&
             building_profile_ && building_entry(*role)))) {
            const auto ground=building_visual_ground(*hovered_,object);
            instances.push_back({{ground.y,ground.x,scene::WorldVisualLayer::SandboxBuilding,
                                  std::numeric_limits<unsigned>::max()},*hovered_,object,
                                 simulation::CourierId::Clay,{},true});
        }
    }
    // Keep the existing logical front-cell order while lifting presentation.
    if (background_.elevated()) for (auto& instance:instances) {
        if(instance.ramp || instance.source_cell_ramp)continue;
        if(instance.bridge) {instance.key.depth=(double(instance.cell.x)+instance.cell.y-2.0*geometry_.border)*20.0+20.0;continue;}
        auto position=instance.position;
        if (instance.key.layer!=scene::WorldVisualLayer::SandboxWalker) {
            auto cell=instance.cell;
            if (instance.key.layer==scene::WorldVisualLayer::SandboxBuilding)
                cell=simulation::building_front_cell(rules_,world_->rule_version(),instance.object,cell);
            position={static_cast<double>(cell.x),static_cast<double>(cell.y)};
        }
        const double flat_y=(position.x+position.y-2*geometry_.border)*20.0+20.0;
        instance.key.depth+=flat_y-world_for(position).y;
        apply_original_field_order(instance);
    }
    // Sandbox roads are flat surfaces. Retain the historical Snapshot and F7
    // comparison paths, including their old shared road/object ordering.
    const bool road_ground_pass=unified_depth_ &&
        background_.landscape_mode()!=LandscapeDebugMode::Snapshot;
    const auto spatial_begin=road_ground_pass ?
        std::partition(instances.begin(),instances.end(),[](const DrawInstance& instance) {
            return instance.object==simulation::Object::Road;
        }):instances.begin();
    const auto road_ground_count=static_cast<std::size_t>(spatial_begin-instances.begin());
    const auto less=[](const DrawInstance& a,const DrawInstance& b) {
        return a.key<b.key;
    };
    std::sort(instances.begin(),spatial_begin,less);
    std::sort(spatial_begin,instances.end(),less);
    const auto draw_instance_body=[&](std::size_t index)->bool {
        const auto& instance=instances[index];
        if (instance.irrigation_ditch) {
            const bool wet=world_->irrigation_ditch_wet(instance.cell);
            const auto ground=camera_.world_to_screen(world_for({double(instance.cell.x),double(instance.cell.y)}));
            if (building_visuals_active() && building_profile_ && building_sprite_)
                if (const auto* art=assets::find_irrigation_ditch_visual(*building_profile_,instance.irrigation_variant,wet))
                    return building_sprite_->draw(ground,camera_.zoom,*building_profile_,*art);
            const auto top=world_for({double(instance.cell.x),double(instance.cell.y)});
            return draw_diamond({top.x,top.y-20},wet ? 50:150,wet ? 160:110,wet ? 230:65,true);
        }
        if(instance.source_cell_ramp) {
            const auto tint=instance.placement_preview?(source_cell_ramp_preview_.accepted?BridgeTint::Valid:
                source_cell_ramp_preview_.diagnostic.blocker==simulation::BuildBlocker::InsufficientFunds?
                    BridgeTint::Unaffordable:BridgeTint::Blocked):BridgeTint::Normal;
            return source_cell_ramp_presentation_.draw_part(renderer_,camera_,source_cell_ramp_ground(*instance.source_cell_ramp),
                *instance.source_cell_ramp,instance.ramp_front,background_.elevated(),tint);
        }
        if(instance.ramp) {
            const auto tint=instance.placement_preview?(ramp_preview_.accepted?BridgeTint::Valid:
                ramp_preview_.diagnostic.blocker==simulation::BuildBlocker::InsufficientFunds?BridgeTint::Unaffordable:BridgeTint::Blocked):BridgeTint::Normal;
            return ramp_presentation_.draw_part(renderer_,camera_,world_for({double(instance.ramp->endpoint_a.x),double(instance.ramp->endpoint_a.y)}),
                *instance.ramp,instance.ramp_half,instance.ramp_front,background_.elevated(),tint,
                instance.ramp_adjacency,road_visuals_active());
        }
        if(instance.bridge) {
            const auto& bridge=*instance.bridge;const auto cell=instance.cell;
            const double u=cell.x-double(geometry_.border),v=cell.y-double(geometry_.border);
            const scene::Point ground{(u-v)*40,(u+v)*20+20-(background_.elevated()?bridge.deck_height*40:0)};
            const auto tint=instance.placement_preview ? (bridge_preview_.accepted?BridgeTint::Valid:
                bridge_preview_.diagnostic.blocker==simulation::BuildBlocker::InsufficientFunds?BridgeTint::Unaffordable:BridgeTint::Blocked):BridgeTint::Normal;
            return draw_bridge_cell(renderer_,camera_,ground,bridge,cell,
                instance.bridge_front_rail?BridgePart::FrontRail:BridgePart::DeckAndBackRail,tint);
        }
        if (instance.key.layer!=scene::WorldVisualLayer::SandboxWalker) {
            if(!draw_object(instance.cell,instance.object,instance.placement_preview))return false;
            return instance.placement_preview || instance.object==simulation::Object::Road ||
                draw_agriculture_state(instance.cell,camera_.world_to_screen(building_visual_ground(instance.cell,instance.object)));
        }
        if (instance.hunter) {
            ++last_courier_draws_;
            if(agriculture_reconfiguration())if(const auto* mesh=agriculture_actor_mesh(AgricultureActorDomain::Hunter,instance.hunter->value))
                return draw_agriculture_mesh(renderer_,*mesh,camera_.world_to_screen(world_for(instance.position)),camera_.zoom);
            return draw_agent(instance.position,{202,151,72,255},{161,76,63,255},instance.hunting_cargo,0);
        }
        if (instance.animal) {
            if(agriculture_reconfiguration())if(const auto* mesh=agriculture_actor_mesh(AgricultureActorDomain::Animal,instance.animal->value))
                return draw_agriculture_mesh(renderer_,*mesh,camera_.world_to_screen(world_for(instance.position)),camera_.zoom);
            const auto p=camera_.world_to_screen(world_for(instance.position));const auto z=camera_.zoom;
            const bool bird=instance.hunting_species==simulation::HuntingSpecies::Pheasant76;
            const bool antelope=instance.hunting_species==simulation::HuntingSpecies::Antelope77;
            const SDL_FColor color=bird ? SDL_FColor{.70F,.30F,.22F,1}:antelope ? SDL_FColor{.80F,.66F,.38F,1}:SDL_FColor{.42F,.32F,.26F,1};
            const float w=float((bird ? 5:8)*z),h=float((antelope ? 10:6)*z);
            const SDL_Vertex points[]{{{float(p.x)-w,float(p.y)},color,{}},{{float(p.x),float(p.y)-h},color,{}},
                {{float(p.x)+w,float(p.y)},color,{}},{{float(p.x),float(p.y)+float(5*z)},color,{}}};
            constexpr int triangles[]{0,1,2,0,2,3};
            return SDL_RenderGeometry(renderer_,nullptr,points,4,triangles,6);
        }
        if (instance.boat) {
            if(agriculture_reconfiguration())if(const auto* mesh=agriculture_actor_mesh(AgricultureActorDomain::Boat,instance.boat->value)) {
                ++last_courier_draws_;
                return draw_agriculture_mesh(renderer_,*mesh,camera_.world_to_screen(world_for(instance.position)),camera_.zoom);
            }
            const auto& boats=world_->fishing_state()->boats;
            const auto boat=std::find_if(boats.begin(),boats.end(),[&](const auto& value){return value.id==*instance.boat;});
            if (boat==boats.end()) return true;
            const auto ground=camera_.world_to_screen(world_for(instance.position));
            const auto z=camera_.zoom;
            const std::array<scene::Point,5> points{{{-15,-3},{-8,6},{8,6},{16,-3},{0,-8}}};
            std::array<SDL_Vertex,5> vertices{};
            for (std::size_t i=0;i<points.size();++i) vertices[i]={{float(ground.x+points[i].x*z),float(ground.y+points[i].y*z)},{.48F,.30F,.15F,1.F},{}};
            constexpr int indices[]{0,1,4,1,2,4,2,3,4};
            if (!SDL_RenderGeometry(renderer_,nullptr,vertices.data(),5,indices,9) ||
                !SDL_SetRenderDrawColor(renderer_,224,210,174,255) ||
                !SDL_RenderLine(renderer_,float(ground.x),float(ground.y+2*z),float(ground.x),float(ground.y-17*z))) return false;
            if (boat->cargo>0) {
                const SDL_FRect cargo{float(ground.x+3*z),float(ground.y-5*z),float(5*z),float(4*z)};
                if (!SDL_SetRenderDrawColor(renderer_,115,184,198,255) || !SDL_RenderFillRect(renderer_,&cargo)) return false;
            }
            ++last_courier_draws_;
            return true;
        }
        const auto id=static_cast<unsigned>(instance.courier);
        const auto position=instance.position;
        if (!simulation::production_profile(rules_)) {
            return draw_agent(position,{255,255,255,255},{255,215,20,255},
                              world_->courier_cargo(),0);
        }
        const auto& courier=world_->courier(instance.courier);
        const auto pending=courier.route_pending;
        const SDL_Color color=debug_open_ ? (pending ? SDL_Color{255,120,40,255}:
            courier.role==simulation::CourierRole::Clay ?
                (id==1 ? SDL_Color{100,240,255,255}:SDL_Color{50,175,255,255}):
            id==2 ? SDL_Color{255,225,130,255}:
            id==3 ? SDL_Color{110,255,130,255}:
            courier.role==simulation::CourierRole::Food ? SDL_Color{235,200,70,255}:
            courier.role==simulation::CourierRole::Service ? SDL_Color{120,205,220,255}:
            courier.role==simulation::CourierRole::OriginalMusic ? SDL_Color{160,140,235,255}:
            courier.role==simulation::CourierRole::OriginalAcrobat ? SDL_Color{235,160,110,255}:
            courier.role==simulation::CourierRole::OriginalDrama ? SDL_Color{220,125,190,255}:
            courier.role==simulation::CourierRole::FireInspector ? SDL_Color{200,150,95,255}:
            courier.role==simulation::CourierRole::MarketPotteryInbound ? SDL_Color{205,145,90,255}:
            courier.role==simulation::CourierRole::MarketFoodInbound ? SDL_Color{180,165,70,255}:
            courier.role==simulation::CourierRole::MarketPotteryDistribution ? SDL_Color{210,125,120,255}:
            courier.role==simulation::CourierRole::MarketFoodDistribution ? SDL_Color{160,150,85,255}:
            SDL_Color{225,145,255,255}) :
            (pending ? SDL_Color{151,104,74,255}:
             courier.role==simulation::CourierRole::Clay ? SDL_Color{104,126,132,255}:
             courier.role==simulation::CourierRole::Pottery ? SDL_Color{143,121,95,255}:
             courier.role==simulation::CourierRole::Food ? SDL_Color{137,125,77,255}:
             courier.role==simulation::CourierRole::Service ? SDL_Color{105,120,126,255}:
             courier.role==simulation::CourierRole::OriginalMusic ? SDL_Color{123,112,170,255}:
             courier.role==simulation::CourierRole::OriginalAcrobat ? SDL_Color{172,121,88,255}:
             courier.role==simulation::CourierRole::OriginalDrama ? SDL_Color{166,99,143,255}:
             courier.role==simulation::CourierRole::FireInspector ? SDL_Color{132,110,85,255}:
             courier.role==simulation::CourierRole::MarketPotteryInbound ? SDL_Color{128,104,79,255}:
             courier.role==simulation::CourierRole::MarketFoodInbound ? SDL_Color{121,112,73,255}:
             courier.role==simulation::CourierRole::MarketPotteryDistribution ? SDL_Color{132,91,87,255}:
             courier.role==simulation::CourierRole::MarketFoodDistribution ? SDL_Color{112,105,72,255}:
             SDL_Color{112,132,108,255});
        const bool food_cargo=courier.role==simulation::CourierRole::Food ||
            courier.role==simulation::CourierRole::MarketFoodInbound ||
            courier.role==simulation::CourierRole::MarketFoodDistribution;
        const SDL_Color cargo=debug_open_ ? (courier.role==simulation::CourierRole::Clay ?
            SDL_Color{25,95,255,255}:food_cargo ?
            SDL_Color{240,190,30,255}:courier.role==simulation::CourierRole::Household ?
            SDL_Color{255,90,150,255}:SDL_Color{240,45,190,255}) :
            (courier.role==simulation::CourierRole::Clay ? SDL_Color{72,94,130,255}:
             food_cargo ? SDL_Color{153,132,68,255}:
             courier.role==simulation::CourierRole::Household ? SDL_Color{148,92,104,255}:
             SDL_Color{133,86,119,255});
        const int shift=walker_marker_shift(position,instance.courier);
        return draw_courier(instance.courier,position,color,cargo,shift);
    };
    const auto draw_instance=[&](std::size_t index) {
        if (!draw_instance_body(index)) return false;
        record_visual_hit(instances[index]); return true;
    };
    painter_stats_={};
    painter_stats_.stored_order_builds=background_.stored_order_builds();
    painter_stats_.road_ground_pass=road_ground_pass;
    painter_stats_.road_ground_items=road_ground_count;
    const auto replacement_for=[&](std::size_t i)->std::uint8_t {
        return background_.ground_replacement_role(i,road_ground_replacements_,
            static_cast<std::size_t>(world_->width()));
    };
    if(authored_terrain_sides_enabled_&&world_->ramps_supported()&&background_.elevated()&&
       background_.landscape_mode()!=LandscapeDebugMode::Snapshot)
        if(!authored_terrain_sides_.draw(renderer_,render_camera,
            background_.landscape_mode()==LandscapeDebugMode::Regenerated||
            background_.landscape_mode()==LandscapeDebugMode::WallsMonuments))return false;
    background_.begin_frame();
    for (std::size_t i=0;i<background_.draw_items().size();++i)
        if (replacement_for(i)!=1 && !background_.draw_ground_item(i,render_camera)) return false;
    // Valid new roads stay alpha-128 over their old ground. Draw that ground once
    // before the painter so its raised grass cannot overwrite an earlier road.
    if (road_start_ && road_preview_.valid && road_preview_.new_road_count)
        for (std::size_t i=0;i<background_.draw_items().size();++i)
            if (replacement_for(i)==2 && !background_.draw_item(i,render_camera)) return false;
    const auto draw_stored=[&](std::size_t i) {
        return replacement_for(i)!=0 || background_.draw_item(i,render_camera);
    };
    // The same prepared road raster/preview draws once, after the existing
    // Ground and preview backdrop, before any spatial object or walker.
    for (std::size_t i=0;i<road_ground_count;++i)
        if (!draw_instance(i)) return false;
    if (unified_depth_) {
        scene::WorldMergeStats stats;
        const auto spatial=std::span<const DrawInstance>{instances}.subspan(road_ground_count);
        if (!scene::merge_world_draw_streams(background_.draw_items(),spatial,
            draw_stored,
            [&](std::size_t i){return draw_instance(road_ground_count+i);},stats)) return false;
        static_cast<scene::WorldMergeStats&>(painter_stats_)=stats;
    } else {
        for (std::size_t i=0;i<background_.draw_items().size();++i)
            if (!draw_stored(i)) return false;
        painter_stats_.sandbox_items=instances.size();
        for (std::size_t i=0;i<instances.size();++i)
            if (!draw_instance(i)) return false;
    }
    if(hovered_)if(const auto* placement=agriculture_placement_inspection())
        for(std::size_t n=0;n<placement->work_area_count;++n) {
            const auto cell=placement->work_area[n];const auto top=world_for({double(cell.x),double(cell.y)});
            // Blue is only the actual parent's geometric work area. These
            // cells may contain bodies, terrain or current/begun actor claims.
            if(!draw_diamond({top.x,top.y-20},90,145,205,false))return false;
        }
    if(hovered_&&tool_==52)if(const auto* placement=processing_placement_inspection()) {
        for(std::size_t n=0;n<placement->adjacent_count;++n) {
            const auto cell=placement->adjacent_positions[n];if(!world_->in_bounds(cell))continue;
            const auto top=world_for({double(cell.x),double(cell.y)});
            if(!draw_diamond({top.x,top.y-20},90,145,205,false))return false;
        }
        for(std::size_t n=0;n<placement->market_count;++n)if(placement->markets[n].id==placement->focused_market||placement->markets[n].id==placement->chosen_parent) {
            const auto cell=placement->markets[n].cell;const auto top=world_for({double(cell.x),double(cell.y)});
            if(!draw_diamond({top.x,top.y-20},80,215,225,false))return false;
        }
    }
    if (original_irrigation()) {
        if (!draw_irrigation_overlay()) return false;
        if (irrigation_start_) {
            for (std::size_t i=0;i<irrigation_preview_.cells.size();++i) {
                const auto cell=irrigation_preview_.cells[i];const auto top=world_for({double(cell.x),double(cell.y)});
                const bool valid=irrigation_preview_.validation.accepted;
                if (valid && i<irrigation_preview_.variants.size() && building_visuals_active() && building_profile_ && building_sprite_)
                    if (const auto* art=assets::find_irrigation_ditch_visual(*building_profile_,irrigation_preview_.variants[i],false))
                        if (!building_sprite_->draw(camera_.world_to_screen(top),camera_.zoom,*building_profile_,*art,true)) return false;
                if (!draw_diamond({top.x,top.y-20},valid ? 65:235,valid ? 220:70,90,false)) return false;
            }
        } else if (hovered_ && (tool_==46 || tool_==48)) {
            const auto top=world_for({double(hovered_->x),double(hovered_->y)});
            const auto allowed=displayed_placement_preview(*hovered_).accepted;
            if (!draw_diamond({top.x,top.y-20},allowed ? 65:235,allowed ? 220:70,90,false)) return false;
        }
        if (hovered_ && tool_==47&&!advanced_food_logistics()) {
            const auto shape=original::pump_geometry(*hovered_,irrigation_orientation_);
            for (const auto cell:shape.water) {
                const auto top=world_for({double(cell.x),double(cell.y)});
                if (!draw_diamond({top.x,top.y-20},60,150,240,false)) return false;
            }
            for (const auto cell:shape.land) {
                const auto top=world_for({double(cell.x),double(cell.y)});
                if (!draw_diamond({top.x,top.y-20},220,190,90,false)) return false;
            }
        }
    }
    if (playable_fishing()) {
        const auto selected=selected_building();
        for (const auto& visual:fishing_visuals_) {
            const auto dock=world_for({double(visual.dock.x),double(visual.dock.y)});
            if (!draw_diamond({dock.x,dock.y-20},75,185,230,false)) return false;
            if (selected!=visual.quay_id) continue;
            if (!SDL_SetRenderDrawColor(renderer_,115,210,235,210)) return false;
            for (const auto& edge:visual.route) {
                const auto a=camera_.world_to_screen(edge.first),b=camera_.world_to_screen(edge.second);
                if (!SDL_RenderLine(renderer_,float(a.x),float(a.y),float(b.x),float(b.y))) return false;
            }
            if (visual.ground) {
                const auto point=world_for({double(visual.ground->x),double(visual.ground->y)});
                if (!draw_diamond({point.x,point.y-20},245,205,80,false)) return false;
            }
        }
        if (tool_==49 && fishing_preview_geometry_&&!advanced_food_logistics()) {
            for (const auto cell:fishing_preview_geometry_->water) {
                const auto p=world_for({double(cell.x),double(cell.y)});
                if (!draw_diamond({p.x,p.y-20},75,155,235,false)) return false;
            }
            for (const auto cell:fishing_preview_geometry_->land) {
                const auto p=world_for({double(cell.x),double(cell.y)});
                if (!draw_diamond({p.x,p.y-20},225,185,85,false)) return false;
            }
        }
    }
    if (playable_hunting()) {
        const auto selected=selected_building();
        for (const auto& visual:hunting_visuals_) if (selected==visual.tent_id) {
            if (!SDL_SetRenderDrawColor(renderer_,224,165,95,210)) return false;
            for (const auto& edge:visual.route) {
                const auto a=camera_.world_to_screen(edge.first),b=camera_.world_to_screen(edge.second);
                if (!SDL_RenderLine(renderer_,float(a.x),float(a.y),float(b.x),float(b.y))) return false;
            }
            for (const auto cell:{visual.habitat,visual.target}) if (cell) {
                const auto p=world_for({double(cell->x),double(cell->y)});
                if (!draw_diamond({p.x,p.y-20},220,170,95,false)) return false;
            }
        }
    }
    if (desirability_overlay_ && simulation::desirability_profile(rules_)) {
        SDL_BlendMode previous_blend=SDL_BLENDMODE_NONE;
        if (!SDL_GetRenderDrawBlendMode(renderer_,&previous_blend) ||
            !SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND)) return false;
        struct RestoreBlend {
            SDL_Renderer* renderer;
            SDL_BlendMode mode;
            ~RestoreBlend() { (void)SDL_SetRenderDrawBlendMode(renderer,mode); }
        } restore_blend{renderer_,previous_blend};
        for (const auto& b:world_->buildings()) if (b.placed && b.kind==simulation::Object::Household) {
            const auto score=world_->household_desirability(b.id);
            const auto color=housing_palette[static_cast<std::size_t>(simulation::desirability_level_cap(score))];
            for (const auto cell:simulation::building_footprint_cells(rules_,world_->rule_version(),b.kind,b.cell)) {
                const auto top=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
                if (!draw_diamond({top.x,top.y-20},color.r,color.g,color.b,true,color.a/255.0F)) return false;
            }
            if (debug_open_) {
                const auto ground=camera_.world_to_screen(building_visual_ground(b.cell,b.kind));
                if (!SDL_SetRenderDrawColor(renderer_,240,244,250,255) ||
                    !draw_text(ground.x,ground.y,std::to_string(score),80*layout_.scale)) return false;
            }
        }
    }
    if (water_overlay_ && simulation::water_profile(rules_)) {
        SDL_BlendMode previous=SDL_BLENDMODE_NONE;
        if (!SDL_GetRenderDrawBlendMode(renderer_,&previous) ||
            !SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND)) return false;
        bool ok=true;
        for (const auto& b:world_->buildings()) if (b.placed && b.kind==simulation::Object::Household) {
            const auto color=world_->household_has_water(b.id) ? SDL_Color{45,195,230,65}:SDL_Color{220,160,60,65};
            for (const auto cell:simulation::building_footprint_cells(rules_,world_->rule_version(),b.kind,b.cell)) {
                const auto top=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
                ok=draw_diamond({top.x,top.y-20},color.r,color.g,color.b,true,color.a/255.0F) && ok;
            }
        }
        if (!SDL_SetRenderDrawBlendMode(renderer_,previous) || !ok) return false;
    }
    if (health_overlay_ && simulation::health_profile(rules_)) {
        SDL_BlendMode previous;
        if (!SDL_GetRenderDrawBlendMode(renderer_,&previous) ||
            !SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND)) return false;
        bool ok=true;
        for (const auto& b:world_->buildings()) if (b.placed && b.kind==simulation::Object::Household) {
            const auto color=world_->household_sick(b.id) ? SDL_Color{196,90,70,65}:
                world_->household_health_protected(b.id) ? SDL_Color{90,155,130,55}:SDL_Color{200,156,69,55};
            for (const auto cell:simulation::building_footprint_cells(rules_,world_->rule_version(),b.kind,b.cell)) {
                const auto top=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
                ok=draw_diamond({top.x,top.y-20},color.r,color.g,color.b,true,color.a/255.0F) && ok;
            }
            if (debug_open_) {
                const auto ground=camera_.world_to_screen(building_visual_ground(b.cell,b.kind));
                ok=SDL_SetRenderDrawColor(renderer_,240,244,250,255) &&
                    draw_text(ground.x,ground.y,"Health "+std::to_string(world_->household_health_risk(b.id)),100*layout_.scale) && ok;
            }
        }
        if (!SDL_SetRenderDrawBlendMode(renderer_,previous) || !ok) return false;
    }
    if (service_overlay_ && simulation::service_profile(rules_)) {
        SDL_BlendMode previous;
        if (!SDL_GetRenderDrawBlendMode(renderer_,&previous) ||
            !SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND)) return false;
        bool ok=true;
        for (const auto& b:world_->buildings()) if (b.placed && b.kind==simulation::Object::Household) {
            const auto coverage=sandbox_ui::service_coverage(world_->ticks(),b.service_until_tick,b.demand_progress);
            const auto color=coverage.state==sandbox_ui::ServiceCoverageState::Covered ? SDL_Color{104,167,137,22}:
                coverage.state==sandbox_ui::ServiceCoverageState::ExpiringByDemand ? SDL_Color{203,157,75,22}:SDL_Color{184,100,83,22};
            const char* symbol=coverage.state==sandbox_ui::ServiceCoverageState::Covered ? "C":
                coverage.state==sandbox_ui::ServiceCoverageState::ExpiringByDemand ? "!":"X";
            for (const auto cell:simulation::building_footprint_cells(rules_,world_->rule_version(),b.kind,b.cell)) {
                const auto top=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
                const auto screen=camera_.world_to_screen(top);
                const double half_w=40*camera_.zoom,half_h=20*camera_.zoom;
                if (screen.x+half_w<layout_.map.x || screen.x-half_w>=layout_.map.x+layout_.map.w ||
                    screen.y+half_h<layout_.map.y || screen.y-half_h>=layout_.map.y+layout_.map.h) continue;
                ok=draw_diamond({top.x,top.y-20},color.r,color.g,color.b,true,color.a/255.0F) && ok;
            }
            const auto cell=simulation::building_front_cell(rules_,world_->rule_version(),b.kind,b.cell);
            const auto marker=camera_.world_to_screen(world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)}));
            if (layout_.map.contains(marker.x,marker.y))
                ok=SDL_SetRenderDrawColor(renderer_,236,239,228,255) &&
                    draw_text(marker.x-4*layout_.scale,marker.y-7*layout_.scale,symbol,12*layout_.scale) && ok;
        }
        if (!SDL_SetRenderDrawBlendMode(renderer_,previous) || !ok) return false;
    }
    if (!draw_original_house_overlay() || !draw_agriculture_routes() || !draw_bootstrap_fire_routes()) return false;
    if (selected_) {
        const auto owner=world_->building_owner_at(*selected_);
        if (owner) {
            const auto& building=world_->building(*owner);
            auto selected_cells=simulation::building_footprint_cells(rules_,world_->rule_version(),building.kind,building.cell);
            if (building.kind==simulation::Object::OriginalFishingQuay) {
                const auto found=std::find_if(fishing_visuals_.begin(),fishing_visuals_.end(),[&](const auto& row){return row.quay_id==*owner;});
                if (found!=fishing_visuals_.end()) selected_cells.assign(found->occupied.begin(),found->occupied.end());
            }
            for (const auto cell:selected_cells) {
                const auto top=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
                if (!draw_diamond({top.x,top.y-20},255,255,255,false)) return false;
            }
        } else {
            const auto top=world_for({static_cast<double>(selected_->x),
                                      static_cast<double>(selected_->y)});
            if (!draw_diamond({top.x,top.y-20},255,255,255,false)) return false;
        }
    }
    if (road_start_) {
        if (!road_preview_.valid) for (const auto cell:road_preview_.cells) {
            const auto top=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
            const bool blocked=sandbox_ui::road_cell_blocked(road_preview_,cell);
            if (!draw_diamond({top.x,top.y-20},blocked ? 245:151,
                blocked ? 60:161,blocked ? 65:121,true,blocked ? 0.65F:0.25F)) return false;
        }
        return true;
    }
    if(ramp_start_&&hovered_&&!(world_->source_cell_ramps_supported()?source_cell_ramp_preview_.geometry_valid:ramp_preview_.geometry_valid)) {
        const auto a=camera_.world_to_screen(world_for({double(ramp_start_->x),double(ramp_start_->y)}));
        const auto b=camera_.world_to_screen(world_for({double(hovered_->x),double(hovered_->y)}));
        if(!SDL_SetRenderDrawColor(renderer_,218,77,63,255)||!SDL_RenderLine(renderer_,float(a.x),float(a.y),float(b.x),float(b.y)))return false;
    }
    if(tool_==15&&hovered_&&!ramp_start_) {
        const auto c=*hovered_;const auto p=world_for({double(c.x),double(c.y)});
        const bool valid=world_->road_cell(c)&&!world_->map_permissions()->protected_original(c)&&
            !world_->map_permissions()->fixed_gate_at(c)&&!world_->bridge_at(c)&&!world_->ramp_endpoint(c);
        if(!draw_diamond({p.x,p.y-20},valid?70:210,valid?178:70,valid?205:63,false))return false;
    }
    if(bridge_start_) {
        if(hovered_ && !bridge_preview_.geometry_valid) {
            const auto from=camera_.world_to_screen(world_for({double(bridge_start_->x),double(bridge_start_->y)}));
            const auto to=camera_.world_to_screen(world_for({double(hovered_->x),double(hovered_->y)}));
            if(!SDL_SetRenderDrawColor(renderer_,230,65,65,220)||!SDL_RenderLine(renderer_,float(from.x),float(from.y),float(to.x),float(to.y)))return false;
            if(bridge_preview_.diagnostic.cell) {
                const auto blocked=*bridge_preview_.diagnostic.cell;
                const auto ground=world_for({double(blocked.x),double(blocked.y)});
                if(!draw_diamond({ground.x,ground.y-20},230,65,65,false))return false;
            }
        }
        return true;
    }
    if(tool_==14 && hovered_) {
        const auto cell=*hovered_;const auto ground=world_for({double(cell.x),double(cell.y)});
        // Cyan identifies a possible starting road, not an accepted span.
        // Complete geometry and price remain solely validate_bridge's decision.
        const auto* permissions=world_->map_permissions().get();
        const bool bank=world_->road_cell(cell) && permissions && permissions->road_allowed(cell) &&
            !permissions->protected_original(cell) && !permissions->fixed_gate_at(cell) &&
            !world_->bridge_at(cell) && !world_->bridge_bank_at(cell);
        return draw_diamond({ground.x,ground.y-20},bank?90:230,bank?200:65,bank?220:65,false);
    }
    if (hovered_ && tool_!=14 && tool_!=15 && tool_!=(simulation::production_profile(rules_) ? 5 : 4)) {
        const auto result=displayed_placement_preview(*hovered_);
        const auto object=tool_==2 ? simulation::Object::ClaySource:
            tool_==3 ? simulation::Object::Pottery:
            tool_==4 ? simulation::Object::Warehouse:
            tool_==7 ? simulation::Object::Household:
            tool_==8 ? simulation::Object::Farm:
            tool_==9 ? simulation::Object::ServicePost:
            tool_==16 ? simulation::Object::OriginalHempFarm:
            tool_==17 ? simulation::Object::OriginalHempField:
            tool_==18 ? simulation::Object::OriginalFoodFarm:
            tool_==19 ? simulation::Object::OriginalWheatField:
            tool_==20 ? simulation::Object::OriginalMilletField:
            tool_==43 ? simulation::Object::OriginalRiceField:
            tool_==44 ? simulation::Object::OriginalCabbageField:
            tool_==45 ? simulation::Object::OriginalSoybeanField:
            tool_==47 ? simulation::Object::OriginalIrrigationPump:
            tool_==49 ? simulation::Object::OriginalFishingQuay:
            tool_==50 ? simulation::Object::OriginalHuntersTent:
            tool_==51 ? simulation::Object::OriginalMill53:
            tool_==52 ? simulation::Object::OriginalFoodShop66:
            tool_==53 ? simulation::Object::OriginalSaltMine37:
            tool_==21 ? simulation::Object::OriginalAncestorShrine214:
            tool_==22 ? simulation::Object::OriginalWaterWell72:
            tool_==23 ? simulation::Object::OriginalDaoistShrine215:
            tool_==24 ? simulation::Object::OriginalBuddhistShrine217:
            tool_==25 ? simulation::Object::OriginalConfucianAcademy219:
            tool_==26 ? simulation::Object::OriginalMusicSchool211:
            tool_==27 ? simulation::Object::OriginalAcrobatSchool212:
            tool_==28 ? simulation::Object::OriginalDramaSchool213:
            tool_==42 ? simulation::Object::OriginalTheatre75:
            tool_==41 ? simulation::Object::OriginalElitePlot:
            industry_tool(tool_) ? industry_tool(tool_)->kind:

            tool_==13 ? simulation::Object::HealthPost:
            tool_==12 ? (original_influence_fixture() ? simulation::Object::OriginalInfluenceSource:simulation::Object::Well):
            tool_==11 ? simulation::Object::FireWatch:
            tool_==0 ? simulation::Object::Market:simulation::Object::Empty;
        const auto* entry=resolved_building_entry(*hovered_,object,true);
        if (object==simulation::Object::OriginalElitePlot) {
            // Future space is advisory only: buying the Plot claims four cells.
            // The authoritative sixteen-cell transaction runs at immigration.
            for (int dy=0;dy<4;++dy) for (int dx=0;dx<4;++dx) {
                if (dx<2 && dy<2) continue;
                const auto top=world_for({double(hovered_->x+dx),double(hovered_->y+dy)});
                if (!draw_diamond({top.x,top.y-20},219,178,93,false)) return false;
            }
        }
        auto preview_cells=simulation::building_footprint_cells(rules_,world_->rule_version(),object,*hovered_);
        if (object==simulation::Object::OriginalFishingQuay && fishing_preview_geometry_)
            preview_cells.assign(fishing_preview_geometry_->occupied.begin(),fishing_preview_geometry_->occupied.end());
        for (const auto cell:preview_cells) {
            const auto top=world_for({static_cast<double>(cell.x),static_cast<double>(cell.y)});
            const bool outline=result.accepted && ((original_production_fixture() && object==simulation::Object::Household) ||
                object==simulation::Object::Well || object==simulation::Object::OriginalInfluenceSource || object==simulation::Object::HealthPost ||
                (entry && building_visuals_active() && building_sprite_));
            if (!draw_diamond({top.x,top.y-20},result.accepted?70:255,
                result.accepted?245:65,result.accepted?100:65,!outline)) return false;
        }
    }
    // Keep diagnostic role letters/failed-cell marks above the overall
    // accepted/refused candidate tint, rather than covering them with it.
    return draw_shore_placement();
}
std::vector<simulation::BuildingId> SandboxView::placed_buildings() const {
    std::vector<simulation::BuildingId> result;
    for (const auto& b:world_->buildings()) if (b.placed) result.push_back(b.id);
    return result;
}
std::optional<simulation::BuildingId> SandboxView::selected_building() const {
    if (selected_walker_ && agriculture_reconfiguration()) {
        const auto& actor=world_->courier(*selected_walker_);
        if (actor.role==simulation::CourierRole::OriginalPlantationGrower) return actor.owner;
    }
    if (selected_walker_ && food_processing()) {
        const auto& actor=world_->courier(*selected_walker_);
        if (processing_food_courier(actor.role)) return actor.owner;
    }
    if(selected_walker_ && physical_food_growers()) {
        const auto& actor=world_->courier(*selected_walker_);
        if(actor.role==simulation::CourierRole::OriginalFoodGrower || actor.role==simulation::CourierRole::OriginalSeasonalHempGrower) return actor.owner;
    }
    if (selected_landscape_ || selected_walker_ || selected_hunting_animal_) return {};
    return selected_ ? world_->building_owner_at(*selected_) : std::nullopt;
}
const simulation::RoadConnectivityReport* SandboxView::road_connectivity_report() const {
    if (!world_ || !road_connectivity_report_ || road_connectivity_world_!=world_.get() ||
        road_connectivity_report_->road_revision!=world_->road_revision() ||
        road_connectivity_report_->command_sequence!=world_->command_sequence() ||
        selected_building()!=road_connectivity_report_->source.id) return nullptr;
    return &*road_connectivity_report_;
}
void SandboxView::request_road_connectivity_diagnosis() {
    const auto source=selected_building();
    if (!source) { last_message_="Select a courier's building, then press G"; return; }
    struct Pair { simulation::CourierId courier; simulation::BuildingId target; bool candidate; };
    std::vector<Pair> pairs;
    for (const auto& courier:world_->couriers()) {
        if (!courier.enabled || courier.owner!=*source) continue;
        auto targets=simulation::road_connectivity_targets(*world_,courier.id);
        const auto dispatch=world_->courier_dispatch_status(courier.id);
        const auto actual=dispatch.selected_target ? dispatch.selected_target:
            courier.phase!=simulation::CourierPhase::IdleAtWorkshop ?
                std::optional{courier.target}:std::nullopt;
        if (actual) {
            const auto found=std::find(targets.begin(),targets.end(),*actual);
            if (found!=targets.end()) std::rotate(targets.begin(),found,found+1);
        }
        for (const auto target:targets)
            pairs.push_back({courier.id,target,!actual || target!=*actual});
    }
    if (pairs.empty()) {
        road_connectivity_report_.reset();road_connectivity_courier_.reset();
        last_message_="No compatible target building; no road query performed";
        return;
    }
    auto chosen=pairs.begin();
    if (const auto* previous=road_connectivity_report()) {
        const auto found=std::find_if(pairs.begin(),pairs.end(),[&](const auto& pair) {
            return road_connectivity_courier_==pair.courier && previous->target.id==pair.target;
        });
        if (found!=pairs.end()) chosen=std::next(found)==pairs.end() ? pairs.begin():std::next(found);
    }
    auto report=simulation::diagnose_road_connectivity(*world_,*source,chosen->target);
    road_connectivity_report_=std::move(report);road_connectivity_world_=world_.get();
    road_connectivity_courier_=chosen->courier;
    road_connectivity_target_candidate_=chosen->candidate;
    ++road_connectivity_check_count_;
    panel_scroll_=0;inspector_hint_scroll_=0;income_open_=false;panel_open_=true;update_layout(true);
    last_message_=std::string("Road check: ")+
        simulation::road_connectivity_category_name(road_connectivity_report_->category)+
        "; G checks the next compatible target";
}
std::vector<std::string> SandboxView::road_connectivity_lines() const {
    const auto source=selected_building();
    if (!source) return {};
    const bool owns_courier=std::any_of(world_->couriers().begin(),world_->couriers().end(),
        [&](const auto& courier) { return courier.enabled && courier.owner==*source; });
    if (!owns_courier) return {};
    const auto* report=road_connectivity_report();
    if (!debug_open_) {
        const bool no_road=std::any_of(world_->couriers().begin(),world_->couriers().end(),[&](const auto& courier) {
            return courier.enabled && courier.owner==*source &&
                world_->courier_dispatch_status(courier.id).status==simulation::CourierDispatchStatus::NoRoad;
        });
        return no_road ? std::vector<std::string>{"F1, then G: check road connections"}:std::vector<std::string>{};
    }
    if (!report) return {"G: check roads to a compatible target","Checks run only when G is pressed."};
    const auto cell=[](simulation::Cell point) {
        return "("+std::to_string(point.x)+","+std::to_string(point.y)+")";
    };
    std::vector<std::string> lines{
        std::string(object_name(report->source.kind))+" #"+
            std::to_string(static_cast<unsigned>(report->source.id))+" -> "+
            object_name(report->target.kind)+" #"+std::to_string(static_cast<unsigned>(report->target.id)),
        road_connectivity_target_candidate_ ? "Candidate target; not a dispatch choice.":"Actual selected/current courier target.",
        std::string("Road check: ")+simulation::road_connectivity_category_name(report->category),
        "Source entrances: "+std::to_string(report->source.entrances.size())+
            " | Target: "+std::to_string(report->target.entrances.size()),
        "Transport components: "+std::to_string(report->components.size()),
        "Rule "+std::to_string(report->rule_version)+" | imported map policy "+std::to_string(report->policy_version),
        "Measured tick "+std::to_string(report->measured_tick)+" | road rev "+std::to_string(report->road_revision),
        "G: check next compatible target"};
    if (report->route) lines.push_back("Authoritative route: "+std::to_string(report->route->size())+" cells");
    for(const auto& r:report->ramps_on_route) {
        lines.push_back("Height transition via Sandbox Ramp #"+std::to_string(r.id.value));
        lines.push_back("Endpoints "+cell(r.endpoint_a)+" -> "+cell(r.endpoint_b)+" | heights "+std::to_string(r.height_a)+" -> "+std::to_string(r.height_b));
        lines.push_back("Paid $"+std::to_string(r.paid_cost)+" | authored edge; demolition unavailable");
    }
    for(const auto& bridge:report->bridges_on_route) {
        lines.push_back("Transport source: Sandbox bridge #"+std::to_string(bridge.id.value));
        lines.push_back(std::string("Bridge axis ")+(bridge.axis==simulation::BridgeAxis::StorageX?"X":"Y")+
            " | water length "+std::to_string(bridge.water_cells.size())+" | deck "+std::to_string(bridge.deck_height));
        lines.push_back("Banks "+cell(bridge.bank_a)+" -> "+cell(bridge.bank_b)+" | paid $"+std::to_string(bridge.paid_cost));
        lines.push_back("Longitudinal only; V1 whole-span removal unavailable.");
    }
    if (!report->unsupported_reason.empty()) lines.push_back(report->unsupported_reason);
    const auto add_endpoint=[&](const auto& endpoint,const char* label) {
        std::string footprint=std::string(label)+" footprint";
        for (const auto point:endpoint.footprint) footprint+=" "+cell(point);
        lines.push_back(std::move(footprint));
        for (const auto& entrance:endpoint.entrances)
            lines.push_back(std::string(label)+" entrance "+cell(entrance.building_cell)+" <-> "+cell(entrance.road_cell));
        for (const auto& entrance:endpoint.entrances) {
            const auto source=world_->transport_source(entrance.road_cell);
            lines.push_back("Transport source: "+std::string(simulation::transport_cell_source_name(source))+
                " at "+cell(entrance.road_cell));
        }
        for (std::size_t i=0;i<std::min<std::size_t>(2,endpoint.rejected_entrances.size());++i) {
            const auto& edge=endpoint.rejected_entrances[i];
            lines.push_back(std::string(label)+" rejected "+cell(edge.from.cell)+" -> "+cell(edge.to.cell));
            lines.push_back(std::string(simulation::road_connectivity_category_name(edge.category))+" | height "+
                std::to_string(edge.from.height)+" -> "+std::to_string(edge.to.height));
            if (!edge.reason.empty()) lines.push_back(edge.reason);
        }
        if (!endpoint.rejected_entrances.empty()) lines.push_back(std::string(label)+" rejected entrances: "+
            std::to_string(endpoint.rejected_entrances.size())+"; showing at most 2.");
    };
    add_endpoint(report->source,"Source");add_endpoint(report->target,"Target");
    const auto ids=[](const auto& components) {
        std::string text;
        for (const auto id:components) text+=(text.empty() ? "":" ")+std::to_string(id);
        return text.empty() ? "none":text;
    };
    lines.push_back("Source components: "+ids(report->source_components));
    lines.push_back("Target components: "+ids(report->target_components));
    for (std::size_t i=0;!report->route && i<std::min<std::size_t>(3,report->blocked_edges.size());++i) {
        const auto& edge=report->blocked_edges[i];
        lines.push_back(std::string(edge.candidate ? "Candidate edge ":"Blocked edge ")+
            cell(edge.from.cell)+" -> "+cell(edge.to.cell));
        lines.push_back(std::string(simulation::road_connectivity_category_name(edge.category))+" | height "+
            std::to_string(edge.from.height)+" -> "+std::to_string(edge.to.height));
        if (!edge.reason.empty()) lines.push_back(edge.reason);
        if (edge.from.protected_original || edge.to.protected_original)
            lines.push_back("Protected original cells on this edge.");
        if (edge.from.fixed_gate || edge.to.fixed_gate) lines.push_back("Fixed gate edge; existing passage rule applies.");
        if (edge.candidate_cell) lines.push_back("Candidate Road "+cell(*edge.candidate_cell)+(edge.place_road_allowed ?
            ": purchase allowed; full repair unproved.":": purchase rejected."));
    }
    if (!report->route && report->blocked_edge_count) lines.push_back("Blocked edges measured: "+
        std::to_string(report->blocked_edge_count)+"; showing at most 3. No unique repair claimed.");
    for (const auto& courier:report->couriers) if (road_connectivity_courier_==courier.id) {
        lines.push_back("Dispatch at check: "+std::string(simulation::courier_dispatch_status_name(courier.dispatch_status)));
        lines.push_back("Workers "+std::to_string(courier.workers_assigned)+"/"+std::to_string(courier.workers_required)+
            " | output stock "+std::to_string(courier.output_stock));
        lines.push_back(std::string("Phase ")+simulation::courier_phase_name(courier.phase)+
            " | cargo "+std::to_string(displayed_courier_cargo(*world_,courier))+" reserved "+
                std::to_string(displayed_courier_reservation(*world_,courier)));
        lines.push_back(courier.route_pending ? "Route pending: yes":"Route pending: no");
        lines.push_back("Selected dispatch target: "+(courier.selected_target ?
            std::to_string(static_cast<unsigned>(*courier.selected_target)):std::string("none")));
        lines.push_back("Route cache rev "+(courier.cached_revision==UINT64_MAX ? std::string("not prepared"):
            std::to_string(courier.cached_revision))+" | road rev "+std::to_string(courier.road_revision));
    }
    return lines;
}
bool SandboxView::fire_watch_selected() const {
    const auto id=selected_building();
    return id && world_->building(*id).kind==simulation::Object::FireWatch;
}
bool SandboxView::industry_inspector_selected() const {
    const auto id=selected_building();
    return original_production_fixture() && id && industry_kind(world_->building(*id).kind);
}
bool SandboxView::agriculture_inspector_selected() const {
    const auto id=selected_building();
    if (!original_agriculture() || !id) return false;
    return agriculture_inspection_kind(world_->building(*id).kind);
}
simulation::DemolitionStatus SandboxView::inspection_demolition_status(simulation::BuildingId id) const {
    if (!agriculture_reconfiguration()) return world_->demolition_status(id);
    const auto found=std::lower_bound(agriculture_demolition_status_.begin(),agriculture_demolition_status_.end(),id,
        [](const auto& row,auto wanted){return row.first<wanted;});
    if (found==agriculture_demolition_status_.end() || found->first!=id)
        throw std::logic_error("Agriculture demolition status was not prepared after World publication");
    return found->second;
}
void SandboxView::prepare_agriculture_inspection(bool force) {
    if (!world_ || !original_agriculture()) {
        agriculture_inspection_workers_.clear();
        agriculture_inspection_farm_roads_.clear();
        physical_grower_dispatch_status_.clear();
        seasonal_field_eligibility_.clear();
        agriculture_seasons_.clear();
        agriculture_calendar_lines_.clear();
        food_processing_lines_.clear();
        salt_mine_lines_.clear();
        food_warehouse_lines_.clear();
        advanced_food_lines_.clear();
        agriculture_demolition_status_.clear();demolition_inspections_.clear();demolition_inspection_world_=nullptr;
        agriculture_inspection_tick_=agriculture_inspection_sequence_=UINT64_MAX;
        return;
    }
    if (!force && agriculture_inspection_tick_==world_->ticks() &&
        agriculture_inspection_sequence_==world_->command_sequence()) return;
    agriculture_inspection_workers_.clear();
    food_processing_lines_.clear();
    salt_mine_lines_.clear();
    food_warehouse_lines_.clear();
    advanced_food_lines_.clear();
    agriculture_demolition_status_.clear();
    agriculture_inspection_farm_roads_.clear();
    physical_grower_dispatch_status_.clear();
    seasonal_field_eligibility_.clear();
    agriculture_inspection_workers_.reserve(world_->buildings().size());
    agriculture_seasons_.clear();auto& seasons=agriculture_seasons_;
    for (const auto& body:world_->buildings()) {
        if (!body.placed) continue;
        if (agriculture_reconfiguration()) agriculture_demolition_status_.emplace_back(body.id,world_->demolition_status(body.id));
        agriculture_inspection_workers_.emplace_back(body.id,world_->workers_assigned(body.id));
        if (advanced_food_logistics() && (body.kind==simulation::Object::Warehouse ||
            body.kind==simulation::Object::OriginalFoodShop66 || body.kind==simulation::Object::Market || simulation::original_house_kind(body.kind)))
            advanced_food_lines_.emplace_back(body.id,wrap_panel_lines(advanced_food_lines(*world_,body.id)));
        if (salt_spices_meals() && body.kind==simulation::Object::OriginalSaltMine37) {
            std::vector<std::string> lines={"Salt Mine37 #"+std::to_string(static_cast<unsigned>(body.id)),
                "AUTHORED2x2 source; native geometry and deposits UNKNOWN",
                "Workers "+std::to_string(inspection_workers_assigned(body.id))+"/"+std::to_string(world_->workforce_required(body.id)),
                std::string("Operation: ")+(body.operating_enabled ? "Running":"Paused"),
                world_->building_on_fire(body.id) ? "Mine on fire":"Mine not burning",
                "Full staff, operation, access and80 work ticks earn one Salt"};
            append_supplement_lines(*world_,body.id,lines);
            for (const auto& actor:world_->couriers()) if (actor.owner==body.id) {
                lines.push_back(std::string("Salt courier: ")+simulation::courier_phase_name(actor.phase)+
                    " | cargo "+std::to_string(actor.cargo)+" | return reserved "+std::to_string(actor.reserved));
                if (actor.route_pending) lines.push_back("Road interrupted; physical cargo and reservations retained");
            }
            salt_mine_lines_.emplace_back(body.id,wrap_panel_lines(lines));
        }
        if (food_warehouses() && !advanced_food_logistics() && body.kind==simulation::Object::Warehouse) {
            const auto status=world_->food_warehouse_status(body.id);
            const auto& food=*world_->processed_food_state();
            const auto own=std::find_if(food.stocks.begin(),food.stocks.end(),[&](const auto& row){return row.building_id==body.id;});
            if (own==food.stocks.end()) throw std::logic_error("Paid Food Warehouse lost its sole Food account");
            int held=0;for (const auto amount:status.amounts) held+=amount;
            simulation::ProcessedFoodAmounts incoming_by_kind{},return_by_kind{};
            for (const auto& trip:food.trips) for (std::size_t kind=0;kind<trip.loaded.size();++kind) {
                const auto cargo=trip.loaded[kind]-trip.delivered[kind]-trip.returned[kind];
                if (trip.target==body.id&&trip.phase==simulation::OriginalGoodsTransferPhase::Loaded) incoming_by_kind[kind]+=cargo;
                if (trip.source==body.id) return_by_kind[kind]+=cargo;
            }
            std::vector<std::string> rows{
                "Food Warehouse #"+std::to_string(static_cast<unsigned>(body.id)),
                "Status: "+status.blocker,
                "Food stock "+std::to_string(held)+"/"+std::to_string(status.capacity),
                "Incoming "+std::to_string(status.incoming)+" | return room "+std::to_string(status.return_reserved),
                "Food compartment:32 shared; intake4 per kind includes incoming and return room",
                "Goods and Auxiliary stock use their unchanged separate compartments",
                "AUTHORED Food storage and physical redistribution",
                "Raw -> Mill or Market; Dinners -> Food Shop; no direct House delivery"};
            for (std::size_t kind=0;kind<status.amounts.size();++kind) {
                rows.push_back(std::string(agriculture_food_name(kind,salt_spices_meals()))+" stock "+std::to_string(status.amounts[kind])+"/4 | incoming "+
                    std::to_string(incoming_by_kind[kind])+" | return room "+std::to_string(return_by_kind[kind]));
                rows.push_back("Arrived "+std::to_string(own->received[kind])+" | loaded "+std::to_string(own->departed[kind])+
                    " | returned "+std::to_string(own->returned[kind]));
            }
            const auto& histories=world_->food_warehouses_state()->warehouses;
            const auto history=std::find_if(histories.begin(),histories.end(),[&](const auto& row){return row.warehouse_id==body.id;});
            if (history==histories.end()) throw std::logic_error("Paid Food Warehouse lost its immutable receipt history");
            for (std::size_t kind=0;kind<status.amounts.size();++kind) {
                if (const auto& first=history->first_received[kind])
                    rows.push_back(std::string("First received ")+agriculture_food_name(kind,salt_spices_meals())+" tick "+std::to_string(first->tick)+
                        " | source #"+std::to_string(static_cast<unsigned>(first->source))+" | courier #"+
                        std::to_string(static_cast<unsigned>(first->transfer.courier_id))+":"+std::to_string(first->transfer.sequence));
                if (const auto& first=history->first_delivered[kind])
                    rows.push_back(std::string("First delivered ")+agriculture_food_name(kind,salt_spices_meals())+" tick "+std::to_string(first->tick)+
                        " | target #"+std::to_string(static_cast<unsigned>(first->target))+" | courier #"+
                        std::to_string(static_cast<unsigned>(first->transfer.courier_id))+":"+std::to_string(first->transfer.sequence));
            }
            if (status.courier) {
                const auto& courier=world_->courier(*status.courier);
                rows.push_back("Food courier #"+std::to_string(static_cast<unsigned>(courier.id))+": "+simulation::delivery_phase_name(courier.phase));
                rows.push_back("Actual Food cargo "+std::to_string(world_->original_food_cargo(courier.id))+"/4 | target #"+
                    std::to_string(static_cast<unsigned>(courier.target)));
                if (courier.phase!=simulation::CourierPhase::IdleAtWorkshop)
                    rows.push_back(std::string("Current destination: ")+object_name(world_->building(courier.target).kind)+" #"+
                        std::to_string(static_cast<unsigned>(courier.target)));
                rows.push_back(courier.route_pending ? "Road interrupted; cargo and reservations retained":"Prepared physical route; arrival required");
            }
            for (const auto& trip:food.trips) if (trip.source==body.id || trip.target==body.id) {
                rows.push_back("Food transfer #"+std::to_string(static_cast<unsigned>(trip.transfer.courier_id))+":"+
                    std::to_string(trip.transfer.sequence)+" | "+object_name(world_->building(trip.source).kind)+" #"+
                    std::to_string(static_cast<unsigned>(trip.source))+" -> "+object_name(world_->building(trip.target).kind)+" #"+
                    std::to_string(static_cast<unsigned>(trip.target)));
                for (std::size_t kind=0;kind<trip.loaded.size();++kind) if (trip.loaded[kind])
                    rows.push_back(std::string(agriculture_food_name(kind,salt_spices_meals()))+" loaded "+std::to_string(trip.loaded[kind])+
                        " | arrived "+std::to_string(trip.delivered[kind])+" | returned "+std::to_string(trip.returned[kind]));
            }
            rows.push_back("Stored Food grants no House quality; only accepted House arrivals do");
            food_warehouse_lines_.emplace_back(body.id,std::move(rows));
        }
        if (food_processing() && (body.kind==simulation::Object::OriginalMill53 || body.kind==simulation::Object::OriginalFoodShop66)) {
            const auto status=world_->food_processing_status(body.id);
            const auto& food_accounts=world_->processed_food_state()->stocks;
            const auto own=std::find_if(food_accounts.begin(),food_accounts.end(),[&](const auto& stock){return stock.building_id==body.id;});
            if (own==food_accounts.end()) throw std::logic_error("Paid processing body lost its sole Food account");
            const bool mill=body.kind==simulation::Object::OriginalMill53;
            std::vector<std::string> rows{object_name(body.kind)+std::string(" #")+std::to_string(static_cast<unsigned>(body.id)),
                "Status: "+status.blocker,
                "Workers "+std::to_string(agriculture_inspection_workers_.back().second)+"/"+std::to_string(world_->workforce_required(body.id)),
                "Paid footprint "+std::to_string(simulation::building_footprint(rules_,world_->rule_version(),body.kind).width)+"x"+
                    std::to_string(simulation::building_footprint(rules_,world_->rule_version(),body.kind).height),
                "AUTHORED recipes, units, work and physical logistics",
                "Original artwork unqualified; AUTHORED labelled body"};
            if (mill) {
                rows.push_back("Requested recipe grade "+std::to_string(status.requested_grade)+(salt_spices_meals() ? " | Shift-G changes 1..5":" | Shift-G changes 1..4"));
                rows.push_back(salt_spices_meals() ? "Grades1..4: distinct raw inputs; grade5 uses actual supplements":"GradeN recipe: N distinct input portions -> N same-grade Dinners28");
                rows.push_back(salt_spices_meals() ? "AUTHORED grade5:100 fully staffed ticks ->5 meals, quality100":"AUTHORED work:20 fully staffed ticks per ingredient");
                rows.push_back("Input priority: Wheat, Millet, Rice, Cabbage, Bean Curd, Fish, Meat");
                rows.push_back(status.active_grade ? "Active grade "+std::to_string(status.active_grade)+" | staffed work "+
                    std::to_string(status.work)+"/"+std::to_string(status.required_work):"Active recipe: none; no input debit");
                rows.push_back("Started "+std::to_string(status.started)+" | completed "+std::to_string(status.completed));
                rows.push_back("Actual staffed work total "+std::to_string(status.productive_ticks));
                rows.push_back(food_warehouses() ? "Ingredients share the sole Food authority with paid Warehouses":
                    "Ingredient lots are the sole Food stock; no Warehouse Food storage");
                for (std::size_t crop=0;crop<status.ingredients.size();++crop)
                    rows.push_back(std::string(agriculture_food_name(crop,salt_spices_meals()))+" input "+std::to_string(status.ingredients[crop])+
                        " | arrived "+std::to_string(own->received[crop])+" | consumed "+std::to_string(own->consumed[crop]));
                const auto& mills=world_->food_processing_state()->mills;
                const auto source=std::find_if(mills.begin(),mills.end(),[&](const auto& value){return value.mill_id==body.id;});
                if (source==mills.end()) throw std::logic_error("Paid Mill lacks processing history");
                std::optional<std::size_t> first_input;
                for (std::size_t resource=0;resource<source->first_ingredients.size();++resource)
                    if (source->first_ingredients[resource] && (!first_input || source->first_ingredients[resource]->tick<source->first_ingredients[*first_input]->tick)) first_input=resource;
                if (first_input) rows.push_back(std::string("First physical input ")+agriculture_food_name(*first_input,salt_spices_meals())+" at tick "+
                    std::to_string(source->first_ingredients[*first_input]->tick)+" from source #"+
                    std::to_string(static_cast<unsigned>(source->first_ingredients[*first_input]->source)));
                std::optional<std::size_t> first_recipe;
                for (std::size_t grade=0;grade<source->first_completions.size();++grade)
                    if (source->first_completions[grade] && (!first_recipe || source->first_completions[grade]->completed_tick<source->first_completions[*first_recipe]->completed_tick)) first_recipe=grade;
                if (first_recipe) rows.push_back("First completed grade "+std::to_string(*first_recipe+1)+" recipe at tick "+
                    std::to_string(source->first_completions[*first_recipe]->completed_tick));
                if (source->active) {
                    rows.push_back("Active batch #"+std::to_string(source->active->sequence)+" | inputs already debited once");
                    for (std::size_t crop=0;crop<source->active->ingredients.size();++crop) if (source->active->ingredients[crop])
                        rows.push_back(std::string("Committed ")+agriculture_food_name(crop,salt_spices_meals())+" "+std::to_string(source->active->ingredients[crop]));
                    if (salt_spices_meals()) for (std::size_t kind=0;kind<source->active->supplements.size();++kind)
                        if (source->active->supplements[kind]) rows.push_back(std::string("Committed ")+
                            (kind==0 ? "Salt ":"Spices ")+std::to_string(source->active->supplements[kind]));
                }
                for (std::size_t grade=0;grade<source->ingredients_consumed.size();++grade) {
                    std::uint64_t consumed=0;
                    for (const auto amount:source->ingredients_consumed[grade]) consumed+=amount;
                    rows.push_back("Grade "+std::to_string(grade+1)+" ingredients consumed "+std::to_string(consumed)+
                        " | recipes completed "+std::to_string(source->completed_by_grade[grade])+
                        " | meals "+std::to_string(source->completed_by_grade[grade]*(grade+1U)));
                }
                if (salt_spices_meals()) {
                    rows.push_back("Grade5 recipes completed "+std::to_string(source->grade5.completed)+
                        " | meals "+std::to_string(source->grade5.completed*5U));
                    for (std::size_t branch=0;branch<source->grade5.first_completions.size();++branch)
                        if (const auto& receipt=source->grade5.first_completions[branch])
                            rows.push_back(std::string("First grade5 ")+(branch==0 ? "four raw+Spices":"three raw+Salt+Spices")+
                                " completion tick "+std::to_string(receipt->completed_tick));
                }
                if (source->last_receipt) rows.push_back("Last recipe receipt #"+std::to_string(source->last_receipt->batch.sequence)+
                    " grade "+std::to_string(source->last_receipt->batch.grade)+" at tick "+std::to_string(source->last_receipt->completed_tick));
                else rows.push_back("Actual recipe receipt: none");
            } else {
                rows.push_back(status.parent_market ? "Bound paid Market #"+std::to_string(static_cast<unsigned>(*status.parent_market)):
                    "Bound Market missing; no meal authority");
                rows.push_back(advanced_food_logistics() ? "Shop and Market own separate physical meal stock; only real arrival credits Market":
                    "Shop owns meal stock; parent Market has no mirrored Dinners");
                rows.push_back("Market direct Food and Shop meals share one House demand");
                rows.push_back(salt_spices_meals() ? "House consumes Dinners grade1..5 before direct raw Food":"House consumes Dinners grade1..4 before direct raw Food");
                const auto& shops=world_->food_processing_state()->shops;
                const auto shop=std::find_if(shops.begin(),shops.end(),[&](const auto& value){return value.shop_id==body.id;});
                if (shop==shops.end()) throw std::logic_error("Paid Food Shop lost its immutable source receipts");
                std::optional<std::size_t> first_meal;
                for (std::size_t grade=0;grade<shop->first_meals.size();++grade)
                    if (shop->first_meals[grade] && (!first_meal || shop->first_meals[grade]->tick<shop->first_meals[*first_meal]->tick)) first_meal=grade;
                if (salt_spices_meals() && shop->first_grade5)
                    rows.push_back("First physical grade5 meal tick "+std::to_string(shop->first_grade5->tick));
                if (first_meal) rows.push_back("First physical meal grade "+std::to_string(*first_meal+1)+" at tick "+
                    std::to_string(shop->first_meals[*first_meal]->tick)+(food_warehouses() ? " from source #":" from Mill #")+
                    std::to_string(static_cast<unsigned>(shop->first_meals[*first_meal]->source)));
            }
            for (std::size_t grade=0;grade<status.meals.size();++grade)
                rows.push_back("Dinners28 grade "+std::to_string(grade+1)+" stock "+std::to_string(status.meals[grade])+
                    " | arrived "+std::to_string(own->received[7+grade])+" | departed "+std::to_string(own->departed[7+grade])+
                    " | returned "+std::to_string(own->returned[7+grade]));
            int held=0;for (const auto amount:status.ingredients) held+=amount;for (const auto amount:status.meals) held+=amount;
            rows.push_back("Shared Food stock "+std::to_string(held)+"/16 | inputs and meals use one capacity");
            rows.push_back("Incoming reserved "+std::to_string(status.incoming)+" | loaded return reserved "+std::to_string(status.return_reserved));
            rows.push_back("Processing output reserved "+std::to_string(status.processing_reserved));
            rows.push_back(salt_spices_meals() ? "Grade5:4 distinct raw+Spices1, else3 raw+Salt1+Spices1":
                "Grade5 unavailable: no earned Salt or Spices producer");
            rows.push_back(salt_spices_meals() ? "Parent binding and grade1..5 delivery policy are AUTHORED":
                "Parent binding and grade1..4 delivery policy are AUTHORED");
            if (salt_spices_meals() && mill) append_supplement_lines(*world_,body.id,rows);
            if (advanced_food_logistics() && !mill) {
                const auto found=std::find_if(advanced_food_lines_.begin(),advanced_food_lines_.end(),[&](const auto& row){return row.first==body.id;});
                if(found==advanced_food_lines_.end())throw std::logic_error("Food Shop logistics status was not prepared at publication");
                rows.insert(rows.end(),found->second.begin(),found->second.end());
            }
            for (const auto& courier:world_->couriers()) if (courier.owner==body.id) {
                rows.push_back(std::string("Food courier: ")+simulation::delivery_phase_name(courier.phase)+
                    " | actual cargo "+std::to_string(world_->original_food_cargo(courier.id)));
                if (courier.route_pending) rows.push_back("Road interrupted; cargo and reservations retained");
            }
            const auto& food=*world_->processed_food_state();
            for (const auto& trip:food.trips) if (trip.source==body.id || trip.target==body.id) {
                rows.push_back("Courier #"+std::to_string(static_cast<unsigned>(trip.transfer.courier_id))+" transfer #"+
                    std::to_string(trip.transfer.sequence)+" | source #"+
                    std::to_string(static_cast<unsigned>(trip.source))+" to #"+std::to_string(static_cast<unsigned>(trip.target)));
                for (std::size_t resource=0;resource<trip.loaded.size();++resource) if (trip.loaded[resource] || trip.delivered[resource] || trip.returned[resource])
                    rows.push_back(std::string(agriculture_food_name(resource,salt_spices_meals()))+" loaded "+std::to_string(trip.loaded[resource])+" | delivered "+
                        std::to_string(trip.delivered[resource])+" | returned "+std::to_string(trip.returned[resource]));
            }
            food_processing_lines_.emplace_back(body.id,std::move(rows));
        }
        if (multi_field_agriculture() && body.kind==simulation::Object::OriginalFoodFarm)
            agriculture_inspection_farm_roads_.emplace_back(body.id,!world_->building_entrances(body.id).empty());
        if (const auto status=world_->agriculture_season_status(body.id)) {
            seasons.push_back(*status);
            if(status->seasonal_production)
                seasonal_field_eligibility_.emplace_back(body.id,status->growing || status->harvest_allowed);
        }
    }
    if(physical_food_growers()) for(const auto& farm:world_->physical_food_growers_state()->farms)
        physical_grower_dispatch_status_.emplace_back(farm.farm_id,world_->courier_dispatch_status(farm.courier_id));
    const auto calendar=world_->agriculture_calendar();
    if (!calendar) throw std::logic_error("Agriculture World lost its sole calendar observation");
    const auto& position=calendar->position;
    const std::vector<std::string> common{
        "Elapsed cycle "+std::to_string(position.year)+" | Outer slot "+std::to_string(position.month),
        "Subslot "+std::to_string(position.step)+" | Phase "+std::to_string(position.phase)+" (next dispatch)",
        "AUTHORED World mapping v"+std::to_string(calendar->mapping_version)+" | Reference numeric slots"};
    agriculture_calendar_lines_.clear();
    for (const auto& body:world_->buildings()) {
        if (!body.placed || !agriculture_inspection_kind(body.kind)) continue;
        auto lines=common;
        if(seasonal_agriculture()) {
            lines={"Elapsed cycle "+std::to_string(position.year)+" | Outer slot "+std::to_string(position.month),
                "Subslot "+std::to_string(position.step)+" | Phase "+std::to_string(position.phase)+" (next dispatch)"};
        }
        if (agriculture_reconfiguration() && !hemp_reconfiguration()) {
            const auto status=inspection_demolition_status(body.id);
            lines.insert(lines.begin(),status.allowed ? "Reconfiguration: READY for confirmation":status.draining ?
                "Reconfiguration: DRAINING; physical settlement required":status.drain_supported ?
                "Reconfiguration: Drain available":"Reconfiguration: BLOCKED");
            lines.insert(lines.begin()+1,status.reason);
        }
        std::vector<original::ModelBuilding> models;
        for (const auto& status:seasons) {
            if (status.subject!=body.id && status.producer!=body.id) continue;
            if (!status.seasonal_production && std::find(models.begin(),models.end(),status.model)!=models.end()) continue;
            models.push_back(status.model);
            const auto& rule=original::season_rule(status.model);
            if(status.seasonal_production) {
                lines.push_back("Seasonal Model"+std::to_string(static_cast<unsigned>(status.model))+" #"+
                    std::to_string(static_cast<unsigned>(status.subject))+" | AUTHORED");
                if(irrigation_productivity())
                    append_irrigation_productivity_lines(lines,world_->irrigation_productivity_status(status.subject));
                lines.push_back(status.ready_expiry_tick ? "Ready crop expires before tick "+std::to_string(*status.ready_expiry_tick):
                    "No pending ready crop expiry");
                lines.push_back(status.next_opening_tick ? "Next growing opening tick "+std::to_string(*status.next_opening_tick):
                    "Next growing opening unavailable");
                lines.push_back("Growing slots "+seasonal_windows(rule));
                lines.push_back(status.growing ? "Actual growing window OPEN":"Off-season: productive work blocked");
                lines.push_back(status.harvest_allowed ? "Actual harvest window OPEN":"Actual harvest window closed");
                lines.push_back("Actual work "+std::to_string(status.productive_progress)+"/80"+
                    (status.harvest_ready ? " | READY":" | not ready"));
                if(status.model>=original::ModelBuilding::WheatField && status.model<=original::ModelBuilding::SoybeanField)
                    lines.push_back("At-field harvest work "+std::to_string(status.harvest_progress)+"/5");
                lines.push_back("Wasted work "+std::to_string(status.wasted_work)+" | expired ready "+std::to_string(status.expired_ready));
                lines.push_back(status.burning ? "Producer on fire":!status.operating ? "Producer paused":
                    !status.staffed ? "Producer understaffed":!status.road_connected ? "Producer road entrance missing":
                    "Producer staffed and operating");
                if(!irrigation_productivity())
                    lines.push_back(std::string("Actual water context ")+(status.water_available ? "wet":"dry")+" | yield inactive");
                lines.push_back("Only physical harvest/pickup and source return credit stock; loaded cargo survives seasons");
                lines.push_back("AUTHORED growing gate; Original period query is not its quantity callback veto");
                continue;
            }
            if (status.subject==body.id && !status.seasonal_production) {
                if(!status.seasonal_production)lines.push_back(status.authored_production_active ? "Actual AUTHORED adapter available":"Original productive quantity disabled");
                const bool plant=simulation::original_industry_plant(body.kind);
                if(status.productive_target && !status.seasonal_production)lines.push_back("Actual progress "+std::to_string(status.productive_progress)+"/"+
                    std::to_string(status.productive_target)+(plant ? status.harvest_ready ? " | ready":" | not ready":
                        " | automatic adapter harvest"));
                lines.push_back(status.burning ? "Producer on fire":!status.operating ? "Producer paused":
                    !status.staffed ? "Producer understaffed":!status.road_connected ? "Producer road entrance missing":
                    "Producer staffed and operating");
                if(original_irrigation())lines.push_back(std::string("Actual Ditch water ")+
                    (status.water_available ? "available":"unavailable")+
                    (status.yield_effect_active ? " | yield effect active":" | yield effect inactive"));
            }
            const auto label="Reference Model"+std::to_string(static_cast<unsigned>(status.model));
            lines.push_back(label+" starts "+reference_slots(rule.start_slots,rule.start_count)+
                " | ends "+reference_slots(rule.end_slots,rule.end_count));
            lines.push_back(std::string("Reference period ")+(status.reference_growing_period ? "inside":"outside")+
                (status.reference_growth_suppressed ? " | quantity callback suppressed":" | quantity callback not season-vetoed"));
            lines.push_back(status.seasonal_production ? "AUTHORED growing gate; Original period query is not its quantity callback veto":
                playable_agriculture() ? "Original seasons are reference only; AUTHORED cycle is independent":
                "Original seasonal production blocked by "+status.blocker);
        }
        if (models.empty()) lines.push_back("Paid field or plant required");
        lines.push_back(calendar->next_source_growth_tick ? "Next reference callback growth20 at tick "+std::to_string(*calendar->next_source_growth_tick):
            "Next reference growth20 unavailable");
        lines.push_back(calendar->next_irrigation_update_tick ? "Next irrigation27 callback at tick "+std::to_string(*calendar->next_irrigation_update_tick):
            "Irrigation callback inactive in this version");
        agriculture_calendar_lines_.emplace_back(body.id,std::move(lines));
    }
    agriculture_inspection_tick_=world_->ticks();
    agriculture_inspection_sequence_=world_->command_sequence();
    ++agriculture_inspection_prepare_count_;
}
bool SandboxView::prepare_production_actions(bool force) {
    auto id=selected_building();
    if(!world_||!advanced_food_logistics()||selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)id.reset();
    if(id&&supplement_binding_mill_&&world_->building(*id).kind==simulation::Object::OriginalMill53&&*id!=*supplement_binding_mill_)supplement_binding_mill_.reset();
    const bool same_owner=id&&production_actions_&&production_actions_->id==*id;
    const bool same_context=same_owner&&production_actions_world_==world_.get()&&production_actions_sequence_==world_->command_sequence()&&
        production_actions_road_==world_->road_revision()&&production_actions_funds_==world_->treasury()&&production_actions_pending_mill_==supplement_binding_mill_;
    if(!force&&same_context&&production_actions_tick_==world_->ticks())return false;
    if(!id) {const bool changed=production_actions_.has_value();production_actions_.reset();return changed;}
    const auto previous=production_actions_;production_actions_=ProductionActionDocument{*id,{}};
    const auto& body=world_->building(*id);using P=ProductionAction;
    const auto add=[&](P action,std::string label,simulation::Command command,std::optional<simulation::BuildingId> target={},bool gateway=false) {
        simulation::CommandResult result;
        bool reused=false;
        // A gateway check may prepare a building route. Reuse it across mere
        // ticks when the selected owner, topology, paid commands and Funds are
        // identical; no getter or drawing path performs this query.
        if(gateway&&!force&&same_context&&previous)for(const auto& row:previous->rows)
            if(row.second.action==action&&row.second.target==target){result.accepted=row.second.enabled;result.reason=row.second.reason;reused=true;break;}
        if(!reused)result=world_->validate(command);
        ProductionControl control{action,target,result.accepted,result.reason};
        production_actions_->rows.emplace_back(std::string(result.accepted?"[ ":"[unavailable: ")+label+"]"+
            (result.accepted?"":" "+result.reason),std::move(control));
    };
    if(body.placed&&body.kind==simulation::Object::OriginalMill53) {
        const auto& mills=world_->food_processing_state()->mills;
        const auto mill=std::find_if(mills.begin(),mills.end(),[&](const auto& row){return row.mill_id==*id;});
        for(unsigned grade=1;grade<=5;++grade)add(static_cast<P>(static_cast<unsigned>(P::Grade1)+grade-1),"Set grade "+std::to_string(grade)+(mill!=mills.end()&&mill->requested_grade==grade?" (selected)":""),simulation::set_mill_recipe(*id,static_cast<std::uint8_t>(grade)));
        const auto status=world_->supplement_status(*id);
        if(!status.gateway) {
            production_actions_->rows.push_back({"[Choose gateway / Shift-B: select a Warehouse next]",{P::ChooseGateway,{},true,{}}});
            for(const auto& warehouse:world_->buildings())if(warehouse.placed&&warehouse.kind==simulation::Object::Warehouse)
                add(P::BindGateway,"Bind Warehouse #"+std::to_string(static_cast<unsigned>(warehouse.id))+" / license 40 Funds",simulation::configure_supplement_import(*id,warehouse.id),warehouse.id,true);
        }
        add(P::ImportSpices,"Order 2 Spices / prepay 12 Funds",simulation::import_spices(*id));
    } else if(body.placed&&body.kind==simulation::Object::Warehouse) {
        add(P::WarehouseAutomatic,"Future: Automatic",simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Automatic));
        add(P::WarehouseMarkets,"Future: Markets",simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Markets));
        add(P::WarehouseHouses,"Future: Houses",simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Houses));
        for(const auto& other:world_->buildings())if(other.placed&&other.kind==simulation::Object::Warehouse&&other.id!=*id)
            add(P::WarehouseRelay,"Future: Relay to Warehouse #"+std::to_string(static_cast<unsigned>(other.id)),simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Relay,other.id),other.id);
        if(supplement_binding_mill_)add(P::BindGateway,"Bind for Mill #"+std::to_string(static_cast<unsigned>(*supplement_binding_mill_))+" / license 40 Funds",simulation::configure_supplement_import(*supplement_binding_mill_,*id),supplement_binding_mill_,true);
    } else if(body.placed&&body.kind==simulation::Object::OriginalFoodShop66) {
        add(P::ShopDirectHouse,"Future: direct House meals",simulation::set_shop_meal_route(*id,simulation::ShopMealRouteMode::DirectHouse));
        add(P::ShopParentMarket,"Future: bound parent Market",simulation::set_shop_meal_route(*id,simulation::ShopMealRouteMode::ParentMarket));
    }
    production_actions_world_=world_.get();production_actions_sequence_=world_->command_sequence();production_actions_road_=world_->road_revision();
    production_actions_tick_=world_->ticks();production_actions_funds_=world_->treasury();production_actions_pending_mill_=supplement_binding_mill_;
    return true;
}
std::vector<SandboxView::ProductionControl> SandboxView::production_controls() const {
    std::vector<ProductionControl> out;
    if(!advanced_food_logistics()||debug_open_||income_open_||!layout_.panel_open||selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)return out;
    if(production_actions_world_!=world_.get()||production_actions_tick_!=world_->ticks()||production_actions_sequence_!=world_->command_sequence()||
        production_actions_road_!=world_->road_revision()||production_actions_funds_!=world_->treasury()||production_actions_pending_mill_!=supplement_binding_mill_)return out;
    const auto id=selected_building();if(!id||!production_actions_||production_actions_->id!=*id)return out;
    for(const auto& row:production_actions_->rows)out.push_back(row.second);
    return out;
}
sandbox_ui::Rect SandboxView::production_action_rect(ProductionAction action,std::optional<simulation::BuildingId> target) const {
    if(production_controls().empty())return {};
    const auto id=selected_building();const auto panel=inspector_layout();std::size_t index=0;
    for(const auto& doc:production_inspections_)if(doc.id==*id)for(const auto& row:doc.rows)for(const auto& text:wrap_panel_lines({row.text})) {
        (void)text;const auto rect=panel.detail_row_rect(index++);
        if(row.action&&row.action->action==action&&row.action->target==target&&rect.h>0)return rect;
    }
    return {};
}
std::optional<SandboxView::ProductionControl> SandboxView::production_action_at(double x,double y) const {
    if(production_controls().empty())return {};
    const auto id=selected_building();const auto panel=inspector_layout();std::size_t index=0;
    for(const auto& doc:production_inspections_)if(doc.id==*id)for(const auto& row:doc.rows)for(const auto& text:wrap_panel_lines({row.text})) {
        (void)text;const auto rect=panel.detail_row_rect(index++);
        if(row.action&&rect.h>0&&rect.contains(x,y))return row.action;
    }
    return {};
}
void SandboxView::perform_production_action(const ProductionControl& control) {
    if(!input_focused_||walker_diagnostic_open_||!advanced_food_logistics())return;
    const auto id=selected_building();if(!id||selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)return;
    if(!control.enabled){last_message_=control.reason;return;}
    using P=ProductionAction;std::optional<simulation::Command> command;
    if(control.action>=P::Grade1&&control.action<=P::Grade5)command=simulation::set_mill_recipe(*id,static_cast<std::uint8_t>(static_cast<unsigned>(control.action)-static_cast<unsigned>(P::Grade1)+1));
    else switch(control.action) {
    case P::ChooseGateway:perform_action(sandbox_ui::Action::ConfigureSupplementImport);return;
    case P::BindGateway:
        if(control.target) {
            command=world_->building(*id).kind==simulation::Object::OriginalMill53?
                simulation::configure_supplement_import(*id,*control.target):simulation::configure_supplement_import(*control.target,*id);
        }
        break;
    case P::ImportSpices:command=simulation::import_spices(*id);break;
    case P::WarehouseAutomatic:command=simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Automatic);break;
    case P::WarehouseMarkets:command=simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Markets);break;
    case P::WarehouseHouses:command=simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Houses);break;
    case P::WarehouseRelay:if(control.target)command=simulation::set_warehouse_food_route(*id,simulation::WarehouseFoodRouteMode::Relay,*control.target);break;
    case P::ShopDirectHouse:command=simulation::set_shop_meal_route(*id,simulation::ShopMealRouteMode::DirectHouse);break;
    case P::ShopParentMarket:command=simulation::set_shop_meal_route(*id,simulation::ShopMealRouteMode::ParentMarket);break;
    default:break;
    }
    if(command) {const auto result=request_execute(*command);if(result.accepted&&control.action==P::BindGateway)supplement_binding_mill_.reset();}
    prepare_production_inspection(true);refresh_hover(true);
}
const simulation::CityStartGuidance* SandboxView::city_start_guidance() const {
    if(!world_||!hemp_reconfiguration()||city_start_world_!=world_.get()||!city_start_guidance_||
        city_start_guidance_->tick!=world_->ticks()||city_start_guidance_->command_sequence!=world_->command_sequence()||
        city_start_road_revision_!=world_->road_revision())return nullptr;
    return &*city_start_guidance_;
}
std::vector<std::string> SandboxView::prepared_fire_lines(simulation::BuildingId id) const {
    if(!city_start_guidance())return {};
    for(const auto& doc:fire_inspections_)if(doc.id==id)return doc.rows;
    return {};
}
bool SandboxView::FireFocusControl::same_target(const FireFocusControl& other) const {
    return kind==other.kind&&subject==other.subject&&destination==other.destination&&
        (kind==Kind::Building||actor.same_actor(other.actor));
}
void SandboxView::prepare_city_start_guidance(bool force) {
    if(!world_||!hemp_reconfiguration()){city_start_guidance_.reset();fire_inspections_.clear();fire_routes_.clear();city_start_world_=nullptr;return;}
    if(!force&&city_start_guidance())return;
    city_start_guidance_=simulation::inspect_city_start(*world_);city_start_world_=world_.get();city_start_road_revision_=world_->road_revision();
    fire_inspections_.clear();fire_routes_.clear();fire_routes_.reserve(simulation::Rules::fire_watch_limit);
    for(const auto& watch:city_start_guidance_->fire_watches)if(watch.visit) {
        const auto& courier=world_->courier(watch.visit->courier_id);FireRoute route;route.courier=courier.id;route.owner=courier.owner;route.target=courier.target;route.interrupted=courier.route_pending;
        if(courier.path_vertex<courier.path.size()) {
            const auto edges=std::min<std::size_t>(256,courier.path.size()-1-courier.path_vertex);
            route.segments.reserve(edges);
            for(std::size_t n=0;n<edges;++n){const auto a=courier.path[courier.path_vertex+n],b=courier.path[courier.path_vertex+n+1];
                const auto from=n==0?world_->courier_position(courier.id):std::optional<simulation::Position>{};
                route.segments.emplace_back(from?world_for(*from):world_for({double(a.x),double(a.y)}),world_for({double(b.x),double(b.y)}));}
        }
        fire_routes_.push_back(std::move(route));
    }
    const auto id=[](auto value){return std::to_string(static_cast<unsigned>(value));};
    for(const auto& body:city_start_guidance_->fire_buildings) {
        FireInspection doc;doc.id=body.id;
        const auto building_link=[&](simulation::BuildingId target,const std::string& title) {
            FireFocusControl control;control.kind=FireFocusControl::Kind::Building;control.subject=body.id;control.destination=target;
            control.label="[Inspect "+title+" #"+id(target)+"]";doc.rows.push_back(control.label);doc.controls.push_back(std::move(control));
        };
        const auto visit=[&](const simulation::StarterFireVisit& trip) {
            doc.rows.push_back(std::string(trip.phase==simulation::CourierPhase::Returning?"Inspector returning: #":"Inspector incoming: #")+id(trip.courier_id)+
                " | Watch #"+id(trip.owner)+" | retained target #"+id(trip.target));
            const auto destination=trip.phase==simulation::CourierPhase::Returning?trip.owner:trip.target;
            doc.rows.push_back("Current leg destination: #"+id(destination)+(trip.eta_tick?
                " | ETA tick "+std::to_string(*trip.eta_tick)+" / "+std::to_string(*trip.eta_remaining)+" simulation ticks":" | ETA unavailable; no usable saved path"));
            doc.rows.push_back("Route: "+std::string(trip.route_pending?"interrupted; repair the real road":trip.route_usable?"actual saved physical path":"no usable physical path")+
                " | remaining edges "+std::to_string(trip.remaining_edges)+" / edge progress "+std::to_string(trip.edge_progress)+"; a dispatch is not protection");
            doc.rows.push_back("Select Watch / target / Inspector for the saved route: cyan usable, amber interrupted; up to 256 remaining edges.");
            if(body.id!=trip.owner)building_link(trip.owner,"Watch");
            if(body.id!=trip.target)building_link(trip.target,"target");
            for(const auto& identity:demolition_focus_identities_)if(identity.courier==trip.courier_id) {
                FireFocusControl control;control.kind=FireFocusControl::Kind::Inspector;control.subject=body.id;control.destination=destination;control.actor=identity;
                control.actor.subject=body.id;control.label="[Inspect Inspector #"+id(trip.courier_id)+"]";
                doc.rows.push_back(control.label);doc.controls.push_back(std::move(control));break;
            }
        };
        doc.rows.push_back(std::string("Fire: ")+(body.burning?"burning / "+std::to_string(body.burn_remaining)+" ticks remaining":"not burning")+
            " | risk "+std::to_string(body.risk)+"/"+std::to_string(simulation::Rules::fire_risk_threshold));
        doc.rows.push_back(std::string("Protection: ")+(body.protected_now?std::to_string(body.protection_remaining)+" actual ticks remaining":"none; nearby or incoming Watches grant no protection"));
        doc.rows.push_back(body.next_ignition_tick?"Next unvisited fire: tick "+std::to_string(*body.next_ignition_tick)+
            " / "+std::to_string(*body.next_ignition_tick-world_->ticks())+" ticks if no further visit":"Next unvisited fire: beyond supported clock");
        if(!body.operating)doc.rows.push_back("Paused work still faces fire risk and installed upkeep.");
        if(body.burning)doc.rows.push_back("Natural expiry is not evidence that an Inspector extinguished this fire.");
        for(const auto& trip:body.incoming)visit(trip);
        for(const auto& watch:city_start_guidance_->fire_watches)if(watch.id==body.id) {
            doc.rows.push_back("Watch staff: "+std::to_string(watch.workers_assigned)+"/"+std::to_string(watch.workers_required)+
                " | operation "+(watch.operating?"on":"paused")+(watch.burning?" | Watch burning":""));
            doc.rows.push_back("Inspector task: "+watch.blocker);
            if(watch.visit)visit(*watch.visit);
            else doc.rows.push_back("Route: "+std::string(watch.road_connected?"connected entrance; ":"no road entrance; ")+watch.blocker);
        }
        fire_inspections_.push_back(std::move(doc));
    }
}
bool SandboxView::draw_bootstrap_fire_routes() {
    if(!city_start_guidance()||debug_open_||income_open_)return true;
    const auto selected=selected_building();
    SDL_Rect old{};const bool clipped=SDL_RenderClipEnabled(renderer_);if(!SDL_GetRenderClipRect(renderer_,&old))return false;
    struct Restore{SDL_Renderer* renderer;bool enabled;SDL_Rect clip;~Restore(){SDL_SetRenderClipRect(renderer,enabled?&clip:nullptr);}}restore{renderer_,clipped,old};
    const SDL_Rect clip{layout_.map.x,layout_.map.y,layout_.map.w,layout_.map.h};
    if(!SDL_SetRenderClipRect(renderer_,&clip))return false;
    for(const auto& route:fire_routes_)if(selected_walker_==route.courier||(!selected_walker_&&selected&&(*selected==route.owner||*selected==route.target))) {
        if(!SDL_SetRenderDrawColor(renderer_,route.interrupted?245:90,route.interrupted?170:205,route.interrupted?80:245,255))return false;
        for(const auto& [from,to]:route.segments){const auto a=camera_.world_to_screen(from),b=camera_.world_to_screen(to);
            if(!SDL_RenderLine(renderer_,static_cast<float>(a.x),static_cast<float>(a.y),static_cast<float>(b.x),static_cast<float>(b.y)))return false;}
    }
    return true;
}
std::vector<SandboxView::FireFocusControl> SandboxView::fire_focus_controls() const {
    std::vector<FireFocusControl> result;
    if(!city_start_guidance()||debug_open_||income_open_||!layout_.panel_open||!input_focused_||walker_diagnostic_open_||
        selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)return result;
    const auto selected=selected_building();if(!selected)return result;
    const auto doc=std::find_if(fire_inspections_.begin(),fire_inspections_.end(),[&](const auto& value){return value.id==*selected;});
    if(doc==fire_inspections_.end())return result;
    const bool house=original_house_inspector_active();const auto lines=house?original_house_section_lines():inspection_lines();
    const auto panel=inspector_layout();const auto content=house?original_house_content_rect():sandbox_ui::Rect{};
    for(std::size_t n=0;n<lines.size();++n)for(const auto& control:doc->controls)if(lines[n]==control.label) {
        auto current=control;
        current.rect=house?sandbox_ui::visible_text_row(content.y+static_cast<int>(n)*17*layout_.scale-original_house_scroll_,12*layout_.scale,content):panel.detail_row_rect(n);
        if(current.rect.h>0)result.push_back(std::move(current));
    }
    return result;
}
void SandboxView::focus_fire_control(const FireFocusControl& control) {
    const auto controls=fire_focus_controls();const auto current=std::find_if(controls.begin(),controls.end(),[&](const auto& row){return row.same_target(control);});
    if(current==controls.end())return;
    if(control.kind==FireFocusControl::Kind::Inspector){focus_courier_obligation(current->actor);last_message_="Inspecting the actual Inspector and saved route; no dispatch or protection grant";return;}
    const auto& body=world_->building(control.destination);if(!body.placed)return;
    cancel_gesture();clear_visual_selection();selected_=body.cell;tool_=5;income_open_=false;panel_open_=true;
    panel_scroll_=inspector_hint_scroll_=original_house_scroll_=0;bind_placement_parent_from_selection();update_layout(true);
    camera_.center_on(world_for({double(body.cell.x),double(body.cell.y)}));camera_.offset.x+=layout_.map.x;camera_.offset.y+=layout_.map.y;
    visual_frame_valid_=false;refresh_hover(true);last_message_="Inspecting actual fire source/target; no World action performed";
}
void SandboxView::prepare_production_inspection(bool force) {
    if(!world_||!advanced_food_logistics()) {production_inspections_.clear();production_courier_names_.clear();return;}
    force=prepare_production_actions(force)||force;
    if(!force&&production_inspection_tick_==world_->ticks()&&production_inspection_sequence_==world_->command_sequence())return;
    hemp_field_purchase_facts_.reset();
    if(hemp_reconfiguration())hemp_field_purchase_facts_=world_->inspect_agriculture_placement({simulation::CommandType::PlaceOriginalHempField,{0,0}});
    constexpr std::array types{simulation::CommandType::PlaceOriginalMill,simulation::CommandType::PlaceOriginalFoodShop,simulation::CommandType::PlaceOriginalSaltMine};
    for(std::size_t n=0;n<types.size();++n)processing_purchase_facts_[n]=world_->inspect_processing_placement({types[n],{0,0}});
    production_inspections_.clear();production_courier_names_.clear();
    for(const auto& courier:world_->couriers())production_courier_names_.emplace_back(courier.id,actual_goods_courier_name(*world_,courier));
    const auto supply=world_->workforce_supply(),required=world_->workforce_required(),used=world_->workforce_used();
    const auto calendar=world_->agriculture_calendar();const auto& food=*world_->processed_food_state();
    for(const auto& body:world_->buildings()) {
        if(!body.placed)continue;
        const auto* visual=agriculture_visual_state_.find(body.id);
        if(!visual&&body.kind!=simulation::Object::Market&&body.kind!=simulation::Object::OriginalSaltMine37)continue;
        ProductionInspection doc;doc.id=body.id;
        const auto add=[&](std::string text,std::optional<simulation::BuildingId> field={}){doc.rows.push_back({std::move(text),field});};
        const auto source=visual?visual->source:body.id;const auto& owner=world_->building(source);
        const auto supplement=(body.kind==simulation::Object::OriginalSaltMine37||body.kind==simulation::Object::OriginalMill53)?
            std::optional{world_->supplement_status(body.id)}:std::nullopt;
        const auto assigned=visual?visual->workers:inspection_workers_assigned(source);
        const auto need=visual?visual->required_workers:world_->workforce_required(source);
        const bool staffed=visual?visual->staffed:assigned>=need;
        const bool fire=visual?visual->burning:world_->building_on_fire(body.id);
        const bool operating=visual?visual->operating:body.operating_enabled;
        const char* title=normal_agriculture_name(body.kind);
        add(std::string(title)+" #"+std::to_string(static_cast<unsigned>(body.id)));
        add(std::string("Operation: ")+(fire?"Fire":!operating?"Paused":"Running")+(world_->agriculture_draining(body.id)?" / Draining":""));
        add("Workers assigned/required: "+std::to_string(assigned)+"/"+std::to_string(need));
        add("City workers: available "+std::to_string(supply)+" / required "+std::to_string(required)+" / assigned "+std::to_string(used));
        const auto account=std::find_if(food.stocks.begin(),food.stocks.end(),[&](const auto& row){return row.building_id==source;});
        simulation::ProcessedFoodAmounts incoming{},returning{};
        for(const auto& trip:food.trips)for(std::size_t kind=0;kind<trip.loaded.size();++kind) {
            const auto cargo=trip.loaded[kind]-trip.delivered[kind]-trip.returned[kind];
            if(trip.target==source&&trip.phase==simulation::OriginalGoodsTransferPhase::Loaded)incoming[kind]+=cargo;
            if(trip.source==source)returning[kind]+=cargo;
        }
        for(const auto& farm:world_->physical_food_growers_state()->farms)if(farm.farm_id==source&&farm.latest_trip&&!farm.latest_trip->returned_tick)
            returning[static_cast<std::size_t>(farm.latest_trip->crop)]+=static_cast<int>(simulation::physical_food_grower_reservations(&*world_->physical_food_growers_state(),source));
        for(const auto& boat:world_->fishing_state()->boats)if(boat.quay_id==source)returning[simulation::fishing_food_index]+=boat.reserved;
        for(const auto& hunter:world_->hunting_state()->hunters)if(hunter.tent_id==source)returning[simulation::hunting_food_index]+=hunter.reserved;
        if(account!=food.stocks.end()) {
            int raw=0,meals=0;for(std::size_t i=0;i<account->amounts.size();++i)(i<7?raw:meals)+=account->amounts[i];
            add("Food stock: raw "+std::to_string(raw)+", meals "+std::to_string(meals)+"; all 12 kinds below");
        } else {
            std::string held;
            const auto amount=[&](const char* name,int value){if(!held.empty())held+=" | ";held+=std::string(name)+" "+std::to_string(value);};
            for(const auto& stock:world_->original_goods_state()->stocks)if(stock.building_id==source)
                for(std::size_t kind=0;kind<stock.amounts.size();++kind)
                    if(stock.amounts[kind]||simulation::original_industry_goods::capacity(owner.kind,static_cast<original::Goods>(kind)))
                        amount(goods_names[kind],stock.amounts[kind]);
            std::array<bool,simulation::original_aux_material_count> relevant{};
            const auto material=[&](simulation::OriginalAuxMaterial kind){relevant[static_cast<std::size_t>(kind)]=true;};
            switch(owner.kind) {
            case simulation::Object::OriginalLoggingShed38:material(simulation::OriginalAuxMaterial::Wood);break;
            case simulation::Object::OriginalBronzeSmelter39:material(simulation::OriginalAuxMaterial::Wood);material(simulation::OriginalAuxMaterial::Bronze);break;
            case simulation::Object::OriginalBronzewareMaker42:material(simulation::OriginalAuxMaterial::Bronze);break;
            case simulation::Object::OriginalLacquerwareMaker44:material(simulation::OriginalAuxMaterial::Wood);material(simulation::OriginalAuxMaterial::Lacquer);break;
            case simulation::Object::OriginalPaperMaker45:material(simulation::OriginalAuxMaterial::Paper);break;
            case simulation::Object::OriginalWeaver47:case simulation::Object::OriginalSilkwormShed239:material(simulation::OriginalAuxMaterial::RawSilk);break;
            case simulation::Object::OriginalLacquerRefinery238:material(simulation::OriginalAuxMaterial::Lacquer);break;
            default:break;
            }
            for(const auto& stock:world_->original_production_state()->industry.auxiliary)if(stock.building_id==source)
                for(std::size_t kind=0;kind<stock.amounts.size();++kind)if(stock.amounts[kind]||relevant[kind])amount(aux_names[kind],stock.amounts[kind]);
            if(body.kind==simulation::Object::OriginalSaltMine37)amount("Salt",supplement->held[0]);
            if(!held.empty())add("Stock: "+held);
        }
        if(hemp_reconfiguration()&&(body.kind==simulation::Object::OriginalHempFarm||body.kind==simulation::Object::OriginalHempField))
            for(const auto& epoch:world_->hemp_reconfiguration_state()->epochs)
                if((body.kind==simulation::Object::OriginalHempFarm&&epoch.farm_id==body.id)||epoch.field_id==body.id) {
                    const auto view=world_->hemp_field_epoch_view(epoch.field_id);
                    if(!view)throw std::logic_error("Paid Hemp field lost its prepared epoch inspection");
                    const auto child=world_->building(epoch.field_id).placed?std::optional{epoch.field_id}:std::nullopt;
                    add("Field #"+std::to_string(static_cast<unsigned>(epoch.field_id))+(view->closed?" closed":" active")+
                        " | actual growth work "+std::to_string(view->counters.productive_ticks)+
                        " | picked "+std::to_string(view->counters.picked)+" | source returns "+std::to_string(view->counters.returned),child);
                }
        std::string activity=visual?agriculture_visual::phase_name(visual->phase):"Waiting for physical deliveries";
        if(body.kind==simulation::Object::OriginalSaltMine37)activity=supplement->mined>=simulation::salt_mine_deposit?"Finite Salt deposit exhausted":
            "Mining: "+std::to_string(supplement->mining_progress)+"/80 fully staffed ticks; "+supplement->blocker;
        if(visual&&visual->cargo)activity="Loaded return: cargo "+std::to_string(visual->cargo)+" on worker; not source stock";
        else if(visual&&body.kind==simulation::Object::OriginalSaltMine37)activity="Mining progress "+std::to_string(visual->progress)+"/80 | "+supplement->blocker;
        else if(visual&&visual->working&&visual->target)activity=std::string(body.kind==simulation::Object::OriginalFoodFarm||source!=body.id?"At-field work ":"Production work ")+std::to_string(visual->progress)+"/"+std::to_string(visual->target);
        else if(visual&&visual->working&&body.kind==simulation::Object::OriginalIrrigationPump)activity="Supplying connected paid Ditches";
        if(visual&&!visual->cargo&&visual->harvest_target)activity=std::string(visual->working?"Harvest work ":"Ready crop; harvest work ")+std::to_string(visual->harvest_progress)+"/"+std::to_string(visual->harvest_target)+"; not received stock";
        if(body.kind==simulation::Object::OriginalFoodFarm&&visual&&!visual->cargo)
            for(const auto& farm:world_->physical_food_growers_state()->farms)if(farm.farm_id==source&&farm.latest_trip&&!farm.latest_trip->returned_tick) {
                const auto& trip=*farm.latest_trip;
                if(trip.phase==simulation::PhysicalFoodGrowerPhase::Outward)activity="Grower travelling to Field #"+std::to_string(static_cast<unsigned>(trip.field_id));
                else if(trip.phase==simulation::PhysicalFoodGrowerPhase::Waiting)activity="At-field wait: "+std::to_string(trip.wait_left)+" sim ticks remain";
                else if(trip.phase==simulation::PhysicalFoodGrowerPhase::Returning)activity="Empty Grower return; no crop received";
                else if(const auto* field=agriculture_visual_state_.find(trip.field_id);field&&field->harvest_target)
                    activity=std::string(visual->blocked?"At field; harvest waiting ":"Harvest work ")+std::to_string(field->harvest_progress)+"/"+std::to_string(field->harvest_target)+"; not received stock";
                else if(visual->blocked)activity="At field; growth waiting on actual work blocker";
            }
        add("Activity: "+activity);
        std::vector<simulation::AgricultureSeasonStatus> seasons;
        for(const auto& season:agriculture_seasons_)if(world_->building(season.subject).placed&&
            (body.id==source?season.producer==source:season.subject==body.id))seasons.push_back(season);
        const bool no_field=body.kind==simulation::Object::OriginalFoodFarm&&std::none_of(world_->agriculture_fields().begin(),world_->agriculture_fields().end(),[&](const auto& field){return field.farm_id==body.id&&world_->building(field.field_id).placed;});
        const bool no_hemp_field=body.kind==simulation::Object::OriginalHempFarm&&std::none_of(world_->original_production_state()->hemp_farms.begin(),world_->original_production_state()->hemp_farms.end(),[&](const auto& farm){return farm.farm_id==body.id&&farm.field_id&&world_->building(*farm.field_id).placed;});
        std::optional<std::uint64_t> next_opening;bool open=false;
        for(const auto& season:seasons) {open=open||season.growing||season.harvest_allowed;if(season.next_opening_tick&&(!next_opening||*season.next_opening_tick<*next_opening))next_opening=season.next_opening_tick;}
        std::string next="Wait for physical deliveries; inspect the current route below";
        if(body.kind==simulation::Object::OriginalSaltMine37)next=supplement->mined>=simulation::salt_mine_deposit?
            "Deposit exhausted; no automatic Salt regeneration":supplement->physical_cargo?
            "Wait for the actual Salt delivery or return; cargo is not received Mill stock":
            supplement->blocker=="Actual staffed mining; Salt requires physical Mill arrival"?
            "Continue eligible mining; Salt reaches a Mill only by physical delivery":supplement->blocker;
        if(visual) {
            if(body.kind==simulation::Object::OriginalSaltMine37) {
                if(visual->blocked)next=supplement->blocker;
            } else if(visual->blocked)next="Resolve the blocker below before the next production step";
            else if(visual->returning)next="Wait for the worker to return before the next trip";
            else if(visual->harvest_target)next="Continue harvest work; wait for pickup and return";
            else if(body.kind==simulation::Object::OriginalHempFarm||body.kind==simulation::Object::OriginalHempField||simulation::original_industry_plant(body.kind))
                next=visual->phase==agriculture_visual::Phase::Ready?"Wait for a Grower to pick up the ready crop":"Growing; wait for crop readiness";
            else if(body.kind==simulation::Object::OriginalTeaCuringShed237||body.kind==simulation::Object::OriginalLacquerRefinery238||body.kind==simulation::Object::OriginalSilkwormShed239)
                next="Wait for a ready plant, pickup and source return";
            else if(body.kind==simulation::Object::OriginalIrrigationPump) {
                const auto pump=std::find_if(irrigation_pump_display_.begin(),irrigation_pump_display_.end(),[&](const auto& row){return row.first==body.id;});
                const bool connected=pump!=irrigation_pump_display_.end()&&std::any_of(world_->irrigation_state()->ditches.begin(),world_->irrigation_state()->ditches.end(),[&](const auto& ditch){
                    return std::find(pump->second.seeds.begin(),pump->second.seeds.end(),ditch.cell)!=pump->second.seeds.end();});
                next=!connected?"Build paid Ditches from a Pump outflow seed to a crop":visual->working?
                    "Keep the Pump operating; connected paid Ditches receive water":"Wait for the next water update; keep the Pump eligible";
            }
            else if(visual->working)next="Continue production; wait for the next finished output";
            else if(visual->output)next="Wait for the next physical pickup or delivery";
            else next="Wait for supply or the next production step";
        }
        if(fire)next="Restore fire coverage; ongoing physical returns retain their cargo";
        else if(!operating)next="Resume work when ready; pause does not discard loaded returns";
        else if(no_field||no_hemp_field)next="Buy a bound paid Field; source staff and season are also required";
        else if(!staffed)next="Allow immigration; inspect House needs or adjust High/Normal/Low priority";
        else if(visual&&!visual->road_connected&&body.kind!=simulation::Object::OriginalIrrigationPump)next="Restore a legal source road entrance";
        else if(!seasons.empty()&&!open&&next_opening)next="Seasonal rest; next growing window in "+std::to_string(*next_opening>world_->ticks()?*next_opening-world_->ticks():0)+" sim ticks";
        if(visual&&visual->cargo)next=visual->worker&&world_->courier(*visual->worker).route_pending?
            "Repair the actual return route; loaded cargo is retained":"Wait for actual source return; harvested cargo is not yet inventory";
        add("Next: "+next);
        if(visual) {
            if(visual->blockers.empty())add("Blocker: none observed");
            else for(std::size_t n=0;n<visual->blockers.size();++n)add(std::string(n?"Also: ":"Blocker: ")+visual->blockers[n]);
            if(visual->draining)add("Drain: new cycles stopped; physical settlement is still required");
            add("Priority: "+std::string(simulation::workforce_priority_name(owner.workforce_priority))+"; change with the separate priority controls");
        }
        if(production_actions_&&production_actions_->id==body.id)for(const auto& row:production_actions_->rows)
            if(body.kind!=simulation::Object::OriginalMill53||row.second.action<=ProductionAction::Grade5)doc.rows.push_back({row.first,{},row.second});
        if(body.kind==simulation::Object::OriginalMill53) {
            const auto& mills=world_->food_processing_state()->mills;
            const auto mill=std::find_if(mills.begin(),mills.end(),[&](const auto& row){return row.mill_id==body.id;});
            if(mill!=mills.end()) {
                add("Future recipe: grade "+std::to_string(mill->requested_grade)+"; click a grade above / Shift-G cycles");
                unsigned distinct=0;std::string ingredients;
                if(account!=food.stocks.end())for(std::size_t kind=0;kind<7;++kind)if(account->amounts[kind]>0) {
                    ++distinct;if(!ingredients.empty())ingredients+=", ";ingredients+=agriculture_food_name(kind);
                }
                add("Available distinct raw ingredients: "+std::to_string(distinct)+" / 7"+(ingredients.empty()?" (none)":": "+ingredients));
                if(mill->requested_grade<5)add("Missing distinct raw ingredients: "+std::to_string(mill->requested_grade>distinct?mill->requested_grade-distinct:0)+"; actual available kinds are selected at commitment");
                else {
                    add("Grade 5 requires 4 distinct raw + Spices 1, or 3 distinct raw + Salt 1 + Spices 1");
                    add("Missing for 4-raw recipe: raw kinds "+std::to_string(distinct<4?4-distinct:0)+" / Spices "+std::to_string(supplement->held[1]>0?0:1));
                    add("Missing for salted recipe: raw kinds "+std::to_string(distinct<3?3-distinct:0)+" / Salt "+std::to_string(supplement->held[0]>0?0:1)+" / Spices "+std::to_string(supplement->held[1]>0?0:1));
                }
                if(mill->active) add("Committed batch: grade "+std::to_string(mill->active->grade)+" | staffed work "+std::to_string(mill->active->work)+"/"+std::to_string(unsigned(mill->active->grade)*simulation::food_processing_work_per_ingredient)+"; changing the future recipe retains these paid ingredients");
                else add("No committed batch; recipe selection creates no ingredients or meals");
                add("Output: physical Mill courier to a Food Shop or eligible Food Warehouse; a completed batch is not House delivery");
            }
        }
        if(supplement) {
            if(body.kind==simulation::Object::OriginalSaltMine37)add("Finite Salt: mined "+std::to_string(supplement->mined)+"/"+std::to_string(simulation::salt_mine_deposit)+" | deposit remaining "+std::to_string(simulation::salt_mine_deposit-supplement->mined)+" | storage limit "+std::to_string(simulation::salt_mine_capacity));
            else {
                add("Supplements accepted stock: Salt "+std::to_string(supplement->held[0])+" / Spices "+std::to_string(supplement->held[1])+" | incoming Salt "+std::to_string(supplement->incoming[0])+" / Spices "+std::to_string(supplement->incoming[1]));
                add("Citywide Spices offer remaining: "+std::to_string(supplement->external_spices_remaining)+" portions / "+std::to_string(supplement->external_spices_remaining/2)+" orders; citywide prepayments "+std::to_string(supplement->import_funds_spent)+" Funds");
                add(supplement->gateway?"Permanent gateway Warehouse #"+std::to_string(static_cast<unsigned>(*supplement->gateway)):"No gateway bound; license costs 40 Funds once");
                if(supplement->caravan) {
                    add("Actual Caravan #"+std::to_string(static_cast<unsigned>(*supplement->caravan))+"; payment is not accepted Mill stock");
                    for(const auto& order:world_->salt_spices_meals_state()->orders)if(order.mill_id==body.id&&!order.completed_tick) {
                        const auto& courier=world_->courier(order.courier_id);
                        add(std::string("Caravan phase: ")+(order.boundary_tick?"loaded at boundary; returning":"outbound empty; not yet loaded")+" | actual Spices cargo "+std::to_string(courier.cargo)+(courier.route_pending?" | route interrupted":""));
                    }
                } else add("Order: prepay 12 Funds for 2 finite Spices; only physical return credits Mill stock");
                add("All physical supplement cargo involving this Mill: "+std::to_string(supplement->physical_cargo)+"; separate from accepted stock");
            }
        }
        if(body.kind==simulation::Object::Warehouse||body.kind==simulation::Object::OriginalFoodShop66) {
            if(body.kind==simulation::Object::Warehouse) {for(const auto& route:world_->advanced_food_logistics_state()->warehouses)if(route.warehouse_id==body.id) {
                constexpr std::array names{"Automatic","Markets","Houses","Relay"};
                add("Future Food route from Warehouse #"+std::to_string(static_cast<unsigned>(body.id))+": "+names[static_cast<std::size_t>(route.route)]+(route.route==simulation::WarehouseFoodRouteMode::Relay?" -> Warehouse #"+std::to_string(static_cast<unsigned>(route.relay_target)):""));
            }} else for(const auto& route:world_->advanced_food_logistics_state()->shops)if(route.shop_id==body.id) {
                const auto& shops=world_->food_processing_state()->shops;
                const auto shop=std::find_if(shops.begin(),shops.end(),[&](const auto& row){return row.shop_id==body.id;});
                add("Permanent parent Market #"+std::to_string(static_cast<unsigned>(shop->market_id)));
                add(std::string("Future meals from Shop #")+std::to_string(static_cast<unsigned>(body.id))+": "+(route.route==simulation::ShopMealRouteMode::DirectHouse?"direct occupied House":"bound parent Market #"+std::to_string(static_cast<unsigned>(shop->market_id))));
            }
            for(const auto& trip:food.trips)if(trip.source==body.id) {
                std::string cargo;for(std::size_t kind=0;kind<trip.loaded.size();++kind)if(const auto value=trip.loaded[kind]-trip.delivered[kind]-trip.returned[kind];value>0) {
                    if(!cargo.empty())cargo+=", ";cargo+=std::string(agriculture_food_name(kind,true))+" "+std::to_string(value);
                }
                add("Existing trip target #"+std::to_string(static_cast<unsigned>(trip.target))+" | carried "+(cargo.empty()?"none":cargo)+"; future route changes preserve this trip and its return reservation");
            }
        }
        if(body.kind==simulation::Object::OriginalMill53&&production_actions_&&production_actions_->id==body.id)for(const auto& row:production_actions_->rows)
            if(row.second.action>ProductionAction::Grade5)doc.rows.push_back({row.first,{},row.second});
        if(calendar) {
            const auto& p=calendar->position;
            const auto section_ticks=std::uint64_t{original::scheduler_phase_count}*original::scheduler_steps_per_month;
            add("Calendar: cycle "+std::to_string(p.year)+" / section "+std::to_string(unsigned(p.month)+1)+"/"+std::to_string(original::scheduler_months_per_year));
            add("Section progress "+std::to_string(std::uint64_t{p.step}*original::scheduler_phase_count+p.phase)+"/"+std::to_string(section_ticks)+" sim ticks; no calendar month names inferred");
        }
        if(body.kind==simulation::Object::OriginalFoodFarm) {
            std::uint64_t returns=0;for(const auto& field:world_->physical_food_growers_state()->fields)if(field.farm_id==source)returns+=field.returned;
            add("Physical source returns "+std::to_string(returns)+"; source stock is credited only on return");
            add("Fields: click a row to inspect");add("One Grower / Farm; fields share labor, not parallel workers");
            for(const auto& field:world_->agriculture_fields())if(field.farm_id==body.id&&world_->building(field.field_id).placed) {
                const auto* row=agriculture_visual_state_.find(field.field_id);if(!row)continue;
                add("Field #"+std::to_string(static_cast<unsigned>(field.field_id))+" > "+agriculture_food_name(static_cast<std::size_t>(field.crop)),field.field_id);
                add(std::string(agriculture_visual::phase_name(row->phase))+" "+std::to_string(row->progress)+"/"+std::to_string(row->target)+
                    (row->wet?" wet":" dry")+(row->blocked?" | "+row->reason:" | eligible"),field.field_id);
            }
        }
        for(const auto& season:seasons)if(season.subject==body.id) {
            const auto& rule=original::season_rule(season.model);std::string windows;
            for(std::size_t n=0;n<rule.start_slots.size();++n)if(rule.start_slots[n]>=0&&rule.end_slots[n]>=0) {
                if(!windows.empty())windows+=", ";windows+=std::to_string(int(rule.start_slots[n])+1)+".."+std::to_string(int(rule.end_slots[n]));
            }
            add("Growing sections "+windows+std::string(season.growing?" / OPEN":" / seasonal rest"));
            add(season.harvest_allowed?"Harvest window OPEN":"Harvest window closed");
            if(season.next_opening_tick)add("Next growing opening in "+std::to_string(*season.next_opening_tick>world_->ticks()?*season.next_opening_tick-world_->ticks():0)+" sim ticks");
            add("Physical source returns "+std::to_string(season.returned)+"; field harvests "+std::to_string(season.harvested));
            if(visual)add(std::string("Water: ")+(visual->wet?"wet":"dry")+"; bonus only from actual eligible growth work");
        }
        if(account!=food.stocks.end())for(std::size_t kind=0;kind<account->amounts.size();++kind)
            add(std::string(agriculture_food_name(kind,true))+" stock "+std::to_string(account->amounts[kind])+" | incoming "+std::to_string(incoming[kind])+" | return "+std::to_string(returning[kind])+" | received "+std::to_string(account->received[kind])+" | consumed "+std::to_string(account->consumed[kind]));
        if(source!=body.id)add("Stock belongs to source #"+std::to_string(static_cast<unsigned>(source))+"; no field inventory copy");
        for(const auto& stock:world_->original_goods_state()->stocks)if(stock.building_id==source)
            for(std::size_t kind=0;kind<stock.amounts.size();++kind)add(std::string(goods_names[kind])+" stock "+std::to_string(stock.amounts[kind]));
        for(const auto& stock:world_->original_production_state()->industry.auxiliary)if(stock.building_id==source)
            for(std::size_t kind=0;kind<stock.amounts.size();++kind)add(std::string(aux_names[kind])+" stock "+std::to_string(stock.amounts[kind]));
        if(body.kind==simulation::Object::OriginalSaltMine37) {add("Salt stock "+std::to_string(supplement->held[0])+" | incoming "+std::to_string(supplement->incoming[0]));add("Mining progress "+std::to_string(supplement->mining_progress)+"/80 | produced "+std::to_string(supplement->mined));if(!supplement->blocker.empty())add("Salt: "+supplement->blocker);}
        for(const auto& courier:world_->couriers())if(courier.owner==source) {
            add("Courier #"+std::to_string(static_cast<unsigned>(courier.id))+" "+courier_inspection_name(courier.id));
            add(std::string(simulation::delivery_phase_name(courier.phase))+" | cargo "+std::to_string(displayed_courier_cargo(*world_,courier))+" | reserved "+std::to_string(displayed_courier_reservation(*world_,courier)));
        }
        // Retain the prepared route/recipe controls after the concise status;
        // F1 alone contains the full callback/model/reconfiguration provenance.
        for(const auto& row:advanced_food_lines_)if(row.first==body.id)for(const auto& text:row.second)add(text);
        for(const auto& row:food_processing_lines_)if(row.first==body.id)for(const auto& text:row.second) {
            if(text.starts_with(object_name(body.kind))||text.find("AUTHORED")!=std::string::npos||text.find("Original artwork")!=std::string::npos)continue;
            add(text);
        }
        add("F1: full technical / provenance details; Ctrl-O Farm, Ctrl-N Hemp Farm");
        if(hemp_reconfiguration()) {
            const auto prepared_fire=prepared_fire_lines(body.id);
            auto position=doc.rows.begin()+static_cast<std::ptrdiff_t>(std::min<std::size_t>(1,doc.rows.size()));
            for(const auto& line:prepared_fire){position=doc.rows.insert(position,ProductionInspectionRow{line,{},{}});++position;}
        }
        production_inspections_.push_back(std::move(doc));
    }
    production_inspection_tick_=world_->ticks();production_inspection_sequence_=world_->command_sequence();
}
std::string SandboxView::courier_inspection_name(simulation::CourierId id) const {
    for(const auto& row:production_courier_names_)if(row.first==id)return row.second;
    return "Courier";
}
sandbox_ui::Rect SandboxView::diagnostic_field_link_rect(simulation::BuildingId target) const {
    if(!advanced_food_logistics()||debug_open_||income_open_||!layout_.panel_open||selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)return {};
    const auto selected=selected_building();if(!selected)return {};
    const auto doc=std::find_if(production_inspections_.begin(),production_inspections_.end(),[&](const auto& value){return value.id==*selected;});
    if(doc==production_inspections_.end())return {};
    const auto panel=inspector_layout();std::size_t row=0;
    for(const auto& item:doc->rows)for(const auto& text:wrap_panel_lines({item.text})) {
        (void)text;
        const auto rect=panel.detail_row_rect(row++);if(item.field==target&&rect.h>0)return rect;
    }
    return {};
}
std::optional<simulation::BuildingId> SandboxView::field_link_at(double x,double y) const {
    if(!advanced_food_logistics()||debug_open_||selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)return {};
    const auto selected=selected_building();if(!selected)return {};
    const auto panel=inspector_layout();std::size_t index=0;
    for(const auto& doc:production_inspections_)if(doc.id==*selected)for(const auto& row:doc.rows)
        for(const auto& text:wrap_panel_lines({row.text})) {
            (void)text;const auto rect=panel.detail_row_rect(index++);
            if(row.field&&rect.contains(x,y))return row.field;
        }
    return {};
}
void SandboxView::select_inspected_field(simulation::BuildingId id) {
    if(!advanced_food_logistics()||!input_focused_||walker_diagnostic_open_||selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)return;
    const auto field=std::find_if(world_->agriculture_fields().begin(),world_->agriculture_fields().end(),[&](const auto& row){return row.field_id==id;});
    const bool hemp=hemp_reconfiguration()&&simulation::hemp_field_epoch(&*world_->hemp_reconfiguration_state(),id);
    if((field==world_->agriculture_fields().end()&&!hemp)||!world_->building(id).placed)return;
    cancel_gesture();clear_visual_selection();selected_=world_->building(id).cell;tool_=5;income_open_=false;
    bind_placement_parent_from_selection();
    panel_scroll_=inspector_hint_scroll_=0;visual_frame_valid_=false;refresh_hover(true);
    last_message_="Inspecting paid Field #"+std::to_string(static_cast<unsigned>(id));
}
void SandboxView::append_agriculture_calendar_lines(std::vector<std::string>& lines,simulation::BuildingId id) const {
    if (!original_agriculture()) return;
    const auto row=std::lower_bound(agriculture_calendar_lines_.begin(),agriculture_calendar_lines_.end(),id,
        [](const auto& value,auto wanted){return value.first<wanted;});
    if (row!=agriculture_calendar_lines_.end() && row->first==id)
        lines.insert(lines.end(),row->second.begin(),row->second.end());
    if(advanced_food_logistics()&&debug_open_)if(const auto* visual=agriculture_visual_state_.find(id))
        lines.push_back("Visual provenance: "+visual->reason);
}
int SandboxView::inspection_workers_assigned(simulation::BuildingId id) const {
    if (!original_agriculture()) return world_->workers_assigned(id);
    const auto row=std::lower_bound(agriculture_inspection_workers_.begin(),agriculture_inspection_workers_.end(),id,
        [](const auto& value,auto wanted){return value.first<wanted;});
    if (row==agriculture_inspection_workers_.end() || row->first!=id)
        throw std::logic_error("Agriculture workforce display was not prepared after World publication");
    return row->second;
}
bool SandboxView::inspection_farm_road_connected(simulation::BuildingId id) const {
    const auto row=std::lower_bound(agriculture_inspection_farm_roads_.begin(),agriculture_inspection_farm_roads_.end(),id,
        [](const auto& value,auto wanted){return value.first<wanted;});
    if (row==agriculture_inspection_farm_roads_.end() || row->first!=id)
        throw std::logic_error("Multi-field Farm access display was not prepared after World publication");
    return row->second;
}
bool SandboxView::inspection_building_staffed(simulation::BuildingId id) const {
    return original_agriculture() ? inspection_workers_assigned(id)>=world_->workforce_required(id):
        world_->building_staffed(id);
}
bool SandboxView::irrigation_inspector_selected() const {
    if (!world_ || !original_irrigation() || !selected_ || selected_walker_) return false;
    if (const auto id=selected_building()) return world_->building(*id).kind==simulation::Object::OriginalIrrigationPump;
    return selected_->x>=0 && selected_->y>=0 && selected_->x<world_->width() && selected_->y<world_->height() &&
        !irrigation_visual_mask_.empty() && irrigation_visual_mask_[static_cast<std::size_t>(selected_->y)*
            static_cast<std::size_t>(world_->width())+static_cast<std::size_t>(selected_->x)]!=0;
}
bool SandboxView::status_first_selected() const {
    if (selected_hunting_animal_) return true;
    if (food_processing() && selected_walker_ && processing_food_courier(world_->courier(*selected_walker_).role)) return true;
    if (irrigation_inspector_selected()) return true;
    const auto id=selected_building();
    if (!id) return false;
    const auto kind=world_->building(*id).kind;
    return kind==simulation::Object::OriginalSaltMine37 || kind==simulation::Object::OriginalMill53 || kind==simulation::Object::OriginalFoodShop66 || kind==simulation::Object::OriginalHuntersTent || kind==simulation::Object::OriginalFishingQuay || kind==simulation::Object::Well || kind==simulation::Object::OriginalInfluenceSource ||
        kind==simulation::Object::FireWatch || industry_inspector_selected() || agriculture_inspector_selected() ||
        (original_production_fixture() &&
            (kind==simulation::Object::Warehouse || kind==simulation::Object::Market)) ||
        (simulation::desirability_profile(rules_) && simulation::original_house_kind(kind));
}
std::vector<std::string> SandboxView::wrap_panel_lines(const std::vector<std::string>& lines) const {
    const auto columns=static_cast<std::size_t>(std::max(1,
        (layout_.panel.w-20*layout_.scale)/(10*layout_.scale)));
    return sandbox_ui::wrap_text(lines,columns);
}
bool SandboxView::original_house_inspector_active() const {
    if (!world_ || !original_production_fixture() || !layout_.panel_open || income_open_ ||
        selected_walker_ || selected_landscape_) return false;
    const auto id=selected_building();
    return id && simulation::original_house_kind(world_->building(*id).kind);
}
void SandboxView::append_prepared_food_logistics(simulation::BuildingId id,std::vector<std::string>& lines) const {
    const auto found=std::lower_bound(advanced_food_lines_.begin(),advanced_food_lines_.end(),id,
        [](const auto& row,auto wanted){return row.first<wanted;});
    if(found==advanced_food_lines_.end() || found->first!=id)
        throw std::logic_error("Advanced Food inspector was not prepared at World publication");
    lines.insert(lines.end(),found->second.begin(),found->second.end());
}

std::vector<std::string> SandboxView::original_house_section_lines() const {
    if (!original_house_inspector_active()) return {};
    auto lines=original_house_ui::section_lines(*world_,*selected_building(),original_house_section_);
    if(hemp_reconfiguration()&&!debug_open_) {
        const auto fire=prepared_fire_lines(*selected_building());lines.insert(lines.begin(),fire.begin(),fire.end());
    }
    if(advanced_food_logistics() && original_house_section_==OriginalHouseSection::Needs)
        append_prepared_food_logistics(*selected_building(),lines);
    if (original_house_section_==OriginalHouseSection::State) {
        const auto visual=original_house_visual_diagnostic(*selected_building());
        std::vector<std::string> art;
        if(visual.authored_vacant_foundation) {
            art.push_back("Art: authored vacant foundation");
            art.push_back("Original art unavailable: "+visual.fallback_reason);
        } else if (visual.active) {
            art.push_back(std::string(original_house_source_==VisualProfileSource::Custom ? "Art: custom; ":"Art: original; ")+visual.selection);
            art.push_back("SG3 "+visual.asset->archive_relative_path.filename().string()+" #"+std::to_string(visual.asset->image_index));
        } else if(building_profile_ && building_profile_->original_house_prepared)
            art.push_back("Art: authored fallback | "+visual.fallback_reason);
        lines.insert(lines.begin()+static_cast<std::ptrdiff_t>(std::min<std::size_t>(3,lines.size())),art.begin(),art.end());
    }
    return wrap_panel_lines(lines);
}
sandbox_ui::Rect SandboxView::original_house_section_rect(OriginalHouseSection section) const {
    const int index=static_cast<int>(section);
    if (!original_house_inspector_active() || index>=4) return {};
    const int scale=layout_.scale,gap=4*scale;
    const int columns=layout_.panel.w<280*scale ? 2:4;
    const int width=std::max(0,(layout_.panel.w-20*scale-(columns-1)*gap)/columns);
    const sandbox_ui::Rect rect{layout_.panel.x+10*scale+static_cast<int>(index%columns)*(width+gap),
        layout_.panel.y+38*scale+static_cast<int>(index/columns)*28*scale,width,24*scale};
    return rect.y+rect.h<=layout_.panel.y+layout_.panel.h-4*scale ? rect:sandbox_ui::Rect{};
}
sandbox_ui::Rect SandboxView::original_house_overlay_rect() const {
    if (!original_house_inspector_active()) return {};
    const int scale=layout_.scale,rows=layout_.panel.w<280*scale ? 2:1;
    const sandbox_ui::Rect rect{layout_.panel.x+10*scale,layout_.panel.y+(42+rows*28)*scale,
        std::max(0,layout_.panel.w-20*scale),24*scale};
    return rect.y+rect.h<=layout_.panel.y+layout_.panel.h-4*scale ? rect:sandbox_ui::Rect{};
}
sandbox_ui::Rect SandboxView::original_house_content_rect() const {
    if (!original_house_inspector_active()) return {};
    const int scale=layout_.scale,rows=layout_.panel.w<280*scale ? 2:1;
    const int top=std::min(layout_.panel.y+layout_.panel.h,layout_.panel.y+(74+rows*28)*scale);
    const auto footer=original_safe_demolition() ? inspector_layout():sandbox_ui::InspectorLayout{};
    const int bottom=original_safe_demolition() ?
        std::min(layout_.panel.y+layout_.panel.h-8*scale,footer.content.y+footer.content.h):
        layout_.panel.y+layout_.panel.h-8*scale;
    return {layout_.panel.x+10*scale,top,std::max(0,layout_.panel.w-20*scale),
        std::max(0,bottom-top)};
}
int SandboxView::original_house_scroll_limit() const {
    const auto rect=original_house_content_rect();
    const auto rows=original_house_section_lines().size();
    const int height=rows ? (static_cast<int>(rows)-1)*17*layout_.scale+12*layout_.scale:0;
    return std::max(0,height-rect.h);
}
void SandboxView::select_original_house_section(OriginalHouseSection section) {
    cancel_gesture();original_house_section_=section;original_house_scroll_=0;
    last_message_=std::string("House ")+original_house_section_name(section)+" | PageUp/PageDown: sections";
}
void SandboxView::cycle_original_house_overlay() {
    cancel_gesture();
    original_house_overlay_=static_cast<OriginalHouseOverlay>((static_cast<unsigned>(original_house_overlay_)+1U)%4U);
    last_message_=std::string("Original House overlay: ")+original_house_overlay_name(original_house_overlay_)+
        " | current observations; future arrivals unknown";
}
std::string SandboxView::original_house_overlay_legend() const {
    switch (original_house_overlay_) {
    case OriginalHouseOverlay::Off:return {};
    case OriginalHouseOverlay::Supply:return "F10 Supply now | G met X missing ? vacant";
    case OriginalHouseOverlay::Desirability:return "F10 DES | current low/high; no growth promise";
    case OriginalHouseOverlay::Risk:return "F10 Risk | G calm ! pressure X risk ? vacant";
    }
    return {};
}
bool SandboxView::DemolitionFocusControl::same_actor(const DemolitionFocusControl& other) const {
    return subject==other.subject&&courier==other.courier&&owner==other.owner&&retained_target==other.retained_target&&
        role==other.role&&phase==other.phase&&identity_domain==other.identity_domain&&
        (identity_domain ? lifetime==other.lifetime:tick==other.tick&&sequence==other.sequence);
}
void SandboxView::prepare_demolition_inspections() {
    if(world_&&demolition_inspection_world_==world_.get()&&demolition_inspection_tick_==world_->ticks()&&
        demolition_inspection_sequence_==world_->command_sequence())return;
    demolition_inspections_.clear();demolition_focus_identities_.clear();demolition_inspection_world_=world_.get();
    demolition_inspection_tick_=world_?world_->ticks():UINT64_MAX;
    demolition_inspection_sequence_=world_?world_->command_sequence():UINT64_MAX;
    if(!world_||!hemp_reconfiguration())return;
    const auto& production=*world_->original_production_state();
    for(const auto& courier:world_->couriers())if(courier.phase!=simulation::CourierPhase::IdleAtWorkshop) {
        DemolitionFocusControl identity;identity.courier=courier.id;identity.owner=courier.owner;identity.retained_target=courier.target;
        identity.role=courier.role;identity.phase=courier.phase;identity.tick=world_->ticks();identity.sequence=world_->command_sequence();
        const auto use=[&](std::uint8_t domain,std::uint64_t lifetime){identity.identity_domain=domain;identity.lifetime=lifetime;};
        if(const auto* actor=agriculture_actor_state_.find_courier(courier.id))use(1,actor->lifetime_id);
        else if(courier.role==simulation::CourierRole::FireInspector&&production.fire_protection) {
            for(const auto& trip:production.fire_protection->trips)if(trip.courier_id==courier.id)use(2,trip.dispatched_tick);
            if(courier.phase==simulation::CourierPhase::Returning)
                for(const auto& arrival:production.fire_protection->arrivals)if(arrival.trip.courier_id==courier.id&&
                    (!identity.identity_domain||arrival.trip.dispatched_tick>identity.lifetime))use(2,arrival.trip.dispatched_tick);
        } else {
            for(const auto& trip:world_->original_goods_state()->reservations)if(trip.transfer.courier_id==courier.id&&
                (identity.identity_domain!=3||trip.transfer.sequence>identity.lifetime))use(3,trip.transfer.sequence);
            for(const auto& trip:production.industry.aux_trips)if(trip.transfer.courier_id==courier.id)use(4,trip.transfer.sequence);
            for(const auto& trip:production.industry.clay_trips)if(trip.transfer.courier_id==courier.id)use(5,trip.transfer.sequence);
            for(const auto& trip:production.services.trips)if(trip.transfer.courier_id==courier.id)use(6,trip.transfer.sequence);
            for(const auto& trip:production.water.trips)if(trip.transfer.courier_id==courier.id)use(7,trip.transfer.sequence);
        }
        // A genuinely unjournalled channel uses the exact publication boundary;
        // the normal Agriculture workers and visits above retain their actual
        // trip identities while moving between pointer press and release.
        demolition_focus_identities_.push_back(identity);
    }
    for(const auto& [id,status]:agriculture_demolition_status_) {
        if(!world_->building(id).placed)continue;
        DemolitionInspection doc;doc.id=id;
        const auto add=[&](std::string text,std::optional<simulation::CourierId> courier={}){doc.rows.push_back({std::move(text),courier});};
        add(!status.removal_supported ? "Removal unavailable for this building type":status.allowed ?
            "Ready: confirm paid removal, without refund":status.draining ?
            "Draining: finish actual work and physical returns":"Removal supported: settle the obligations below");
        add(status.reason);
        if(!status.drain_reason.empty())add(status.drain_reason);
        if(!status.stored_goods_summary.empty())add("Stored: "+status.stored_goods_summary);
        if(!status.obligations.empty())add("Wheel here for blocker details; choose an Inspect link");
        for(const auto& obligation:status.obligations) {
            const auto& courier=world_->courier(obligation.courier_id);
            add("[Inspect blocker #"+std::to_string(static_cast<unsigned>(courier.id))+"] "+actual_goods_courier_name(*world_,courier),courier.id);
            add(std::string(obligation.phase==simulation::CourierPhase::Returning?"Returning":"Outward / visiting")+
                " | owner #"+std::to_string(static_cast<unsigned>(obligation.owner))+" | retained target #"+
                std::to_string(static_cast<unsigned>(obligation.retained_target)));
            const auto destination=obligation.phase==simulation::CourierPhase::Returning?obligation.owner:obligation.retained_target;
            add("Current leg destination #"+std::to_string(static_cast<unsigned>(destination))+
                " | actual cargo "+std::to_string(displayed_courier_cargo(*world_,courier))+
                " | reserved "+std::to_string(displayed_courier_reservation(*world_,courier)));
            if(obligation.role==simulation::CourierRole::FireInspector)
                add("Fire Inspector service visit: empty cargo is not a completed return");
            if(obligation.current_claim||obligation.begun_claim)add(std::string("Footprint claim:")+
                (obligation.current_claim?" current cell":"")+(obligation.begun_claim?" begun edge":""));
            add(courier.route_pending?"Route interrupted: repair the real road and let the actor return":
                "Wait for the actual visit / delivery and physical source return");
        }
        if(doc.rows.size()>360)throw std::logic_error("Removal inspection exceeds its bounded channel document");
        demolition_inspections_.push_back(std::move(doc));
    }
}
std::vector<SandboxView::DemolitionFocusControl> SandboxView::demolition_focus_controls() const {
    std::vector<DemolitionFocusControl> out;
    if(!hemp_reconfiguration()||!world_||demolition_inspection_world_!=world_.get()||
        demolition_inspection_tick_!=world_->ticks()||demolition_inspection_sequence_!=world_->command_sequence()||
        income_open_||!layout_.panel_open||!input_focused_||walker_diagnostic_open_||
        selected_walker_||selected_hunting_animal_||selected_agriculture_actor_)return out;
    const auto selected=selected_building();if(!selected)return out;
    const auto doc=std::find_if(demolition_inspections_.begin(),demolition_inspections_.end(),[&](const auto& row){return row.id==*selected;});
    if(doc==demolition_inspections_.end())return out;
    const auto panel=inspector_layout();std::size_t index=0;
    for(const auto& row:doc->rows) {
        bool first=true;
        for(const auto& text:wrap_panel_lines({row.text})) {
            (void)text;const auto rect=panel.hint_row_rect(index++);
            if(first&&row.courier&&rect.h>0) {
                const auto found=std::find_if(demolition_focus_identities_.begin(),demolition_focus_identities_.end(),[&](const auto& value){return value.courier==*row.courier;});
                if(found!=demolition_focus_identities_.end()){auto control=*found;control.subject=*selected;control.rect=rect;out.push_back(control);}
            }
            first=false;
        }
    }
    return out;
}
void SandboxView::focus_demolition_obligation(const DemolitionFocusControl& control) {
    const auto controls=demolition_focus_controls();
    const auto current=std::find_if(controls.begin(),controls.end(),[&](const auto& row){return row.same_actor(control);});
    if(current==controls.end())return;
    focus_courier_obligation(*current);
}
void SandboxView::focus_courier_obligation(const DemolitionFocusControl& control) {
    const auto& courier=world_->courier(control.courier);const auto position=world_->courier_position(courier.id);
    if(courier.phase==simulation::CourierPhase::IdleAtWorkshop||!position)return;
    cancel_gesture();clear_visual_selection();selected_walker_=courier.id;
    selected_=simulation::Cell{static_cast<int>(std::floor(position->x)),static_cast<int>(std::floor(position->y))};
    if(const auto* actor=agriculture_actor_state_.find_courier(courier.id)) {
        selected_agriculture_actor_={{AgricultureVisualDiagnostic::Domain::Courier,actor->id}};
        selected_agriculture_lifetime_=actor->lifetime_id;
    }
    tool_=5;income_open_=false;panel_open_=true;panel_scroll_=inspector_hint_scroll_=original_house_scroll_=0;
    update_layout(true);camera_.center_on(world_for(*position));camera_.offset.x+=layout_.map.x;camera_.offset.y+=layout_.map.y;
    visual_frame_valid_=false;refresh_hover(true);
    last_message_="Inspecting actual blocker #"+std::to_string(static_cast<unsigned>(courier.id))+"; no World action performed";
}

std::vector<std::string> SandboxView::demolition_hint_lines() const {
    const auto id=selected_building();
    if (!id) return {};
    const auto status=inspection_demolition_status(*id);
    if(hemp_reconfiguration()) {
        const auto doc=std::find_if(demolition_inspections_.begin(),demolition_inspections_.end(),[&](const auto& row){return row.id==*id;});
        std::vector<std::string> rows;if(doc!=demolition_inspections_.end())for(const auto& row:doc->rows)rows.push_back(row.text);
        return wrap_panel_lines(rows);
    }
    if (agriculture_reconfiguration()) {
        std::string headline=status.allowed ? "Ready: confirm no-refund removal":status.draining ?
            "Draining: wait for physical settlement":status.drain_supported ? "Drain available: finish earned work and returns":"Blocked: removal refused";
        if(complete_agriculture_reconfiguration()) {
            using Blocker=simulation::DemolitionBlocker;
            if(status.allowed)headline=status.draining ? "Safe to remove":"Ready to remove";
            else if(status.blocker==Blocker::IncomingDelivery || status.blocker==Blocker::IncomingReservation)headline="Waiting for delivery";
            else if(status.blocker==Blocker::OwnedPayload)headline="Waiting for cargo";
            else if(status.blocker==Blocker::StoredGoods)headline="Stock remains";
            else if(status.blocker==Blocker::DependentField)headline="Child buildings remain";
            else if(status.blocker==Blocker::OwnedActiveCourier)headline="Actor still active";
            else if(status.blocker==Blocker::UnsupportedKind || status.blocker==Blocker::UnsupportedProfile)headline="Unsupported context";
            else if(status.draining)headline="Draining";
        }
        std::vector<std::string> rows{std::move(headline),status.reason};
        if (!status.drain_reason.empty()) rows.push_back(status.drain_reason);
        rows.push_back("Active channels "+std::to_string(status.active_couriers)+" | incoming deliveries "+std::to_string(status.incoming_deliveries));
        if (!status.stored_goods_summary.empty()) rows.push_back("Stored: "+status.stored_goods_summary);
        return wrap_panel_lines(rows);
    }
    std::string hint=status.allowed ? "Demolition gives no refund.":status.reason;
    if (!status.allowed && original_irrigation() &&
        world_->building(*id).kind==simulation::Object::OriginalIrrigationPump)
        hint="Pump demolition is unavailable in this irrigation version. Pause operation to stop supply.";
    if (fire_watch_selected() && status.blocker==simulation::DemolitionBlocker::OwnedActiveCourier) {
        const auto found=std::find_if(world_->couriers().begin(),world_->couriers().end(),
            [&](const auto& c) { return c.owner==*id &&
                c.phase!=simulation::CourierPhase::IdleAtWorkshop; });
        if (found!=world_->couriers().end()) hint=found->route_pending ?
            "Inspector route interrupted; reconnect roads.":
            found->phase==simulation::CourierPhase::Returning ?
            "Waiting for the Inspector to return.":"Inspector is still on patrol.";
    }
    return wrap_panel_lines({hint});
}
std::vector<std::string> SandboxView::prepare_actor_inspection(const AgricultureActorVisual& actor) const {
    std::vector<std::string> lines{std::string(agriculture_actor_kind_name(actor.pose.kind))+" #"+std::to_string(actor.id)+" / lifetime "+std::to_string(actor.lifetime_id)};
    const auto id=[](simulation::BuildingId value){return std::to_string(static_cast<unsigned>(value));};
    const auto cell=[](simulation::Cell value){return std::to_string(value.x)+","+std::to_string(value.y);};
    const auto owner=static_cast<unsigned>(actor.owner);
    if(owner)lines.push_back("Owner: "+std::string(normal_agriculture_name(world_->building(actor.owner).kind))+" #"+id(actor.owner));
    else lines.push_back("Living animal; no carried Food or paid owner");
    const auto route=[&](const auto& saved) {
        lines.push_back("Actual movement edge "+std::to_string(saved.edge_progress)+"/5");
        if(saved.path_vertex<saved.path.size())lines.push_back("Current route cell: "+cell(saved.path[saved.path_vertex]));
        if(saved.path_vertex+1<saved.path.size()) {
            lines.push_back("Begun/next edge: "+cell(saved.path[saved.path_vertex])+" -> "+cell(saved.path[saved.path_vertex+1]));
            lines.push_back("Prepared route: "+std::to_string(saved.path.size()-saved.path_vertex-1)+" edges remain; first 256 at most shown");
        } else lines.push_back("No remaining prepared path edge");
    };
    std::string cargo,task,blocker="none observed";
    if(actor.domain==AgricultureActorDomain::Courier) {
        const auto& courier=world_->courier(static_cast<simulation::CourierId>(actor.id));
        const auto destination=courier.phase==simulation::CourierPhase::Returning?courier.owner:courier.target;
        lines.push_back("Current leg destination: #"+id(destination));
        lines.push_back("Retained target: #"+id(courier.target));
        lines.push_back("Actual reservation: "+std::to_string(displayed_courier_reservation(*world_,courier)));
        task=simulation::delivery_phase_name(courier.phase);
        if(courier.route_pending)blocker="Actual route interrupted; begun edge and cargo retained";
        if(courier.role==simulation::CourierRole::SaltMineCourier||courier.role==simulation::CourierRole::SupplementCaravan) {
            if(courier.cargo) cargo=std::string(courier.role==simulation::CourierRole::SaltMineCourier?"Salt ":"Spices ")+std::to_string(courier.cargo);
            if(courier.role==simulation::CourierRole::SupplementCaravan)for(const auto& order:world_->salt_spices_meals_state()->orders)
                if(order.courier_id==courier.id&&!order.completed_tick&&static_cast<std::uint32_t>(order.caravan_id)==actor.lifetime_id) {
                    lines.push_back("Permanent gateway: Warehouse #"+id(order.gateway_id));
                    task=order.boundary_tick?"Returning from actual boundary loading":"Outbound prepaid order; empty until boundary arrival";
                }
        } else if(courier.role==simulation::CourierRole::OriginalFoodGrower) {
            for(const auto& farm:world_->physical_food_growers_state()->farms)if(farm.courier_id==courier.id&&farm.latest_trip) {
                const auto& trip=*farm.latest_trip;if(actor.pose.cargo)cargo=std::string(agriculture_food_name(static_cast<std::size_t>(trip.crop),true))+" "+std::to_string(actor.pose.cargo);
                lines.push_back("Assigned Field: #"+id(trip.field_id));task=physical_grower_phase_name(trip.phase);
                lines.push_back("Actual tending work ticks: "+std::to_string(trip.work_ticks));
                if(const auto* field=agriculture_visual_state_.find(trip.field_id)) {
                    lines.push_back("Earned field growth: "+std::to_string(field->progress)+"/"+std::to_string(field->target));
                    if(field->harvest_target)lines.push_back("Actual harvest work: "+std::to_string(field->harvest_progress)+"/"+std::to_string(field->harvest_target));
                    if(field->blocked)blocker=field->reason;
                }
            }
        } else if(courier.role==simulation::CourierRole::OriginalSeasonalHempGrower) {
            if(actor.pose.cargo)cargo="Hemp "+std::to_string(actor.pose.cargo);
            task=courier.phase==simulation::CourierPhase::Returning?"Returning from actual Hemp pickup":"Travelling to actual Hemp pickup; no tending loop";
        } else if(courier.role==simulation::CourierRole::OriginalPlantationGrower) {
            if(actor.pose.cargo) {
                const auto kind=world_->building(actor.owner).kind;
                cargo=std::string(kind==simulation::Object::OriginalTeaCuringShed237?"Tea ":kind==simulation::Object::OriginalLacquerRefinery238?"Lacquer ":"Raw Silk ")+std::to_string(actor.pose.cargo);
            }
            task=courier.phase==simulation::CourierPhase::Returning?"Returning from actual plant pickup":"Travelling to the assigned plant; pickup is not source stock";
        } else if(world_->processed_food_state())for(const auto& trip:world_->processed_food_state()->trips)if(trip.transfer.courier_id==courier.id) {
            for(std::size_t kind=0;kind<trip.loaded.size();++kind)if(const auto value=trip.loaded[kind]-trip.delivered[kind]-trip.returned[kind];value>0) {
                if(!cargo.empty())cargo+=", ";cargo+=std::string(agriculture_food_name(kind,true))+" "+std::to_string(value);
            }
        }
        route(courier);
    } else if(actor.domain==AgricultureActorDomain::Boat) {
        for(const auto& boat:world_->fishing_state()->boats)if(boat.id.value==actor.id) {
            task=simulation::fishing_boat_phase_name(boat.phase);
            const auto dock=original::fishing_quay_geometry(world_->building(boat.quay_id).cell,
                std::find_if(world_->fishing_state()->quays.begin(),world_->fishing_state()->quays.end(),[&](const auto& row){return row.quay_id==boat.quay_id;})->orientation).dock;
            const bool returning=boat.phase==simulation::FishingBoatPhase::Returning||boat.phase==simulation::FishingBoatPhase::Unloading;
            lines.push_back("Current leg destination: "+std::string(returning?"dock ":"fishing site ")+cell(returning?dock:world_->fishing_state()->sites.at(boat.site_index).cell));
            lines.push_back("Actual work/unload progress: "+std::to_string(boat.work_progress));
            if(boat.cargo)cargo="Fish "+std::to_string(boat.cargo);
            if(boat.movement==simulation::FishingMovementResult::Retry||boat.movement==simulation::FishingMovementResult::Failed)blocker=simulation::fishing_movement_result_name(boat.movement);
            route(boat);
        }
    } else if(actor.domain==AgricultureActorDomain::Hunter) {
        for(const auto& hunter:world_->hunting_state()->hunters)if(hunter.id.value==actor.id) {
            task=simulation::hunting_hunter_phase_name(hunter.phase);
            if(hunter.phase==simulation::HuntingHunterPhase::Returning||hunter.phase==simulation::HuntingHunterPhase::Unloading)lines.push_back("Current leg destination: Tent #"+id(hunter.tent_id));
            else if(hunter.target)lines.push_back("Actual prey target: #"+std::to_string(hunter.target->value));
            lines.push_back("Actual work/unload progress: "+std::to_string(hunter.work_progress));
            if(hunter.cargo)cargo="Meat "+std::to_string(hunter.cargo);
            if(hunter.movement==simulation::HuntingMovementResult::Retry||hunter.movement==simulation::HuntingMovementResult::Failed)blocker=simulation::hunting_movement_result_name(hunter.movement);
            route(hunter);
        }
    } else for(const auto& animal:world_->hunting_state()->animals)if(animal.id.value==actor.id) {
        task=actor.pose.moving?"Actual living animal movement":"Standing; no decorative population or Food";
        lines.push_back("Current cell: "+cell(animal.current)+" | actual edge "+std::to_string(animal.edge_progress)+"/5");
        if(animal.next)lines.push_back("Actual next cell: "+cell(*animal.next));
        if(animal.reserved_by)lines.push_back("Reserved by Hunter #"+std::to_string(animal.reserved_by->value));
    }
    lines.insert(lines.begin()+2,"Task: "+task);
    lines.push_back("Cargo: "+(cargo.empty()?std::string("empty"):cargo));
    lines.push_back("Cargo is physical; only actual arrival/unload credits its destination");
    lines.push_back("Blocker: "+blocker);
    if(owner)if(const auto* source=agriculture_visual_state_.find(actor.owner);source&&source->blocked)
        lines.push_back("Source condition: "+source->reason+"; actual begun/loaded returns remain separate");
    lines.push_back("Position: "+std::to_string(actor.position.x)+","+std::to_string(actor.position.y));
    lines.push_back("F1: detailed source/provenance and history");
    if(lines.size()>64)throw std::logic_error("Prepared actor Inspector exceeds its bounded row allowance");
    return lines;
}
std::vector<std::string> SandboxView::inspection_lines() const {
    if(hemp_reconfiguration()&&!debug_open_&&!selected_walker_&&!selected_hunting_animal_&&!selected_agriculture_actor_)if(const auto id=selected_building()) {
        if(fire_watch_selected()) {
            auto lines=prepared_fire_lines(*id);lines.insert(lines.begin(),"Fire Watch #"+std::to_string(static_cast<unsigned>(*id)));
            return wrap_panel_lines(lines);
        }
        auto lines=base_inspection_lines();
        const bool prepared=std::any_of(production_inspections_.begin(),production_inspections_.end(),[&](const auto& doc){return doc.id==*id;});
        if(!prepared){const auto fire=wrap_panel_lines(prepared_fire_lines(*id));lines.insert(lines.begin()+static_cast<std::ptrdiff_t>(std::min<std::size_t>(1,lines.size())),fire.begin(),fire.end());}
        return lines;
    }
    return base_inspection_lines();
}
std::vector<std::string> SandboxView::base_inspection_lines() const {
    std::vector<std::string> lines;
    if(advanced_food_logistics()&&!debug_open_)if(const auto selected=selected_agriculture_actor())
        for(const auto& row:agriculture_actor_meshes_) {
            const auto domain=selected->first==AgricultureVisualDiagnostic::Domain::Courier?AgricultureActorDomain::Courier:
                selected->first==AgricultureVisualDiagnostic::Domain::Boat?AgricultureActorDomain::Boat:
                selected->first==AgricultureVisualDiagnostic::Domain::Hunter?AgricultureActorDomain::Hunter:AgricultureActorDomain::Animal;
            if(row.actor.domain==domain&&row.actor.id==selected->second&&row.actor.lifetime_id==selected_agriculture_lifetime_)return wrap_panel_lines(row.inspection);
        }
    if(advanced_food_logistics()&&!debug_open_&&!selected_walker_&&!selected_hunting_animal_&&!selected_agriculture_actor_)if(const auto id=selected_building())
        for(const auto& doc:production_inspections_)if(doc.id==*id) {
            for(const auto& row:doc.rows) {const auto wrapped=wrap_panel_lines({row.text});lines.insert(lines.end(),wrapped.begin(),wrapped.end());}
            return lines;
        }
    if(advanced_food_logistics()&&!debug_open_&&selected_walker_) {
        const auto& actor=world_->courier(*selected_walker_);
        if(actor.role==simulation::CourierRole::MarketPotteryDistribution||actor.role==simulation::CourierRole::MarketPotteryInbound)
            return wrap_panel_lines({"Courier #"+std::to_string(static_cast<unsigned>(actor.id))+" "+courier_inspection_name(actor.id),
                "Owner #"+std::to_string(static_cast<unsigned>(actor.owner))+" / target #"+std::to_string(static_cast<unsigned>(actor.target)),
                std::string("Phase: ")+simulation::delivery_phase_name(actor.phase),
                std::string("Goods: ")+(displayed_courier_cargo(*world_,actor)>0?displayed_courier_good(*world_,actor):"Empty")+" | actual cargo "+std::to_string(displayed_courier_cargo(*world_,actor)),
                "Reserved: "+std::to_string(displayed_courier_reservation(*world_,actor)),
                actor.route_pending?"Route interrupted; cargo remains physical":"Actual physical route; dispatch is not arrival",
                "F1: internal role, provenance and route details"});
    }
    if (food_processing() && selected_walker_ && processing_food_courier(world_->courier(*selected_walker_).role)) {
        const auto& actor=world_->courier(*selected_walker_);
        const char* role=food_warehouses()&&actor.role==simulation::CourierRole::OriginalFoodToMarket ? "Producer Food (AUTHORED)":
            food_warehouses()&&actor.role==simulation::CourierRole::OriginalMealsToShop ? "Mill Dinners (AUTHORED)":courier_role_label(actor.role);
        lines={"Physical Food courier #"+std::to_string(static_cast<unsigned>(actor.id)),
            std::string("Role: ")+role,
            "Paid owner #"+std::to_string(static_cast<unsigned>(actor.owner))+" | target #"+std::to_string(static_cast<unsigned>(actor.target)),
            std::string("Phase: ")+simulation::delivery_phase_name(actor.phase),
            "Actual Food cargo "+std::to_string(world_->original_food_cargo(actor.id))+"/4",
            actor.route_pending ? "Road interrupted; actual cargo and reservations retained":"Prepared physical route; no arrival grant",
            "Actual edge progress "+std::to_string(actor.edge_progress)+"/5",
            "AUTHORED physical deliveries; Original transport behavior unverified"};
        for (const auto& trip:world_->processed_food_state()->trips) if (trip.transfer.courier_id==actor.id) {
            lines.push_back("Transfer #"+std::to_string(trip.transfer.sequence));
            for (std::size_t resource=0;resource<trip.loaded.size();++resource) if (trip.loaded[resource]) {
                lines.push_back(std::string(agriculture_food_name(resource,salt_spices_meals()))+" cargo "+
                    std::to_string(trip.loaded[resource]-trip.delivered[resource]-trip.returned[resource]));
                lines.push_back("Loaded "+std::to_string(trip.loaded[resource])+" | delivered "+std::to_string(trip.delivered[resource])+
                    " | returned "+std::to_string(trip.returned[resource]));
            }
        }
        return wrap_panel_lines(lines);
    }
    if (playable_hunting() && selected_hunting_animal_ && world_->hunting_state()) {
        const auto& state=*world_->hunting_state();
        const auto animal=std::find_if(state.animals.begin(),state.animals.end(),[&](const auto& row){return row.id==*selected_hunting_animal_;});
        if (animal==state.animals.end()) return {"Animal no longer alive"};
        const auto& habitat=state.habitats.at(animal->habitat_index);
        const auto live=std::count_if(state.animals.begin(),state.animals.end(),[&](const auto& row){return row.habitat_index==animal->habitat_index;});
        lines={std::string(simulation::hunting_species_name(animal->species))+" #"+std::to_string(animal->id.value),
            "Actual live animal; no Food stock", "Cell "+std::to_string(animal->current.x)+","+std::to_string(animal->current.y),
            "Movement edge "+std::to_string(animal->edge_progress)+"/5",
            "Habitat "+std::to_string(habitat.centre.x)+","+std::to_string(habitat.centre.y),
            "Habitat population "+std::to_string(live)+"/3",
            animal->reserved_by ? "Reserved by Hunter #"+std::to_string(animal->reserved_by->value):"Available; no hunter reservation",
            "Habitat births "+std::to_string(habitat.births)+" | hunted "+std::to_string(habitat.killed),
            "Regeneration "+std::to_string(habitat.regeneration_progress)+"/720 (AUTHORED)",
            habitat.source_marker ? "Source183 geography; AUTHORED ecology":"AUTHORED habitat geography and ecology",
            "Animal art: AUTHORED fallback; Original clip unqualified"};
        if (animal->next) lines.insert(lines.begin()+4,"Next cell "+std::to_string(animal->next->x)+","+std::to_string(animal->next->y));
        return wrap_panel_lines(lines);
    }
    if (playable_hunting() && selected_ && !selected_walker_) {
        const auto owner=world_->building_owner_at(*selected_);
        if (owner && world_->building(*owner).kind==simulation::Object::OriginalHuntersTent) {
            const auto& state=*world_->hunting_state();const auto& body=world_->building(*owner);
            const auto tent=std::find_if(state.tents.begin(),state.tents.end(),[&](const auto& row){return row.tent_id==*owner;});
            const auto visual=std::find_if(hunting_visuals_.begin(),hunting_visuals_.end(),[&](const auto& row){return row.tent_id==*owner;});
            if (tent==state.tents.end() || visual==hunting_visuals_.end()) throw std::logic_error("Paid Hunting Tent lost prepared identity");
            const auto hunter=std::find_if(state.hunters.begin(),state.hunters.end(),[&](const auto& row){return tent->hunter && row.id==*tent->hunter;});
            int reserved=0;std::uint64_t dispatched=0;
            for (const auto& active:state.hunters) if (active.tent_id==*owner) reserved+=active.reserved;
            return visit_agriculture_food(*world_,[&](const auto& food) {
            for (const auto& trip:food.trips) if (trip.source==*owner)
                for (std::size_t resource=0;resource<trip.loaded.size();++resource) reserved+=trip.loaded[resource]-trip.delivered[resource]-trip.returned[resource];
            lines={"Hunters Tent33 #"+std::to_string(static_cast<unsigned>(*owner))};
            for (const auto& stock:food.stocks) if (stock.building_id==*owner) {
                lines.push_back("Meat stock "+std::to_string(stock.amounts[simulation::hunting_food_index])+"/8 | reserved "+std::to_string(reserved));
                dispatched=stock.departed[simulation::hunting_food_index];
                if (stock.amounts[simulation::hunting_food_index]+reserved>=8) lines.push_back("Tent capacity committed; no additional hunt");
            }
            lines.push_back("Workers "+std::to_string(inspection_workers_assigned(*owner))+"/"+std::to_string(world_->workforce_required(*owner)));
            lines.push_back(world_->building_on_fire(*owner) ? "Status: Tent on fire":!body.operating_enabled ?
                "Status: paused; begun movement drains safely":!inspection_building_staffed(*owner) ? "Status: understaffed":
                !visual->road_connected ? "Status: road entrance missing":"Status: staffed and operating");
            lines.push_back("Active hunters "+std::to_string(hunter==state.hunters.end() ? 0:1)+"/1");
            lines.push_back("Animals alive "+std::to_string(state.animals.size())+" | habitats "+std::to_string(state.habitats.size()));
            if (hunter!=state.hunters.end()) {
                lines.push_back("Hunter #"+std::to_string(hunter->id.value)+" "+simulation::hunting_hunter_phase_name(hunter->phase));
                lines.push_back("Hunter cargo "+std::to_string(hunter->cargo)+"/1 Meat | reserved "+std::to_string(hunter->reserved));
                lines.push_back(std::string("Movement: ")+simulation::hunting_movement_result_name(hunter->movement));
                lines.push_back("Route vertex "+std::to_string(hunter->path_vertex)+"/"+std::to_string(hunter->path.size())+
                    " | edge "+std::to_string(hunter->edge_progress)+"/5");
                lines.push_back("Hunter cell "+std::to_string(hunter->current.x)+","+std::to_string(hunter->current.y));
                lines.push_back("Work "+std::to_string(hunter->work_progress)+
                    (hunter->phase==simulation::HuntingHunterPhase::Unloading ? "/20 unload ticks":"/60 hunting ticks"));
                const auto animal=std::find_if(state.animals.begin(),state.animals.end(),[&](const auto& row){return hunter->target && row.id==*hunter->target;});
                lines.push_back(animal!=state.animals.end() ? "Target #"+std::to_string(animal->id.value)+" "+simulation::hunting_species_name(animal->species):"Target: none; actual return or unloading");
                if (hunter->habitat_index<state.habitats.size()) {
                    const auto& habitat=state.habitats[hunter->habitat_index];
                    const auto live=std::count_if(state.animals.begin(),state.animals.end(),[&](const auto& row){return row.habitat_index==hunter->habitat_index;});
                    lines.push_back("Hunting ground "+std::to_string(habitat.centre.x)+","+std::to_string(habitat.centre.y));
                    lines.push_back("Ground population "+std::to_string(live)+"/3 | regen "+std::to_string(habitat.regeneration_progress)+"/720");
                }
            } else {
                lines.push_back("Hunter: waiting for eligible reachable prey and capacity");
                if (state.animals.empty()) lines.push_back("No live prey; AUTHORED regeneration pending");
            }
            lines.push_back("Meat unloaded "+std::to_string(tent->unloaded)+" | dispatched "+std::to_string(dispatched));
            lines.push_back("Route overlay "+std::to_string(visual->route.size())+"/"+std::to_string(visual->route_total_edges)+" upcoming actual edges (max256)");
            lines.push_back("One hunted animal = one AUTHORED Meat portion");
            lines.push_back("Tent/Hunter/animal art: AUTHORED fallback; Original clips unqualified");
            return wrap_panel_lines(lines);
            });
        }
    }
    if (playable_fishing() && selected_ && !selected_walker_) {
        const auto owner=world_->building_owner_at(*selected_);
        if (owner && world_->building(*owner).kind==simulation::Object::OriginalFishingQuay) {
            const auto& state=*world_->fishing_state();const auto& body=world_->building(*owner);
            const auto quay=std::find_if(state.quays.begin(),state.quays.end(),[&](const auto& row){return row.quay_id==*owner;});
            if (quay==state.quays.end()) throw std::logic_error("Paid Quay lost fishing identity");
            const auto visual=std::find_if(fishing_visuals_.begin(),fishing_visuals_.end(),[&](const auto& row){return row.quay_id==*owner;});
            if (visual==fishing_visuals_.end()) throw std::logic_error("Paid Quay display was not prepared");
            const auto dock=visual->dock;
            lines={"Fishing Quay31 #"+std::to_string(static_cast<unsigned>(*owner))};
            int reserved=0;
            for (const auto& active:state.boats) if (active.quay_id==*owner) reserved+=active.reserved;
            std::uint64_t dispatched=0;
            visit_agriculture_food(*world_,[&](const auto& food) {
            for (const auto& trip:food.trips) if (trip.source==*owner)
                for (std::size_t crop=0;crop<trip.loaded.size();++crop) reserved+=trip.loaded[crop]-trip.delivered[crop]-trip.returned[crop];
            for (const auto& stock:food.stocks) if (stock.building_id==*owner) {
                lines.push_back("Fish stock "+std::to_string(stock.amounts[simulation::fishing_food_index])+"/8 | reserved "+std::to_string(reserved));
                dispatched=stock.departed[simulation::fishing_food_index];
                if (stock.amounts[simulation::fishing_food_index]+reserved>=8) lines.push_back("Quay capacity committed; no additional catch trip");
            }
            });
            lines.push_back("Workers "+std::to_string(inspection_workers_assigned(*owner))+"/"+std::to_string(world_->workforce_required(*owner)));
            lines.push_back(world_->building_on_fire(*owner) ? "Status: Quay on fire":!body.operating_enabled ?
                "Status: paused; begun movement drains safely":!inspection_building_staffed(*owner) ? "Status: understaffed":
                !visual->road_connected ? "Status: road entrance missing":"Status: staffed and operating");
            const auto boat=std::find_if(state.boats.begin(),state.boats.end(),[&](const auto& row){return quay->boat && row.id==*quay->boat;});
            if (boat!=state.boats.end()) {
                lines.push_back("Boat #"+std::to_string(boat->id.value)+" "+simulation::fishing_boat_phase_name(boat->phase));
                lines.push_back("Boat cargo "+std::to_string(boat->cargo)+"/4 | reserved "+std::to_string(boat->reserved));
                lines.push_back(std::string("Movement: ")+simulation::fishing_movement_result_name(boat->movement));
                lines.push_back("Route vertex "+std::to_string(boat->path_vertex)+"/"+std::to_string(boat->path.size())+
                    " | edge "+std::to_string(boat->edge_progress)+"/5");
                lines.push_back("Boat cell "+std::to_string(boat->current.x)+","+std::to_string(boat->current.y));
                if (boat->path_vertex+1<boat->path.size()) {
                    const auto next=boat->path[boat->path_vertex+1];
                    lines.push_back("Next water cell "+std::to_string(next.x)+","+std::to_string(next.y));
                }
                lines.push_back("Work "+std::to_string(boat->work_progress)+
                    (boat->phase==simulation::FishingBoatPhase::Unloading ? "/20 unload ticks":"/40 catch ticks"));
                if (boat->site_index<state.sites.size()) {
                    const auto& site=state.sites[boat->site_index];
                    lines.push_back("Fishing ground "+std::to_string(site.cell.x)+","+std::to_string(site.cell.y));
                    lines.push_back("Ground Fish "+std::to_string(site.stock)+"/8 | regen "+std::to_string(site.regeneration_progress)+"/240");
                    lines.push_back(std::string(site.source_marker ? "Source179 geography":"AUTHORED water ground")+"; finite AUTHORED ecology");
                }
            } else {
                lines.push_back("Boat: idle; waiting for an eligible reachable ground and dock capacity");
                if (state.sites.empty()) lines.push_back("No eligible fishing grounds");
            }
            lines.push_back("Fish unloaded "+std::to_string(quay->unloaded)+" | dispatched "+std::to_string(dispatched));
            lines.push_back("Dock "+std::to_string(dock.x)+","+std::to_string(dock.y)+" | orientation "+std::to_string(quay->orientation));
            lines.push_back("Route overlay "+std::to_string(visual->route.size())+"/"+std::to_string(visual->route_total_edges)+" upcoming actual edges (max256)");
            lines.push_back("One Fish = one AUTHORED World Food portion");
            lines.push_back(building_visuals_active() && building_sprite_ && building_profile_ && building_profile_->fishing_prepared ?
                "Quay art: curated Original pixels; authored static pose/anchor":agriculture_reconfiguration() ?
                "Quay art: AUTHORED geometry; Original static art unavailable":"Quay art: authored marker; Original static art disabled/unavailable");
            lines.push_back("Boat art: explicit authored fallback; Original clip unqualified");
            return wrap_panel_lines(lines);
        }
    }
    if (original_irrigation() && selected_ && !selected_walker_) {
        if (const auto id=world_->building_owner_at(*selected_);
            id && world_->building(*id).kind==simulation::Object::OriginalIrrigationPump) {
            const auto row=std::lower_bound(irrigation_pump_display_.begin(),irrigation_pump_display_.end(),*id,
                [](const auto& status,auto wanted){return status.first<wanted;});
            if (row==irrigation_pump_display_.end() || row->first!=*id)
                throw std::logic_error("Paid Pump display status was not prepared after World publication");
            const auto& pump=row->second;
            lines={"Irrigation Pump203 #"+std::to_string(static_cast<unsigned>(*id)),
                pump.supplying ? "Supplying connected Ditches":"Not supplying: "+pump.reason,
                "Workers "+std::to_string(pump.assigned_workers)+"/"+std::to_string(world_->workforce_required(*id)),
                std::string("Intake: ")+(pump.intake_valid ? "eight water cells valid":"INVALID"),
                "Orientation "+std::to_string(pump.orientation)+"; paid shoreline2x2",
                "Water starts at the next scheduled irrigation update",
                irrigation_productivity() ? "Eligible wet growth earns +1 progress per4 actual wet growth ticks":
                playable_agriculture() ? "AUTHORED base yields; all five Food crops active; no irrigation bonus":
                    "Yield bonuses PARTIAL; Rice/Cabbage/Soy remain locked"};
            if (!building_profile_ || !building_profile_->irrigation_prepared) lines.push_back(agriculture_reconfiguration() ?
                "Irrigation art: AUTHORED geometry; supply is World-owned":"Original irrigation art unavailable; authored marker");
            return wrap_panel_lines(lines);
        }
        const bool installed=selected_->x>=0 && selected_->y>=0 && selected_->x<world_->width() && selected_->y<world_->height() &&
            !irrigation_visual_mask_.empty() && irrigation_visual_mask_[static_cast<std::size_t>(selected_->y)*static_cast<std::size_t>(world_->width())+static_cast<std::size_t>(selected_->x)];
        if (installed) return wrap_panel_lines({"Irrigation Ditch202",world_->irrigation_ditch_wet(*selected_) ? "WET: supplied by an eligible Pump":"DRY: no current supplied connection", "Shift-X removes installed Ditch; no refund", irrigation_productivity() ? "Shift-V shows actual supply; only eligible wet growth earns extra work":playable_agriculture() ? "Shift-V shows actual supplied state; AUTHORED base yields, no water bonus":
            "Shift-V shows actual supplied state; yield bonuses PARTIAL"});
    }

    if (selected_ && !selected_walker_ && world_->map_permissions()) {
        const auto& permissions=*world_->map_permissions();
        if(const auto* ramp=world_->source_cell_ramp_claim(*selected_))return wrap_panel_lines({
            "Authored source-cell ramp #"+std::to_string(ramp->id.value),
            "Low source: "+std::to_string(ramp->source_cell.x)+","+std::to_string(ramp->source_cell.y),
            "High road: "+std::to_string(ramp->high_neighbor.x)+","+std::to_string(ramp->high_neighbor.y),
            "Stored heights: "+std::to_string(int(ramp->low_height))+" -> "+std::to_string(int(ramp->high_height)),
            "Source-centre surface: "+std::to_string(double(ramp->low_height)+.5),
            "Paid $40; authored classic economy",
            "Three axial road claims; no lateral entry",
            "No ramp removal or refund in V1"});
        if(const auto* r=world_->ramp_endpoint(*selected_))return wrap_panel_lines({
            "OpenEmperor Ramp #"+std::to_string(r->id.value),
            "Endpoint A: "+std::to_string(r->endpoint_a.x)+","+std::to_string(r->endpoint_a.y),
            "Endpoint B: "+std::to_string(r->endpoint_b.x)+","+std::to_string(r->endpoint_b.y),
            "Heights: "+std::to_string(r->height_a)+" -> "+std::to_string(r->height_b)+" | delta "+std::to_string(int(r->height_b)-int(r->height_a)),
            std::string("Axis: storage ")+(r->endpoint_a.x!=r->endpoint_b.x?"X":"Y"),
            "Paid $40; upkeep 0; authored slope",
            world_->transport_edge_allowed(r->endpoint_a,r->endpoint_b)?"Height transition via Sandbox Ramp":"Disconnected: endpoint road missing",
            "Ramp demolition unsupported in V1"});
        const auto* bridge=world_->bridge_at(*selected_);
        if(!bridge)bridge=world_->bridge_bank_at(*selected_);
        if(bridge) {
            lines={"OpenEmperor Bridge #"+std::to_string(bridge->id.value),
                std::string("Axis: ")+(bridge->axis==simulation::BridgeAxis::StorageX?"storage X":"storage Y"),
                "Water length: "+std::to_string(bridge->water_cells.size()),
                "Bank A: "+std::to_string(bridge->bank_a.x)+","+std::to_string(bridge->bank_a.y),
                "Bank B: "+std::to_string(bridge->bank_b.x)+","+std::to_string(bridge->bank_b.y),
                "Signed deck height: "+std::to_string(bridge->deck_height),
                "Paid cost: $"+std::to_string(bridge->paid_cost)+"; upkeep: 0",
                "Source: Sandbox bridge; authored timber visual",
                world_->transport_cell(*selected_)?"Traversable now: yes":"Bank road missing; blocked now",
                world_->transport_edge_allowed(bridge->bank_a,bridge->water_cells.front())?"Bank A connected":"Bank A road missing",
                world_->transport_edge_allowed(bridge->water_cells.back(),bridge->bank_b)?"Bank B connected":"Bank B road missing",
                "Longitudinal deck edges only; no building entrance",
                "Whole-span removal unavailable in V1"};
            return wrap_panel_lines(lines);
        }
        if(permissions.bridge_water(*selected_))return wrap_panel_lines({"Normal water: bridge-eligible",
            "Unbuilt water: blocked now","Not a verified original traversable bridge",
            "B Bridge: drag between existing equal-height bank roads"});
        if (const auto* gate=permissions.fixed_gate(*selected_)) {
            lines={"Original gate #"+std::to_string(gate->id.value),
                permissions.fixed_passage(*selected_) ? "Fixed passage":"Protected gate structure",
                "OpenEmperor open passage rule"};
            if (debug_open_) {
                lines.push_back("Transport source: "+std::string(simulation::transport_cell_source_name(world_->transport_source(*selected_))));
                lines.push_back("Map policy: "+std::to_string(permissions.policy_version()));
                lines.push_back(world_->transport_cell(*selected_) ? "Traversable: yes":"Traversable: no");
            }
            for (std::size_t side=0;side<2;++side) {
                const auto corridor=side==0 ? gate->corridor.front():gate->corridor.back();
                lines.push_back(std::string("Opening ")+(side==0 ? "A":"B")+
                    (world_->transport_edge_allowed(corridor,gate->openings[side]) ?
                        " connected":" not connected"));
            }
            if (debug_open_) {
                const auto provenance=maps::landscape_inspection_lines(background_.plan(),
                    {static_cast<unsigned>(selected_->x),static_cast<unsigned>(selected_->y)},
                    background_.elevated(),&camera_);
                lines.insert(lines.end(),provenance.begin(),provenance.end());
            }
            return wrap_panel_lines(lines);
        }
        const auto classification=permissions.original_road_classification(*selected_);
        if (world_->object_at(*selected_)==simulation::Object::Empty &&
            classification!=simulation::OriginalRoadClassification::None) {
            lines={"Original map road",std::string("Classification: ")+
                simulation::original_road_classification_name(classification)};
            if (world_->original_road(*selected_)) {
                lines.push_back("Transport source: Original map road");
                lines.push_back("Imported under policy: "+std::to_string(permissions.policy_version()));
                lines.push_back("Traversable: yes");
                lines.push_back("Fixed road: free; cannot build over or remove.");
            } else {
                lines.push_back("Traversable: no");
                lines.push_back(classification==simulation::OriginalRoadClassification::GroundRoad ?
                    "Original road is visual-only under this saved policy.":
                    simulation::original_road_classification_reason(classification));
            }
            lines.push_back("Signed height: "+std::to_string(permissions.cell_height(*selected_)));
            if (debug_open_) {
                const auto visual=road_visual_diagnostic(*selected_);
                constexpr char hex[]="0123456789abcdef";
                lines.push_back(std::string("Road mask 0x")+hex[visual.mask]+" | entrance 0x"+hex[visual.entrance]);
                lines.push_back(visual.mode);
                if(visual.actual_asset)lines.push_back("Draw asset "+visual.actual_asset->archive_relative_path.generic_string()+
                    " #"+std::to_string(visual.actual_asset->image_index));
                if(!visual.fallback.empty())lines.push_back(visual.fallback);
                const auto provenance=maps::landscape_inspection_lines(background_.plan(),
                    {unsigned(selected_->x),unsigned(selected_->y)},background_.elevated(),&camera_);
                lines.insert(lines.end(),provenance.begin(),provenance.end());
            }
            return wrap_panel_lines(lines);
        }
    }
    if (debug_open_ && selected_walker_) {
        const auto found=std::find_if(world_->couriers().begin(),world_->couriers().end(),
            [&](const auto& courier){return courier.id==*selected_walker_;});
        if (found!=world_->couriers().end()) {
            std::vector<std::string> walker_lines{
                "Visible walker #"+std::to_string(static_cast<unsigned>(found->id)),
                std::string("Role: ")+courier_role_label(found->role),
                "Owner: "+std::to_string(static_cast<unsigned>(found->owner))+
                    " target: "+std::to_string(static_cast<unsigned>(found->target)),
                std::string("Phase: ")+simulation::courier_phase_name(found->phase),
                "Cargo: "+std::to_string(displayed_courier_cargo(*world_,*found)),
                std::string("Goods: ")+displayed_courier_good(*world_,*found)};
            if (original_agriculture()) visit_agriculture_food(*world_,[&](const auto& food) { for (const auto& trip:food.trips)
                if (trip.transfer.courier_id==found->id) for (std::size_t crop=0;crop<trip.loaded.size();++crop)
                    walker_lines.push_back(std::string(agriculture_food_name(crop,salt_spices_meals()))+" cargo "+
                        std::to_string(trip.loaded[crop]-trip.delivered[crop]-trip.returned[crop])); });
            if (original_production_fixture()) walker_lines.push_back("Incoming reserved: "+
                std::to_string(displayed_courier_reservation(*world_,*found)));
            if (found->role==simulation::CourierRole::OriginalMusicPerformer && original_music_venues()) {
                for (const auto& school:world_->original_production_state()->culture->schools)
                    if (school.courier_id==found->id && school.latest_trip) {
                        walker_lines.push_back("Performer #"+std::to_string(static_cast<std::uint64_t>(school.latest_trip->performer_id)));
                        walker_lines.push_back(original_venue_house_service() ?
                            "One-way to Theatre75; no direct House grant":"One-way to Theatre75; no House effect");
                        break;
                    }
            }
            if (found->role==simulation::CourierRole::OriginalVenueMusic && original_venue_house_service()) {
                for (const auto& trip:world_->original_production_state()->services.trips)
                    if (trip.transfer.courier_id==found->id && trip.venue_walker) {
                        const auto& evidence=*trip.venue_walker;
                        walker_lines.push_back("Venue walker #"+std::to_string(static_cast<std::uint64_t>(evidence.walker_id)));
                        walker_lines.push_back("Authored physical House roundtrip");
                        walker_lines.push_back("Departed "+std::to_string(evidence.dispatched_tick)+
                            " | Music performer #"+std::to_string(static_cast<std::uint64_t>(evidence.dispatch_music.performer_id)));
                        if (trip.arrival_tick) walker_lines.push_back("House arrival "+std::to_string(*trip.arrival_tick)+
                            (trip.visit_applied ? "; Music96 granted":"; no Music grant"));
                        else walker_lines.push_back("No actual House arrival yet");
                        if (evidence.arrival_music) walker_lines.push_back("Arrival Music performer #"+
                            std::to_string(static_cast<std::uint64_t>(evidence.arrival_music->performer_id)));
                        break;
                    }
            }
            const auto role=walker_visual_role(found->role);
            const bool configured=role && walker_profile_ && walker_profile_->find(*role);
            const auto source=walker_source_==VisualProfileSource::Custom ? walker_source_:
                food_market_visual(role) && (market_walker_extension_ || !configured) ? market_walker_source_:
                role==assets::WalkerVisualRole::FireInspector && (fire_inspector_extension_ || !configured) ?
                    fire_inspector_source_:
                role==assets::WalkerVisualRole::Service && (service_walker_extension_ || !configured) ?
                    service_walker_source_:
                role==assets::WalkerVisualRole::HealthWorker && (health_walker_extension_ || !configured) ?
                    health_walker_source_:walker_source_;
            walker_lines.push_back(std::string("Family: ")+(role ? assets::walker_role_name(*role):"unassigned")+
                " | source: "+visual_profile_source_name(source));
            if (found->path.size()>1 && found->path_vertex<found->path.size()-1) {
                const auto from=found->path[found->path_vertex],to=found->path[found->path_vertex+1];
                const auto direction=current_storage_direction(*found);
                walker_lines.push_back("Edge: ("+std::to_string(from.x)+","+std::to_string(from.y)+
                    ")->("+std::to_string(to.x)+","+std::to_string(to.y)+") "+
                    (direction ? storage_direction_label(*direction):"invalid"));
            } else {
                walker_lines.push_back("Edge: none | static pose");
            }
            walker_lines.push_back(walker_clip_status(*found));
            return wrap_panel_lines(walker_lines);
        }
    }
    if (debug_open_ && selected_ && (selected_landscape_ || world_->object_at(*selected_)==simulation::Object::Empty))
        return wrap_panel_lines(maps::landscape_inspection_lines(background_.plan(),
            {static_cast<unsigned>(selected_->x),static_cast<unsigned>(selected_->y)},background_.elevated(),&camera_));
    const auto add_maintenance=[&](simulation::BuildingId id) {
        const auto& b=world_->building(id);
        const auto cost=original_production_fixture() ?
            static_cast<std::int64_t>(world_->workforce_required(id))*simulation::original_worker_upkeep_funds:
            simulation::maintenance_cost(rules_,b.kind);
        if (!cost) {
            if (debug_open_ && simulation::maintenance_profile(rules_) && b.kind==simulation::Object::Household)
                lines.push_back("Maintenance none.");
            return;
        }
        const auto interval=original_production_fixture() ? world_->original_worker_upkeep_interval():
            simulation::Rules::maintenance_interval_ticks;
        lines.push_back("Maintenance: "+std::to_string(cost)+" every "+std::to_string(interval)+" ticks");
        const auto due=world_->maintenance_due_in(id);
        if (due) lines.push_back("Next due: "+std::to_string(*due ? *due:interval)+" ticks");
        if (!b.operating_enabled) lines.push_back("Maintenance continues while paused.");
    };
    const auto add_service_diagnosis=[&](simulation::BuildingId id) {
        if (!service_overlay_ || !simulation::service_profile(rules_)) return;
        const auto& home=world_->building(id);
        const auto service=sandbox_ui::service_coverage(world_->ticks(),home.service_until_tick,home.demand_progress);
        if (!service.active) lines.push_back("Coverage remaining: 0 ticks");
        lines.push_back(!service.next_demand ? "Coverage at next demand: unknown":
            service.valid_at_next_demand ? "Coverage at next demand: valid":
            service.active ? "Coverage expires by demand unless revisited.":
            "Coverage missing at next demand unless revisited.");
        lines.push_back("Future Service arrival: unknown.");
        const auto reachable=world_->service_route_available(id);
        lines.push_back(!reachable ? "Service route: unknown":
            *reachable ? "Service route: known reachable":"Service route: no known route");
    };
    const auto add_house_income=[&](simulation::BuildingId id) {
        const auto& home=world_->building(id);
        const auto demand=world_->household_demand_status(id);
        lines.push_back(std::string("Food: ")+(demand.food_available ? "available":"missing")+
            " ("+std::to_string(home.food_stock)+")");
        lines.push_back(std::string("Pottery: ")+(demand.pottery_available ? "available":"missing")+
            " ("+std::to_string(home.pottery_stock)+")");
        lines.push_back(demand.service_available ? "Service active: "+
            std::to_string(world_->household_service_remaining(id))+" ticks left":"Service: missing");
        if (demand.burning) lines.push_back("Fire blocks demand now.");
        if (demand.sick) lines.push_back("Sickness blocks demand now.");
        lines.push_back("Next demand: "+std::to_string(simulation::Rules::household_demand_ticks-
            home.demand_progress)+" ticks");
        lines.push_back(home.last_demand_status==0 ? "Last demand: none yet":
            home.last_demand_status==1 ? "Last demand: supplied; tax paid":"Last demand: unmet; no tax");
        add_service_diagnosis(id);
        lines.push_back("Taxes contributed: "+std::to_string(world_->household_tax_contributed(id)));
        lines.push_back("Payment depends on conditions at the demand deadline.");
    };
    const auto add_connectivity=[&]() {
        const auto diagnostic=road_connectivity_lines();
        lines.insert(lines.end(),diagnostic.begin(),diagnostic.end());
    };
    const auto add_fire_status=[&](simulation::BuildingId id) {
        const auto& body=world_->building(id);
        if (!original_fire_protection() || !simulation::fire_eligible(body.kind,rules_,world_->rule_version())) return;
        lines.push_back("Fire risk: "+std::to_string(body.fire_risk)+"/"+
            std::to_string(simulation::Rules::fire_risk_threshold));
        lines.push_back(world_->building_on_fire(id) ?
            "ON FIRE - "+std::to_string(world_->fire_remaining(id))+" ticks remaining":
            world_->building_fire_protected(id) ?
            "Protection active - "+std::to_string(world_->fire_protection_remaining(id))+" ticks":"Unprotected");
    };
    if (fire_watch_selected()) {
        const auto id=*selected_building();
        const auto& b=world_->building(id);
        lines.push_back("Fire Watch #"+std::to_string(static_cast<std::uint32_t>(id)));
        if (original_fire_protection()) {
            lines.push_back("Authored price $80; requires 2 workers");
            lines.push_back("Actual arrival grants 2400 ticks protection");
            add_fire_status(id);
        }
        lines.push_back("Workers assigned "+std::to_string(inspection_workers_assigned(id))+"/"+
            std::to_string(world_->workforce_required(id)));
        lines.push_back(std::string("Operation: ")+(b.operating_enabled ? "Running":"Paused"));
        lines.push_back(std::string("Priority: ")+simulation::workforce_priority_name(b.workforce_priority));
        for (const auto& c:world_->couriers()) if (c.owner==id) {
            lines.push_back(std::string("Inspector phase: ")+simulation::delivery_phase_name(c.phase));
            lines.push_back("Current target: "+(c.phase==simulation::CourierPhase::IdleAtWorkshop ?
                std::string("-"):std::to_string(static_cast<std::uint32_t>(c.target))));
            const auto decision=world_->courier_dispatch_status(c.id);
            lines.push_back(std::string("Route status: ")+simulation::courier_dispatch_status_name(decision.status));
            if (c.phase!=simulation::CourierPhase::IdleAtWorkshop && b.operating_enabled)
                lines.push_back("Pause operation to prevent a new patrol.");
        }
        add_connectivity();
        add_maintenance(id);
        lines.push_back("City-wide protected "+std::to_string(world_->protected_buildings())+"/"+
            std::to_string(world_->fire_eligible_buildings()));
        lines.push_back("City-wide burning "+std::to_string(world_->burning_buildings()));
        if (debug_open_) {
            lines.push_back(original_fire_protection() ? "Can burn; footprint 1x1":"Fireproof; footprint 1x1");
            const auto inspector=fire_inspector_display_stats();
            lines.push_back(inspector.active ? "Inspector: curated original walk clip":
                "Inspector marker: "+inspector.fallback_reason);
            const auto* entry=building_profile_ ? building_profile_->find(assets::BuildingVisualRole::FireWatch):nullptr;
            lines.push_back(std::string("Building visuals ")+(building_enabled_ ? "ON":"OFF"));
            lines.push_back(entry ? "SG3 "+entry->id.archive_relative_path.generic_string()+
                " #"+std::to_string(entry->id.image_index):"Fire Watch visual: fallback");
        }
        return wrap_panel_lines(lines);
    }
    const auto house_id=selected_building();
    if (original_production_fixture() && house_id) if (const auto* info=industry_kind(world_->building(*house_id).kind)) {
        const auto id=*house_id;const auto& body=world_->building(id);
        lines={std::string(info->name)+" #"+std::to_string(static_cast<unsigned>(id)),
            "Authored managed recipes",info->recipe,"80 productive ticks / unit",
            "Workers "+std::to_string(inspection_workers_assigned(id))+"/"+std::to_string(world_->workforce_required(id))+
                (body.operating_enabled ? " | Running":" | Paused")};
        append_agriculture_calendar_lines(lines,id);
        const bool plantation=original_plantations() && (body.kind==simulation::Object::OriginalTeaCuringShed237 ||
            body.kind==simulation::Object::OriginalLacquerRefinery238 || body.kind==simulation::Object::OriginalSilkwormShed239 ||
            simulation::original_industry_plant(body.kind));
        if (plantation && world_->plantations_state()) {
            lines[1]="Paid physical plantations (authored work clock)";
            if (original_irrigation() && simulation::original_industry_plant(body.kind)) {
                const auto status=world_->irrigation_field_status(body.cell);
                lines.push_back(status.water_available ? "Irrigation: supplied Ditch within5 cells":"Irrigation: "+status.reason);
                lines.push_back(irrigation_productivity() ? "AUTHORED wet growth earns progress; physical return credits stock":playable_agriculture() ? "AUTHORED base yield; no irrigation bonus":"Irrigation yield bonus: PARTIAL / inactive");
            }

            lines[2]=simulation::original_industry_plant(body.kind) ?
                "Bound paid source; work area -3..+4":"Paid plants -> physical returned harvest -> output";
            lines[3]=irrigation_productivity() ? "80 earned growth units / plant;1 unit / real return":"80 productive ticks / plant;1 unit / returned harvest";
            const auto& plantations=*world_->plantations_state();
            const auto plant_line=[&](const simulation::PlantationPlant& plant) {
                lines.push_back("Plant #"+std::to_string(static_cast<unsigned>(plant.plant_id))+" growth "+
                    std::to_string(plant.growth)+"/80"+(plant.growth==80 ? " READY":""));
                lines.push_back("Picked "+std::to_string(plant.harvested)+"; returned "+std::to_string(plant.returned));
            };
            if (simulation::original_industry_plant(body.kind)) {
                for (const auto& plant:plantations.plants) if (plant.plant_id==id) {
                    plant_line(plant);
                    const auto& source_body=world_->building(plant.source_id);
                    lines.push_back("Bound source #"+std::to_string(static_cast<unsigned>(plant.source_id)));
                    lines.push_back("Source workers "+std::to_string(inspection_workers_assigned(plant.source_id))+"/"+
                        std::to_string(world_->workforce_required(plant.source_id))+(source_body.operating_enabled ? " | Running":" | Paused"));
                }
            } else {
                std::size_t plants=0,ready=0;
                for (const auto& plant:plantations.plants) if (plant.source_id==id) {++plants;ready+=plant.growth==80;}
                lines.push_back("Paid plants "+std::to_string(plants)+"; ready "+std::to_string(ready));
                for (const auto& plant:plantations.plants) if (plant.source_id==id) plant_line(plant);
            }
            for (const auto& source:plantations.sources) if (source.building_id==id ||
                (simulation::original_industry_plant(body.kind) && source.latest_trip && source.latest_trip->plant_id==id)) {
                const auto& actor=world_->courier(source.courier_id);
                lines.push_back("Grower channel #"+std::to_string(static_cast<unsigned>(source.courier_id))+" | "+simulation::courier_phase_name(actor.phase));
                if (source.latest_trip) {
                    const auto& trip=*source.latest_trip;
                    lines.push_back("Grower #"+std::to_string(static_cast<std::uint64_t>(trip.grower_id))+" plant #"+
                        std::to_string(static_cast<unsigned>(trip.plant_id))+" cargo "+std::to_string(world_->plantation_grower_cargo(source.courier_id)));
                    lines.push_back(trip.returned_tick ? "Actual return received":trip.picked_tick ? "Picked; returning to source":"Travelling to harvest");
                }
                lines.push_back(std::string("Grower state: ")+world_->courier_blockage(source.courier_id));
                lines.push_back("Grower art: named marker (native family budget)");
            }
        }
        const auto& state=world_->original_production_state()->industry;
        for (const auto& source:state.sources) if (source.building_id==id && !plantation) {
            lines.push_back("Progress "+std::to_string(source.progress)+"/80 | made "+std::to_string(source.completed));
            if (info->kind==simulation::Object::OriginalPaperMaker45)
                lines.push_back("Hemp input "+std::to_string(displayed_original_stock(*world_,id,original::Goods::Hemp))+"/8");
            if (info->kind==simulation::Object::OriginalBronzewareMaker42)
                lines.push_back("Clay input "+std::to_string(body.input_clay)+"/8; used "+std::to_string(source.clay_used));
            if (info->kind>=simulation::Object::OriginalTeaCuringShed237 && info->kind<=simulation::Object::OriginalSilkwormShed239)
                lines.push_back(source.plant_id ? "Paid plant #"+std::to_string(static_cast<unsigned>(*source.plant_id)):"Buy matching adjacent plant");
        }
        for (const auto& stock:state.auxiliary) if (stock.building_id==id) {
            const auto amount=[&](std::size_t g){return std::string(aux_names[g])+" "+std::to_string(stock.amounts[g])+"/8";};
            if (info->kind==simulation::Object::OriginalBronzeSmelter39) lines.push_back(amount(0)+" "+amount(1));
            else if (info->kind==simulation::Object::OriginalLacquerwareMaker44) lines.push_back(amount(0)+" "+amount(3));
            else if (info->kind==simulation::Object::OriginalLoggingShed38) lines.push_back(amount(0));
            else if (info->kind==simulation::Object::OriginalBronzewareMaker42) lines.push_back(amount(1));
            else if (info->kind==simulation::Object::OriginalPaperMaker45) lines.push_back(amount(4));
            else if (info->kind==simulation::Object::OriginalWeaver47 || info->kind==simulation::Object::OriginalSilkwormShed239) lines.push_back(amount(2));
            else if (info->kind==simulation::Object::OriginalLacquerRefinery238) lines.push_back(amount(3));
        }
        if (const auto output=simulation::original_industry_goods::output(body.kind))
            lines.push_back(std::string(body.kind==simulation::Object::OriginalTeaCuringShed237 ? "Tea":
                body.kind==simulation::Object::OriginalWeaver47 ? "Silk":
                body.kind==simulation::Object::OriginalBronzewareMaker42 ? "Bronzeware":"Lacquerware")+
                " output "+std::to_string(displayed_original_stock(*world_,id,*output))+"/8");
        for (const auto& ore:state.managed_ore) if (ore.building_id==id)
            lines.push_back("Managed Ore "+std::to_string(ore.stock)+"/8 | work "+std::to_string(ore.progress)+"/80");
        for (const auto& source:state.sources) if (source.plant_id==id)
            lines.push_back("Bound source #"+std::to_string(static_cast<unsigned>(source.building_id)));
        for (const auto& actor:world_->couriers()) if (actor.owner==id)
            lines.push_back(std::string(displayed_courier_good(*world_,actor))+" cargo "+std::to_string(displayed_courier_cargo(*world_,actor)));
        const auto plant_art=plantation_visual_diagnostic(id);
        if (plant_art.applicable) {
            lines.push_back(plant_art.active ? "Art: Original plant; authored growth projection":"Art: "+plant_art.fallback_reason);
            if (plant_art.stage) lines.push_back("Canonical plant image offset "+std::to_string(*plant_art.stage));
        } else if (!append_original_building_visual_diagnostic(lines,id)) {
            lines.push_back(agriculture_reconfiguration() ? "Art: AUTHORED state-driven geometry":"Art: authored marker");
            lines.push_back("Original static lifecycle unverified");
        }
        add_fire_status(id);add_connectivity();return wrap_panel_lines(lines);
    }
    if (original_influence_fixture() && house_id) {
        const auto& b=world_->building(*house_id);
        if (original_production_fixture() && simulation::original_house_kind(b.kind)) {
            const auto d=world_->original_housing_diagnosis(*house_id);const auto& h=d.actual;
            const auto at=std::find_if(world_->original_production_state()->water.houses.begin(),
                world_->original_production_state()->water.houses.end(),[&](const auto& row){return row.building_id==*house_id;});
            const int raw=at==world_->original_production_state()->water.houses.end() ? 0:at->normal_timer;
            lines={std::string(d.elite_family ? "Elite #":"Common #")+std::to_string(static_cast<unsigned>(*house_id))+
                    " Type"+std::to_string(static_cast<unsigned>(h.type))+(d.elite_family ?
                        d.actual_footprint_side==4 ? " 4x4":" plot2x2":" 2x2"),
                "Residents"+std::to_string(h.occupants)+" Admit"+std::to_string(d.admission_capacity)+" Census"+std::to_string(d.census_capacity),
                "Des"+std::to_string(d.cached_desirability)+" ["+std::to_string(d.current.low)+","+
                    std::to_string(d.current.high)+"] Ctr"+std::to_string(h.devolve_counter)+"/"+std::to_string(d.devolve_limit),
                "Water"+std::to_string(h.water)+" Raw"+std::to_string(raw),
                "Goods H"+std::to_string(h.hemp)+" C"+std::to_string(h.ceramics)+" T"+std::to_string(h.tea)+
                    " S"+std::to_string(h.silk)+" B"+std::to_string(h.bronzeware)+" L"+std::to_string(h.lacquerware),
                "Herbalist"+std::to_string(h.herbalist)+" | Acupuncture"+std::to_string(h.acupuncture),
                "Ancestor"+std::to_string(h.ancestor)+" Confucian"+std::to_string(h.confucian),
                "Daoist"+std::to_string(h.daoist)+" Buddhist"+std::to_string(h.buddhist)+" /40",
                "Music"+std::to_string(h.music)+" Acrobat"+std::to_string(h.acrobat)+" Drama"+std::to_string(h.drama)};
            if (original_venue_house_service()) {
                for (const auto& witness:world_->original_production_state()->services.witnesses)
                    if (witness.building_id==*house_id && witness.role==original::ServiceRole::Music && witness.venue_walker) {
                        lines.push_back("Actual Venue Music arrival "+std::to_string(witness.arrival_tick));
                        lines.push_back("Theatre #"+std::to_string(static_cast<std::uint32_t>(witness.provider_id))+
                            " | walker #"+std::to_string(static_cast<std::uint64_t>(witness.venue_walker->walker_id)));
                        break;
                    }
            }
            if (!append_agriculture_stock_lines(*world_,*house_id,lines,8)) for (const auto& food:world_->original_production_state()->food.stocks) if (food.building_id==*house_id) {
                lines.push_back("Food: "+std::to_string(food.amounts[0]+food.amounts[1])+"/8 Quality: "+std::to_string(h.food_quality)+
                    " W"+std::to_string(food.amounts[0])+" M"+std::to_string(food.amounts[1]));
                lines.push_back("Food demand misses: "+std::to_string(food.missed_demands));
            }
            const auto tax=world_->original_house_tax_status(*house_id);
            lines.push_back("Tax rate "+std::to_string(tax.rate)+" x residents "+std::to_string(tax.occupants));
            lines.push_back("If assessed now "+std::to_string(tax.amount_if_assessed_now)+
                (tax.burning ? " | FIRE exempt":tax.inhabited ? " | eligible":" | empty exempt"));
            lines.push_back("Tax paid total "+std::to_string(tax.paid_total));
            lines.push_back(tax.next_assessment_tick ? "Next tax tick "+std::to_string(*tax.next_assessment_tick):"Next tax unavailable");
            if (tax.last_assessment) lines.push_back("Last tax tick "+std::to_string(tax.last_assessment->tick)+
                " type"+std::to_string(static_cast<unsigned>(tax.last_assessment->type))+
                " residents"+std::to_string(tax.last_assessment->occupants));
            add_fire_status(*house_id);
            lines.push_back("Scroll: housing diagnosis");
            lines.push_back(std::string(simulation::original_housing_type_name(h.type)));
            const auto visual=original_house_visual_diagnostic(*house_id);
            lines.push_back(d.elite_family ? d.actual_footprint_side==4 ?
                visual.active ? original_house_source_==VisualProfileSource::Custom ?
                    "Elite4x4; custom static body":"Elite4x4; original static body":"Elite4x4; authored courtyard":
                "Growth4x4 unreserved":"Common family; Original2x2");
            if (d.materialization_pending) {
                lines.push_back(d.materialization_ready ? "Growth ready; await immigration":
                    std::string("Growth blocked: ")+(d.materialization_diagnostic.blocker==simulation::BuildBlocker::InvalidEdge ?
                        "No legal4x4 road entrance":simulation::build_blocker_reason(d.materialization_diagnostic.blocker)));
                if (!d.materialization_ready && d.materialization_diagnostic.cell) lines.push_back("Growth cell "+
                    std::to_string(d.materialization_diagnostic.cell->x)+","+
                    std::to_string(d.materialization_diagnostic.cell->y));
            }
            if (visual.active) {
                lines.push_back(std::string(original_house_source_==VisualProfileSource::Custom ?
                    "Custom House art: ":"Original House art: ")+visual.selection);
                lines.push_back("SG3 "+visual.asset->archive_relative_path.generic_string()+" #"+std::to_string(visual.asset->image_index));
                lines.push_back("Evidence: "+visual.evidence);
            } else if (building_profile_ && building_profile_->original_house_prepared) {
                lines.push_back("Art: authored fallback");
                lines.push_back("Art fallback: "+visual.fallback_reason);
            } else lines.push_back("Original housing art pending");
            if (d.awaiting_admission) lines.push_back("Await actual immigration");
            else if (d.common_terminal) lines.push_back("Common terminal; no Elite jump");
            else if (d.elite_terminal) lines.push_back("Elite terminal");
            else lines.push_back("Pure next type"+std::to_string(static_cast<unsigned>(d.pure_result_type))+
                " counter"+std::to_string(d.pure_result_counter));
            lines.push_back("Current row"+std::to_string(static_cast<unsigned>(d.current.row))+
                (d.current.needs_met ? " requirements met":" requirements missing"));
            lines.push_back("Next row"+std::to_string(static_cast<unsigned>(d.next.row))+
                (d.next.needs_met ? " requirements met":" requirements missing"));
            lines.push_back("Actual DES"+std::to_string(d.cached_desirability)+" Low"+std::to_string(d.current.low)+
                " High"+std::to_string(d.current.high));
            lines.push_back("Counter"+std::to_string(h.devolve_counter)+" / "+std::to_string(d.devolve_limit)+" tolerated");
            const auto requirements=[&](std::string_view name,const simulation::OriginalHousingRowDiagnosis& row) {
                lines.push_back(std::string(name)+" actual / model needs");
                for (const auto& need:row.requirements) {
                    const bool alternative=need.field==original::HouseField::DaoistOrBuddhist ||
                        need.field==original::HouseField::BronzewareOrLacquerware;
                    lines.push_back(std::string(simulation::original_housing_requirement_name(need.field))+" "+
                        std::to_string(need.actual)+(alternative ? "|"+std::to_string(need.alternative):"")+" need"+
                        std::to_string(need.required)+(need.met ? " OK":" MISSING"));
                }
            };
            requirements("Current",d.current);requirements("Next",d.next);
            lines.push_back("H Hemp C Ceramics T Tea");lines.push_back("S Silk B Bronze L Lacquer");
            lines.push_back("15-row matrix hypothetical");
            lines.push_back("Availability is not arrival");
            return wrap_panel_lines(lines);
        }
        if (b.kind==simulation::Object::OriginalInfluenceSource)
            return wrap_panel_lines({"Well72 influence source #"+
                std::to_string(static_cast<std::uint32_t>(*house_id)),
                "Authored binding; footprint 2x2; paid 60 Funds",
                "Desirability only; no water, workers, goods or upkeep",
                "Model SHA: "+world_->original_rules_model()->provenance().sha256,
                "Remove: no refund; a new purchase gets a new ID"});
        if (b.kind==simulation::Object::Household) {
            const auto info=world_->original_influence_inspection(*house_id);
            lines={"OriginalHouse #"+std::to_string(static_cast<std::uint32_t>(*house_id)),
                original_production_fixture() ? "Residents: "+std::to_string(world_->household_population(*house_id)):
                    "Paid vacant container; no residents or supply simulation",
                "Desirability: "+std::to_string(info.value),
                "Maximum cell: "+std::to_string(info.selected_cell.x)+","+std::to_string(info.selected_cell.y)};
            if (original_production_fixture()) {
                const auto& houses=world_->original_economy_state()->houses;
                const auto home=std::find_if(houses.begin(),houses.end(),[&](const auto& value){return value.building_id==*house_id;});
                if (home!=houses.end()) {
                    const auto& water=world_->original_production_state()->water.houses[static_cast<std::size_t>(home-houses.begin())];
                    lines[1]="Type "+std::to_string(static_cast<unsigned>(home->house.type))+" | Residents "+std::to_string(home->house.occupants);
                    lines[3]="Water"+std::to_string(home->house.water)+" Raw"+std::to_string(water.normal_timer)+" Counter"+std::to_string(home->house.devolve_counter);
                }
                if (home!=houses.end()) lines.push_back("Ceramics"+std::to_string(home->house.ceramics)+" Hemp"+std::to_string(home->house.hemp)+" /8");
                if (home!=houses.end()) {
                    lines.push_back("Herbalist"+std::to_string(home->house.herbalist)+" | Acupuncture"+std::to_string(home->house.acupuncture));
                    lines.push_back("Ancestor"+std::to_string(home->house.ancestor)+" Confucian"+std::to_string(home->house.confucian));
                    lines.push_back("Daoist"+std::to_string(home->house.daoist)+" Buddhist"+std::to_string(home->house.buddhist)+" /40");
                    lines.push_back("Music"+std::to_string(home->house.music)+" Acrobat"+std::to_string(home->house.acrobat)+
                        " Drama"+std::to_string(home->house.drama));
                }
                if (!append_agriculture_stock_lines(*world_,*house_id,lines,8)) for (const auto& food:world_->original_production_state()->food.stocks) if (food.building_id==*house_id) {
                    lines.push_back("Food: "+std::to_string(food.amounts[0]+food.amounts[1])+"/8 Quality: "+
                        std::to_string(home!=houses.end() ? home->house.food_quality:0)+
                        " W"+std::to_string(food.amounts[0])+" M"+std::to_string(food.amounts[1]));
                    lines.push_back("Food demand misses: "+std::to_string(food.missed_demands));
                }
            }
            for (const auto& entry:info.entries)
                lines.push_back("Source #"+std::to_string(static_cast<std::uint32_t>(entry.building_id))+
                    " Well72 at "+std::to_string(entry.origin.x)+","+std::to_string(entry.origin.y)+
                    ": "+std::to_string(entry.before)+" + "+std::to_string(entry.contribution)+
                    " -> "+std::to_string(entry.after));
            lines.push_back(std::string("Difficulty: ")+original_difficulty_name(world_->original_rules_model()->difficulty()));
            lines.push_back("Model SHA: "+world_->original_rules_model()->provenance().sha256);
            lines.push_back("Well72 fields: DES/STP/SZE/RGE; SZE is value delta");
            return wrap_panel_lines(lines);
        }
    }
    if (original_save_fixture_ && house_id &&
        world_->building(*house_id).kind==simulation::Object::Household)
        return wrap_panel_lines({"OriginalHouse #"+
            std::to_string(static_cast<std::uint32_t>(*house_id)),
            "Developer empty container; scheduler only",
            "No active residents, goods, services or economy operations",
            "Original housing art is not selected"});
    if (original_music_venues() && house_id &&
        (world_->building(*house_id).kind==simulation::Object::OriginalMusicSchool211 ||
         world_->building(*house_id).kind==simulation::Object::OriginalTheatre75)) {
        const auto id=*house_id;const auto& body=world_->building(id);
        const auto& culture=*world_->original_production_state()->culture;
        const bool theatre=body.kind==simulation::Object::OriginalTheatre75;
        lines.push_back(std::string(theatre ? "Theatre75 #":"Music211 #")+
            std::to_string(static_cast<std::uint32_t>(id)));
        lines.push_back(theatre ? "Paid4x4; authored stage art":"Paid2x2; actual Actor34 route");
        lines.push_back("Workers assigned "+std::to_string(inspection_workers_assigned(id))+"/"+
            std::to_string(world_->workforce_required(id)));
        lines.push_back(std::string("Operation: ")+(body.operating_enabled ? "Running":"Paused"));
        if (theatre) {
            const auto row=std::find_if(culture.venues.begin(),culture.venues.end(),[&](const auto& value){return value.building_id==id;});
            if (row!=culture.venues.end()) {
                lines.push_back("Music duration: "+std::to_string(row->music_timer)+"/32");
                lines.push_back("Authored phase35 countdown");
                if (row->last_arrival) {
                    const auto& visit=*row->last_arrival;
                    lines.push_back("Actual arrival: "+std::to_string(visit.arrival_tick));
                    lines.push_back("Performer #"+std::to_string(static_cast<std::uint64_t>(visit.performer_id))+
                        " from School #"+std::to_string(static_cast<std::uint32_t>(visit.school_id)));
                } else lines.push_back("No actual Music arrival");
                for (const auto& source:culture.schools) if (source.latest_trip &&
                    source.latest_trip->venue_id==id && !source.latest_trip->arrival_tick)
                    lines.push_back("Incoming performer #"+std::to_string(static_cast<std::uint64_t>(source.latest_trip->performer_id))+
                        " from School #"+std::to_string(static_cast<std::uint32_t>(source.building_id)));
            }
        } else {
            const auto row=std::find_if(culture.schools.begin(),culture.schools.end(),[&](const auto& value){return value.building_id==id;});
            if (row!=culture.schools.end()) {
                lines.push_back("Spawn counter: "+std::to_string(row->spawn_counter));
                lines.push_back("Due attempts: "+std::to_string(row->attempts)+" | spawned: "+std::to_string(row->spawned));
                const auto& channel=world_->courier(row->courier_id);
                lines.push_back("Route: "+std::string(simulation::courier_dispatch_status_name(world_->courier_dispatch_status(channel.id).status)));
                if (row->latest_trip) {
                    const auto& trip=*row->latest_trip;
                    lines.push_back(std::string(trip.arrival_tick ? "Retired performer #":"Active performer #")+
                        std::to_string(static_cast<std::uint64_t>(trip.performer_id)));
                    lines.push_back("Venue #"+std::to_string(static_cast<std::uint32_t>(trip.venue_id))+
                        " | departed "+std::to_string(trip.dispatched_tick));
                    if (trip.arrival_tick) lines.push_back("Arrival "+std::to_string(*trip.arrival_tick)+
                        (trip.accepted ? "; Music accepted":"; admission refused"));
                } else lines.push_back("No performer spawned");
            }
        }
        if (theatre && original_venue_house_service() && culture.venue_house_service) {
            for (const auto& source:culture.venue_house_service->sources) if (source.building_id==id) {
                const auto& channel=world_->courier(source.courier_id);
                lines.push_back("Venue spawn counter: "+std::to_string(source.spawn_counter));
                lines.push_back("Venue attempts "+std::to_string(source.attempts)+" | spawned "+std::to_string(source.spawned));
                lines.push_back(std::string("House trip: ")+simulation::courier_phase_name(channel.phase));
                lines.push_back(std::string("Route: ")+simulation::courier_dispatch_status_name(world_->courier_dispatch_status(channel.id).status));
                for (const auto& trip:world_->original_production_state()->services.trips)
                    if (trip.transfer.courier_id==channel.id && trip.venue_walker) {
                        lines.push_back(std::string(channel.phase==simulation::CourierPhase::IdleAtWorkshop ? "Retired venue walker #":"Venue walker #")+
                            std::to_string(static_cast<std::uint64_t>(trip.venue_walker->walker_id)));
                        lines.push_back("House #"+std::to_string(static_cast<std::uint32_t>(trip.target))+
                            " | departed "+std::to_string(trip.dispatched_tick));
                        if (trip.arrival_tick) lines.push_back("House arrival "+std::to_string(*trip.arrival_tick)+
                            (trip.visit_applied ? "; Music96 granted":"; no Music grant"));
                        else lines.push_back("No actual House arrival yet");
                        break;
                    }
            }
        }
        lines.push_back(original_venue_house_service() ? theatre ?
            "Current Music + real House arrival -> Music96":"School supplies Venue; no direct House grant":"House effect UNSUPPORTED");
        lines.push_back(original_venue_house_service() ? "Authored roundtrip; no passive coverage":"No Actor36; no free coverage");
        add_fire_status(id);add_connectivity();return wrap_panel_lines(lines);
    }
    if (original_production_fixture() && house_id &&
        (world_->building(*house_id).kind==simulation::Object::HealthPost ||
         world_->building(*house_id).kind==simulation::Object::ServicePost ||
         world_->building(*house_id).kind==simulation::Object::OriginalAncestorShrine214 ||
         world_->building(*house_id).kind==simulation::Object::OriginalWaterWell72 ||
         world_->building(*house_id).kind==simulation::Object::OriginalDaoistShrine215 ||
         world_->building(*house_id).kind==simulation::Object::OriginalBuddhistShrine217 ||
         world_->building(*house_id).kind==simulation::Object::OriginalConfucianAcademy219 ||
         world_->building(*house_id).kind==simulation::Object::OriginalMusicSchool211 ||
         world_->building(*house_id).kind==simulation::Object::OriginalAcrobatSchool212 ||
         world_->building(*house_id).kind==simulation::Object::OriginalDramaSchool213)) {
        const auto id=*house_id;const auto& b=world_->building(id);
        const bool ancestor=b.kind==simulation::Object::OriginalAncestorShrine214;
        const bool water=b.kind==simulation::Object::OriginalWaterWell72;
        const bool culture=b.kind==simulation::Object::OriginalMusicSchool211 ||
            b.kind==simulation::Object::OriginalAcrobatSchool212 || b.kind==simulation::Object::OriginalDramaSchool213;
        const bool religion=ancestor || b.kind==simulation::Object::OriginalDaoistShrine215 ||
            b.kind==simulation::Object::OriginalBuddhistShrine217 || b.kind==simulation::Object::OriginalConfucianAcademy219;
        lines.push_back(std::string(water ? "WaterWell72 #":ancestor ? "Ancestor214 #":
            b.kind==simulation::Object::OriginalDaoistShrine215 ? "Daoist215 #":
            b.kind==simulation::Object::OriginalBuddhistShrine217 ? "Buddhist217 #":
            b.kind==simulation::Object::OriginalConfucianAcademy219 ? "Confucian219 #":
            b.kind==simulation::Object::OriginalMusicSchool211 ? "Music211 #":
            b.kind==simulation::Object::OriginalAcrobatSchool212 ? "Acrobat212 #":
            b.kind==simulation::Object::OriginalDramaSchool213 ? "Drama213 #":
            b.kind==simulation::Object::HealthPost ? "Herbalist207 #":"Acupuncture208 #")+
            std::to_string(static_cast<std::uint32_t>(id)));
        lines.push_back("Workers assigned "+std::to_string(inspection_workers_assigned(id))+"/"+
            std::to_string(world_->workforce_required(id)));
        lines.push_back(std::string("Operation: ")+(b.operating_enabled ? "Running":"Paused"));
        if (culture) lines.push_back("Experimental school-to-House");
        if (b.kind==simulation::Object::OriginalConfucianAcademy219) {
            for (const auto& stock:world_->original_production_state()->industry.auxiliary) if (stock.building_id==id)
                lines.push_back("Paper "+std::to_string(stock.amounts[4])+"/8; 1 per new tour");
            lines.push_back("Authored Paper material gate");
            lines.push_back("Elite-only; occupied targets");
        }
        lines.push_back(water ? "Arrival96; phase28 water":religion ? "Actual visits set this timer to40 cycles":
            culture ? "Actual arrival grants96":"Actual visits set this timer to96 cycles");
        if (religion) lines.push_back("Authored service visits; original lifecycle unverified");
        for (const auto& c:world_->couriers()) if (c.owner==id) {
            lines.push_back(std::string("Visitor: ")+simulation::delivery_phase_name(c.phase));
            lines.push_back("Target: "+(c.phase==simulation::CourierPhase::IdleAtWorkshop ?
                std::string("-"):std::to_string(static_cast<std::uint32_t>(c.target))));
            lines.push_back(std::string("Route: ")+simulation::courier_dispatch_status_name(
                world_->courier_dispatch_status(c.id).status));
            if (const auto category=original_service_role(c.role); category && c.phase!=simulation::CourierPhase::IdleAtWorkshop) {
                const auto status=world_->original_service_availability(c.target,*category);
                lines.push_back("Target timer: "+std::to_string(status.delivered_timer)+
                    " | travelling: "+std::to_string(status.travelling_to_target_count));
                lines.push_back("Available "+std::to_string(status.available_source_count)+
                    "/"+std::to_string(status.provider_count)+" | reachable "+std::to_string(status.reachable_source_count));
                lines.push_back(status.last_arrival_tick ? "Last arrival: "+std::to_string(*status.last_arrival_tick):"No actual arrival yet");
                lines.push_back("No future visit promised");
            }
        }
        append_original_building_visual_diagnostic(lines,id);
        add_fire_status(id);add_connectivity();return wrap_panel_lines(lines);
    }
    if (house_id && world_->building(*house_id).kind==simulation::Object::HealthPost) {
        const auto id=*house_id;
        const auto& b=world_->building(id);
        lines.push_back("Health Post #"+std::to_string(static_cast<std::uint32_t>(id)));
        lines.push_back("Workers assigned "+std::to_string(inspection_workers_assigned(id))+"/2");
        lines.push_back(std::string("Operation: ")+(b.operating_enabled ? "Running":"Paused"));
        lines.push_back(std::string("Priority: ")+simulation::workforce_priority_name(b.workforce_priority));
        for (const auto& c:world_->couriers()) if (c.owner==id) {
            lines.push_back(std::string("Worker phase: ")+simulation::delivery_phase_name(c.phase));
            lines.push_back("Current target: "+(c.phase==simulation::CourierPhase::IdleAtWorkshop ?
                std::string("-"):std::to_string(static_cast<std::uint32_t>(c.target))));
            lines.push_back(std::string("Route status: ")+simulation::courier_dispatch_status_name(
                world_->courier_dispatch_status(c.id).status));
        }
        add_connectivity();
        add_maintenance(id);
        int houses=0,protected_houses=0,sick=0;
        for (const auto& h:world_->buildings()) if (h.kind==simulation::Object::Household) {
            ++houses; protected_houses+=world_->household_health_protected(h.id); sick+=world_->household_sick(h.id);
        }
        lines.push_back("City-wide protected Houses "+std::to_string(protected_houses)+"/"+std::to_string(houses));
        lines.push_back("City-wide sick Houses "+std::to_string(sick));
        lines.push_back(world_->building_on_fire(id) ? "ON FIRE: new visits suspended.":"Road connection required; no goods.");
        lines.push_back("Arrival cures illness and grants 2400 ticks protection.");
        return wrap_panel_lines(lines);
    }
    if (house_id && world_->building(*house_id).kind==simulation::Object::Well) {
        const auto& well=world_->building(*house_id);
        lines.push_back("Well #"+std::to_string(static_cast<std::uint32_t>(*house_id)));
        lines.push_back("Footprint 1x1; water radius "+std::to_string(simulation::Rules::water_radius));
        lines.push_back("Covered Houses "+std::to_string(world_->well_coverage_at(well.cell).households));
        add_maintenance(*house_id);
        lines.push_back("Local infrastructure; roads not required.");
        lines.push_back("Fireproof; desirability impact 0.");
        if (debug_open_) lines.push_back("Origin "+std::to_string(well.cell.x)+","+std::to_string(well.cell.y));
        return wrap_panel_lines(lines);
    }
    if (simulation::desirability_profile(rules_) && house_id &&
        world_->building(*house_id).kind==simulation::Object::Household) {
        const auto id=*house_id;
        const auto& b=world_->building(id);
        const int score=world_->household_desirability(id);
        lines.push_back("House #"+std::to_string(static_cast<std::uint32_t>(id)));
        add_house_income(id);
        add_maintenance(id);
        if (simulation::health_profile(rules_)) {
            lines.push_back(std::string("Health: ")+(world_->household_sick(id) ? "Sick":
                world_->household_health_protected(id) ? "Protected":"At risk"));
            lines.push_back("Health risk: "+std::to_string(world_->household_health_risk(id))+" / 100");
            if (world_->household_sick(id))
                lines.push_back("Illness remaining: "+std::to_string(world_->household_sickness_remaining(id))+" ticks");
            else if (world_->household_health_protected(id))
                lines.push_back("Protection remaining: "+std::to_string(world_->household_health_protection_remaining(id))+" ticks");
        }
        if (simulation::water_profile(rules_)) {
            const auto well=world_->nearest_water_source(id);
            lines.push_back(well ? "Water: Available":"No water access");
            if (well) {
                lines.push_back("Nearest Well #"+std::to_string(static_cast<std::uint32_t>(*well)));
                lines.push_back("Distance "+std::to_string(world_->building_distance(id,*well))+"/"+
                    std::to_string(simulation::Rules::water_radius));
            }
            lines.push_back("Water cap: "+std::to_string(well ? 2:0));
        }
        lines.push_back("House Level: "+std::to_string(world_->household_level(id)));
        lines.push_back("Historical development: "+std::to_string(world_->historical_household_level(id)));
        lines.push_back("Desirability: "+std::to_string(score));
        const int cap=simulation::desirability_level_cap(score);
        lines.push_back(std::string(simulation::water_profile(rules_) ? "Desirability cap: ":"Level cap: ")+std::to_string(cap));
        lines.push_back("Population: "+std::to_string(b.population)+" / "+
            std::to_string(world_->household_population_capacity(id)));
        if (b.population>world_->household_population_capacity(id))
            lines.push_back("Over capacity: one resident leaves per demand.");
        lines.push_back("Desirability sources:");
        int negative=0,positive=0;
        const auto sources=world_->household_desirability_sources(id);
        for (const auto& source:sources) {
            auto& count=source.contribution<0 ? negative:positive;
            if (count++>=3) continue;
            lines.push_back(object_name(source.kind)+std::string(" #")+
                std::to_string(static_cast<std::uint32_t>(source.id))+" "+
                (source.contribution>0 ? "+":"")+std::to_string(source.contribution));
        }
        if (sources.empty()) lines.push_back("None in radius 8.");
        lines.push_back("Fire: "+std::string(world_->building_on_fire(id) ? "ON FIRE":
            world_->building_fire_protected(id) ? "protected":"unprotected"));
        lines.push_back("Fulfilled "+std::to_string(b.fulfilled_demand)+"; missed "+std::to_string(b.missed_demand));
        lines.push_back("Full supply still required; score gives no goods or Service.");
        if (debug_open_) lines.push_back("Origin "+std::to_string(b.cell.x)+","+std::to_string(b.cell.y));
        return wrap_panel_lines(lines);
    }
    if (selected_ && !selected_walker_ && world_->object_at(*selected_)==simulation::Object::Road) {
        constexpr const char* names[]{"neg_y","pos_x","pos_y","neg_x"};
        constexpr char hex[]="0123456789abcdef";
        const auto roads=sandbox_ui::road_neighbor_mask(*world_,*selected_);
        const auto entrances=sandbox_ui::entrance_mask(*world_,*selected_);
        lines.push_back("Road cell "+std::to_string(selected_->x)+", "+
                        std::to_string(selected_->y));
        lines.push_back(std::string("Road mask 0x")+hex[roads & 0x0fU]);
        lines.push_back("Road neighbors");
        for (unsigned bit=0;bit<4;++bit)
            lines.push_back(std::string(names[bit])+" "+
                ((roads & (1U<<bit))!=0 ? "yes":"no"));
        lines.push_back("Entrances");
        for (unsigned bit=0;bit<4;++bit)
            lines.push_back(std::string(names[bit])+" "+
                ((entrances & (1U<<bit))!=0 ? "building":"none"));
        const auto* entry=road_profile_ ? road_profile_->find(roads):nullptr;
        lines.push_back(std::string("Road asset configured ")+(entry ? "yes":"no"));
        lines.push_back(std::string("Road visuals ")+(road_visuals_active() ? "ON":"OFF"));
        if (entry) lines.push_back("SG3 "+entry->id.archive_relative_path.generic_string()+
                                  " #"+std::to_string(entry->id.image_index));
        return lines;
    }
    const auto id=selected_building();
    if (!id) {
        lines.push_back("Select a building or list entry");
        lines.push_back("Placed: "+std::to_string(placed_buildings().size()));
        if (simulation::market_profile(rules_)) lines.push_back("Income details: T / Income");
        return lines;
    }
    const auto& b=world_->building(*id);
    if (salt_spices_meals() && b.kind==simulation::Object::OriginalSaltMine37) {
        const auto prepared=std::lower_bound(salt_mine_lines_.begin(),salt_mine_lines_.end(),*id,
            [](const auto& row,auto wanted){return row.first<wanted;});
        if (prepared==salt_mine_lines_.end() || prepared->first!=*id)
            throw std::logic_error("Paid Salt Mine lacks its prepared physical status");
        return prepared->second;
    }
    if (food_processing() && (b.kind==simulation::Object::OriginalMill53 || b.kind==simulation::Object::OriginalFoodShop66)) {
        const auto prepared=std::lower_bound(food_processing_lines_.begin(),food_processing_lines_.end(),*id,
            [](const auto& row,auto wanted){return row.first<wanted;});
        if (prepared==food_processing_lines_.end() || prepared->first!=*id)
            throw std::logic_error("Food processing inspector was not prepared after World publication");
        lines=prepared->second;
        add_connectivity();add_maintenance(*id);add_fire_status(*id);
        return wrap_panel_lines(lines);
    }
    if(world_->authored_land_trade_enabled() && b.kind==simulation::Object::Warehouse) {
        const auto& state=*world_->land_trade_state();const auto balance=world_->land_trade_balance();
        lines={"Authored finite land trade (rule21)","Warehouse #"+std::to_string(static_cast<unsigned>(*id)),
            "Pottery stock "+std::to_string(b.pottery_stock)+" / incoming reserved "+std::to_string(b.reserved_incoming),
            "Funds $"+std::to_string(world_->treasury()),
            "Import 4 x $6 = $24 prepaid; export 4 x $3 = $12 at boundary",
            "External offer: import "+std::to_string(balance.import_offer_remaining)+" / export "+std::to_string(balance.export_offer_remaining),
            "External buyer budget $"+std::to_string(24-balance.exports_received),
            "Paid imports $"+std::to_string(balance.imports_paid)+"; received exports $"+std::to_string(balance.exports_received),
            "Workers "+std::to_string(inspection_workers_assigned(*id))+"/"+std::to_string(world_->workforce_required(*id)),
            std::string("Operation: ")+(b.operating_enabled?"Running":"Paused")};
        if(!state.binding)lines.push_back("Unbound: select city Warehouse, then G.");
        else {
            const auto& bind=*state.binding;
            lines.push_back("City #"+std::to_string(static_cast<unsigned>(bind.warehouse))+" -> boundary #"+std::to_string(static_cast<unsigned>(bind.gateway)));
            const auto& actor=world_->courier(bind.courier);
            lines.push_back(std::string("Caravan: ")+simulation::delivery_phase_name(actor.phase)+
                " | physical cargo "+std::to_string(actor.cargo)+" | reservation "+std::to_string(actor.reserved));
            lines.push_back(actor.route_pending?"Road interrupted: waiting; paid repair required.":"Physical route prepared; no instant arrival.");
            if(!state.orders.empty()) {
                const auto& order=state.orders.back();
                lines.push_back("Order #"+std::to_string(static_cast<unsigned>(order.id))+
                    (order.direction==simulation::LandTradeDirection::Import?" import":" export")+
                    (order.completed_tick?" complete":order.boundary_tick?" returning":" outbound"));
                lines.push_back("Import escrow $"+std::to_string(order.direction==simulation::LandTradeDirection::Import && !order.boundary_tick?24:0));
            }
        }
        lines.push_back("No mid-trip cancel/refund. Begun caravan completes.");
        lines.push_back("No original trader or venue parity claim.");
        return wrap_panel_lines(lines);
    }
    // Rule27 normal inspection leads with paid production, never reference clocks.
    // The older rules retain their historical inspector order below.
    const bool playable_crop=playable_agriculture() && (b.kind==simulation::Object::OriginalWheatField ||
        b.kind==simulation::Object::OriginalMilletField || b.kind==simulation::Object::OriginalRiceField ||
        b.kind==simulation::Object::OriginalCabbageField || b.kind==simulation::Object::OriginalSoybeanField);
    if (multi_field_agriculture() && (playable_crop || b.kind==simulation::Object::OriginalFoodFarm)) {
        lines.push_back(object_name(b.kind)+std::string(" #")+std::to_string(static_cast<unsigned>(*id)));
        return visit_agriculture_food(*world_,[&](const auto& food) {
        const auto& work=*world_->multi_field_agriculture_state();
        const auto selected_field=std::find_if(food.fields.begin(),food.fields.end(),[&](const auto& field) {
            return field.field_id==*id;
        });
        const auto farm_id=selected_field!=food.fields.end() ? selected_field->farm_id:*id;
        const auto& farm=world_->building(farm_id);
        const auto schedule=std::find_if(work.farms.begin(),work.farms.end(),[&](const auto& row) {
            return row.farm_id==farm_id;
        });
        lines.push_back("Farm workers "+std::to_string(inspection_workers_assigned(farm_id))+"/"+
            std::to_string(world_->workforce_required(farm_id)));
        if(seasonal_agriculture())append_agriculture_calendar_lines(lines,*id);
        lines.push_back(physical_food_growers() ? "AUTHORED one Grower/Farm; shared staff":"AUTHORED labor: one work unit per staffed Farm/tick");
        lines.push_back(physical_food_growers() ? "Only actual field tending earns work":"80 field work units per portion; shared fairly");
        const simulation::PhysicalFoodGrowerFarm* grower=nullptr;
        if(physical_food_growers()) for(const auto& row:world_->physical_food_growers_state()->farms)
            if(row.farm_id==farm_id) {grower=&row;break;}
        const bool active_grower=grower && grower->latest_trip && !grower->latest_trip->returned_tick;
        int stock_total=0,reserved=0;
        for (const auto& stock:food.stocks) if (stock.building_id==farm_id)
            for (const auto amount:stock.amounts) stock_total+=amount;
        for (const auto& trip:food.trips) {
            if (trip.source!=farm_id && !(trip.target==farm_id && trip.phase==simulation::OriginalGoodsTransferPhase::Loaded)) continue;
            for (std::size_t crop=0;crop<trip.loaded.size();++crop)
                reserved+=trip.loaded[crop]-trip.delivered[crop]-trip.returned[crop];
        }
        if(physical_food_growers()) reserved+=simulation::physical_food_grower_reservations(&*world_->physical_food_growers_state(),farm_id);
        const bool road=inspection_farm_road_connected(farm_id);
        const char* farm_blocker=world_->building_on_fire(farm_id) ? "Farm on fire":
            !farm.operating_enabled ? "Farm paused":!inspection_building_staffed(farm_id) ? "Farm understaffed":
            !road ? "Road entrance missing":stock_total+reserved>=8 && !active_grower ? "Stock/reservations full":nullptr;
        // Keep each bounded status phrase intact in the narrow inspector.
        lines.push_back(farm_blocker ? farm_blocker:physical_food_growers() ? "Physical Grower channel active/ready":"Ready for shared Farm work");
        lines.push_back("Farm stock "+std::to_string(stock_total)+"/8 | return/inbound reserved "+std::to_string(reserved));
        if (schedule!=work.farms.end())
            lines.push_back(schedule->last_field ? "Last worked field #"+std::to_string(static_cast<unsigned>(*schedule->last_field)):
                "Last worked field: none");
        if(grower) {
            const auto& actor=world_->courier(grower->courier_id);
            lines.push_back(agriculture_reconfiguration() ? "Grower: AUTHORED state-driven art":"Grower* AUTHORED marker");
            lines.push_back("Grower channel #"+std::to_string(static_cast<unsigned>(actor.id)));
            lines.push_back("Spawned "+std::to_string(grower->spawned)+" | retired "+std::to_string(grower->retired));
            const auto diagnosis=std::lower_bound(physical_grower_dispatch_status_.begin(),physical_grower_dispatch_status_.end(),farm_id,
                [](const auto& row,auto wanted){return row.first<wanted;});
            if(diagnosis!=physical_grower_dispatch_status_.end() && diagnosis->first==farm_id)
                lines.push_back(std::string("Grower dispatch: ")+simulation::courier_dispatch_status_name(diagnosis->second.status));
            if(grower->latest_trip) {
                const auto& trip=*grower->latest_trip;
                lines.push_back("Grower lifetime #"+std::to_string(trip.grower_id.value));
                lines.push_back(trip.returned_tick ? "Grower retired after real return":physical_grower_phase_name(trip.phase));
                lines.push_back("Assigned field #"+std::to_string(static_cast<unsigned>(trip.field_id)));
                lines.push_back(std::string("Crop: ")+agriculture_food_name(static_cast<std::size_t>(trip.crop)));
                lines.push_back("Field wait "+std::to_string(trip.wait_left)+(irrigation_productivity() ? " | base work ":" | earned work ")+std::to_string(trip.work_ticks));
                lines.push_back("Grower crop cargo "+std::to_string(world_->physical_food_grower_cargo(actor.id))+"/1");
                lines.push_back("Farm return reserved "+std::to_string(active_grower ? 1:0));
                if(trip.cancel_requested) lines.push_back("Empty work cancelled; physical return required");
                if(trip.harvested_tick && !trip.returned_tick) lines.push_back("Harvest held by Grower; Farm not yet credited");
                if(trip.returned_tick) lines.push_back("Real Farm receipt "+std::to_string(trip.delivered));
                if(actor.route_pending) lines.push_back("Grower route blocked; cargo retained for repair");
            } else lines.push_back("Grower idle; no visible actor");
        }
        std::size_t field_count=0,retired_fields=0,eligible=0;
        std::optional<simulation::BuildingId> first,next;
        for (const auto& field:food.fields) {
            if (field.farm_id!=farm_id) continue;
            const auto& body=world_->building(field.field_id);
            const bool retired=agriculture_reconfiguration() && !body.placed;
            if (retired) ++retired_fields;
            else ++field_count;
            const auto season=std::lower_bound(seasonal_field_eligibility_.begin(),seasonal_field_eligibility_.end(),field.field_id,
                [](const auto& row,auto wanted){return row.first<wanted;});
            const bool in_season=!seasonal_agriculture() || (season!=seasonal_field_eligibility_.end() &&
                season->first==field.field_id && season->second);
            const char* blocker=retired ? "Retired; no active work":
                farm_blocker ? farm_blocker:world_->building_on_fire(field.field_id) ? "Field on fire":
                !body.operating_enabled ? "Field paused":!in_season ? "Off-season: field work blocked":nullptr;
            if (!blocker) {
                ++eligible;
                if (!first) first=field.field_id;
                if (!next && (schedule==work.farms.end() || !schedule->last_field || field.field_id>*schedule->last_field)) next=field.field_id;
            }
            if (playable_crop && field.field_id!=*id) continue;
            const auto row=std::find_if(work.fields.begin(),work.fields.end(),[&](const auto& value) {
                return value.field_id==field.field_id;
            });
            lines.push_back(std::string(retired ? "Retired Field #":"Field #")+std::to_string(static_cast<unsigned>(field.field_id))+" "+
                agriculture_food_names[static_cast<std::size_t>(field.crop)]+" | progress "+
                std::to_string(world_->agriculture_field_progress(field.field_id))+"/80");
            if (row!=work.fields.end()) lines.push_back(std::string(irrigation_productivity() ? "Base work total ":"Work total ")+std::to_string(row->productive_ticks));
            lines.push_back("Actually harvested "+std::to_string(field.harvested));
            if(physical_food_growers()) {
                for(const auto& receipt:world_->physical_food_growers_state()->fields) if(receipt.field_id==field.field_id) {
                    lines.push_back("Actually Farm-returned "+std::to_string(receipt.returned));break;
                }
                if(active_grower && grower->latest_trip->field_id==field.field_id) lines.push_back("Assigned to actual Grower");
            }
            lines.push_back(blocker ? blocker:"Eligible for Farm work");
            if (field.crop==simulation::AgricultureCrop::Rice)
                lines.push_back("Rice fertility100; no universal Pump requirement");
        }
        lines.push_back("Bound fields "+std::to_string(field_count)+"/8 | eligible "+std::to_string(eligible));
        if (agriculture_reconfiguration() && retired_fields)
            lines.push_back("Retired fields "+std::to_string(retired_fields)+" | work and receipts retained");
        const auto next_field=next ? next:first;
        if(physical_food_growers()) {
            const auto diagnosis=std::lower_bound(physical_grower_dispatch_status_.begin(),physical_grower_dispatch_status_.end(),farm_id,
                [](const auto& row,auto wanted){return row.first<wanted;});
            if(diagnosis!=physical_grower_dispatch_status_.end() && diagnosis->first==farm_id &&
                diagnosis->second.status==simulation::CourierDispatchStatus::Ready && diagnosis->second.selected_target)
                lines.push_back("Next reachable field #"+std::to_string(static_cast<unsigned>(*diagnosis->second.selected_target)));
            else lines.push_back("Next dispatch waits for Grower eligibility");
        } else lines.push_back(next_field ? "Next eligible field #"+std::to_string(static_cast<unsigned>(*next_field))+" (current state)":
            field_count ? "Next eligible field: none":"Place paid Food fields within Farm range");
        lines.push_back("Bound Farmhouse #"+std::to_string(static_cast<unsigned>(farm_id)));
        for (const auto& courier:world_->couriers()) if (courier.owner==farm_id && courier.role!=simulation::CourierRole::OriginalFoodGrower) {
            lines.push_back(std::string("Food courier: ")+simulation::delivery_phase_name(courier.phase)+
                " | cargo "+std::to_string(world_->original_food_cargo(courier.id)));
            if (courier.route_pending) lines.push_back("Courier road blocked; cargo and reservations retained");
        }
        append_agriculture_stock_lines(*world_,farm_id,lines,8);
        add_connectivity();add_maintenance(farm_id);add_fire_status(farm_id);
        lines.push_back(irrigation_productivity() ? "Wet growth earns progress; no direct stock grant":"Base yield; no irrigation bonus");
        if (debug_open_) {
            if(!seasonal_agriculture())append_agriculture_calendar_lines(lines,*id);
            append_original_building_visual_diagnostic(lines,*id);
        }
        return wrap_panel_lines(lines);
        });
    }
    if (playable_agriculture() && (playable_crop || b.kind==simulation::Object::OriginalFoodFarm)) {
        lines.push_back(object_name(b.kind)+std::string(" #")+std::to_string(static_cast<unsigned>(*id)));
        return visit_agriculture_food(*world_,[&](const auto& food) {
        const auto field=std::find_if(food.fields.begin(),food.fields.end(),[&](const auto& row) {
            return playable_crop ? row.field_id==*id:row.farm_id==*id;
        });
        const auto farm_id=playable_crop && field!=food.fields.end() ? field->farm_id:*id;
        const auto& farm=world_->building(farm_id);
        if (field!=food.fields.end()) {
            const auto crop=static_cast<std::size_t>(field->crop);
            lines.push_back(std::string("Output: ")+agriculture_food_names[crop]);
            lines.push_back("Harvest progress "+std::to_string(farm.progress)+"/80 AUTHORED");
            lines.push_back("Farm workers "+std::to_string(inspection_workers_assigned(farm_id))+"/"+
                std::to_string(world_->workforce_required(farm_id)));
            for (const auto& stock:food.stocks) if (stock.building_id==farm_id) {
                int total=0;for (const auto amount:stock.amounts)total+=amount;
                lines.push_back("Farm crop stock "+std::to_string(stock.amounts[crop])+"/8");
                lines.push_back("Actually harvested "+std::to_string(field->harvested));
                lines.push_back("Farm crop dispatched "+std::to_string(stock.departed[crop]));
                lines.push_back(world_->building_on_fire(farm_id) || world_->building_on_fire(field->field_id) ? "Status: on fire":
                    !farm.operating_enabled || !world_->building(field->field_id).operating_enabled ? "Status: paused":
                    !inspection_building_staffed(farm_id) ? "Status: understaffed":
                    total>=8 ? "Status: Farm inventory full":"Status: staffed and operating");
                break;
            }
            lines.push_back("Bound Farmhouse #"+std::to_string(static_cast<unsigned>(farm_id)));
            lines.push_back("AUTHORED80 productive ticks per unit");
            if (field->crop==simulation::AgricultureCrop::Rice)
                lines.push_back("Rice fertility100; no universal Pump requirement");
        } else {
            lines.push_back("Output: none; place one paid Food field");
            lines.push_back("Farm workers "+std::to_string(inspection_workers_assigned(farm_id))+"/"+
                std::to_string(world_->workforce_required(farm_id)));
        }
        append_agriculture_stock_lines(*world_,farm_id,lines,8);
        add_connectivity();add_maintenance(farm_id);add_fire_status(farm_id);
        lines.push_back(irrigation_productivity() ? "Wet growth earns progress; no direct stock grant":"Base yield; no irrigation bonus");
        if (seasonal_agriculture() || debug_open_) {
            append_agriculture_calendar_lines(lines,*id);
            append_original_building_visual_diagnostic(lines,*id);
        }
        return wrap_panel_lines(lines);
        });
    }
    const bool original_storage=original_production_fixture() &&
        (b.kind==simulation::Object::Warehouse || b.kind==simulation::Object::Market);
    const auto number=std::to_string(static_cast<unsigned>(*id));
    lines.push_back(object_name(b.kind)+std::string(" #")+number);
    if (seasonal_agriculture() || !playable_agriculture() || debug_open_) append_agriculture_calendar_lines(lines,*id);
    const bool playable_market=playable_agriculture() && b.kind==simulation::Object::Market;
    if (playable_market) {
        if(advanced_food_logistics()) append_prepared_food_logistics(*id,lines);
        else append_agriculture_stock_lines(*world_,*id,lines,16);
    }
    if (advanced_food_logistics() && b.kind==simulation::Object::Warehouse) {
        append_prepared_food_logistics(*id,lines);
        if(supplement_binding_mill_)lines.push_back("Bind gateway / Shift-B: confirm this Warehouse for selected Mill #"+
            std::to_string(static_cast<unsigned>(*supplement_binding_mill_))+"; license40 Funds");
        lines.push_back("Goods and Auxiliary compartments");
    } else if (food_warehouses() && b.kind==simulation::Object::Warehouse) {
        const auto prepared=std::lower_bound(food_warehouse_lines_.begin(),food_warehouse_lines_.end(),*id,
            [](const auto& row,auto wanted){return row.first<wanted;});
        if (prepared==food_warehouse_lines_.end() || prepared->first!=*id)
            throw std::logic_error("Food Warehouse inspector was not prepared after World publication");
        if (salt_spices_meals() && supplement_binding_mill_)
            lines.push_back("Bind gateway / Shift-B: confirm this Warehouse for selected Mill #"+
                std::to_string(static_cast<unsigned>(*supplement_binding_mill_))+"; license40 Funds");
        lines.insert(lines.end(),prepared->second.begin(),prepared->second.end());
        lines.push_back("Goods and Auxiliary compartments");
    }
    if (original_storage) {
        const int capacity=b.kind==simulation::Object::Warehouse ? 32:16;
        for (std::size_t good=0;good<goods_names.size();++good) {
            lines.push_back(std::string(goods_names[good])+" stock "+
                std::to_string(displayed_original_stock(*world_,*id,static_cast<original::Goods>(good)))+
                "/"+std::to_string(capacity));
        }
        if (b.kind==simulation::Object::Warehouse) {
            for (const auto& stock:world_->original_production_state()->industry.auxiliary) {
                if (stock.building_id!=*id) continue;
                for (std::size_t material=0;material<aux_names.size();++material)
                    lines.push_back(std::string(aux_names[material])+" stock "+
                        std::to_string(stock.amounts[material])+"/32");
                break;
            }
        } else if (original_agriculture()) {
            if (!playable_market) append_agriculture_stock_lines(*world_,*id,lines,capacity);
        } else {
            for (const auto& food:world_->original_production_state()->food.stocks)
                if (food.building_id==*id)
                    lines.push_back("Food Wheat "+std::to_string(food.amounts[0])+" / Millet "+
                        std::to_string(food.amounts[1])+" (total cap16)");
        }
    }
    if (world_->demolition_supported()) {
        const auto status=inspection_demolition_status(*id);
        lines.push_back(status.reason);
        if (!status.stored_goods_summary.empty()) lines.push_back("Stored: "+status.stored_goods_summary);
    }
    add_connectivity();
    if (simulation::market_profile(rules_) && b.kind==simulation::Object::Household) add_house_income(*id);
    add_maintenance(*id);
    if (simulation::fire_profile(rules_) && simulation::fire_eligible(b.kind,rules_,world_->rule_version())) {
        lines.push_back("Fire risk: "+std::to_string(b.fire_risk)+"/"+
            std::to_string(simulation::Rules::fire_risk_threshold));
        lines.push_back(world_->building_on_fire(*id) ?
            "ON FIRE - "+std::to_string(world_->fire_remaining(*id))+" ticks remaining":
            world_->building_fire_protected(*id) ?
            "Protection active - "+std::to_string(world_->fire_protection_remaining(*id))+" ticks":
            "Unprotected");
    }
    const auto footprint=simulation::building_footprint(rules_,world_->rule_version(),b.kind);
    const auto front=simulation::building_front_cell(rules_,world_->rule_version(),b.kind,b.cell);
    lines.push_back("Footprint "+std::to_string(footprint.width)+"x"+
                    std::to_string(footprint.height));
    lines.push_back("Origin "+std::to_string(b.cell.x)+", "+std::to_string(b.cell.y));
    lines.push_back("Front "+std::to_string(front.x)+", "+std::to_string(front.y));
    if (debug_open_) {
        std::string occupied="Occupied";
        for (const auto cell:simulation::building_footprint_cells(rules_,world_->rule_version(),b.kind,b.cell))
            occupied+=" "+std::to_string(cell.x)+","+std::to_string(cell.y);
        lines.push_back(std::move(occupied));
        const auto entrances=world_->building_entrances(*id);
        lines.push_back("Active entrances "+std::to_string(entrances.size()));
        for (const auto& entrance:entrances)
            lines.push_back("Road "+std::to_string(entrance.road_cell.x)+","+
                std::to_string(entrance.road_cell.y)+" -> cell "+
                std::to_string(entrance.building_cell.x)+","+
                std::to_string(entrance.building_cell.y));
    }
    if (simulation::city_profile(rules_)) {
        if (b.kind==simulation::Object::Household)
            lines.push_back("Workers supplied "+std::to_string(
                simulation::population_profile(rules_) ? b.population:
                    simulation::Rules::household_workers));
        else {
            const auto required=world_->workforce_required(*id);
            lines.push_back("Workers assigned "+std::to_string(inspection_workers_assigned(*id))+
                "/"+std::to_string(required));
            if (world_->operation_controls_supported() &&
                world_->operation_controllable_for_rules(b.kind)) {
                lines.push_back(std::string("Operation: ")+
                    (b.operating_enabled ? "Running":"Paused by player"));
                lines.push_back(std::string("Worker priority: ")+
                    simulation::workforce_priority_name(b.workforce_priority));
                if (world_->building_on_fire(*id))
                    lines.push_back("On fire - operation suspended.");
                else if (!b.operating_enabled) {
                    const bool moving=std::any_of(world_->couriers().begin(),world_->couriers().end(),
                        [&](const simulation::CourierState& courier) {
                            return courier.owner==b.id &&
                                courier.phase!=simulation::CourierPhase::IdleAtWorkshop;
                        });
                    lines.push_back(moving ? "Operation paused; current delivery is finishing.":
                                           "Paused by player; production and new dispatch stopped.");
                } else if (!inspection_building_staffed(*id)) lines.push_back("Status: Unstaffed");
            } else if (!inspection_building_staffed(*id)) lines.push_back("Status: Unstaffed");
        }
    }
    if (b.kind==simulation::Object::Workshop) {
        lines.push_back("Output "+std::to_string(world_->workshop_stock())+"/8");
        lines.push_back("Progress "+std::to_string(world_->production_progress())+"/100");
        lines.push_back("Produced "+std::to_string(world_->total_produced()));
        lines.push_back(world_->workshop_stock()==simulation::Rules::workshop_capacity ?
            "Output full" : "Workshop active");
    } else if (b.kind==simulation::Object::ClaySource) {
        lines.push_back("Clay output "+std::to_string(b.output)+"/8");
        lines.push_back("Progress "+std::to_string(b.progress)+"/"+
            std::to_string(world_->active_rules().clay_ticks));
        lines.push_back("Produced total "+std::to_string(b.clay_extracted));
        if (b.operating_enabled && !world_->building_on_fire(*id))
            lines.push_back(b.output==simulation::Rules::clay_output_capacity ? "Output full" :
                "Extraction active");
    } else if (b.kind==simulation::Object::Pottery) {
        lines.push_back("Clay input "+std::to_string(b.input_clay)+"/8");
        lines.push_back("Reserved input "+std::to_string(b.reserved_incoming));
        lines.push_back("Recipe Clay "+std::to_string(b.active_recipe_clay));
        lines.push_back("Recipe "+std::to_string(b.progress)+"/"+
            std::to_string(world_->active_rules().pottery_recipe_ticks));
        lines.push_back("Pottery output "+std::to_string(b.output)+"/8");
        lines.push_back("Produced total "+std::to_string(b.recipes_completed));
        if (b.operating_enabled && !world_->building_on_fire(*id)) lines.push_back(b.active_recipe_clay>0 ? "Processing" :
            b.output>=simulation::Rules::pottery_output_capacity ? "Output full" :
            b.input_clay<simulation::Rules::pottery_recipe_clay ? "Awaiting input" : "Ready");
    } else if (original_storage) {
        if (b.kind==simulation::Object::Warehouse) lines.push_back("Unconverted Pottery incoming "+std::to_string(b.reserved_incoming));
    } else if (original_agriculture() && b.kind==simulation::Object::OriginalFoodFarm) {
        append_agriculture_stock_lines(*world_,*id,lines,8);
        std::size_t fields=0;
        for (const auto& field:world_->agriculture_fields()) if (field.farm_id==*id && world_->building(field.field_id).placed) ++fields;
        lines.push_back("Paid bound fields "+std::to_string(fields));
        lines.push_back("Work area: -3..+5 cells on both axes");
        lines.push_back("Nearest eligible paid Farmhouse owns each field");
        if (original_plantations()) {
            lines.push_back(std::string(playable_agriculture() ? "Food harvest progress ":"Wheat/Millet harvest progress ")+std::to_string(b.progress)+"/80 (AUTHORED)");
            lines.push_back(playable_agriculture() ? "One productive Food field per Farmhouse":"One productive Wheat or Millet field per Farmhouse");
        }
        for (const auto& field:world_->agriculture_fields()) if (field.farm_id==*id && world_->building(field.field_id).placed)
            lines.push_back(std::string(agriculture_food_names[static_cast<std::size_t>(field.crop)])+
                " field #"+std::to_string(static_cast<unsigned>(field.field_id))+"; harvested "+std::to_string(field.harvested));
        lines.push_back(agriculture_production_status(original_plantations(),playable_agriculture(),multi_field_agriculture(),physical_food_growers()));
    } else if (original_agriculture() && (b.kind==simulation::Object::OriginalWheatField ||
        b.kind==simulation::Object::OriginalMilletField || b.kind==simulation::Object::OriginalRiceField ||
        b.kind==simulation::Object::OriginalCabbageField || b.kind==simulation::Object::OriginalSoybeanField)) {
        if (original_irrigation()) {
            const auto status=world_->irrigation_field_status(b.cell);
            lines.push_back(status.water_available ? "Irrigation: supplied Ditch within5 cells":"Irrigation: "+status.reason);
            lines.push_back(irrigation_productivity() ? "AUTHORED wet growth earns progress; physical return credits stock":playable_agriculture() ? "AUTHORED base yield; no irrigation bonus":"Irrigation yield bonus: PARTIAL / inactive");
        }
        for (const auto& field:world_->agriculture_fields()) if (field.field_id==*id) {
            lines.push_back(std::string("Output: ")+agriculture_food_names[static_cast<std::size_t>(field.crop)]);
            lines.push_back("Bound Farmhouse #"+std::to_string(static_cast<unsigned>(field.farm_id)));
            lines.push_back("Farm workers "+std::to_string(inspection_workers_assigned(field.farm_id))+"/"+
                std::to_string(world_->workforce_required(field.farm_id)));
            const auto& farm=world_->building(field.farm_id);
            lines.push_back(world_->building_on_fire(field.farm_id) ? "Farm on fire":
                !farm.operating_enabled ? "Farm paused":
                !inspection_building_staffed(field.farm_id) ? "Farm understaffed":"Farm staffed");
            visit_agriculture_food(*world_,[&](const auto& food) {
            for (const auto& stock:food.stocks) if (stock.building_id==field.farm_id) {
                const auto crop=static_cast<std::size_t>(field.crop);
                lines.push_back("Farm crop stock "+std::to_string(stock.amounts[crop])+"/8");
                if (playable_agriculture()) {
                    int total=0;for (const auto amount:stock.amounts)total+=amount;
                    lines.push_back("Shared Farm stock "+std::to_string(total)+"/8");
                    if (total>=8) lines.push_back("Production blocked: Farm inventory full");
                }
                lines.push_back("Farm crop dispatched "+std::to_string(stock.departed[crop]));
                break;
            }
            });
            lines.push_back(playable_agriculture() ? "Field work: staffed AUTHORED Farm adapter":"Field Grower: unavailable");
            if (original_plantations() && (playable_agriculture() || field.crop==simulation::AgricultureCrop::Wheat || field.crop==simulation::AgricultureCrop::Millet)) {
                lines.push_back("Harvest progress "+std::to_string(world_->building(field.farm_id).progress)+"/80 productive ticks (AUTHORED)");
                lines.push_back("Actually harvested "+std::to_string(field.harvested));
                lines.push_back(playable_agriculture() ? "AUTHORED80 productive ticks per unit; no Original season claim":"Existing Wheat/Millet adapter; no Original quantity or season claim");
            } else {
                lines.push_back("Quantity "+std::to_string(field.quantity)+"/10000");
                lines.push_back("Productive events "+std::to_string(field.productive_events));
                lines.push_back("Actually harvested "+std::to_string(field.harvested));
                lines.push_back("Last harvest cycle "+std::to_string(field.last_harvest_cycle));
                lines.push_back("Harvest locked: Original worker/yield contract incomplete");
            }
            lines.push_back(agriculture_production_status(original_plantations(),playable_agriculture(),multi_field_agriculture(),physical_food_growers()));
            if (field.crop==simulation::AgricultureCrop::Rice)
                lines.push_back(playable_agriculture() ? "Rice requires source fertility100; no universal Pump requirement":original_irrigation() ?
                    "Rice fertility100 admission; irrigation does not prove harvest/yield inputs":
                    "Rice fertility100 admission; dynamic irrigation unavailable in this version");
            break;
        }
    } else if (b.kind==simulation::Object::OriginalFoodFarm) {
        for (const auto& food:world_->original_production_state()->food.stocks) if (food.building_id==*id)
            lines.push_back("Food stock "+std::to_string(food.amounts[0]+food.amounts[1])+"/8");
        lines.push_back("Harvest "+std::to_string(b.progress)+"/80 productive ticks (authored)");
        for (const auto& farm:world_->original_production_state()->food.farms) if (farm.farm_id==*id) {
            lines.push_back(farm.field_id ? "Paid field #"+std::to_string(static_cast<unsigned>(*farm.field_id)):
                "Select Food Farm; W Wheat or L Millet; buy adjacent field");
            lines.push_back("Harvested "+std::to_string(farm.harvested));
            lines.push_back(farm.crop==simulation::OriginalFoodCrop::Wheat ? "Wheat source20 (authored)":"Millet source80 (authored)");
        }
    } else if (b.kind==simulation::Object::OriginalWheatField || b.kind==simulation::Object::OriginalMilletField) {
        for (const auto& farm:world_->original_production_state()->food.farms) if (farm.field_id==id)
            lines.push_back("Bound Food Farm #"+std::to_string(static_cast<unsigned>(farm.farm_id)));
        lines.push_back("Authored field ownership and harvest timing");
    } else if (b.kind==simulation::Object::OriginalHempFarm) {
        lines.push_back("Hemp stock "+std::to_string(displayed_original_stock(*world_,*id,original::Goods::Hemp))+"/8");
        lines.push_back("Harvest progress "+std::to_string(b.progress)+(irrigation_productivity() ?
            "/80 earned growth units (authored)":"/80 productive ticks (authored)"));
        for (const auto& farm:world_->original_production_state()->hemp_farms) if (farm.farm_id==*id) {
            lines.push_back(farm.field_id ? "Paid field #"+std::to_string(static_cast<unsigned>(*farm.field_id)):"Missing paid field: select Farm, M, place adjacent field");
            lines.push_back("Harvested "+std::to_string(farm.harvested));
        }
        append_seasonal_hemp_lines(*world_,*id,lines);
    } else if (b.kind==simulation::Object::OriginalHempField) {
        for (const auto& farm:world_->original_production_state()->hemp_farms) if (farm.field_id==id) {
            lines.push_back("Bound Farm #"+std::to_string(static_cast<unsigned>(farm.farm_id)));
            if (original_agriculture()) {
                const auto& source=world_->building(farm.farm_id);
                lines.push_back("Actual Hemp progress "+std::to_string(source.progress)+(irrigation_productivity() ?
                    "/80 earned growth units (AUTHORED)":"/80 productive ticks (AUTHORED)"));
                lines.push_back("Actually harvested "+std::to_string(farm.harvested));
                lines.push_back("Farm workers "+std::to_string(inspection_workers_assigned(farm.farm_id))+"/"+
                    std::to_string(world_->workforce_required(farm.farm_id)));
                lines.push_back(world_->building_on_fire(farm.farm_id) ? "Farm on fire":
                    !source.operating_enabled ? "Farm paused":
                    !inspection_building_staffed(farm.farm_id) ? "Farm understaffed":"Farm staffed");
                lines.push_back(seasonal_agriculture() ? "AUTHORED seasonal Hemp; only physical Farm return credits stock":
                    "Actual Hemp uses the existing adapter; no Original quantity or seasonal yield grant");
                append_seasonal_hemp_lines(*world_,farm.farm_id,lines);
            }
        }
    } else if (b.kind==simulation::Object::Warehouse) {
        const int stock=simulation::production_profile(rules_) ? b.pottery_stock :
            world_->warehouse_stock();
        lines.push_back("Pottery stock "+std::to_string(stock)+"/32");
        lines.push_back("Reserved input "+std::to_string(b.reserved_incoming));
        lines.push_back("Free "+std::to_string(simulation::Rules::warehouse_capacity-stock-
            b.reserved_incoming));
    } else if (b.kind==simulation::Object::Household) {
        lines.push_back("Pottery stock "+std::to_string(b.pottery_stock)+"/8");
        lines.push_back("Reserved "+std::to_string(b.reserved_incoming));
        lines.push_back("Demand clock "+std::to_string(b.demand_progress)+"/400");
        lines.push_back("Fulfilled "+std::to_string(b.fulfilled_demand)+
            " Missed "+std::to_string(b.missed_demand));
        lines.push_back("Consumed "+std::to_string(b.consumed_total));
        if (simulation::market_profile(rules_)) {
            lines.push_back("House level "+std::to_string(world_->household_level(*id)));
            if (simulation::population_profile(rules_)) lines.push_back("Population "+
                std::to_string(b.population)+"/"+std::to_string(world_->household_population_capacity(*id)));
            lines.push_back("Move-in grace "+std::to_string(world_->household_move_in_grace_remaining(*id))+" ticks");
            lines.push_back("Food reserved "+std::to_string(b.reserved_food_incoming));
            lines.push_back("Food consumed "+std::to_string(b.food_consumed_total));
        }
        if (simulation::food_profile(rules_) && !simulation::market_profile(rules_)) {
            lines.push_back("Tax requires Food, Pottery and Service at the demand deadline.");
            const auto next=b.fulfilled_demand+1;
            const auto next_tax=next>=simulation::Rules::city_v7_level2_demands ? 60:
                next>=simulation::Rules::city_v7_level1_demands ? 40:25;
            lines.push_back("House level "+std::to_string(world_->household_level(*id)));
            if (simulation::population_profile(rules_))
                lines.push_back("Population "+std::to_string(b.population)+"/"+
                    std::to_string(world_->household_population_capacity(*id)));
            lines.push_back("Next demand in "+
                std::to_string(std::max(0,simulation::Rules::household_demand_ticks-
                    b.demand_progress))+" ticks");
            lines.push_back("Move-in grace "+
                std::to_string(world_->household_move_in_grace_remaining(*id))+" ticks");
            lines.push_back("Food stock "+std::to_string(b.food_stock)+"/8");
            lines.push_back("Food reserved "+std::to_string(b.reserved_food_incoming));
            lines.push_back("Food consumed "+std::to_string(b.food_consumed_total));
            lines.push_back("Next fulfilled tax "+std::to_string(next_tax));
            lines.push_back("Taxes earned "+std::to_string(world_->household_tax_contributed(*id)));
            if (simulation::service_profile(rules_)) {
                lines.push_back(std::string("Service ")+
                    (world_->household_service_active(*id) ? "active":"expired"));
                lines.push_back("Coverage remaining "+
                    std::to_string(world_->household_service_remaining(*id))+" ticks");
                std::string missing;
                const auto add_missing=[&](const char* value) {
                    if (!missing.empty()) missing+=" + ";
                    missing+=value;
                };
                if (b.pottery_stock==0) add_missing("Pottery");
                if (b.food_stock==0) add_missing("Food");
                if (!world_->household_service_active(*id)) add_missing("Service");
                lines.push_back(world_->building_on_fire(*id) ? "On fire - demand cannot be fulfilled":
                    missing.empty() ? "Demand ready":"Missing "+missing);
            }
        } else if (rules_==simulation::RulesProfile::CityV6) {
            lines.push_back("Tax per supplied demand 25");
            lines.push_back("Taxes earned "+std::to_string(world_->household_tax_contributed(*id)));
        }
        lines.push_back(b.last_demand_status==0 ? "Last demand: none yet" :
            b.last_demand_status==1 ? "Last demand: supplied; tax paid" :
                                      "Last demand: unmet; no tax");
        if (!simulation::market_profile(rules_)) add_service_diagnosis(*id);
    } else if (b.kind==simulation::Object::Farm) {
        lines.push_back("Food output "+std::to_string(b.output)+"/12");
        lines.push_back("Progress "+std::to_string(b.progress)+"/"+
            std::to_string(world_->active_rules().farm_ticks));
        lines.push_back("Produced total "+std::to_string(b.food_produced));
    } else if (b.kind==simulation::Object::Market) {
        if (b.operating_enabled && !world_->building_on_fire(*id)) lines.push_back(std::string("Market ")+
            (inspection_building_staffed(*id) ? "staffed":"unstaffed"));
        lines.push_back("Pottery stock "+std::to_string(b.pottery_stock)+"/16");
        lines.push_back("Pottery incoming "+std::to_string(b.reserved_incoming));
        lines.push_back("Food stock "+std::to_string(b.food_stock)+"/16");
        lines.push_back("Food incoming "+std::to_string(b.reserved_food_incoming));
    } else if (b.kind==simulation::Object::FireWatch) {
        lines.push_back(original_fire_protection() ? "Authored Fire Watch | $80 | 2 workers":"Fire Watch - fireproof");
        if (original_fire_protection())
            lines.push_back("Inspector arrival grants 2400 ticks protection");
        lines.push_back(std::string("Staffed ")+(inspection_building_staffed(*id) ? "yes":"no"));
        lines.push_back("Protected "+std::to_string(world_->protected_buildings())+"/"+
            std::to_string(world_->fire_eligible_buildings()));
        lines.push_back("Burning "+std::to_string(world_->burning_buildings()));
    } else if (b.kind==simulation::Object::ServicePost) {
        const auto found=std::find_if(world_->couriers().begin(),world_->couriers().end(),
            [&](const simulation::CourierState& c) { return c.owner==b.id; });
        if (found==world_->couriers().end()) return lines;
        const auto& c=*found;
        lines.push_back("City-wide covered Houses "+std::to_string(world_->covered_households())+"/"+
            std::to_string(std::count_if(world_->buildings().begin(),world_->buildings().end(),
                [](const simulation::BuildingState& value) {
                    return value.placed && value.kind==simulation::Object::Household;
                })));
        lines.push_back(std::string("Walker phase ")+simulation::delivery_phase_name(c.phase));
        lines.push_back("Current target "+(c.phase==simulation::CourierPhase::IdleAtWorkshop ?
            std::string("-"):std::to_string(static_cast<unsigned>(c.target))));
        const auto decision=world_->courier_dispatch_status(c.id);
        lines.push_back(std::string("Road status ")+
            simulation::courier_dispatch_status_name(decision.status));
        if (simulation::scalable_profile(rules_) && c.last_dispatched_target)
            lines.push_back("Last target "+std::to_string(static_cast<unsigned>(*c.last_dispatched_target)));
        else if (!simulation::scalable_profile(rules_) && world_->last_dispatched_service_household())
            lines.push_back("Last target "+std::to_string(static_cast<unsigned>(
                *world_->last_dispatched_service_household())));
    }
    if (!append_original_building_visual_diagnostic(lines,*id)) if (const auto role=visual_role(b.cell,b.kind)) {
        lines.push_back(std::string("Building visuals ")+(building_enabled_ ? "ON":"OFF"));
        lines.push_back(std::string("Visual role ")+assets::building_role_name(*role));
        const auto* entry=building_profile_ ? building_entry(*role):nullptr;
        lines.push_back(std::string("Visual configured ")+(entry ? "yes":"no"));
        if (entry) {
            const auto& image=building_profile_->unique_images.at(entry->image_index);
            lines.push_back("SG3 "+entry->id.archive_relative_path.generic_string()+
                " #"+std::to_string(entry->id.image_index));
            lines.push_back("Image "+std::to_string(image.width)+"x"+
                std::to_string(image.height));
            lines.push_back("Anchor "+std::to_string(entry->ground_x)+","+
                std::to_string(entry->ground_y));
            lines.push_back("Evidence: curated preview");
        }
    }
    if (simulation::production_profile(rules_)) {
        for (const auto& c:world_->couriers()) {
            if (!c.enabled || c.owner!=*id) continue;
            const char* role_name=c.role==simulation::CourierRole::Clay ? "Clay":
                c.role==simulation::CourierRole::Pottery ? "Pottery":
                c.role==simulation::CourierRole::Food ? "Food":
                c.role==simulation::CourierRole::Service ? "Service":
                c.role==simulation::CourierRole::FireInspector ? "Fire Inspector":
                c.role==simulation::CourierRole::MarketPotteryInbound ? "Pottery Market Supplier":
                c.role==simulation::CourierRole::MarketFoodInbound ? "Market Food Supplier":
                c.role==simulation::CourierRole::MarketPotteryDistribution ? "Pottery distributor":
                c.role==simulation::CourierRole::MarketFoodDistribution ? "Food distributor":
                "House supply";
            lines.push_back("Courier #"+std::to_string(static_cast<std::uint32_t>(c.id))+" "+
                (advanced_food_logistics()?courier_inspection_name(c.id):std::string(role_name)));
            lines.push_back("Target "+(c.phase==simulation::CourierPhase::IdleAtWorkshop ?
                std::string("-"):std::to_string(static_cast<unsigned>(c.target)))+
                " cargo "+std::to_string(displayed_courier_cargo(*world_,c)));
            lines.push_back(std::string("Phase ")+simulation::delivery_phase_name(c.phase));
            if (food_market_visual(walker_visual_role(c.role))) {
                lines.push_back(std::string("Role ")+courier_role_label(c.role)+" | Owner "+
                    std::to_string(static_cast<std::uint32_t>(c.owner)));
                lines.push_back(std::string("Goods ")+displayed_courier_good(*world_,c));
                lines.push_back(walker_clip_status(c));
            }
            const auto decision=world_->courier_dispatch_status(c.id);
            lines.push_back(std::string("Status ")+
                simulation::courier_dispatch_status_name(decision.status));
            if (decision.selected_target)
                lines.push_back("Next target "+
                    std::to_string(static_cast<unsigned>(*decision.selected_target)));
            if (b.kind!=simulation::Object::Market) break;
        }
    } else if (b.kind==simulation::Object::Warehouse || b.kind==simulation::Object::Workshop) {
        lines.push_back(std::string("Courier ")+simulation::courier_phase_name(world_->courier_phase()));
        lines.push_back("Cargo "+std::to_string(world_->courier_cargo()));
    }
    return simulation::maintenance_profile(rules_) ? wrap_panel_lines(lines):lines;
}
std::vector<std::string> SandboxView::income_summary_lines() const {
    if(const auto* start=city_start_guidance()) {
        if(!start->fire_eligible)return {"No paid buildings at fire risk | T: city start plan",start->next_step};
        std::string action=start->fire_warning;
        const auto first=action.find(" | ");const auto second=first==std::string::npos?first:action.find(" | ",first+3);
        if(second!=std::string::npos)action=action.substr(second+3);
        if(action=="Incoming Inspector is not protection")action=start->next_step;
        return {"Fire: "+std::to_string(start->fire_burning)+" burning | protected "+std::to_string(start->fire_protected)+"/"+std::to_string(start->fire_eligible)+
            (start->earliest_ignition_tick?" | next unvisited tick "+std::to_string(*start->earliest_ignition_tick):"")+" | T: start plan",std::move(action)};
    }
    if (original_production_fixture()) {
        const auto goal=world_->original_goal_status();
        return {"Funds "+std::to_string(world_->treasury())+" | Tax received "+std::to_string(world_->taxes_collected_total())+
                " | Upkeep "+std::to_string(world_->current_maintenance_rate())+"/"+
                    std::to_string(world_->original_worker_upkeep_interval())+"t",
            "Residents "+std::to_string(world_->total_population())+" | Workers "+std::to_string(world_->workforce_supply())+
                " | Difficulty "+original_difficulty_name(world_->original_rules_model()->difficulty()),
            std::string("Authored mission ")+(goal.reached ? "MET":"pending")+" | Homes "+
                std::to_string(goal.inhabited_houses)+"/"+std::to_string(simulation::OriginalGoalStatus::required_inhabited_houses)+
                " Plain+ "+std::to_string(goal.common_houses)+"/"+std::to_string(simulation::OriginalGoalStatus::required_common_houses)+
                " Pop "+std::to_string(goal.population)+"/"+std::to_string(simulation::OriginalGoalStatus::required_population)+" | T: finances"};
    }
    if (original_influence_fixture()) return {"Funds "+std::to_string(world_->treasury()),
        "Well72 influence development | no income or upkeep"};
    if (original_save_fixture_) return {"Funds "+std::to_string(world_->treasury()),
        "Scheduler-only development fixture; original economy unavailable"};
    const auto status=simulation::inspect_city_start(*world_);
    if (!status.applicable) return {};
    std::string funds="Funds "+std::to_string(status.funds_current)+" | ";
    funds+=status.taxes_received_total ? "Taxes received: "+std::to_string(status.taxes_received_total):
        "Taxes: none yet";
    if (status.maintenance.applicable) funds+=" | Upkeep "+
        std::to_string(status.maintenance.installed_rate)+"/"+
        std::to_string(simulation::Rules::maintenance_interval_ticks)+"t";
    std::string houses="Current Houses: ";
    if (status.households.empty()) houses+="none; no household tax";
    else {
        std::vector<std::string> blockers;
        if (status.households_burning) blockers.push_back("burning "+std::to_string(status.households_burning));
        if (status.households_sick) blockers.push_back("sick "+std::to_string(status.households_sick));
        if (status.households_missing_service) blockers.push_back("Service missing "+std::to_string(status.households_missing_service));
        if (status.households_missing_food) blockers.push_back("Food missing "+std::to_string(status.households_missing_food));
        if (status.households_missing_pottery) blockers.push_back("Pottery missing "+std::to_string(status.households_missing_pottery));
        for (const auto& blocker:blockers) { if (houses!="Current Houses: ") houses+=", "; houses+=blocker; }
        if (blockers.empty()) houses+="supplied now; payment depends on the demand deadline";
    }
    std::string next;
    const auto unstaffed=std::find_if(status.facility_instances.begin(),status.facility_instances.end(),
        [](const auto& facility) { return facility.kind==simulation::Object::Farm &&
            facility.condition==simulation::StarterSupplyCondition::Unstaffed; });
    const auto bottleneck=unstaffed!=status.facility_instances.end() ? unstaffed:
        std::find_if(status.facility_instances.begin(),status.facility_instances.end(),[](const auto& facility) {
            return facility.condition==simulation::StarterSupplyCondition::Unstaffed;
        });
    if (bottleneck!=status.facility_instances.end()) next=
        std::string(simulation::starter_building_name(bottleneck->kind))+" #"+
        std::to_string(static_cast<std::uint32_t>(bottleneck->id))+" unstaffed "+
        std::to_string(bottleneck->workers_assigned)+"/"+std::to_string(bottleneck->workers_required);
    if (!status.missing_supply_buildings.empty()) {
        if (!next.empty()) next+=" | ";
        next+=status.missing_supply_buildings.size()==1 ?
            std::string(simulation::starter_building_name(status.missing_supply_buildings.front())):
            "Missing supply buildings";
        next+=" cost "+std::to_string(status.minimum_missing_building_funds);
        if (!status.missing_building_funds_gap) next+="; gap exceeds display range";
        else if (*status.missing_building_funds_gap>0) next+="; short "+std::to_string(*status.missing_building_funds_gap);
        else next+="; affordable before roads";
    }
    if (next.empty()) next="Income details: T | Current stocks and coverage can change";
    return {std::move(funds),std::move(houses),std::move(next)};
}

std::vector<std::string> SandboxView::income_lines() const {
    if (original_production_fixture()) {
        const auto balance=world_->original_goods_balance(original::Goods::Ceramics);
        const auto hemp=world_->original_goods_balance(original::Goods::Hemp);
        const auto goal=world_->original_goal_status();
        const auto next=next_original_tax_tick(world_->ticks());
        std::vector<std::string> lines{"Original economy development",
        std::string("Difficulty: ")+original_difficulty_name(world_->original_rules_model()->difficulty()),
        "Funds: "+std::to_string(world_->treasury())+" | Debt: "+std::to_string(original_debt(world_->treasury())),
        "Taxes actually received: "+std::to_string(world_->taxes_collected_total()),
        "Upkeep actually paid: "+std::to_string(world_->maintenance_spent_total()),
        "Construction spent: "+std::to_string(world_->construction_spent_total()),
        "Installed upkeep: "+std::to_string(world_->current_maintenance_rate())+" /"+
            std::to_string(world_->original_worker_upkeep_interval())+"t",
        "Authored upkeep:2 Funds /required worker; installed even paused",
        "Authored direct tax: residents x model rate /816t",
        "1 rate point =1 Fund per resident per authored month",
        next ? "Next tax tick: "+std::to_string(*next)+" (in "+std::to_string(*next-world_->ticks())+")":"Next tax: clock exhausted",
        "Current eligibility is not a promised future payment",
        std::string("Authored housing mission: ")+(goal.reached ? "MET":"pending"),
        "Nonburning occupied homes: "+std::to_string(goal.inhabited_houses)+" /"+
            std::to_string(simulation::OriginalGoalStatus::required_inhabited_houses),
        "Nonburning Common Plain+ homes: "+std::to_string(goal.common_houses)+" /"+
            std::to_string(simulation::OriginalGoalStatus::required_common_houses),
        "Actual population: "+std::to_string(goal.population)+" /"+
            std::to_string(simulation::OriginalGoalStatus::required_population),
        std::string("Positive tax received: ")+(goal.positive_tax ? "yes":"no")+" (required >0)",
        std::string("Funds >=0: ")+(goal.nonnegative_funds ? "yes":"no"),
        "Live conditions; can be lost. No bonus or win latch",
        "Residents: "+std::to_string(world_->total_population()),
        "Ceramics stock: "+std::to_string(balance.stock)+" | cargo: "+std::to_string(balance.cargo),
        "Hemp stock: "+std::to_string(hemp.stock)+" | cargo: "+std::to_string(hemp.cargo),
        "Incoming reserved: "+std::to_string(balance.incoming_reserved),
        "Paid sources and goods; deliveries at actual arrival"};
        if(const auto* start=city_start_guidance()) {
            lines.insert(lines.begin(),{"FIRE AND CITY START",start->fire_warning,"Next: "+start->next_step,
                "Active workers required: "+std::to_string(start->workforce_active_demand)+" | installed: "+std::to_string(start->workforce_installed_demand)+
                    " | assigned: "+std::to_string(start->workforce_used)+" / available: "+std::to_string(start->workforce_supply),
                "Core jobs from the current source model: "+std::to_string(start->workforce_required_for_starter)+"; immigration is actual, never promised",
                "Missing planned construction: "+std::to_string(start->minimum_missing_building_funds)+" Funds before roads",
                "Paused operations keep their installed upkeep and fire risk; two Watches cannot promise all-city coverage."});
            lines.insert(lines.begin()+7,start->bootstrap_steps.begin(),start->bootstrap_steps.end());
            for(const auto& watch:start->fire_watches) {
                lines.push_back("Fire Watch #"+std::to_string(static_cast<unsigned>(watch.id))+" staff "+std::to_string(watch.workers_assigned)+"/"+
                    std::to_string(watch.workers_required)+" | "+watch.blocker);
                if(watch.visit)lines.push_back(std::string(watch.visit->phase==simulation::CourierPhase::Returning?"Returning":"Outward")+
                    " Inspector #"+std::to_string(static_cast<unsigned>(watch.visit->courier_id))+" | "+
                    (watch.visit->eta_tick?"actual-path ETA tick "+std::to_string(*watch.visit->eta_tick):"ETA unavailable")+"; dispatch is not protection");
            }
        }
        return wrap_panel_lines(lines);
    }
    if (original_influence_fixture()) return {"Well72 influence development",
        "Paid sources affect desirability only; no water, workers, income or upkeep"};
    if (original_save_fixture_) return {"Scheduler-only development fixture",
        "Original economy unavailable; no income, goods or service simulation"};
    const auto status=simulation::inspect_city_start(*world_);
    if (!status.applicable) return {};
    std::vector<std::string> lines{
        "Funds: "+std::to_string(status.funds_current),
        status.taxes_received_total ? "Taxes received total: "+std::to_string(status.taxes_received_total):"Taxes: none received yet",
        "Houses pay for actual supplied demand; Market creates no Food or Service."};
    if (status.maintenance.applicable) lines.push_back("Installed upkeep: "+
        std::to_string(status.maintenance.installed_rate)+" / "+
        std::to_string(simulation::Rules::maintenance_interval_ticks)+" ticks");
    if (status.households_missing_service) lines.push_back("Service missing in "+std::to_string(status.households_missing_service)+" Houses now.");
    if (status.households_burning) lines.push_back(std::to_string(status.households_burning)+" Houses burning: demand blocked.");
    if (status.households_sick) lines.push_back(std::to_string(status.households_sick)+" Houses sick: demand blocked.");
    if (status.missing_supply_buildings.empty()) lines.push_back("Basic buildings installed. This does not prove House supply.");
    else {
        lines.push_back("Missing for ongoing supply:");
        for (const auto& missing:status.missing_supply_costs)
            lines.push_back(std::string(simulation::starter_building_name(missing.kind))+": "+std::to_string(missing.cost)+" Funds");
        if (!status.missing_building_funds_gap) lines.push_back("Building funds gap exceeds supported range.");
        else if (*status.missing_building_funds_gap>0)
            lines.push_back("Short "+std::to_string(*status.missing_building_funds_gap)+" for these buildings alone.");
        else lines.push_back("These buildings are affordable before roads.");
        lines.push_back("Existing stocks / Service can remain after a supply building is removed.");
    }
    lines.push_back("Workers available: "+std::to_string(status.workforce_supply)+
        "; assigned: "+std::to_string(status.workforce_used));
    lines.push_back("Active demand: "+std::to_string(status.workforce_active_demand)+
        "; installed demand: "+std::to_string(status.workforce_installed_demand));
    lines.push_back("Active excludes paused / burning operations; installed includes them.");
    bool staffing_issue=false;
    for (const auto& facility:status.facility_instances) {
        if (facility.condition!=simulation::StarterSupplyCondition::Unstaffed) continue;
        staffing_issue=true;
        lines.push_back(std::string(simulation::starter_building_name(facility.kind))+" #"+
            std::to_string(static_cast<std::uint32_t>(facility.id))+" unstaffed: "+
            std::to_string(facility.workers_assigned)+"/"+std::to_string(facility.workers_required));
    }
    lines.push_back("NEXT STEPS");
    if (staffing_issue) lines.push_back("Review staffing of the named business; changing priority can take workers from another.");
    if (!status.missing_supply_buildings.empty()) {
        if (status.missing_building_funds_gap && *status.missing_building_funds_gap==0)
            lines.push_back("Build missing supply and connect it by road.");
        else lines.push_back("Building funds are short. Review existing supply and staffing before spending more.");
    } else if (!status.household_count)
        lines.push_back("No House is installed. Check the House construction estimate.");
    else if (status.households_ready_now<status.household_count)
        lines.push_back("Check House stocks, Service and business delivery status below.");
    else lines.push_back("Houses are supplied now. Wait for actual demand; conditions may change.");
    lines.push_back("CONSTRUCTION PLAN (estimate)");
    lines.push_back("Missing buildings: "+std::to_string(status.minimum_missing_building_funds));
    lines.push_back("Full-staff starter demand: "+std::to_string(status.workforce_required_for_starter));
    lines.push_back("Extra Houses estimate: "+std::to_string(status.houses_needed_for_shortfall)+
        " / "+std::to_string(status.minimum_house_funds_for_starter)+" Funds");
    const auto construction_reserve=status.minimum_missing_building_funds+
        status.minimum_house_funds_for_starter;
    lines.push_back("Construction reserve: "+std::to_string(construction_reserve)+" (estimate)");
    if (construction_reserve>0) {
        if (!status.construction_funds_gap) lines.push_back("Plan funds gap exceeds supported range.");
        else if (*status.construction_funds_gap>0) lines.push_back("Plan funds gap: "+
            std::to_string(*status.construction_funds_gap)+" (estimate)");
    }
    lines.push_back("Assumes simultaneous full staffing and "+
        std::to_string(simulation::Rules::household_initial_population)+" initial residents per new House.");
    if (!status.starter_workforce_within_house_limit) lines.push_back("Estimated House count exceeds the remaining House limit.");
    lines.push_back("Other staffing / population sequences may work. This is not a minimum solution.");
    lines.push_back("Future roads excluded; land and reachability are not proven.");
    lines.push_back("Construction reserve does not guarantee funds until first tax.");
    if (status.maintenance.applicable) {
        const auto& upkeep=status.maintenance;
        lines.push_back("UPKEEP (separate assumption)");
        lines.push_back("Current buildings; no new income or purchases.");
        if (upkeep.next_bill_tick) lines.push_back("Next future bill: "+std::to_string(upkeep.next_bill_cost)+
            " in "+std::to_string(*upkeep.next_bill_tick-world_->ticks())+" ticks");
        else lines.push_back(upkeep.installed_rate ? "Next bill exceeds supported tick range.":"No future bill for current buildings.");
        if (upkeep.interval_cost) lines.push_back("Next "+std::to_string(upkeep.horizon_ticks)+
            " ticks upkeep: "+std::to_string(*upkeep.interval_cost));
        else lines.push_back("Upkeep horizon exceeds supported range.");
        if (upkeep.funds_after_interval) lines.push_back("Funds after that upkeep: "+std::to_string(*upkeep.funds_after_interval));
        else lines.push_back("Funds after upkeep exceed supported range.");
        lines.push_back("Paused / unstaffed buildings still pay. Demolition gives no refund.");
    }
    lines.push_back("CURRENT BUSINESSES");
    for (const auto& facility:status.facility_instances) {
        lines.push_back(std::string(simulation::starter_building_name(facility.kind))+" #"+
            std::to_string(static_cast<std::uint32_t>(facility.id))+": "+
            std::to_string(facility.workers_assigned)+"/"+std::to_string(facility.workers_required)+" workers");
        using C=simulation::StarterSupplyCondition;
        const auto state=facility.condition==C::Paused ? "Paused by player":
            facility.condition==C::OnFire ? "Burning; new work suspended":
            facility.condition==C::Unstaffed ? "Unstaffed; new work suspended":
            facility.condition==C::NoReachableTarget ? "No reachable delivery target":
            facility.condition==C::AwaitingGoods ? "Awaiting goods / production":"Staffed; work enabled";
        lines.push_back(state);
        if (facility.delivery_active) lines.push_back("Existing delivery trip in progress.");
    }
    lines.push_back("CURRENT HOUSE CONDITIONS");
    lines.push_back("Next demand is not a promised tax payment. Conditions are tested then.");
    for (const auto& house:status.households) {
        lines.push_back("House #"+std::to_string(static_cast<std::uint32_t>(house.id)));
        lines.push_back(std::string("Food: ")+(house.food_available ? "available":"missing")+
            "; Pottery: "+(house.pottery_available ? "available":"missing"));
        lines.push_back(house.service_available ? "Service active: "+std::to_string(house.service_ticks_remaining)+" ticks left":"Service: missing");
        if (house.burning) lines.push_back("Fire blocks demand now.");
        if (house.sick) lines.push_back("Sickness blocks demand now.");
        if (house.food_inbound || house.pottery_inbound) lines.push_back("Incoming: Food "+
            std::to_string(house.food_inbound)+", Pottery "+std::to_string(house.pottery_inbound));
        lines.push_back("Next demand: "+std::to_string(house.demand_ticks_remaining)+" ticks");
        lines.push_back(house.last_demand_status==0 ? "Last demand: none yet":
            house.last_demand_status==1 ? "Last demand: supplied; tax paid":"Last demand: unmet; no tax");
        lines.push_back("Taxes contributed: "+std::to_string(house.taxes_contributed));
    }
    return wrap_panel_lines(lines);
}

std::vector<std::string> SandboxView::budget_warning_lines() const {
    if (!budget_warning_) return {};
    const auto& warning=*budget_warning_;
    std::vector<std::string> lines{
        "Purchase: "+std::to_string(warning.purchase_cost)+" Funds; afterwards: "+
            std::to_string(warning.funds_after_purchase),
        warning.remaining_missing_supply_buildings.empty() ? "Basic supply buildings remain installed.":
            "Still missing: "+joined_buildings(warning.remaining_missing_supply_buildings),
        "Missing buildings cost: "+std::to_string(warning.minimum_remaining_building_funds)};
    if (warning.funds_after_purchase<warning.minimum_remaining_building_funds)
        lines.push_back("Short "+std::to_string(warning.minimum_remaining_building_funds-warning.funds_after_purchase)+
            " for those buildings alone, excluding roads.");
    lines.push_back("Full-staff estimate: +"+std::to_string(warning.additional_houses_needed)+
        " Houses / "+std::to_string(warning.minimum_remaining_house_funds)+" Funds");
    if (!warning.starter_workforce_within_house_limit) lines.push_back("Estimated House count exceeds remaining slots.");
    lines.push_back("Construction reserve: "+std::to_string(warning.minimum_remaining_start_cost)+
        "; future roads excluded.");
    lines.push_back("Estimate assumes all starter jobs staffed together.");
    if (warning.maintenance.applicable) {
        lines.push_back("Separate upkeep: "+std::to_string(warning.maintenance.installed_rate)+" / "+
            std::to_string(simulation::Rules::maintenance_interval_ticks)+" ticks");
        lines.push_back("Paused / unstaffed buildings still pay upkeep.");
    }
    lines.push_back("This reserve does not guarantee funds until first tax.");
    const int width=std::min(540*layout_.scale,std::max(0,layout_.map.w-24*layout_.scale));
    return sandbox_ui::wrap_text(lines,static_cast<std::size_t>(std::max(1,(width-28*layout_.scale)/(10*layout_.scale))));
}
bool SandboxView::draw_text(double x,double y,const std::string& value,int max_width) {
    if (max_width<=0) return true;
    const float scale=1.25F*static_cast<float>(layout_.scale);
    const int max_chars=static_cast<int>(static_cast<float>(max_width)/(8.0F*scale));
    if (max_chars<=0) return true;
    std::string text=value;
    if (static_cast<int>(text.size())>max_chars) {
        text.resize(static_cast<std::size_t>(max_chars));
        if (max_chars>=3) text.replace(text.size()-3,3,"...");
    }
    if (!SDL_SetRenderScale(renderer_,scale,scale)) return false;
    const bool okay=SDL_RenderDebugText(renderer_,static_cast<float>(x/scale),
                                        static_cast<float>(y/scale),text.c_str());
    return SDL_SetRenderScale(renderer_,1,1) && okay;
}
bool SandboxView::draw_demolition_controls() {
    const auto id=selected_building();
    if (!id) return true;
    const auto panel=inspector_layout();
    const auto fill=[&](sandbox_ui::Rect rect,SDL_Color color) {
        const SDL_FRect area{static_cast<float>(rect.x),static_cast<float>(rect.y),
            static_cast<float>(rect.w),static_cast<float>(rect.h)};
        return SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,color.a) &&
            SDL_RenderFillRect(renderer_,&area);
    };
    if (panel.demolition.h>0) {
        const auto status=inspection_demolition_status(*id);
        const auto rect=panel.demolition;
        const bool drain=agriculture_reconfiguration()&&!status.allowed&&status.drain_supported&&!status.draining;
        const char* label=agriculture_reconfiguration() ? status.allowed ? "Demolish":status.draining ? "Draining":drain ? "Drain":advanced_food_logistics()?"No removal":"Blocked":"Demolish";
        if (!fill(rect,status.allowed ? SDL_Color{117,65,45,255}:drain ? SDL_Color{45,84,104,255}:SDL_Color{55,55,61,255}) ||
            !SDL_SetRenderDrawColor(renderer_,245,247,250,255) ||
            !draw_text(rect.x+6*layout_.scale,rect.y+9*layout_.scale,label,rect.w-12*layout_.scale)) return false;
    }
    if (panel.hints.h>0) {
        if (!SDL_SetRenderDrawColor(renderer_,245,247,250,255)) return false;
        const auto hints=demolition_hint_lines();const auto links=demolition_focus_controls();
        for (std::size_t i=0;i<hints.size();++i) {
            const auto row=panel.hint_row_rect(i);
            if(row.h>0) {
                const bool link=std::any_of(links.begin(),links.end(),[&](const auto& control){return control.rect.y==row.y;});
                if(!SDL_SetRenderDrawColor(renderer_,link?100:245,link?225:247,link?238:250,255)||
                    !draw_text(row.x,row.y,hints[i],row.w))return false;
            }
        }
        if (original_house_inspector_active() && panel.hint_scroll_limit>0) {
            const int width=3*layout_.scale;
            const int thumb=std::min(panel.hints.h,std::max(12*layout_.scale,
                static_cast<int>(double(panel.hints.h)*panel.hints.h/(panel.hints.h+double(panel.hint_scroll_limit)))));
            const int y=panel.hints.y+static_cast<int>(double(panel.hint_scroll)*(panel.hints.h-thumb)/panel.hint_scroll_limit);
            if (!fill({layout_.panel.x+layout_.panel.w-6*layout_.scale,panel.hints.y,width,panel.hints.h},{38,58,77,255}) ||
                !fill({layout_.panel.x+layout_.panel.w-6*layout_.scale,y,width,thumb},{140,181,200,255})) return false;
        }
    }
    return true;
}
bool SandboxView::draw_original_house_panel() {
    if (!original_house_inspector_active()) return true;
    const int scale=layout_.scale;
    if (layout_.panel.h>=28*scale &&
        (!SDL_SetRenderDrawColor(renderer_,240,244,250,255) ||
         !draw_text(layout_.panel.x+10*scale,layout_.panel.y+14*scale,"ORIGINAL HOUSE",layout_.panel.w-20*scale))) return false;
    const auto button=[&](sandbox_ui::Rect rect,const std::string& label,bool active) {
        if (rect.w<=0 || rect.h<=0) return true;
        const SDL_FRect area{static_cast<float>(rect.x),static_cast<float>(rect.y),
            static_cast<float>(rect.w),static_cast<float>(rect.h)};
        return SDL_SetRenderDrawColor(renderer_,38,active ? 100:58,active ? 125:77,255) &&
            SDL_RenderFillRect(renderer_,&area) && SDL_SetRenderDrawColor(renderer_,240,244,250,255) &&
            draw_text(rect.x+4*scale,rect.y+7*scale,label,rect.w-8*scale);
    };
    for (unsigned index=0;index<4;++index) {
        const auto section=static_cast<OriginalHouseSection>(index);
        if (!button(original_house_section_rect(section),original_house_section_name(section),section==original_house_section_)) return false;
    }
    if (!button(original_house_overlay_rect(),std::string("F10: ")+original_house_overlay_name(original_house_overlay_)+" overlay",
                original_house_overlay_!=OriginalHouseOverlay::Off)) return false;
    const auto content=original_house_content_rect();
    const auto lines=original_house_section_lines();
    const int height=lines.empty() ? 0:(static_cast<int>(lines.size())-1)*17*scale+12*scale;
    const int limit=std::max(0,height-content.h);
    original_house_scroll_=std::clamp(original_house_scroll_,0,limit);
    for (std::size_t row=0;row<lines.size();++row) {
        const int y=content.y+static_cast<int>(row)*17*scale-original_house_scroll_;
        // Complete glyph rows only: draw_text changes SDL scale, so an
        // absolute output-pixel clip must not be carried into that call.
        if (content.w<=0 || y<content.y || y+12*scale>content.y+content.h) continue;
        if (!SDL_SetRenderDrawColor(renderer_,205,225,238,255) ||
            !draw_text(content.x,y,lines[row],content.w)) return false;
    }
    if (limit>0 && content.h>0) {
        const double thumb_height=std::min<double>(content.h,std::max(12.0*scale,double(content.h)*content.h/height));
        const double travel=content.h-thumb_height;
        const SDL_FRect thumb{static_cast<float>(layout_.panel.x+layout_.panel.w-5*scale),
            static_cast<float>(content.y+travel*original_house_scroll_/limit),static_cast<float>(2*scale),
            static_cast<float>(thumb_height)};
        if (!SDL_SetRenderDrawColor(renderer_,119,150,165,255) || !SDL_RenderFillRect(renderer_,&thumb)) return false;
    }
    return draw_demolition_controls();
}
bool SandboxView::draw_original_house_overlay() {
    original_house_overlay_stats_={};
    if (!original_production_fixture() || original_house_overlay_==OriginalHouseOverlay::Off) return true;
    SDL_BlendMode previous_blend=SDL_BLENDMODE_NONE;
    SDL_Rect previous_clip{};
    const bool clipped=SDL_RenderClipEnabled(renderer_);
    if (!SDL_GetRenderDrawBlendMode(renderer_,&previous_blend) || !SDL_GetRenderClipRect(renderer_,&previous_clip) ||
        !SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND)) return false;
    struct Restore {
        SDL_Renderer* renderer;SDL_BlendMode blend;SDL_Rect clip;bool clipped;
        ~Restore() {
            (void)SDL_SetRenderDrawBlendMode(renderer,blend);
            (void)SDL_SetRenderClipRect(renderer,clipped ? &clip:nullptr);
        }
    } restore{renderer_,previous_blend,previous_clip,clipped};
    // The runtime contains at most20 purchased Houses, each at most4x4.
    // No terrain scan, frame cache preparation or routing is involved.
    for (const auto& house:world_->original_economy_state()->houses) {
        if (original_house_overlay_stats_.houses>=original_house_overlay_records_.size()) break;
        const auto observation=original_house_ui::overlay_observation(*world_,house.building_id,original_house_overlay_);
        if (!observation.applicable) continue;
        const auto& body=world_->building(house.building_id);
        const auto footprint=simulation::building_footprint(rules_,world_->rule_version(),body.kind);
        const auto color=original_house_status_color(observation.status);
        auto& record=original_house_overlay_records_[original_house_overlay_stats_.houses++];
        record={};record.building_id=house.building_id;record.origin=body.cell;record.footprint=footprint;
        record.status=observation.status;record.symbol=observation.symbol;record.value=observation.value;
        for (int y=0;y<footprint.height;++y) for (int x=0;x<footprint.width;++x) {
            const auto ground=world_for({double(body.cell.x+x),double(body.cell.y+y)});
            const scene::Point center{ground.x,ground.y-20};
            const auto screen=camera_.world_to_screen(center);
            if (screen.x+40*camera_.zoom<layout_.map.x || screen.x-40*camera_.zoom>=layout_.map.x+layout_.map.w ||
                screen.y+20*camera_.zoom<layout_.map.y || screen.y-20*camera_.zoom>=layout_.map.y+layout_.map.h) continue;
            if (!draw_diamond(center,color.r,color.g,color.b,true,color.a/255.0F)) return false;
            ++record.visible_cells;++original_house_overlay_stats_.cells;
        }
        const auto front=simulation::building_front_cell(rules_,world_->rule_version(),body.kind,body.cell);
        record.screen_ground=camera_.world_to_screen(world_for({double(front.x),double(front.y)}));
    }
    // Avoid SDL's scaled clip-coordinate ambiguity: only submit labels whose
    // complete glyph rectangle lies inside the existing map aperture.
    if (!SDL_SetRenderClipRect(renderer_,nullptr)) return false;
    for (std::size_t index=0;index<original_house_overlay_stats_.houses;++index) {
        auto& record=original_house_overlay_records_[index];
        const std::string label=std::string(1,record.symbol)+(original_house_overlay_==OriginalHouseOverlay::Desirability ?
            std::to_string(record.value):"");
        const int width=static_cast<int>(label.size())*10*layout_.scale;
        const double left=record.screen_ground.x-width*.5,top=record.screen_ground.y-12*layout_.scale;
        if (left-2*layout_.scale<layout_.map.x || top-layout_.scale<layout_.map.y ||
            left+width+2*layout_.scale>layout_.map.x+layout_.map.w ||
            top+13*layout_.scale>layout_.map.y+layout_.map.h) continue;
        const SDL_FRect label_background{static_cast<float>(left-2*layout_.scale),
            static_cast<float>(top-layout_.scale),static_cast<float>(width+4*layout_.scale),
            static_cast<float>(14*layout_.scale)};
        if (!SDL_SetRenderDrawColor(renderer_,19,29,43,235) || !SDL_RenderFillRect(renderer_,&label_background) ||
            !SDL_SetRenderDrawColor(renderer_,245,244,224,255) || !draw_text(left,top,label,width)) return false;
        record.marker_visible=true;++original_house_overlay_stats_.markers;
    }
    return true;
}
bool SandboxView::draw_original_house_overlay_legend() {
    if (!original_production_fixture() || original_house_overlay_==OriginalHouseOverlay::Off) return true;
    const int scale=layout_.scale;
    const int width=std::min(500*scale,std::max(0,layout_.map.w-16*scale));
    const auto lines=sandbox_ui::wrap_text({original_house_overlay_legend()},
        static_cast<std::size_t>(std::max(1,(width-12*scale)/(10*scale))));
    const int height=(static_cast<int>(lines.size())*17+8)*scale;
    if (width<=12*scale || height>layout_.map.h-8*scale) return true;
    const int left=layout_.map.x+8*scale,top=layout_.map.y+layout_.map.h-height-4*scale;
    const SDL_FRect area{static_cast<float>(left),static_cast<float>(top),static_cast<float>(width),static_cast<float>(height)};
    if (!SDL_SetRenderDrawColor(renderer_,19,29,43,255) || !SDL_RenderFillRect(renderer_,&area)) return false;
    for (std::size_t row=0;row<lines.size();++row)
        if (!SDL_SetRenderDrawColor(renderer_,236,239,228,255) ||
            !draw_text(left+6*scale,top+(4+static_cast<int>(row)*17)*scale,lines[row],width-12*scale)) return false;
    return true;
}
std::string SandboxView::hud_status_line() const {
    std::string status=road_start_ && !road_preview_.valid ? sandbox_ui::road_plan_status(road_preview_) :
        last_message_.empty() ? "OpenEmperor sandbox | Select a tool, then click the map" :
        last_message_;
    if (simulation::city_profile(rules_) && road_start_ &&
        !road_preview_.valid && road_preview_.reason=="Not enough money") {
        const auto count=world_->map_permissions() ? road_preview_.new_road_count:
            static_cast<std::size_t>(std::count_if(road_preview_.cells.begin(),road_preview_.cells.end(),
                [&](simulation::Cell cell) { return world_->object_at(cell)!=simulation::Object::Road; }));
        status="Need "+std::to_string(count*simulation::Rules::road_cost)+
            " funds; treasury "+std::to_string(world_->treasury());
    }
    if (simulation::city_profile(rules_) && !road_start_ && !bridge_start_ && !ramp_start_ && hovered_ && tool_!=14 && tool_!=15 &&
        tool_!=(simulation::production_profile(rules_) ? 5:4)) {
        const auto result=displayed_placement_preview(*hovered_);
        if (!result.accepted && std::string_view(result.reason)=="Not enough money") {
            const auto cost=world_->construction_cost(command_type(rules_,tool_,original_influence_fixture()));
            status="Need "+std::to_string(cost)+" funds; treasury "+
                std::to_string(world_->treasury());
        }
    }
    if (simulation::maintenance_profile(rules_) && hovered_ && !road_start_ && tool_!=5 && tool_!=6 && tool_!=14 && tool_!=15) {
        const auto type=command_type(rules_,tool_,original_influence_fixture());
        const auto cost=world_->construction_cost(type);
        const auto kind=simulation::placed_object(type);
        if (cost>0 && kind) {
            if (original_production_fixture()) status="$"+std::to_string(cost)+
                " | upkeep "+std::to_string(simulation::original_worker_upkeep_funds)+"/required worker/"+
                std::to_string(world_->original_worker_upkeep_interval())+"t; T: installed | "+status;
            else status="$"+std::to_string(cost)+" | upkeep $"+
                std::to_string(simulation::maintenance_cost(rules_,*kind))+"/400t | "+status;
        }
    }
    if (tool_==13 && simulation::health_profile(rules_)) status="Road connection required. | "+status;
    if (simulation::water_profile(rules_)) {
        if (!original_production_fixture() && world_->taxes_collected_total()>0 && world_->water_covered_households()==0 &&
            std::all_of(world_->buildings().begin(),world_->buildings().end(),[&](const auto& b) {
                return b.kind!=simulation::Object::Household || (b.pottery_stock>0 && b.food_stock>0 &&
                    world_->household_service_active(b.id) && !world_->building_on_fire(b.id) && !world_->household_sick(b.id));
            }))
            status="Your city is supplied. Add water to improve housing. | "+status;
        if (predicted_water_) status=std::string("Water: ")+(*predicted_water_ ? "Yes":"No")+" | "+status;
        if (predicted_well_coverage_) status="Would supply water to "+
            std::to_string(predicted_well_coverage_->households)+" Houses ("+
            std::to_string(predicted_well_coverage_->currently_dry)+" currently without water) | "+status;
    }
    if (predicted_desirability_) status="Predicted desirability at this location: "+
        std::to_string(*predicted_desirability_)+" | "+status;
    if (!recovery_status_.empty() && !budget_warning_ && !pending_demolition_ && !road_start_)
        status+=" | "+recovery_status_;
    if (original_production_fixture()) status+=world_->original_goal_status().reached ?
        " | AUTHORED HOUSING MISSION MET | T: live conditions":
        " | Housing mission pending | T: live conditions";
    if (!original_influence_fixture() && simulation::city_profile(rules_))
        status+=world_->settlement_goal_reached() ?
            (simulation::population_profile(rules_) ?
                " | GOAL REACHED - houses developed and population stable":
             simulation::food_profile(rules_) ?
                " | GOAL REACHED - all houses level 2":" | GOAL REACHED - settlement supplied") :
            " | Goal "+std::to_string(world_->settlement_goal_households_ready())+
                (simulation::food_profile(rules_) ?
                    ((simulation::scalable_profile(rules_)) ? "/8 houses at level 2":
                     "/4 houses at level 2"):"/4 households ready");
    if (!original_influence_fixture() && simulation::population_profile(rules_) && !world_->settlement_goal_reached())
        status+=" | Population "+std::to_string(world_->total_population())+"/"+
            std::to_string((simulation::scalable_profile(rules_)) ?
                simulation::Rules::city_v10_population_goal:simulation::Rules::city_v9_population_goal);
    if (debug_open_ && walker_profile_) {
        status+=" | Walkers ";
        status+=walker_visuals_enabled_ ? "ON ":"OFF ";
        for (std::size_t r=0;r<assets::walker_visual_role_count;++r) {
            if (r) status+=' ';
            status+=assets::walker_role_name(static_cast<assets::WalkerVisualRole>(r));
            status+=walker_profile_->roles[r] ? ":yes":":no";
        }
    }
    return status;
}
bool SandboxView::draw_hud() {
    using A=sandbox_ui::Action;
    const auto fill=[&](sandbox_ui::Rect rect,SDL_Color color)->bool {
        if (rect.w<=0 || rect.h<=0) return true;
        const SDL_FRect area{static_cast<float>(rect.x),static_cast<float>(rect.y),
            static_cast<float>(rect.w),static_cast<float>(rect.h)};
        return SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,color.a) &&
            SDL_RenderFillRect(renderer_,&area);
    };
    if (!fill(layout_.top,{14,22,34,255}) || !fill(layout_.toolbar,{16,24,36,255}) ||
        !fill(layout_.status,{13,21,31,255}) ||
        !fill(layout_.panel,{19,29,43,250})) return false;
    if (!SDL_SetRenderDrawColor(renderer_,230,236,244,255)) return false;
    const std::string profile=debug_open_ ? simulation::rules_profile_name(rules_):profile_title(rules_);
    std::string overview=profile;
    if (simulation::market_profile(rules_))
        overview+=" v"+std::to_string(world_->rule_version());
    if (world_->map_permissions())
        overview+=" | Map policy "+std::to_string(world_->map_permissions()->policy_version());
    overview+=" | Tick "+std::to_string(world_->ticks())+" | "+
        (clock_.paused()?"Paused ":"Running ")+std::to_string(clock_.speed())+"x";
    if (simulation::water_profile(rules_)) {
        const auto houses=std::count_if(world_->buildings().begin(),world_->buildings().end(),
            [](const auto& b) { return b.kind==simulation::Object::Household; });
        overview+=" | Funds "+std::to_string(world_->treasury());
        if (simulation::maintenance_profile(rules_))
            overview+=" | Maint "+std::to_string(world_->current_maintenance_rate())+"/"+
                std::to_string(simulation::Rules::maintenance_interval_ticks)+"t";
        overview+=" | Water "+
            std::to_string(world_->water_covered_households())+"/"+std::to_string(houses)+
            " | Pop "+std::to_string(world_->total_population());
    }
    if (simulation::desirability_profile(rules_)) {
        int good=0,houses=0;
        for (const auto& b:world_->buildings()) if (b.kind==simulation::Object::Household) {
            ++houses; if (world_->household_desirability(b.id)>=10) ++good;
        }
        overview+=" | Desirable homes "+std::to_string(good)+"/"+std::to_string(houses);
    }
    if (simulation::fire_profile(rules_))
        overview+=" | Fire "+std::to_string(world_->protected_buildings())+"/"+
            std::to_string(world_->fire_eligible_buildings())+" protected, "+
            std::to_string(world_->burning_buildings())+" BURNING";
    if (simulation::city_profile(rules_) && !simulation::water_profile(rules_)) {
        overview+=" | Funds "+std::to_string(world_->treasury())+" | Workers ";
        if (simulation::population_profile(rules_))
            overview+="avail "+std::to_string(world_->workforce_supply())+
                " assigned "+std::to_string(world_->workforce_used())+
                " active "+std::to_string(world_->active_workforce_required())+
                " installed "+std::to_string(world_->workforce_required());
        else
            overview+=std::to_string(world_->workforce_used())+"/"+
                std::to_string(world_->workforce_supply());
    }
    if (simulation::population_profile(rules_) && !simulation::water_profile(rules_))
        overview+=" | Pop "+std::to_string(world_->total_population());
    if (simulation::food_profile(rules_)) {
        int food=0; std::size_t houses=0;
        for (const auto& b:world_->buildings()) {
            if (b.kind==simulation::Object::Farm) food+=b.output;
            if (b.kind==simulation::Object::Market || b.kind==simulation::Object::Household)
                food+=b.food_stock;
            if (b.kind==simulation::Object::Household) ++houses;
        }
        for (const auto& c:world_->couriers()) if (c.good==simulation::Good::Food) food+=c.cargo;
        overview+=" | Food stock "+std::to_string(food);
        if (simulation::service_profile(rules_))
            overview+=" | Service "+std::to_string(world_->covered_households())+"/"+
                std::to_string(houses);
        overview+=" | Goal "+std::to_string(world_->settlement_goal_households_ready())+"/"+
            std::to_string((simulation::scalable_profile(rules_)) ?
                           simulation::Rules::city_v10_goal_level2_households:4);
        if (simulation::population_profile(rules_))
            overview+=" Pop "+std::to_string(world_->total_population())+"/"+
                std::to_string((simulation::scalable_profile(rules_)) ?
                    simulation::Rules::city_v10_population_goal:
                    simulation::Rules::city_v9_population_goal);
    }
    if (simulation::production_profile(rules_)) {
        int stored=0; for (const auto& b:world_->buildings())
            if (b.kind==simulation::Object::Warehouse) stored+=b.pottery_stock;
        overview+=" | Clay produced total "+std::to_string(world_->clay_extracted_total())+
            " | Pottery produced total "+std::to_string(world_->pottery_completed_total())+
            " | Warehouse stock "+std::to_string(stored);
    }
    else overview+=" | Goods "+std::to_string(world_->total_produced());
    if (world_->burning_buildings()>0 && !SDL_SetRenderDrawColor(renderer_,255,174,80,255)) return false;
    if (simulation::market_profile(rules_)) {
        overview=profile+" v"+std::to_string(world_->rule_version());
        if (rules_==simulation::RulesProfile::CityV16 && world_->rule_version()==4)
            overview+=" | Policy 2 | Save 20";
        if(hemp_reconfiguration())overview+=" | Policy3 | Save58 | Hemp reconfiguration";
        else if(advanced_food_logistics())overview+=" | Policy3 | Save57 | Advanced Food logistics";
        else if(salt_spices_meals())overview+=" | Policy3 | Save56 | Salt, Spices and grade5 meals";
        else if(complete_agriculture_reconfiguration())overview+=" | Policy3 | Save55 | Complete agriculture reconfiguration";
        else if(quality_aware_food_dispatch())overview+=" | Policy3 | Save54 | Quality-aware Food";
        else if(irrigated_harvest())overview+=" | Policy3 | Save53 | Irrigated harvest";
        else if(agriculture_reconfiguration())overview+=" | Policy3 | Save52 | Safe agriculture reconfiguration";
        else if(food_warehouses())overview+=" | Policy3 | Save51 | Food Warehouses | Physical redistribution";
        else if(food_processing())overview+=" | Policy3 | Save50 | Mill to Food Shop | Graded Dinners";
        else if(irrigation_productivity())overview+=" | Policy3 | Save49 | Irrigation productivity | earned wet work";
        else if(seasonal_agriculture())overview+=" | Policy3 | Save48 | Seasons | real harvest and return";
        else if(physical_food_growers())overview+=" | Policy3 | Save47 | Physical Food Growers | real crop return";
        else if(multi_field_agriculture())overview+=" | Policy3 | Save46 | Multi-field Agriculture | shared Farm labor";
        else if(playable_hunting())overview+=" | Policy3 | Save45 | Playable Hunting | AUTHORED seven Foods";
        else if(playable_fishing())overview+=" | Policy3 | Save44 | Playable Fishing | AUTHORED six Foods";
        else if(playable_agriculture())overview+=" | Policy3 | Save43 | Playable Agriculture | AUTHORED five crops";
        else if(original_irrigation())overview+=" | Policy3 | Save42 | Irrigation | Yield bonus PARTIAL";
        else if(original_plantations())overview+=" | Policy3 | Save41 | Agriculture | AUTHORED Wheat/Millet | Other Food LOCKED";
        else if(original_agriculture())overview+=" | Policy 3 | Save 40 | Agriculture | Production LOCKED";
        else if(original_venue_house_service())overview+=" | Policy3 | Save39 | physical Venue to House Music";
        else if(original_music_venues())overview+=" | Policy3 | Save38 | Music to Theatre; no House effect";
        else if(world_->authored_land_trade_enabled())overview+=" | Policy3 | Save37 | Authored finite Pottery trade";
        else if(world_->source_cell_ramps_supported())overview+=" | Policy 3 | Save 36 | Authored source-cell ramps "+std::to_string(world_->source_cell_ramps().size());
        else if(original_safe_demolition())overview+=" | Policy 3 | Save 35 | Safe demolition";
        else if(original_deadline_food_dispatch())overview+=" | Policy 3 | Save 34 | Deadline-aware Food";
        else if(original_deadline_service_dispatch())overview+=" | Policy 3 | Save 33 | Deadline-aware services";
        else if(original_deadline_fire_dispatch())overview+=" | Policy 3 | Save 32 | Deadline-aware fire dispatch";
        else if(original_inspector_coordination())overview+=" | Policy 3 | Save 31 | Inspector coordination";
        else if(original_cardinal_water())overview+=" | Policy 3 | Save 30 | Cardinal-water DES";
        else if(original_market_logistics())overview+=" | Policy 3 | Save 29 | Authored market logistics";
        else if(original_sustainable_economy())overview+=" | Policy 3 | Save 28 | Authored sustainable economy";
        else if(original_fire_protection())overview+=" | Policy 3 | Save 27 | Authored fire protection";
        else if(original_production_fixture())overview+=" | Policy 3 | Save 26 | Production development "+
            std::to_string(simulation::kOriginalProductionDevelopmentRevision);
        else if(original_goods_fixture())overview+=" | Policy 3 | Save 25 | Goods accounting development";
        else if(original_influence_fixture())overview+=" | Policy 3 | Save 24 | Well72 influence development";
        else if(original_save_fixture_)overview+=" | Policy 3 | Save 23 | Scheduler-only fixture";
        else if(world_->ramps_supported())overview+=" | Policy 3 | Save 22 | Ramps "+std::to_string(world_->ramps().size())+" | Bridges "+std::to_string(world_->bridges().size());
        else if(world_->bridges_supported())overview+=" | Policy 3 | Save 21 | Bridges "+std::to_string(world_->bridges().size());
        if(const auto* start=city_start_guidance())overview="Rule42 / policy3 / save58 | Funds "+std::to_string(start->funds_current)+
            " | Residents "+std::to_string(start->workforce_supply);
        overview+=" | Tick "+
            std::to_string(world_->ticks())+" | "+(clock_.paused() ? "Paused ":"Running ")+
            std::to_string(clock_.speed())+"x";
        if (!draw_text(8*layout_.scale,10*layout_.scale,overview,layout_.top.w-310*layout_.scale)) return false;
        const auto income=income_summary_lines();
        for (std::size_t i=0;i<income.size();++i)
            if (!draw_text(8*layout_.scale,(28+static_cast<int>(i)*(hemp_reconfiguration()?12:18))*layout_.scale,income[i],
                layout_.top.w-(managed_ && i>0 ? 112:16)*layout_.scale)) return false;
    } else if (!draw_text(8*layout_.scale,18*layout_.scale,overview,
        layout_.top.w-200*layout_.scale)) return false;
    if (!SDL_SetRenderDrawColor(renderer_,230,236,244,255)) return false;
    const auto menu=menu_button_rect();
    if (managed_ && !draw_text(menu.x+6*layout_.scale,menu.y+10*layout_.scale,
                               "[ MENU ]",menu.w-8*layout_.scale)) return false;
    const auto status=hud_status_line();
    const auto& generated=background_.plan().regenerated;
    const bool preview_notice=generated && !generated->great_wall_preview_notice.empty();
    if (preview_notice && !draw_text(8*layout_.scale,layout_.status.y+2*layout_.scale,
        generated->great_wall_preview_notice,layout_.status.w-16*layout_.scale)) return false;
    if (!draw_text(8*layout_.scale,layout_.status.y+(preview_notice ? 13:7)*layout_.scale,status,
                   layout_.status.w-16*layout_.scale)) return false;
    const bool scalable=simulation::scalable_profile(rules_);
    const auto label=[&](A action)->std::string {
        const auto count=[&](simulation::Object kind) {
            return std::count_if(world_->buildings().begin(),world_->buildings().end(),
                [&](const simulation::BuildingState& b) { return b.placed && b.kind==kind; });
        };
        if (const auto* industry=industry_action(action)) return std::string(industry->name)+" $"+std::to_string(world_->construction_cost(industry->command));
        switch (action) {
        case A::ToolGroupCity:return sandbox_ui::tool_group_name(sandbox_ui::ToolGroup::City);
        case A::ToolGroupAgriculture:return sandbox_ui::tool_group_name(sandbox_ui::ToolGroup::Agriculture);
        case A::ToolGroupFood:return sandbox_ui::tool_group_name(sandbox_ui::ToolGroup::FoodLogistics);
        case A::ToolGroupMaterials:return sandbox_ui::tool_group_name(sandbox_ui::ToolGroup::Materials);
        case A::ToolPagePrevious:return "< tools";
        case A::ToolPageNext:return "tools >";
        case A::OriginalMill: return std::string(layout_.toolbar.w<1100*layout_.scale ? "Mill53 $":"Shift-M Mill $")+std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalMill));
        case A::OriginalFoodShop: return std::string(layout_.toolbar.w<1100*layout_.scale ? "Shop66 $":"Shift-K Food Shop $")+std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalFoodShop));
        case A::OriginalSaltMine: return std::string(layout_.toolbar.w<1100*layout_.scale ? "Salt Mine $":"Shift-J Salt Mine $")+std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalSaltMine));
        case A::ConfigureSupplementImport: return "Bind gateway";
        case A::ImportSpices: return "Spices2 $12";
        case A::CycleFoodRoute: return "Shift-L route";
        case A::PreviousFoodRoute: return "Previous route";
        case A::CycleMillRecipe: return layout_.toolbar.w<1100*layout_.scale ? "Recipe":salt_spices_meals() ? "Recipe 1..5":"Recipe 1..4";
        case A::OriginalHuntersTent: return "Shift-H Hunters Tent $"+std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalHuntersTent));
        case A::OriginalFishingQuay: return "Shift-F Fishing Quay $"+std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalFishingQuay));
        case A::RotateFishingQuay: return "R Rotate Quay: "+std::to_string(fishing_orientation_);
        case A::IrrigationDitch: return "Shift-D Ditch $"+std::to_string(world_->construction_cost(simulation::CommandType::PlaceIrrigationDitch));
        case A::IrrigationPump: return "Shift-P Pump $"+std::to_string(world_->construction_cost(simulation::CommandType::PlaceIrrigationPump));
        case A::RemoveIrrigationDitch: return "Shift-X Remove Ditch";
        case A::RotateIrrigationPump: return "R Rotate Pump: "+std::to_string(irrigation_orientation_);
        case A::IrrigationOverlay: return irrigation_overlay_ ? "Shift-V Irrigation ON":"Shift-V Irrigation";
        case A::Select: return simulation::production_profile(rules_) ? "5 Select":"4 Select";
        case A::Road: return simulation::city_profile(rules_) ? "1 Road $2":"1 Road";
        case A::Clay: return original_production_fixture() ? "2 Clay $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceClaySource)):scalable ? "2 Clay "+std::to_string(count(simulation::Object::ClaySource))+
            "/4 $120":simulation::city_profile(rules_) ? "2 Clay $120":
            simulation::production_profile(rules_) ? "2 Clay" : "2 Workshop";
        case A::Pottery: return original_production_fixture() ? "3 Pottery $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlacePottery)):scalable ? "3 Pottery "+std::to_string(count(simulation::Object::Pottery))+
            "/4 $180":simulation::city_profile(rules_) ? "3 Pottery $180":"3 Pottery";
        case A::Warehouse: return original_production_fixture() ? "4 Store $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceWarehouse)):scalable ? "4 Store "+std::to_string(count(simulation::Object::Warehouse))+
            "/2 $150":simulation::city_profile(rules_) ? "4 Store $150":
            simulation::production_profile(rules_) ? "4 Store" : "3 Store";
        case A::RemoveRoad: return "6 Remove";
        case A::Household: return original_production_fixture() ? "7 House $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceHousehold)):scalable ? "7 House "+std::to_string(count(simulation::Object::Household))+
            "/20 $80":simulation::city_profile(rules_) ? "7 House $80":"7 House";
        case A::OriginalElitePlot:return "Elite plot $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalElitePlot))+" "+
            std::to_string(world_->original_economy_state()->houses.size())+"/20";
        case A::Farm: return scalable ? "8 Farm "+std::to_string(count(simulation::Object::Farm))+
            "/2 $160":"8 Farm $160";
        case A::ServicePost: return original_production_fixture() ? "9 Acupuncture $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceServicePost)):scalable ? "9 Service "+
            std::to_string(count(simulation::Object::ServicePost))+"/2 $100":"9 Service $100";
        case A::Market: return original_production_fixture() ? "0 Market $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceMarket)):"0 Market $140";
        case A::OriginalHempFarm: return "N Hemp Farm $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalHempFarm));
        case A::OriginalHempField: return "M Hemp Field $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalHempField));
        case A::OriginalFoodFarm: return "O Food Farm $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalFoodFarm))+
            (original_agriculture() ? " "+std::to_string(world_->agriculture_farms().size())+"/"+std::to_string(simulation::original_food_farm_limit(rules_,world_->rule_version())):
             original_sustainable_economy() ? " "+std::to_string(world_->original_production_state()->food.farms.size())+"/3":"");
        case A::OriginalWheatField: return "W Wheat $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalWheatField));
        case A::OriginalMilletField: return "L Millet $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalMilletField));
        case A::OriginalRiceField: return "Shift-R Rice $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalRiceField));
        case A::OriginalCabbageField: return "Shift-C Cabbage $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalCabbageField));
        case A::OriginalSoybeanField: return "Shift-S Soy $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalSoybeanField));
        case A::OriginalDaoistShrine: return "U Daoist "+
            std::to_string(count(simulation::Object::OriginalDaoistShrine215))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalDaoistShrine));
        case A::OriginalBuddhistShrine: return "K Buddhist "+
            std::to_string(count(simulation::Object::OriginalBuddhistShrine217))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalBuddhistShrine));
        case A::OriginalConfucianAcademy: return "V Confucian "+
            std::to_string(count(simulation::Object::OriginalConfucianAcademy219))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalConfucianAcademy));
        case A::OriginalTheatre: return "G Theatre75 "+
            std::to_string(count(simulation::Object::OriginalTheatre75))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalTheatre));
        case A::OriginalMusicSchool: return "E Music "+
            std::to_string(count(simulation::Object::OriginalMusicSchool211))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalMusicSchool));
        case A::OriginalAcrobatSchool: return "C Acrobat "+
            std::to_string(count(simulation::Object::OriginalAcrobatSchool212))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalAcrobatSchool));
        case A::OriginalDramaSchool: return "A Drama "+
            std::to_string(count(simulation::Object::OriginalDramaSchool213))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalDramaSchool));
        case A::OriginalWaterWell: return "Q Water Well "+
            std::to_string(count(simulation::Object::OriginalWaterWell72))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalWaterWell));
        case A::OriginalAncestorShrine: return "Y Ancestor "+
            std::to_string(count(simulation::Object::OriginalAncestorShrine214))+"/2 $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceOriginalAncestorShrine));
        case A::HealthPost: return original_production_fixture() ? "J Herbalist $"+
            std::to_string(world_->construction_cost(simulation::CommandType::PlaceHealthPost)):"J Health Post $120";
        case A::Health: return health_overlay_ ? "K Health ON":"K Health";
        case A::ServiceOverlay: return service_overlay_ ? "V Service ON":"V Service";
        case A::Ramp: return "P Ramp $40";
        case A::Bridge: return "B Bridge $40 + $20/cell";
        case A::Well: return original_influence_fixture() ? "I Influence $60":"I Well $60";
        case A::Water: return water_overlay_ ? "U Water ON":"U Water";
        case A::Desirability: return desirability_overlay_ ? "D Desirability ON":"D Desirability";
        case A::FireWatch: return original_fire_protection() ? "F Watch $80 2W":
            "F Fire Watch $"+std::to_string(simulation::Rules::fire_watch_cost);
        case A::Pause: return clock_.paused()?"Continue":"Pause";
        case A::Step: return "Step";
        case A::Speed1: return "1x";
        case A::Speed2: return "2x";
        case A::Speed4: return "4x";
        case A::Reset: return "Reset";
        case A::Save: return "Save F5";
        case A::Load: return "Load F9";
        case A::TogglePanel: return layout_.panel_open ? "Hide info":"Show info";
        case A::ToggleHelp: return help_open_ ? "Hide help":"Help";
        case A::HelpPrevious: return "Prev";
        case A::HelpNext: return "Next";
        case A::ToggleIncome: return income_open_ ? "Inspect T":"Income T";
        case A::ToggleIndustryPage:return industry_page_ ? "Back to city":"Industry";
        case A::OriginalLoggingShed:
        case A::OriginalBronzeSmelter:
        case A::OriginalBronzewareMaker:
        case A::OriginalLacquerwareMaker:
        case A::OriginalPaperMaker:
        case A::OriginalWeaver:
        case A::OriginalTeaCuringShed:
        case A::OriginalLacquerRefinery:
        case A::OriginalSilkwormShed:
        case A::OriginalTeaBush:
        case A::OriginalLacquerTree:
        case A::OriginalMulberryTree:
            break;
        }
        return "";
    };
    for (const auto& button:layout_.buttons) {
        bool active=false;
        switch (button.action) {
        case A::OriginalSaltMine: active=tool_==53; break;
        case A::ConfigureSupplementImport: active=supplement_binding_mill_.has_value(); break;
        case A::ImportSpices: break;
        case A::CycleFoodRoute: case A::PreviousFoodRoute: break;
        case A::OriginalMill: active=tool_==51; break;
        case A::OriginalFoodShop: active=tool_==52; break;
        case A::CycleMillRecipe: break;
        case A::OriginalHuntersTent: active=tool_==50; break;
        case A::OriginalFishingQuay: active=tool_==49; break;
        case A::RotateFishingQuay: active=tool_==49; break;
        case A::IrrigationDitch: active=tool_==46; break;
        case A::IrrigationPump: active=tool_==47; break;
        case A::RemoveIrrigationDitch: active=tool_==48; break;
        case A::RotateIrrigationPump: active=tool_==47; break;
        case A::IrrigationOverlay: active=irrigation_overlay_; break;
        case A::Select: active=tool_==(simulation::production_profile(rules_) ? 5:4); break;
        case A::Road: active=tool_==1; break;
        case A::Clay: active=tool_==2; break;
        case A::Pottery: active=simulation::production_profile(rules_) && tool_==3; break;
        case A::Warehouse: active=tool_==(simulation::production_profile(rules_) ? 4:3); break;
        case A::RemoveRoad: active=tool_==6; break;
        case A::Household: active=tool_==7; break;
        case A::Farm: active=tool_==8; break;
        case A::ServicePost: active=tool_==9; break;
        case A::Market: active=tool_==0; break;
        case A::OriginalHempFarm: active=tool_==16; break;
        case A::OriginalHempField: active=tool_==17; break;
        case A::OriginalFoodFarm: active=tool_==18; break;
        case A::OriginalWheatField: active=tool_==19; break;
        case A::OriginalMilletField: active=tool_==20; break;
        case A::OriginalRiceField: active=tool_==43; break;
        case A::OriginalCabbageField: active=tool_==44; break;
        case A::OriginalSoybeanField: active=tool_==45; break;
        case A::OriginalAncestorShrine: active=tool_==21; break;
        case A::OriginalWaterWell: active=tool_==22; break;
        case A::OriginalDaoistShrine: active=tool_==23; break;
        case A::OriginalBuddhistShrine: active=tool_==24; break;
        case A::OriginalConfucianAcademy: active=tool_==25; break;
        case A::OriginalTheatre: active=tool_==42; break;
        case A::OriginalMusicSchool: active=tool_==26; break;
        case A::OriginalAcrobatSchool: active=tool_==27; break;
        case A::OriginalDramaSchool: active=tool_==28; break;

        case A::FireWatch: active=tool_==11; break;
        case A::HealthPost: active=tool_==13; break;
        case A::Health: active=health_overlay_; break;
        case A::ServiceOverlay: active=service_overlay_; break;
        case A::Ramp: active=tool_==15; break;
        case A::Bridge: active=tool_==14; break;
        case A::Well: active=tool_==12; break;
        case A::Water: active=water_overlay_; break;
        case A::ToggleIncome: active=income_open_; break;
        case A::Desirability: active=desirability_overlay_; break;
        default: break;
        }
        if (const auto* industry=industry_action(button.action)) active=industry_tool(tool_)==industry;
        if (button.action==A::OriginalElitePlot) active=tool_==41;
        if (button.action==A::ToggleIndustryPage) active=industry_page_;
        if(button.action==A::ToolGroupCity)active=tool_group_==sandbox_ui::ToolGroup::City;
        if(button.action==A::ToolGroupAgriculture)active=tool_group_==sandbox_ui::ToolGroup::Agriculture;
        if(button.action==A::ToolGroupFood)active=tool_group_==sandbox_ui::ToolGroup::FoodLogistics;
        if(button.action==A::ToolGroupMaterials)active=tool_group_==sandbox_ui::ToolGroup::Materials;
        const bool enabled=action_enabled(button.action);
        if (!fill(button.rect,!enabled ? SDL_Color{43,47,55,255}:
            active ? SDL_Color{38,100,125,255}:SDL_Color{38,58,77,255})) return false;
        if (!SDL_SetRenderDrawColor(renderer_,enabled ? 245:135,enabled ? 247:140,
                                    enabled ? 250:145,255)) return false;
        std::string text=label(button.action);
        if(advanced_food_logistics()&&sandbox_ui::tool_group_for_action(button.action)) {
            if(!draw_text(button.rect.x+5*layout_.scale,button.rect.y+4*layout_.scale,
                grouped_action_name(button.action),button.rect.w-10*layout_.scale)||
               !draw_text(button.rect.x+5*layout_.scale,button.rect.y+18*layout_.scale,
                tool_action_detail(button.action),button.rect.w-10*layout_.scale))return false;
            continue;
        }
        if(advanced_food_logistics()&&button.action==A::Select)text="5 Select";
        if (button.action==A::Clay || button.action==A::Pottery ||
            button.action==A::Warehouse || button.action==A::Household ||
            button.action==A::Farm || button.action==A::ServicePost ||
            button.action==A::Market || button.action==A::OriginalHempFarm || button.action==A::OriginalHempField || button.action==A::FireWatch || button.action==A::Well || button.action==A::HealthPost) {
            const auto wanted=button.action==A::Clay ?
                (simulation::production_profile(rules_) ? simulation::Object::ClaySource:
                 simulation::Object::Workshop) :
                button.action==A::Pottery ? simulation::Object::Pottery :
                button.action==A::Warehouse ? simulation::Object::Warehouse:
                button.action==A::Household ? simulation::Object::Household:
                button.action==A::Farm ? simulation::Object::Farm:
                button.action==A::OriginalHempFarm ? simulation::Object::OriginalHempFarm:
                button.action==A::OriginalHempField ? simulation::Object::OriginalHempField:
                button.action==A::ServicePost ? simulation::Object::ServicePost:
                button.action==A::HealthPost ? simulation::Object::HealthPost:
                button.action==A::Well ? (original_influence_fixture() ? simulation::Object::OriginalInfluenceSource:simulation::Object::Well):
                button.action==A::FireWatch ? simulation::Object::FireWatch:
                simulation::Object::Market;
            int count=0;
            for (const auto id:placed_buildings()) if (world_->building(id).kind==wanted ||
                (original_production_fixture() && wanted==simulation::Object::Household &&
                 simulation::original_elite_house_kind(world_->building(id).kind))) ++count;
            const int limit=button.action==A::Well ? 4:(button.action==A::FireWatch || button.action==A::HealthPost || button.action==A::OriginalHempFarm || button.action==A::OriginalHempField) ? 2:button.action==A::Market ? 4:
                scalable ? (button.action==A::Household ? 20:
                    (button.action==A::Clay || button.action==A::Pottery) ? 4:
                    (button.action==A::Warehouse || button.action==A::Farm ||
                     button.action==A::ServicePost) ? 2:1):
                button.action==A::Household ?
                (simulation::industry_profile(rules_) ||
                 rules_==simulation::RulesProfile::SettlementV4 ? 4:1) :
                simulation::industry_profile(rules_) &&
                (button.action==A::Clay || button.action==A::Pottery) ? 2:1;
            if (button.action!=A::HealthPost) text+=" "+std::to_string(count)+"/"+std::to_string(limit);
        }
        if (!draw_text(button.rect.x+5*layout_.scale,button.rect.y+10*layout_.scale,
                       text,button.rect.w-8*layout_.scale)) return false;
    }
    if(advanced_food_logistics()&&layout_.tool_context.h>0) {
        const auto rows=tool_context_lines();
        const auto first=std::min(static_cast<std::size_t>(std::max(0,tool_context_scroll_)),rows.size()>3?rows.size()-3:0);
        const int text_width=placement_family(tool_)?std::max(0,placement_parent_cycle_rect().x-layout_.tool_context.x-8*layout_.scale):layout_.tool_context.w;
        for(std::size_t row=0;row<3&&first+row<rows.size();++row)
            if(!SDL_SetRenderDrawColor(renderer_,225,236,241,255)||
                !draw_text(layout_.tool_context.x,layout_.tool_context.y+static_cast<int>(row)*17*layout_.scale,
                    rows[first+row],std::max(0,text_width)))return false;
        for(const bool clear:{false,true}) {
            const auto rect=clear?placement_parent_clear_rect():placement_parent_cycle_rect();
            if(rect.w<=0||rect.h<=0)continue;
            const SDL_FRect box{float(rect.x),float(rect.y),float(rect.w),float(rect.h)};
            if(!SDL_SetRenderDrawColor(renderer_,43,65,84,255)||!SDL_RenderFillRect(renderer_,&box)||
                !SDL_SetRenderDrawColor(renderer_,225,236,241,255)||
                !draw_text(rect.x+4*layout_.scale,rect.y+5*layout_.scale,clear?(tool_==17?"Clear":"Auto / clear"):"Cycle parent",rect.w-8*layout_.scale))return false;
        }
    }
    if (layout_.panel_open && income_open_) {
        if (!SDL_SetRenderDrawColor(renderer_,240,244,250,255)) return false;
        if (!draw_text(layout_.panel.x+10*layout_.scale,layout_.panel.y+14*layout_.scale,
            "INCOME - T / SELECT RETURNS",layout_.panel.w-20*layout_.scale)) return false;
        const auto details=income_lines();
        const SDL_Rect clip{layout_.panel.x,layout_.panel.y+40*layout_.scale,
            layout_.panel.w,std::max(0,layout_.panel.h-40*layout_.scale)};
        // Draw only complete wrapped rows. draw_text temporarily scales SDL's
        // coordinates, which would also scale an absolute-pixel clip here.
        for (std::size_t i=0;i<details.size();++i) {
            const int y=layout_.panel.y+(46+static_cast<int>(i)*17)*layout_.scale-income_scroll_;
            if (y<clip.y || y+10*layout_.scale>=clip.y+clip.h) continue;
            if (!SDL_SetRenderDrawColor(renderer_,205,225,238,255) ||
                !draw_text(layout_.panel.x+10*layout_.scale,y,details[i],
                    layout_.panel.w-20*layout_.scale)) return false;
        }
    }
    if (original_house_inspector_active()) {
        if (!draw_original_house_panel()) return false;
    } else if (layout_.panel_open && !income_open_) {
        if (!SDL_SetRenderDrawColor(renderer_,240,244,250,255)) return false;
        if (!draw_text(layout_.panel.x+10*layout_.scale,layout_.panel.y+14*layout_.scale,
                       selected_hunting_animal_ ? "WILDLIFE INSPECTOR":
                       food_processing() && selected_walker_ && processing_food_courier(world_->courier(*selected_walker_).role) ? "FOOD COURIER INSPECTOR":
                       irrigation_inspector_selected() ? (selected_building() ? "PUMP INSPECTOR":"DITCH INSPECTOR"):
                       salt_spices_meals() && selected_building() && world_->building(*selected_building()).kind==simulation::Object::OriginalSaltMine37 ? "SALT MINE INSPECTOR":
                       food_processing() && selected_building() && world_->building(*selected_building()).kind==simulation::Object::OriginalMill53 ? "MILL INSPECTOR":
                       food_processing() && selected_building() && world_->building(*selected_building()).kind==simulation::Object::OriginalFoodShop66 ? "FOOD SHOP INSPECTOR":
                       industry_inspector_selected() ? "INDUSTRY INSPECTOR":
                       agriculture_inspector_selected() ? "AGRICULTURE INSPECTOR":
                       original_production_fixture() && selected_building() && world_->building(*selected_building()).kind==simulation::Object::Warehouse ? "WAREHOUSE INSPECTOR":
                       original_production_fixture() && selected_building() && world_->building(*selected_building()).kind==simulation::Object::Market ? "MARKET INSPECTOR":
                       selected_building() && world_->building(*selected_building()).kind==simulation::Object::Well ? "WELL INSPECTOR":
                       fire_watch_selected() ? "FIRE WATCH INSPECTOR":
                       playable_hunting() && selected_building() && world_->building(*selected_building()).kind==simulation::Object::OriginalHuntersTent ? "HUNTERS TENT INSPECTOR":
                       playable_fishing() && selected_building() && world_->building(*selected_building()).kind==simulation::Object::OriginalFishingQuay ? "FISHING QUAY INSPECTOR":
                       status_first_selected() ? "HOUSE INSPECTOR":"BUILDINGS",
                       layout_.panel.w-20*layout_.scale)) return false;
        const auto panel=inspector_layout();
        const auto production_owner=selected_building();
        const bool production_status=advanced_food_logistics()&&!debug_open_&&production_owner&&
            std::any_of(production_inspections_.begin(),production_inspections_.end(),[&](const auto& doc){return doc.id==*production_owner;});
        if (panel.content.h>0 &&
            !draw_text(layout_.panel.x+10*layout_.scale,layout_.panel.y+29*layout_.scale,
                production_status?"Ctrl-O Farm | Ctrl-N Hemp":(panel.scroll_limit || panel.hint_scroll_limit) ? "Wheel: scroll panel areas":"List / details",layout_.panel.w-20*layout_.scale)) return false;
        const auto entries=placed_buildings();
        for (std::size_t i=0;i<entries.size();++i) {
            const auto row=panel.list_row_rect(i);
            if (row.h<=0) continue;
            const auto& b=world_->building(entries[i]);
            const std::string text=std::to_string(static_cast<unsigned>(b.id))+" "+
                object_name(b.kind)+" ("+std::to_string(b.cell.x)+","+
                std::to_string(b.cell.y)+")";
            if (selected_building()==entries[i] && !fill(row,{34,92,113,255})) return false;
            if (!SDL_SetRenderDrawColor(renderer_,235,240,250,255) ||
                !draw_text(layout_.panel.x+10*layout_.scale,row.y+2*layout_.scale,text,
                           layout_.panel.w-20*layout_.scale)) return false;
        }
        const auto details=inspection_lines();
        for (std::size_t i=0;i<details.size();++i) {
            const auto row=panel.detail_row_rect(i);
            if (row.h<=0) continue;
            if (!SDL_SetRenderDrawColor(renderer_,advanced_food_logistics()&&!debug_open_&&(details[i].starts_with("Field #")||details[i].starts_with("[ ")||details[i].starts_with("[Choose"))?100:205,225,238,255) ||
                !draw_text(layout_.panel.x+10*layout_.scale,row.y,details[i],
                           layout_.panel.w-20*layout_.scale)) return false;
        }
        const auto controls_id=selected_building();
        if(land_trade_selected()) {
            constexpr std::array<const char*,4> labels{"G Bind","I Buy","E Sell","Demol."};
            for(int i=0;i<4;++i) {
                const auto r=land_trade_button_rect(i);
                if(r.h>0 && (!fill(r,{38,82,105,255}) || !SDL_SetRenderDrawColor(renderer_,245,247,250,255) ||
                    !draw_text(r.x+4*layout_.scale,r.y+9*layout_.scale,labels[std::size_t(i)],r.w-8*layout_.scale)))return false;
            }
            const auto hints=land_trade_hint_lines();
            for(std::size_t i=0;i<hints.size();++i) {
                const auto r=panel.hint_row_rect(i);
                if(r.h>0 && (!SDL_SetRenderDrawColor(renderer_,205,225,238,255) ||
                    !draw_text(r.x,r.y,hints[i],r.w)))return false;
            }
        } else if (!draw_demolition_controls()) return false;
        if (controls_id) {
            const auto& selected=world_->building(*controls_id);
            const auto toggle=panel.operation_toggle;
            if (toggle.h>0 && (!fill(toggle,{38,82,105,255}) ||
                !SDL_SetRenderDrawColor(renderer_,245,247,250,255) ||
                !draw_text(toggle.x+6*layout_.scale,toggle.y+9*layout_.scale,
                    advanced_food_logistics() ? (selected.operating_enabled ? "Pause work":"Resume work"):
                    agriculture_reconfiguration() ? (selected.operating_enabled ? "Pause":"Resume"):
                        selected.operating_enabled ? "Pause operation":"Resume operation",
                    toggle.w-12*layout_.scale))) return false;
            constexpr std::array<const char*,3> labels{"High","Normal","Low"};
            for (int i=0;i<3;++i) {
                const auto priority=static_cast<simulation::WorkforcePriority>(i);
                const auto rect=panel.operation_priorities[static_cast<std::size_t>(i)];
                if (rect.h<=0) continue;
                if (!fill(rect,selected.workforce_priority==priority ?
                    SDL_Color{38,100,125,255}:SDL_Color{38,58,77,255}) ||
                    !SDL_SetRenderDrawColor(renderer_,245,247,250,255) ||
                    !draw_text(rect.x+5*layout_.scale,rect.y+9*layout_.scale,
                               labels[static_cast<std::size_t>(i)],rect.w-10*layout_.scale)) return false;
            }
        }
        // Prepared row bounds provide clipping without a scaled SDL clip leaking
        // through draw_text's temporary render scale. The thumb marks both ranges.
        const auto scrollbar=[&](sandbox_ui::Rect viewport,int position,int limit) {
            if (limit<=0 || viewport.h<=0) return true;
            const int width=3*layout_.scale;
            const int thumb=std::min(viewport.h,std::max(12*layout_.scale,
                static_cast<int>(double(viewport.h)*viewport.h/(viewport.h+double(limit)))));
            const int y=viewport.y+static_cast<int>(double(position)*(viewport.h-thumb)/limit);
            return fill({layout_.panel.x+layout_.panel.w-6*layout_.scale,viewport.y,width,viewport.h},{38,58,77,255}) &&
                fill({layout_.panel.x+layout_.panel.w-6*layout_.scale,y,width,thumb},{140,181,200,255});
        };
        if (!scrollbar(panel.content,panel.scroll,panel.scroll_limit) ||
            !scrollbar(panel.hints,panel.hint_scroll,panel.hint_scroll_limit)) return false;
    }
    if (debug_open_) {
        if (!SDL_SetRenderDrawColor(renderer_,255,230,150,255)) return false;
        const bool balance_valid=simulation::production_profile(rules_) ?
            world_->production_balance_valid():world_->goods_balance_valid();
        std::string debug="Road revision "+std::to_string(world_->road_revision())+
            " | Commands "+std::to_string(world_->command_sequence())+
            " | Balance "+(balance_valid?"OK":"ERROR");
        if (original_influence_fixture())
            debug+=" | Influence cache builds "+std::to_string(world_->original_influence_cache_build_count());
        else if (simulation::city_profile(rules_))
            debug+=" | Taxes "+std::to_string(world_->taxes_collected_total())+
                " | Spent "+std::to_string(world_->construction_spent_total())+
                " | Worker need "+std::to_string(world_->workforce_required())+
                " | Goal "+std::to_string(world_->settlement_goal_households_ready())+"/"+
                std::to_string((simulation::scalable_profile(rules_)) ? 8:4);
        if (simulation::food_profile(rules_))
            debug+=" | Food produced "+std::to_string(world_->food_produced_total())+
                " | Food balance "+(world_->food_balance_valid()?"OK":"ERROR");
        if (simulation::service_profile(rules_))
            debug+=" | Service "+std::to_string(world_->covered_households())+"/"+
                std::to_string(std::count_if(world_->buildings().begin(),world_->buildings().end(),
                    [](const simulation::BuildingState& b) {
                        return b.placed && b.kind==simulation::Object::Household;
                    }))+
                " | Service state "+(world_->service_state_valid()?"OK":"ERROR");
        if (!draw_text(8*layout_.scale,layout_.map.y+8*layout_.scale,debug,
                       layout_.map.w-16*layout_.scale)) return false;
        int debug_row=22;
        const auto fire=fire_display_stats();
        const std::string fire_line=fire.animated ?
            "Fire visual: Original animated clip | "+fire.clip_id+" | frames "+
                std::to_string(fire.frames)+" | shared textures "+std::to_string(fire.texture_uploads)+
                " | RGBA "+std::to_string(fire.logical_bytes)+" B | draws "+std::to_string(fire.draws):
            "Fire visual: Fallback - "+fire.fallback_reason;
        if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,fire_line,
                       layout_.map.w-16*layout_.scale)) return false;
        debug_row+=14;
        if (simulation::fire_profile(rules_)) {
            const auto inspector=fire_inspector_display_stats();
            const auto line=inspector.active ? "FireInspector: Curated original walk clip":
                "FireInspector: Marker - "+inspector.fallback_reason;
            if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,line,
                           layout_.map.w-16*layout_.scale)) return false;
            debug_row+=14;
            if (inspector.configured) {
                if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,
                    inspector.clip_id+" | "+std::to_string(inspector.frames)+" frames | +"+
                    std::to_string(inspector.additional_assets)+" textures / "+
                    std::to_string(inspector.additional_bytes)+" B | draws "+std::to_string(inspector.draws),
                    layout_.map.w-16*layout_.scale)) return false;
                debug_row+=14;
            }
        }
        if (simulation::food_profile(rules_)) {
            const auto market=market_walker_display_stats();
            const bool any_family=!market.clip_ids[0].empty() || !market.clip_ids[1].empty();
            const auto line=any_family ? (walker_visuals_enabled_ ?
                "Food/Market: Selected curated family clips":"Food/Market: F2 marker comparison"):
                "Food/Market: Marker - "+market.fallback_reason;
            if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,line,
                           layout_.map.w-16*layout_.scale)) return false;
            debug_row+=14;
            if (any_family) {
                const auto family=[&](std::size_t index) {
                    return market.clip_ids[index].empty() ? std::string("Marker (unconfigured)"):
                        market.clip_ids[index];
                };
                if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,
                    "Supplier: "+family(0)+" / Distributor: "+family(1)+" | "+
                    std::to_string(market.frames)+" aliases | +"+
                    std::to_string(market.additional_assets)+" textures / "+
                    std::to_string(market.additional_bytes)+" B | draws "+std::to_string(market.draws),
                    layout_.map.w-16*layout_.scale)) return false;
                debug_row+=14;
            }
            std::size_t logical=0,live_submitted=0,supplier=0,distributor=0,foreign_markers=0;
            std::array<bool,static_cast<std::size_t>(simulation::CourierRole::OriginalVenueMusic)+1> logical_roles{};
            for (const auto& courier:world_->couriers()) {
                const auto role=walker_visual_role(courier.role);
                const auto hit=std::find_if(visual_hits_.begin(),visual_hits_.end(),
                    [&](const VisualHit& value){return value.walker==courier.id;});
                const bool submitted=walker_live_visible(courier) && hit!=visual_hits_.end() &&
                    !help_open_ && !budget_warning_ && !pending_demolition_ && !walker_diagnostic_open_;
                if (food_market_visual(role)) {
                    ++logical;
                    logical_roles[static_cast<std::size_t>(courier.role)]=true;
                    if (submitted) {
                        ++live_submitted;
                        if (hit->image) {
                            if (role==assets::WalkerVisualRole::Supplier) ++supplier;
                            else ++distributor;
                        }
                    }
                } else if (submitted && !hit->image &&
                    (courier.role==simulation::CourierRole::Service ||
                     courier.role==simulation::CourierRole::HealthWorker)) ++foreign_markers;
            }
            if (logical>0) {
                if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,
                    "Food/Market roles "+std::to_string(std::count(logical_roles.begin(),logical_roles.end(),true))+
                    " | instances "+std::to_string(logical)+" | submitted "+std::to_string(live_submitted)+
                    " | families "+std::to_string(int(!market.clip_ids[0].empty())+int(!market.clip_ids[1].empty()))+
                    " | S/D figures "+std::to_string(supplier)+"/"+
                    std::to_string(distributor)+" | Service/Health markers "+
                    std::to_string(foreign_markers),layout_.map.w-16*layout_.scale)) return false;
                debug_row+=14;
            }
        }
        if (simulation::population_profile(rules_)) {
            std::string staffing="Staffing order:";
            for (const auto& b:world_->buildings()) {
                if (!b.placed || world_->workforce_required(b.id)==0) continue;
                staffing+=" "+std::to_string(static_cast<std::uint32_t>(b.id))+" "+object_name(b.kind)+
                    (world_->building_staffed(b.id)?" yes":" no");
            }
            if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,staffing,
                           layout_.map.w-16*layout_.scale)) return false;
            debug_row+=14;
        }
        if (simulation::market_profile(rules_)) {
            const auto stock=world_->resource_inventory();
            const std::string clay="Current Clay: source "+std::to_string(stock.clay_source_output)+
                " courier "+std::to_string(stock.clay_courier_cargo)+" input "+
                std::to_string(stock.pottery_clay_input)+" recipe "+
                std::to_string(stock.recipe_clay)+" | Produced total "+
                std::to_string(world_->clay_extracted_total());
            if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,clay,
                           layout_.map.w-16*layout_.scale)) return false;
            debug_row+=14;
            const std::string pottery="Current Pottery: producer "+
                std::to_string(stock.pottery_producer_output)+" warehouse "+
                std::to_string(stock.pottery_warehouse_stock)+" market "+
                std::to_string(stock.pottery_market_stock)+" houses "+
                std::to_string(stock.pottery_household_stock)+" courier "+
                std::to_string(stock.pottery_courier_cargo)+" reservations "+
                std::to_string(stock.pottery_reservations);
            if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,pottery,
                           layout_.map.w-16*layout_.scale)) return false;
            debug_row+=14;
            const std::string food="Current Food: farm "+std::to_string(stock.food_farm_output)+
                " market "+std::to_string(stock.food_market_stock)+" houses "+
                std::to_string(stock.food_household_stock)+" courier "+
                std::to_string(stock.food_courier_cargo)+" reservations "+
                std::to_string(stock.food_reservations)+" | Produced total "+
                std::to_string(world_->food_produced_total());
            if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,food,
                           layout_.map.w-16*layout_.scale)) return false;
            debug_row+=14;
        }
        if (simulation::maintenance_profile(rules_)) {
            std::size_t due=0;
            for (const auto& b:world_->buildings()) {
                const auto next=world_->maintenance_due_in(b.id);
                if (next && *next>0 && *next<=100) ++due;
            }
            const auto interval=original_production_fixture() ? world_->original_worker_upkeep_interval():400U;
            const auto line="Maintenance spent "+std::to_string(world_->maintenance_spent_total())+
                " | Installed "+std::to_string(world_->current_maintenance_rate())+"/"+
                std::to_string(interval)+"t | Due next 100t "+std::to_string(due);
            if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,line,layout_.map.w-16*layout_.scale)) return false;
            debug_row+=14;
        }
        const auto roads=road_display_stats();
        const std::string road_line=std::string("Road visuals ")+
            (road_visuals_active()?"ON":"OFF")+" | masks "+
            std::to_string(road_profile_ ? road_profile_->configured_count():0)+
            "/16 | assets "+std::to_string(roads.unique_assets)+
            " | fallbacks "+std::to_string(roads.fallback_draws);
        if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,road_line,
                       layout_.map.w-16*layout_.scale)) return false;
        debug_row+=14;
        const std::string depth_line=std::string("Depth painter: ")+
            (painter_stats_.road_ground_pass ? "ground+spatial":unified_depth_ ? "snapshot":"legacy")+
            " | roads "+std::to_string(painter_stats_.road_ground_items)+" | stored "+
            std::to_string(painter_stats_.stored_items_visited)+
            (painter_stats_.road_ground_pass ? " | spatial ":" | shared ")+
            std::to_string(painter_stats_.sandbox_items);
        if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,depth_line,
                       layout_.map.w-16*layout_.scale)) return false;
        debug_row+=14;
        const auto debug_source=[](VisualProfileSource source) {
            return source==VisualProfileSource::Builtin ? "auto":
                visual_profile_source_name(source);
        };
        const std::string visual_line="Compatibility: "+compatibility_id_+
            " | Walker: "+debug_source(walker_source_)+
            " | Buildings: "+debug_source(building_source_)+
            " | Roads: "+debug_source(road_source_);
        if (!draw_text(8*layout_.scale,layout_.map.y+debug_row*layout_.scale,visual_line,
                       layout_.map.w-16*layout_.scale)) return false;
        debug_row+=14;

    }
    return draw_original_house_overlay_legend();
}
std::string SandboxView::walker_clip_status(const simulation::CourierState& courier) const {
    const auto role=walker_visual_role(courier.role);
    const auto* visual=role && walker_profile_ ? walker_profile_->find(*role):nullptr;
    if (!walker_live_visible(courier)) return "Hidden live instance: "+
        std::string(simulation::courier_phase_name(courier.phase));
    std::string reason;
    if (!role) reason=std::string(courier_role_label(courier.role))+
        " has no qualified visual family";
    else if (!walker_visuals_enabled_) reason="F2 marker comparison";
    else if (!visual) {
        if (walker_source_==VisualProfileSource::Custom)
            reason="Custom profile has no configured "+std::string(assets::walker_role_name(*role));
        else if (food_market_visual(role)) reason=market_walker_fallback_reason_;
        else if (role==assets::WalkerVisualRole::FireInspector) reason=fire_inspector_fallback_reason_;
        else if (role==assets::WalkerVisualRole::Service) reason=service_walker_fallback_reason_;
        else if (role==assets::WalkerVisualRole::HealthWorker) reason=health_walker_fallback_reason_;
        else if (assets::walker_role_index(*role)>=assets::walker_schema6_role_count)
            reason=walker_animation_fallback_reason_;
        else reason="Core profile has no configured "+std::string(assets::walker_role_name(*role));
    } else if (!walker_sprites_) reason="Walker asset preparation unavailable";
    else {
        const auto pose=resolved_walker_pose(*world_,courier,*visual);
        if (pose.fallback==WalkerFallback::InvalidEdge) reason="Invalid current path edge";
        else if (pose.fallback==WalkerFallback::UnmappedDirection) reason="Unmapped path direction";
    }
    if (!visual && reason.empty()) reason="No configured visual family";
    if (!reason.empty()) return agriculture_reconfiguration() && agriculture_actor_state_.find_courier(courier.id) ?
        "AUTHORED actor art; actual work/edge/cargo: "+reason:"Marker fallback: "+reason;
    const auto pose=resolved_walker_pose(*world_,courier,*visual);
    const auto* frame=pose.frame ? &visual->frames[*pose.frame]:nullptr;
    const bool profession_bound=walker_animation_active_ && world_->original_production_enabled() &&
        (assets::walker_role_index(*role)>=assets::walker_schema6_role_count ||
         *role==assets::WalkerVisualRole::Service || *role==assets::WalkerVisualRole::HealthWorker);
    const bool flip=frame && assets::walker_frame_transform(*frame,
        walker_profile_->unique_images[frame->image_index].width,pose.clip_flip_x).flip_x;
    return std::string(profession_bound ? "Source-bound clip; authored feet/timing: ":"Curated clip: ")+
        (visual->clip_id.empty() ? std::string(assets::walker_role_name(*role)):visual->clip_id)+
        (frame ? " | #"+std::to_string(frame->id.image_index)+(flip ? " flip_x":" native"):"");
}
std::vector<SandboxView::WalkerDiagnostic> SandboxView::walker_diagnostics() const {
    std::vector<WalkerDiagnostic> rows;
    if (!world_ || !simulation::production_profile(rules_)) return rows;
    rows.reserve(world_->couriers().size());
    for (const auto& courier:world_->couriers()) {
        WalkerDiagnostic row;
        row.id=courier.id;row.role=courier.role;row.owner=courier.owner;row.target=courier.target;
        row.phase=courier.phase;row.good=courier.good;row.cargo=displayed_courier_cargo(*world_,courier);
        row.route_pending=courier.route_pending;row.marker_comparison=!walker_visuals_enabled_;
        row.live_visible=walker_live_visible(courier);row.direction=current_storage_direction(courier);
        if (courier.path.size()>1 && courier.path_vertex<courier.path.size()-1) {
            row.edge_from=courier.path[courier.path_vertex];row.edge_to=courier.path[courier.path_vertex+1];
        }
        const auto role=walker_visual_role(courier.role);
        row.family=role ? assets::walker_role_name(*role):"unassigned";
        const bool configured=role && walker_profile_ && walker_profile_->find(*role);
        const auto source=walker_source_==VisualProfileSource::Custom ? walker_source_:
            food_market_visual(role) && (market_walker_extension_ || !configured) ? market_walker_source_:
            role==assets::WalkerVisualRole::FireInspector && (fire_inspector_extension_ || !configured) ?
                fire_inspector_source_:
            role==assets::WalkerVisualRole::Service && (service_walker_extension_ || !configured) ?
                service_walker_source_:
                role==assets::WalkerVisualRole::HealthWorker && (health_walker_extension_ || !configured) ?
                    health_walker_source_:walker_source_;
        row.profile_source=role ? visual_profile_source_name(source):"unassigned";
        row.status=walker_clip_status(courier);
        const auto* visual=role && walker_profile_ ? walker_profile_->find(*role):nullptr;
        if (visual) {
            row.clip_id=visual->clip_id;
            const auto pose=resolved_walker_pose(*world_,courier,*visual);
            if (pose.frame) row.native_asset=visual->frames[*pose.frame].id;
        }
        if (const auto position=world_->courier_position(courier.id))
            row.screen_ground=camera_.world_to_screen(world_for(*position));
        if (row.live_visible && visual_frame_valid_) {
            const auto hit=std::find_if(visual_hits_.begin(),visual_hits_.end(),
                [&](const VisualHit& value){return value.walker==courier.id;});
            if (hit!=visual_hits_.end()) {
                row.submitted=true;row.sprite_drawn=hit->image.has_value();row.flip_x=hit->flip_x;
                row.image_origin=visual_hit_camera_.world_to_screen(hit->origin);
                row.image_width=hit->width*visual_hit_camera_.zoom;
                row.image_height=hit->height*visual_hit_camera_.zoom;
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}
bool SandboxView::draw_walker_diagnostic() {
    if (!walker_diagnostic_open_ || !walker_profile_ || !walker_sprites_) return true;
    const float scale=static_cast<float>(layout_.scale);
    const SDL_FRect panel{static_cast<float>(layout_.map.x)+8*scale,
        static_cast<float>(layout_.map.y)+8*scale,
        std::min(470*scale,static_cast<float>(layout_.map.w)-16*scale),320*scale};
    if (!SDL_SetRenderDrawColor(renderer_,walker_diagnostic_light_ ? 232:22,
        walker_diagnostic_light_ ? 232:26,walker_diagnostic_light_ ? 220:34,255) ||
        !SDL_RenderFillRect(renderer_,&panel)) return false;
    if (!SDL_SetRenderDrawColor(renderer_,walker_diagnostic_light_ ? 15:245,
        walker_diagnostic_light_ ? 20:245,walker_diagnostic_light_ ? 30:245,255)) return false;
    constexpr const char* directions[]={"pos_x  right/down","neg_x  left/up",
        "pos_y  left/down","neg_y  right/up"};
    const auto label=[&](int row,const std::string& value)->bool {
        return draw_text(panel.x+8*scale,panel.y+static_cast<float>(12+row*18)*scale,value,
                         static_cast<int>(std::min(255*scale,panel.w-16*scale)));
    };
    const auto role=static_cast<assets::WalkerVisualRole>(walker_diagnostic_role_);
    const auto* visual=walker_profile_->find(role);
    if (!label(0,std::string("WALKER ")+assets::walker_role_name(role)+" | F3 close") ||
        !label(1,std::string(directions[walker_diagnostic_direction_])+
            (walker_diagnostic_zoom4_ ? "  4x":"  1x")) ||
        !label(2,"V role Q dir C/E X zoom B bg")) return false;
    if (!visual) return label(3,"UNCONFIGURED - no original series");
    const auto& clip=visual->clips[walker_diagnostic_direction_];
    if (clip.empty()) return label(3,"UNMAPPED - no image selected");
    const auto step=walker_diagnostic_step_%clip.size();
    const auto& frame=visual->frames[clip[step]];
    const auto& image=walker_profile_->unique_images[frame.image_index];
    const bool clip_flip=visual->clip_flip_x[walker_diagnostic_direction_];
    const auto transform=assets::walker_frame_transform(frame,image.width,clip_flip);
    const auto compact=[](double value) {
        auto text=std::to_string(value);
        while (!text.empty() && text.back()=='0') text.pop_back();
        if (!text.empty() && text.back()=='.') text.pop_back();
        return text;
    };
    if (!label(3,"Physical #"+std::to_string(frame.id.image_index)+"  step "+
        std::to_string(step+1)+"/"+std::to_string(clip.size())) ||
        !label(4,"Size "+std::to_string(image.width)+"x"+std::to_string(image.height)+
            "  foot "+compact(transform.foot_x)+","+compact(transform.foot_y)) ||
        !label(5,frame.id.archive_relative_path.generic_string()) ||
        !label(6,"tick/frame "+std::to_string(visual->ticks_per_frame)+" | "+visual->evidence) ||
        !label(7,"Clip: "+visual->clip_id+(transform.flip_x ? " | flip_x":" | native")))
        return false;
    const double zoom=(walker_diagnostic_zoom4_ ? 4.0:1.0)*layout_.scale;
    const scene::Point ground{panel.x+panel.w-105*scale,panel.y+300*scale};
    const SDL_FRect bounds{static_cast<float>(ground.x-transform.foot_x*zoom),
        static_cast<float>(ground.y-transform.foot_y*zoom),
        static_cast<float>(image.width*zoom),static_cast<float>(image.height*zoom)};
    if (!walker_sprites_->draw(clip[step],ground,zoom,*visual,*walker_profile_,
            {panel.x,panel.y},{panel.x+panel.w,panel.y+panel.h},clip_flip) ||
        !SDL_SetRenderDrawColor(renderer_,20,210,245,255) ||
        !SDL_RenderRect(renderer_,&bounds)) return false;
    const float gx=static_cast<float>(ground.x),gy=static_cast<float>(ground.y);
    return SDL_SetRenderDrawColor(renderer_,245,225,40,255) &&
        SDL_RenderLine(renderer_,gx-5*scale,gy,gx+5*scale,gy) &&
        SDL_RenderLine(renderer_,gx,gy-5*scale,gx,gy+5*scale);
}
void SandboxView::prepare_agriculture_help(bool reset_page) {
    const auto old_page=reset_page ? 0U:agriculture_help_.page_index();
    agriculture_help_=sandbox_ui::prepare_agriculture_help(layout_.map,layout_.scale,quality_aware_food_dispatch(),complete_agriculture_reconfiguration(),salt_spices_meals(),advanced_food_logistics(),hemp_reconfiguration());
    if (!agriculture_help_.pages().empty())
        (void)agriculture_help_.select_page(std::min(old_page,agriculture_help_.pages().size()-1));
    ++agriculture_help_prepare_count_;
}
std::optional<sandbox_ui::Action> SandboxView::help_action_at(scene::Point point) const {
    using A=sandbox_ui::Action;
    if (agriculture_reconfiguration()) {
        if (const auto action=agriculture_help_.button_at(point.x,point.y)) {
            if (*action==sandbox_ui::AgricultureHelpAction::Previous) return A::HelpPrevious;
            if (*action==sandbox_ui::AgricultureHelpAction::Next) return A::HelpNext;
            return A::ToggleHelp;
        }
    }
    return layout_.button_at(point.x,point.y)==A::ToggleHelp ? std::optional{A::ToggleHelp}:std::nullopt;
}
bool SandboxView::draw_help_overlay() {
    if (!help_open_) return true;
    if (agriculture_reconfiguration()) {
        const auto* page=agriculture_help_.page();
        if (!page) return true;
        const auto box=agriculture_help_.panel();
        const SDL_FRect panel{static_cast<float>(box.x),static_cast<float>(box.y),
            static_cast<float>(box.w),static_cast<float>(box.h)};
        if (!SDL_SetRenderDrawColor(renderer_,12,19,30,248) || !SDL_RenderFillRect(renderer_,&panel) ||
            !SDL_SetRenderDrawColor(renderer_,235,241,248,255)) return false;
        const auto row=[&](const sandbox_ui::AgricultureHelpRow& value) {
            return draw_text(value.rect.x,value.rect.y,value.text,value.rect.w);
        };
        if (!row(page->heading) || !row(page->footer)) return false;
        for (const auto& value:page->rows) if (!row(value)) return false;
        const auto button=[&](sandbox_ui::Rect rect,const char* label,bool enabled) {
            const SDL_FRect bounds{static_cast<float>(rect.x),static_cast<float>(rect.y),
                static_cast<float>(rect.w),static_cast<float>(rect.h)};
            return SDL_SetRenderDrawColor(renderer_,enabled ? 76:40,enabled ? 103:50,enabled ? 139:65,255) &&
                SDL_RenderFillRect(renderer_,&bounds) && SDL_SetRenderDrawColor(renderer_,235,241,248,255) &&
                draw_text(rect.x+6*layout_.scale,rect.y+6*layout_.scale,label,rect.w-12*layout_.scale);
        };
        return button(agriculture_help_.previous_button(),"Prev",agriculture_help_.page_index()>0) &&
            button(agriculture_help_.next_button(),"Next",agriculture_help_.page_index()+1<agriculture_help_.pages().size()) &&
            button(agriculture_help_.close_button(),"Close",true);
    }
    const int margin=12*layout_.scale;
    const int x=layout_.map.x+margin;
    const int y=layout_.map.y+margin;
    const int width=std::max(0,layout_.map.w-2*margin);
    const int height=std::max(0,std::min(layout_.map.h-2*margin,(simulation::maintenance_profile(rules_) ? 350:
        simulation::service_profile(rules_) ? 280:250)*layout_.scale));
    if (width<=0 || height<=0) return true;
    const SDL_FRect panel{static_cast<float>(x),static_cast<float>(y),
        static_cast<float>(width),static_cast<float>(height)};
    if (!SDL_SetRenderDrawColor(renderer_,12,19,30,248) || !SDL_RenderFillRect(renderer_,&panel) ||
        !SDL_SetRenderDrawColor(renderer_,235,241,248,255)) return false;
    const int pad=12*layout_.scale;
    const int line=16*layout_.scale;
    if (original_production_fixture()) {
        const std::array<const char*,17> help{
            agriculture_reconfiguration() ? "AGRICULTURE RECONFIGURATION - H closes":
            food_warehouses() ? "FOOD WAREHOUSES - H closes":
            food_processing() ? "FOOD PROCESSING - H closes":
            irrigation_productivity() ? "IRRIGATION PRODUCTIVITY - H closes":
            seasonal_agriculture() ? "SEASONAL AGRICULTURE - H closes":
            physical_food_growers() ? "PHYSICAL FOOD GROWERS - H closes":
                multi_field_agriculture() ? "MULTI-FIELD AGRICULTURE - H closes":
                playable_hunting() ? "PLAYABLE HUNTING - H closes":
                playable_fishing() ? "PLAYABLE FISHING - H closes":
                playable_agriculture() ? "PLAYABLE AGRICULTURE - H closes":"ORIGINAL ECONOMY - H closes", "Q Water Well | Y Ancestor Shrine",
            "U Daoist | K Buddhist | V Confucian",
            original_music_venues() ? "E Music -> G Theatre75 (4x4)":"E Music | C Acrobat | A Drama",
            "O Food Farm | W Wheat | L Millet", original_agriculture() ?
                "Shift-R Rice | Shift-C Cabbage | Shift-S Soy":"N Hemp Farm | M Hemp Field",
            original_irrigation() ? "Shift-D Ditch | Shift-P Pump":"J Herbalist | 9 Acupuncture",
            playable_hunting() ? "Shift-H Hunters Tent | Shift-F Quay":
                playable_fishing() ? "Shift-F Fishing Quay | R rotate":
                original_irrigation() ? "R rotate | Shift-X remove Ditch | Shift-V water":"0 Market | 5 Select | 1 Road",
            salt_spices_meals() ? "Shift-J Mine | Shift-B gateway | Shift-I Spices":
            food_processing() ? "Shift-M Mill | Shift-K Food Shop | Shift-G recipe":"F5 Save | F9 Load | Space Pause", original_agriculture() ?
                physical_food_growers() ? "Grower: real tending, cargo and Farm return":
                multi_field_agriculture() ? "Farm: one work/tick shared by up to eight fields":
                playable_agriculture() ? "AUTHORED80 ticks: all five Food crops active":
                original_plantations() ? "AUTHORED Wheat/Millet; Rice/Cabbage/Soy locked":
                "Production LOCKED: Original timing unverified":"Panel wheel scrolls; sources need workers",
            original_fire_protection() ? "F Watch: $80; 2 workers (2W)":"Actual arrivals supply Houses",
            original_fire_protection() ? "Inspector arrival:2400 ticks protection":"Water is evaluated on phase28",
            "PageUp/Down: sections | F10: overlays", "Plain needs Water/Food/Ancestor",
            complete_agriculture_reconfiguration() ? "Select owner -> Drain -> settled -> confirm Demolish":
            agriculture_reconfiguration() ? "Select leaf -> Drain -> settled -> confirm Demolish":
            food_warehouses() ? "4 Warehouse: Food32 + separate Goods/materials":
            food_processing() ? "Ingredients -> staffed Mill -> Shop -> House meals":
            playable_hunting() ? "Meat: actual animals, hunt, return and deliveries":
                playable_fishing() ? "Fish: finite grounds; AUTHORED regeneration":
                original_venue_house_service() ? "Theatre visits: current Music -> House96":
            original_music_venues() ? "Music arrival: Venue32; no House effect":"Schools: experimental direct visits", world_->original_worker_upkeep_interval()==816 ?
                "T:816t tax;2/worker/816t upkeep":"T:816t tax;2/worker/400t upkeep",
            agriculture_reconfiguration() ? "AUTHORED actors/Mill/Shop; saved work/water bars":
            food_processing() ? "Mill/Shop labelled bodies: AUTHORED fallback":
            playable_hunting() ? "Hunter/animal markers: AUTHORED fallback":
                playable_fishing() ? "Boat marker: authored fallback; click for Quay":
                building_profile_ && building_profile_->original_house_prepared ?
                "House art: State; other art pending":"Original graphics follow separately"};
        for (std::size_t row=0;row<help.size();++row)
            if (!draw_text(x+pad,y+pad+static_cast<int>(row)*line,help[row],width-2*pad)) return false;
        return true;
    }
    if (simulation::maintenance_profile(rules_) && width<650*layout_.scale) {
        constexpr std::array<const char*,20> compact{
            "HELP - H / ? closes", "1-0 Build | F Watch | I Well | J Health",
            "Arrows Move | Wheel Zoom | 5 Select", "Space Pause | . Step | + / - Speed",
            "F5 Save | F9 Load | Esc Menu", "D Score | U Water | K Health | V Service",
            "V: C covered | ! risk | X missing", "Houses pay tax after full supply",
            "Food, Pottery and Service enable tax", "Residents provide workers",
            "Select a business: Pause / Resume", "High / Normal / Low controls staffing",
            "! expires by demand unless revisited", "BUILDING MAINTENANCE",
            "Upkeep starts 400 ticks after building", "Then every 400 ticks per building",
            "Maint HUD = installed rates", "Funds may go negative; taxes repay debt",
            "Paused buildings still pay upkeep", "Demolition stops future upkeep"};
        for (std::size_t row=0;row<compact.size();++row)
            if (!draw_text(x+pad,y+pad+static_cast<int>(row)*line,compact[row],width-2*pad)) return false;
        return true;
    }
    const int column=std::max(160*layout_.scale,(width-3*pad)/2);
    const auto text=[&](int col,int row,const std::string& value)->bool {
        return draw_text(x+pad+col*column,y+pad+row*line,value,column-pad);
    };
    if (simulation::maintenance_profile(rules_)) {
        if (!text(0,16,"BUILDING MAINTENANCE") ||
            !text(0,17,"Upkeep starts 400t after building") ||
            !text(0,18,"Each building has its own cycle") ||
            !text(0,19,"Maint HUD = installed rates") ||
            !text(0,20,"Houses and roads have no upkeep") ||
            !text(1,16,"Upkeep can push Funds below zero") ||
            !text(1,17,"Taxes repay debt automatically") ||
            !text(1,18,"Paused buildings still pay upkeep") ||
            !text(1,19,"Demolition stops future upkeep") ||
            !text(1,20,"No interest or bankruptcy")) return false;
    }
    if (simulation::health_profile(rules_)) {
        if (!text(0,14,"J Health Post | K Health") ||
            !text(1,11,"Wells slow risk: +1 vs +3") ||
            !text(1,12,"Health Workers visit by road") ||
            !text(1,13,"Sick blocks demand. Visits cure.")) return false;
    }
    if (simulation::service_profile(rules_) &&
        (!text(0,15,"V Service: C covered | ! at risk | X missing") ||
         !text(1,15,"! expires by demand unless revisited"))) return false;
    return text(0,0,"HELP - H / ? closes") &&
        text(0,2,"BUILD AND NAVIGATE") && text(0,3,"1 Road | 2 Clay | 3 Pottery") &&
        text(0,4,"4 Store | 5 Select | 6 Remove") &&
        text(0,5,"7 House | 8 Farm | 9 Service") &&
        text(0,6,simulation::water_profile(rules_) ? "0 Market | F Watch | I Well | U Water":"0 Market | F Fire Watch (v12/v13)") &&
        text(0,7,"Space Pause | . Step | + / - Speed") &&
        text(0,8,simulation::desirability_profile(rules_) ? "Arrows Move | D Desirability | Wheel Zoom":"WASD / Arrows Move | Wheel Zoom") &&
        text(0,9,"F5 Save | F9 Load | Esc Menu") &&
        text(0,11,"DIAGNOSTICS") &&
        text(0,12,"F1 Runtime | F2/F4/F6 Visuals") &&
        text(0,13,world_->bridges_supported()?"B Bridge: bank road -> bank road, straight":"F1 + G checks selected building roads") &&
        text(1,2,"ECONOMY AND WORKFORCE") &&
        text(1,3,"Houses pay tax after full supply") &&
        text(1,4,"T Income: supply / costs / upkeep") &&
        text(1,5,"Residents provide Available workers") &&
        text(1,6,"Assigned is actual staffed workforce") &&
        text(1,7,"Active excludes paused / burning work") &&
        text(1,8,"Select a business in the Inspector") &&
        text(1,9,"Pause/Resume preserves goods/building") &&
        text(1,10,"High/Normal/Low controls staffing") &&
        (simulation::health_profile(rules_) || (text(1,11,"Current deliveries finish when paused") &&
        text(1,13,"Paused work can resume without reset")));
}

bool SandboxView::draw_budget_warning_overlay() {
    if (!budget_warning_) return true;
    const int scale=layout_.scale;
    const auto bounds=budget_panel_rect();
    const int width=bounds.w;
    const int x=bounds.x,y=bounds.y;
    if (width<=0) return true;
    const SDL_FRect panel{static_cast<float>(x),static_cast<float>(y),
                          static_cast<float>(width),static_cast<float>(bounds.h)};
    if (!SDL_SetRenderDrawColor(renderer_,18,25,36,250) || !SDL_RenderFillRect(renderer_,&panel) ||
        !SDL_SetRenderDrawColor(renderer_,244,238,220,255) ||
        !draw_text(x+14*scale,y+16*scale,"STARTER BUDGET WARNING",width-28*scale)) return false;
    const auto lines=budget_warning_lines();
    for (std::size_t i=0;i<lines.size();++i)
        if (!draw_text(x+14*scale,y+(43+17*static_cast<int>(i))*scale,
                       lines[i],width-28*scale)) return false;
    const auto draw_button=[&](sandbox_ui::Rect rect,SDL_Color color,const char* label) {
        const SDL_FRect area{static_cast<float>(rect.x),static_cast<float>(rect.y),
                             static_cast<float>(rect.w),static_cast<float>(rect.h)};
        return SDL_SetRenderDrawColor(renderer_,color.r,color.g,color.b,255) &&
            SDL_RenderFillRect(renderer_,&area) &&
            SDL_SetRenderDrawColor(renderer_,245,247,250,255) &&
            draw_text(rect.x+10*scale,rect.y+11*scale,label,rect.w-20*scale);
    };
    return draw_button(budget_build_rect(),{117,74,48,255},"Build anyway (Y)") &&
        draw_button(budget_cancel_rect(),{45,76,94,255},"Cancel (Enter / Esc)");
}
bool SandboxView::draw_demolition_overlay() {
    if (!pending_demolition_) return true;
    const auto& b=world_->building(*pending_demolition_);
    const int scale=layout_.scale;
    const int width=std::min(540*scale,std::max(0,layout_.map.w-24*scale));
    const int height=260*scale;
    const int x=layout_.map.x+(layout_.map.w-width)/2;
    const int y=layout_.map.y+(layout_.map.h-height)/2;
    const SDL_FRect panel{static_cast<float>(x),static_cast<float>(y),static_cast<float>(width),static_cast<float>(height)};
    if (!SDL_SetRenderDrawColor(renderer_,18,25,36,250) || !SDL_RenderFillRect(renderer_,&panel) ||
        !SDL_SetRenderDrawColor(renderer_,244,238,220,255) ||
        !draw_text(x+14*scale,y+24*scale,"Demolish "+std::string(object_name(b.kind))+" #"+
            std::to_string(static_cast<std::uint32_t>(b.id))+"?",width-28*scale) ||
        !draw_text(x+14*scale,y+60*scale,"No refund. This cannot be undone.",width-28*scale) ||
        !draw_text(x+14*scale,y+88*scale,agriculture_reconfiguration() ? "Paid history stays. No refund.":original_safe_demolition() && simulation::original_house_kind(b.kind) ?
            "Empty House only: 0 residents. No refund.":b.kind==simulation::Object::Household ?
            "Residents leave immediately.":"Only an empty building can be removed.",width-28*scale)) return false;
    for (const bool confirm:{true,false}) {
        const auto rect=confirm ? budget_build_rect():budget_cancel_rect();
        const SDL_FRect area{static_cast<float>(rect.x),static_cast<float>(rect.y),static_cast<float>(rect.w),static_cast<float>(rect.h)};
        if (!SDL_SetRenderDrawColor(renderer_,confirm ? 117:45,confirm ? 65:76,confirm ? 45:94,255) ||
            !SDL_RenderFillRect(renderer_,&area) || !SDL_SetRenderDrawColor(renderer_,245,247,250,255) ||
            !draw_text(rect.x+10*scale,rect.y+11*scale,confirm ? "Demolish (Enter)":"Cancel (Esc)",rect.w-20*scale)) return false;
    }
    return true;
}
bool SandboxView::render() {
    if (hover_dirty_&&!advanced_food_logistics()) refresh_hover();
    resize_camera(!advanced_food_logistics());
    original_house_overlay_stats_={};
    if (!SDL_SetRenderViewport(renderer_,nullptr) ||
        !SDL_SetRenderClipRect(renderer_,nullptr) ||
        !SDL_SetRenderScale(renderer_,1,1) ||
        !SDL_SetRenderDrawColor(renderer_,22,26,32,255) || !SDL_RenderClear(renderer_)) return false;
    const SDL_Rect map_clip{layout_.map.x,layout_.map.y,layout_.map.w,layout_.map.h};
    if (layout_.map.w>0 && layout_.map.h>0) {
        if (!SDL_SetRenderClipRect(renderer_,&map_clip)) return false;
        auto render_camera=camera_;
        render_camera.viewport_width=layout_.map.x+layout_.map.w;
        render_camera.viewport_height=layout_.map.y+layout_.map.h;
        bool map_ok=false;
        {
            performance::ScopedTimer timer(performance::Timing::WorldRender);
            map_ok=draw_world(render_camera);
        }
        if (!SDL_SetRenderClipRect(renderer_,nullptr) || !map_ok) return false;
        // A submitted blocking overlay hides the map until another frame is
        // drawn, including after any Help/budget/demolition close branch.
        visual_frame_valid_=!help_open_ && !budget_warning_ && !pending_demolition_ &&
            !walker_diagnostic_open_;
    }
    bool ui_ok=false;
    {
        performance::ScopedTimer timer(performance::Timing::HudRender);
        ui_ok=draw_hud() && draw_walker_diagnostic() && draw_help_overlay() &&
            draw_budget_warning_overlay() && draw_demolition_overlay();
    }
    const bool reset=SDL_SetRenderClipRect(renderer_,nullptr) &&
        SDL_SetRenderViewport(renderer_,nullptr) && SDL_SetRenderScale(renderer_,1,1);
    if (!ui_ok || !reset) return false;
    if (SDL_GetRenderTarget(renderer_)) return true;
    performance::ScopedTimer timer(performance::Timing::Present);
    return SDL_RenderPresent(renderer_);
}

} // namespace openemperor
