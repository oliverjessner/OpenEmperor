// Independently authored inputs and scripted SDL. This does not claim native
// pointer delivery, Original artwork parity or human acceptance.
#include "EconomyStartViewFixture.h"
#include "AdvancedFoodLogisticsFixture.h"
#include "app/WalkerPose.h"
#include "app/AgricultureActorPresentation.h"
#include "core/PerformanceDiagnostics.h"
#include "renderer/AgricultureFallbackRenderer.h"
#include "simulation/original/IrrigationRules.h"
#include "simulation/original/FishingRules.h"

#include <cmath>
#include <cctype>
#include <memory>

namespace {
namespace oe=openemperor;namespace sim=oe::simulation;
namespace t=oe_advanced_food_logistics_fixture;namespace art=oe::testing::economy;
namespace fs=std::filesystem;using Menu=oe::menu::MenuSession;using t::check;
using Point=oe::scene::Point;

void event(Menu& menu,SDL_Event value){check(SDL_PushEvent(&value),"Queue ordinary menu event");
    while(SDL_PollEvent(&value))menu.handle_event(value);}
void key(Menu& menu,SDL_Keycode code){SDL_Event value{};value.type=SDL_EVENT_KEY_DOWN;value.key.key=code;event(menu,value);menu.advance();}
void click(Menu& menu,SDL_Window* window,SDL_Renderer* renderer,const char* label){
    check(menu.render(),"Render ordinary menu before its control");const auto r=menu.diagnostic_button_rect(label);
    check(r.has_value(),"Expected ordinary menu control is absent");
    const float scale=1.5F*std::max(1.F,SDL_GetWindowPixelDensity(window));float x=0,y=0;
    check(SDL_RenderCoordinatesToWindow(renderer,(r->x+r->w/2)*scale,(r->y+r->h/2)*scale,&x,&y),"Invert actual menu coordinates");
    const auto hit=menu.diagnostic_button_hit(x,y);check(hit&&hit->enabled,"Visible menu control is not an enabled hit");
    SDL_Event value{};value.type=SDL_EVENT_MOUSE_BUTTON_DOWN;value.button.button=SDL_BUTTON_LEFT;value.button.x=x;value.button.y=y;
    event(menu,value);value.type=SDL_EVENT_MOUSE_BUTTON_UP;event(menu,value);menu.advance();
}
void wait_map(Menu& menu,unsigned version){
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(menu.map_rules_result().status==oe::maps::MapRulesStatus::Checking&&std::chrono::steady_clock::now()<deadline){menu.advance();std::this_thread::yield();}
    const auto& request=menu.map_rules_result().request;
    check(menu.map_rules_can_start()&&request.profile==sim::RulesProfile::CityV16&&request.rule_version==version&&request.policy_version==3,
        "Explicit agriculture menu setup lost exact generation or source-bound policy3");
}
void bounds(Menu& menu,bool retained){
    constexpr std::array labels{"Play Original economy","X Irrigation yields (33)","L Load Save","Advanced / Legacy",
        "Original Data Folder","R Reconfigure (36)","Quit","Autosave: ON","Q Food processing (34)",
        "G Agriculture Irrigation (rule 26)","V Food warehouses (35)","P Playable Agriculture (rule 27)",
        "E Physical Growers (31)","F Playable Fishing (rule 28)","Z Seasons (32)","Y Playable Hunting (rule 29)",
        "C Multi-field Agriculture (30)","J Irrigated harvest (37)","8 Quality-aware Food (38)",
        "9 Reconfigure owners (39)","0 Salt & Spices (40)","7 Food logistics (41)"};
    std::vector<SDL_FRect> all;
    const auto add=[&](const char* label){const auto r=menu.diagnostic_button_rect(label);
        check(r&&r->x>=0&&r->y>=0&&r->x+r->w<=600&&r->y+r->h<=358,
            "Regular menu control escapes its600x400 aperture or explanatory footer");
        for(const auto& other:all)check(!SDL_HasRectIntersectionFloat(&*r,&other),"Regular menu controls overlap");all.push_back(*r);};
    for(const char* label:labels)add(label);
    if(retained){add("Enter Continue");check(all.back().y>=100,"Continue overlaps retained-city status text");}
    else check(!menu.diagnostic_button_rect("Enter Continue"),"Fresh menu invented a retained city");
}
void unchanged_defaults(const Menu& menu){
    check(menu.settings().profile==sim::RulesProfile::CityV11&&menu.settings().prepared_starter&&menu.settings().autosave_enabled&&
        sim::current_rule_version(sim::RulesProfile::CityV11)==3&&sim::current_rule_version(sim::RulesProfile::CityV16)==4,
        "Explicit40 changed general profile, starter, autosave or rule defaults");
}
void start(Menu& menu){key(menu,SDLK_RETURN);check(menu.state()==Menu::State::Loading,"Start bypassed deferred Loading");
    check(menu.render(),"Render normal Loading boundary");menu.advance();check(menu.state()==Menu::State::Playing,"Exact-generation candidate did not commit");}
void save_restore(Menu& menu,unsigned version,unsigned schema){
    const auto before=menu.sandbox()->world().snapshot();const auto saved=menu.sandbox()->save_generation();key(menu,SDLK_F5);
    check(menu.sandbox()->save_generation()==saved+1,"Menu F5 failed ordinary save publication");
    const auto path=menu.settings().last_save;const auto bytes=t::f::read_text(path);const auto doc=oe::persistence::read_save(path);
    check(doc.source_schema_version==schema&&doc.world==before&&doc.world.rule_version==version,
        "Menu save selected another generation or altered the paid World");
    menu.sandbox()->tick_once();const auto loaded=menu.sandbox()->load_generation();key(menu,SDLK_F9);
    check(menu.sandbox()->load_generation()==loaded+1&&menu.sandbox()->world().snapshot()==before&&t::f::read_text(path)==bytes,
        "Menu F9 changed exact generation, source bytes or immutable paid state");
}

void event(oe::SandboxView& view,SDL_Event value){bool running=true;view.handle_event(value,running);check(running,"Ordinary View event unexpectedly closed its session");}
void key(oe::SandboxView& view,SDL_Keycode code){SDL_Event value{};value.type=SDL_EVENT_KEY_DOWN;value.key.key=code;event(view,value);}
void click(oe::SandboxView& view,SDL_Renderer* renderer,Point point){
    float x=0,y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(point.x),float(point.y),&x,&y),"Invert production View pointer coordinates");
    SDL_Event value{};value.type=SDL_EVENT_MOUSE_MOTION;value.motion.x=x;value.motion.y=y;event(view,value);view.update(0);
    value={};value.type=SDL_EVENT_MOUSE_BUTTON_DOWN;value.button.button=SDL_BUTTON_LEFT;value.button.x=x;value.button.y=y;event(view,value);
    value.type=SDL_EVENT_MOUSE_BUTTON_UP;event(view,value);view.update(0);
}
void center(oe::SandboxView& view,Point ground){
    const auto map=view.layout().map;const auto zoom=view.camera().zoom;
    const Point wanted{map.x+map.w*.5-ground.x*zoom,map.y+map.h*.5-ground.y*zoom};
    const auto start=view.camera().offset;
    for(unsigned n=0;n<1000;++n){const auto now=view.camera().offset;const auto dx=wanted.x-now.x,dy=wanted.y-now.y;
        if(std::abs(dx)<1e-6&&std::abs(dy)<1e-6)return;oe::SandboxView::PanKeyState held{};
        const bool move_x=std::abs(dx)>=1e-6,move_y=std::abs(dy)>=1e-6;
        held.left=move_x&&dx>0;held.right=move_x&&dx<0;held.up=move_y&&dy>0;held.down=move_y&&dy<0;
        const auto remaining=move_x&&move_y?std::min(std::abs(dx),std::abs(dy)):move_x?std::abs(dx):std::abs(dy);
        view.update(std::min(.05,remaining/400),held);}
    const auto actual=view.camera().offset;const auto input=view.input_diagnostic_state();
    throw std::runtime_error("Paused normal camera did not reach paid construction: start="+
        std::to_string(start.x)+","+std::to_string(start.y)+" desired="+std::to_string(wanted.x)+","+std::to_string(wanted.y)+
        " actual="+std::to_string(actual.x)+","+std::to_string(actual.y)+" ground="+std::to_string(ground.x)+","+std::to_string(ground.y)+
        " zoom="+std::to_string(view.camera().zoom)+" tool="+std::to_string(view.tool())+" tick="+std::to_string(view.world().ticks())+
        " paused="+std::to_string(view.paused())+" focused="+std::to_string(input.input_focused)+
        " budget="+std::to_string(view.budget_warning_pending())+" demolition="+std::to_string(view.demolition_pending()));
}

void select(oe::SandboxView& view,SDL_Renderer* renderer,sim::BuildingId id) {
    const auto cell=view.world().building(id).cell;
    const auto ground=oe::maps::terrain_ground({unsigned(cell.x),unsigned(cell.y)},1);
    view.set_tool(5);center(view,ground);check(view.render(),"Submit paid owner before ordinary picking");
    const auto screen=view.camera().world_to_screen(ground);
    for(const int dy:{0,-8,-16,-24,-32,-48,-64,8,16})for(const int dx:{0,-4,4,-8,8,-12,12,-20,20}) {
        const Point point{screen.x+dx*view.camera().zoom,screen.y+dy*view.camera().zoom};
        const auto picked=view.pick(point);if(!picked||view.world().building_owner_at(*picked)!=id)continue;
        click(view,renderer,point);if(view.selected_building()==id&&!view.input_diagnostic_state().selected_walker)return;
    }
    throw std::runtime_error("Ordinary pixel selection missed paid Farm owner");
}

void shift(oe::SandboxView& view,SDL_Keycode code) {
    SDL_Event value{};value.type=SDL_EVENT_KEY_DOWN;value.key.key=code;value.key.mod=SDL_KMOD_SHIFT;event(view,value);
}
void control(oe::SandboxView& view,SDL_Keycode code) {
    SDL_Event value{};value.type=SDL_EVENT_KEY_DOWN;value.key.key=code;value.key.mod=SDL_KMOD_CTRL;event(view,value);
}
std::string document(const oe::SandboxView& view) {
    std::string out;for(const auto& line:view.inspection_lines())out+=line+" ";return out;
}
std::unique_ptr<oe::SandboxView> empty(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer,
        std::optional<oe::persistence::SaveDocument> initial={}) {
    auto session=oe::maps::load_stored_map_session(source.root.data,t::f::map_relative,oe::maps::FootprintPolicy::EdgeByte4x4Preview,
        oe::maps::StoredGraphicsProfile::Slot8,oe::maps::GreatWallPresentationMode::Automatic,{},true);
    auto view=oe::SandboxView::create_advanced_food_logistics(std::move(session),std::nullopt,false);
    view->configure_save(source.root.data,t::f::map_relative,source.root.path/"ui57.save.json",std::move(initial));
    view->initialize(window,renderer);SDL_Event focus{};focus.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,focus);
    for(unsigned n=0;n<3&&view->camera().zoom!=1.;++n)key(*view,SDLK_Z);
    return view;
}

void generation_menu(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    const auto app=source.root.path/"logistics-menu-app";
    oe::menu::Settings preferences;preferences.data_root=source.root.data;preferences.last_map=t::f::map_relative;
    oe::menu::write_settings(app,preferences);Menu menu({},app);menu.initialize(window,renderer);
    bounds(menu,false);unchanged_defaults(menu);
    click(menu,window,renderer,"7 Food logistics (41)");wait_map(menu,41);
    check(menu.advanced_food_logistics_setup()&&menu.original_agriculture_setup()&&!menu.salt_spices_meals_setup(),
        "Pointer7 selected an inherited generation");
    const auto paid_summary=menu.start_summary_lines();
    check(paid_summary.size()==3&&paid_summary[0]=="Rule41 / policy3 / schema57"&&
        paid_summary[1]==std::string("Map: ")+t::f::map_relative&&
        paid_summary[2].find("Normal | Paid four-house starter: real purchases")!=std::string::npos,
        "Displayed Agriculture start summary lost its actual paid selection");
    check(menu.render(),"Render actual paid Agriculture selection summary");
    key(menu,SDLK_ESCAPE);key(menu,SDLK_7);wait_map(menu,41);start(menu);
    check(menu.sandbox()->world().rule_version()==41&&menu.sandbox()->world().advanced_food_logistics_state()&&
        menu.sandbox()->world().ticks()==0&&!menu.sandbox()->world().total_population(),"Key7 lost exact41 or invented population/time");
    check(!menu.sandbox()->world().buildings().empty()&&menu.sandbox()->world().construction_spent_total()>0&&
        menu.sandbox()->world().treasury()+static_cast<std::int64_t>(menu.sandbox()->world().construction_spent_total())==12000,
        "Displayed paid starter did not perform actual funded purchases");
    for(const auto& row:menu.sandbox()->world().processed_food_state()->stocks)
        check(std::all_of(row.amounts.begin(),row.amounts.end(),[](auto n){return n==0;}),
            "Paid tick0 starter granted Food before physical production/arrival");
    for(const auto& row:menu.sandbox()->world().original_goods_state()->stocks)
        check(std::all_of(row.amounts.begin(),row.amounts.end(),[](auto n){return n==0;}),
            "Paid tick0 starter granted Goods before physical production/arrival");
    check(std::string(SDL_GetWindowTitle(window)).find("save schema 57")!=std::string::npos,"Rule41 title selected another schema");
    save_restore(menu,41,57);const auto saved=oe::persistence::read_save(menu.settings().last_save);
    key(menu,SDLK_ESCAPE);bounds(menu,true);unchanged_defaults(menu);key(menu,SDLK_L);start(menu);
    check(menu.sandbox()->world().snapshot()==saved.world,"Listed57 save changed routing or paid state");
    key(menu,SDLK_ESCAPE);key(menu,SDLK_7);wait_map(menu,41);
    click(menu,window,renderer,"P Paid four-house starter");key(menu,SDLK_D);
    const auto empty_summary=menu.start_summary_lines();
    check(!menu.original_paid_starter()&&menu.original_difficulty()==oe::original::Difficulty::Hard&&
        empty_summary.size()==3&&empty_summary[0]==paid_summary[0]&&empty_summary[1]==paid_summary[1]&&
        empty_summary[2]=="Hard | Empty city: no paid buildings/people/stock",
        "Displayed Empty city or difficulty did not follow actual menu selection");
    for(unsigned n=0;n<3;++n)check(menu.render(),"Render selected Empty city summary without construction");
    check(menu.sandbox()->world().snapshot()==saved.world,
        "Read-only setup summary or selection mutated the retained city");
    start(menu);const auto& empty_world=menu.sandbox()->world();
    check(empty_world.rule_version()==41&&empty_world.ticks()==0&&empty_world.buildings().empty()&&
        empty_world.couriers().empty()&&empty_world.total_population()==0&&
        empty_world.treasury()==12000&&empty_world.construction_spent_total()==0&&
        empty_world.processed_food_state()->stocks.empty()&&empty_world.processed_food_state()->trips.empty()&&
        empty_world.original_goods_state()->stocks.empty()&&
        empty_world.original_goods_state()->cargo.empty(),
        "Displayed Empty city gained paid construction, residents, inventory or deliveries");
    save_restore(menu,41,57);const auto empty_saved=oe::persistence::read_save(menu.settings().last_save);
    check(empty_saved.map_relative==t::f::map_relative&&empty_saved.map_permissions_policy_version==3&&
        empty_saved.world.original_economy->model_source->difficulty==oe::original::Difficulty::Hard,
        "Actual Empty city save differs from displayed map/policy/difficulty");
    key(menu,SDLK_ESCAPE);key(menu,SDLK_0);wait_map(menu,40);start(menu);
    check(menu.sandbox()->world().rule_version()==40&&!menu.sandbox()->world().advanced_food_logistics_state(),"Historical0 gained Rule41 routing");
    save_restore(menu,40,56);key(menu,SDLK_ESCAPE);click(menu,window,renderer,"Play Original economy");wait_map(menu,18);
    check(menu.original_deadline_food_dispatch_setup(),"Recommended play no longer selects18");menu.shutdown();
}
void modified(oe::SandboxView& view,SDL_Keycode code,SDL_Keymod mods) {
    SDL_Event value{};value.type=SDL_EVENT_KEY_DOWN;value.key.key=code;value.key.mod=mods;event(view,value);
}
void warehouse(oe::SandboxView& view,sim::BuildingId wanted) {
    for(std::size_t n=0;n<=view.world().buildings().size()&&view.selected_building()!=wanted;++n)control(view,SDLK_W);
    check(view.selected_building()==wanted,"Ctrl-W did not select the requested paid Warehouse");
}
void toolbar(oe::SandboxView& view,SDL_Renderer* renderer,oe::sandbox_ui::Action action) {
    const auto& buttons=view.layout().buttons;
    const auto found=std::find_if(buttons.begin(),buttons.end(),[&](const auto& b){return b.action==action;});
    check(found!=buttons.end(),"Visible toolbar action is absent from its current group/page");
    const auto rect=found->rect;
    click(view,renderer,{rect.x+rect.w*.5,rect.y+rect.h*.5});
}
void tool_group(oe::SandboxView& view,SDL_Renderer* renderer,oe::sandbox_ui::ToolGroup group) {
    using G=oe::sandbox_ui::ToolGroup;using A=oe::sandbox_ui::Action;
    toolbar(view,renderer,group==G::City?A::ToolGroupCity:group==G::Agriculture?A::ToolGroupAgriculture:
        group==G::FoodLogistics?A::ToolGroupFood:A::ToolGroupMaterials);
    check(view.tool_group()==group&&view.layout().tool_page==0,"Ordinary group click did not select its first page");
}
void route_button(oe::SandboxView& view,SDL_Renderer* renderer) {
    tool_group(view,renderer,oe::sandbox_ui::ToolGroup::FoodLogistics);
    toolbar(view,renderer,oe::sandbox_ui::Action::CycleFoodRoute);
}
void grouped_tools_and_read_only_input(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    using G=oe::sandbox_ui::ToolGroup;using A=oe::sandbox_ui::Action;
    for(const auto size:std::array<std::array<int,2>,3>{{{900,600},{1680,960},{1920,1080}}}) {
        check(SDL_SetWindowSize(window,size[0],size[1]),"Resize ordinary grouped Agriculture View");
        auto view=empty(source,window,renderer);check(view->render(),"Render grouped Agriculture View");
        const auto initial=view->world().snapshot();const auto routes=view->world().route_refresh_count();
        const auto baseline=view->layout();std::size_t visited=0;
        const auto same=[](auto a,auto b){return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h;};
        for(const auto group:{G::City,G::Agriculture,G::FoodLogistics,G::Materials}) {
            tool_group(*view,renderer,group);const auto actions=oe::sandbox_ui::tool_group_actions(group);
            for(std::size_t page=0;page<view->layout().tool_pages;++page) {
                check(same(view->layout().map,baseline.map)&&same(view->layout().toolbar,baseline.toolbar)&&
                    same(view->layout().panel,baseline.panel),"Tool group/page moved the map or Inspector");
                for(std::size_t i=page*oe::sandbox_ui::tool_page_size;i<std::min(actions.size(),(page+1)*oe::sandbox_ui::tool_page_size);++i) {
                    toolbar(*view,renderer,actions[i]);++visited;
                    check(view->render(),"Render ordinary mouse-selected Agriculture tool or disabled reason");
                    for(const auto& line:view->tool_context_lines())
                        check(!line.starts_with("Tool: Action")&&!line.starts_with("Reason: Action:"),
                            "A selected or explained tool lost its player-facing name");
                    check(view->world().snapshot()==initial&&view->world().route_refresh_count()==routes,
                        "Tool selection/disabled explanation created a payment, identity, route or tick");
                }
                if(page+1<view->layout().tool_pages)toolbar(*view,renderer,A::ToolPageNext);
            }
        }
        check(visited==60,"Ordinary mouse navigation failed to reach the complete Rule41 tool catalogue");
        tool_group(*view,renderer,G::FoodLogistics);toolbar(*view,renderer,A::CycleMillRecipe);
        check(view->last_message().find("paid Mill")!=std::string::npos,
            "Disabled recipe mouse click did not explain its required owner");
        toolbar(*view,renderer,A::ConfigureSupplementImport);
        check(view->last_message().find("paid Mill")!=std::string::npos,
            "Disabled gateway mouse click did not explain its required owner");
        tool_group(*view,renderer,G::Agriculture);toolbar(*view,renderer,A::OriginalWheatField);
        check(view->last_message().find("paid Food Farm")!=std::string::npos,
            "Disabled field mouse click lost its missing-parent explanation");
        toolbar(*view,renderer,A::Select);toolbar(*view,renderer,A::Speed4);toolbar(*view,renderer,A::Pause);
        check(!view->paused()&&view->simulation_speed()==4,"Choose actual running4x clock through permanent controls");
        for(const auto group:{G::Materials,G::City,G::FoodLogistics,G::Agriculture})tool_group(*view,renderer,group);
        toolbar(*view,renderer,A::ToggleHelp);key(*view,SDLK_PAGEDOWN);key(*view,SDLK_H);
        check(!view->paused()&&view->simulation_speed()==4&&view->world().snapshot()==initial,
            "UI-only navigation changed running speed or advanced simulation without elapsed time");
        toolbar(*view,renderer,A::Pause);
        tool_group(*view,renderer,G::City);toolbar(*view,renderer,A::Road);
        const auto road_context=view->tool_context_lines();
        check(view->tool()==1&&!road_context.empty()&&road_context.front().starts_with("Tool: Road |"),
            "Ordinary Road toolbar click displayed a generic action instead of the active Road tool");
        std::optional<sim::Cell> legal;
        for(int y=130;y<150&&!legal;++y)for(int x=100;x<140&&!legal;++x)
            if(view->world().validate({sim::CommandType::PlaceRoad,{x,y}}).accepted)legal=sim::Cell{x,y};
        check(legal.has_value(),"Input regression has no actual legal paid Road cell");
        const auto ground=oe::maps::terrain_ground({unsigned(legal->x),unsigned(legal->y)},1);
        center(*view,ground);check(view->render(),"Render actual legal cell behind grouped toolbar");
        const auto map_point=view->camera().world_to_screen(ground);
        check(view->pick(map_point)==legal,"Road-cancellation witness is not on its actual map cell");
        const auto tab=std::find_if(view->layout().buttons.begin(),view->layout().buttons.end(),[](const auto& b){return b.action==A::ToolGroupMaterials;});
        check(tab!=view->layout().buttons.end(),"Visible group tab missing for cross-boundary press test");
        const Point ui_point{tab->rect.x+tab->rect.w*.5,tab->rect.y+tab->rect.h*.5};
        const auto press=[&](Point point,bool down) {
            float x=0,y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(point.x),float(point.y),&x,&y),"Convert actual grouped boundary point");
            SDL_Event e{};e.type=down?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;event(*view,e);
        };
        press(ui_point,true);press(map_point,false);
        press(map_point,true);check(view->input_diagnostic_state().road_drag,"Real map press did not begin its Road gesture");press(ui_point,false);
        press(map_point,true);SDL_Event focus{};focus.type=SDL_EVENT_WINDOW_FOCUS_LOST;event(*view,focus);
        focus.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,focus);press(map_point,false);
        check(view->world().snapshot()==initial&&!view->input_diagnostic_state().map_pressed&&!view->input_diagnostic_state().road_drag,
            "UI release or focus loss committed a grouped-toolbar Road gesture");
        const auto group_before_load=view->tool_group();const auto page_before_load=view->layout().tool_page;
        view->save_now();view->tick_once();view->load_now();
        check(view->world().snapshot()==initial&&view->tool_group()==group_before_load&&
            view->layout().tool_page==page_before_load&&same(view->layout().map,baseline.map),
            "Exact load lost the group/page or moved its stable aperture");
        view->shutdown();
    }
}
void paid_controls(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize owned scripted logistics View");
    auto view=empty(source,window,renderer);auto paid=view->world();const auto city=t::build(paid);
    auto initial=view->capture_save_document();initial.world=paid.snapshot();view->shutdown();
    view=empty(source,window,renderer,std::move(initial));
    const auto funds=view->world().treasury();const auto tick=view->world().ticks();const auto channels=view->world().couriers().size();
    const auto before_selection=view->world().snapshot();warehouse(*view,city.warehouse1);
    check(view->world().snapshot()==before_selection,"Read-only Warehouse cycling changed World authority");
    route_button(*view,renderer);
    check(view->world().advanced_food_logistics_status(city.warehouse1).warehouse_route==sim::WarehouseFoodRouteMode::Markets,
        "Ordinary route button did not select Markets");
    shift(*view,SDLK_L);check(view->world().advanced_food_logistics_status(city.warehouse1).warehouse_route==sim::WarehouseFoodRouteMode::Houses,
        "Shift-L did not select direct House supply");
    shift(*view,SDLK_L);const auto relay=view->world().advanced_food_logistics_status(city.warehouse1);
    check(relay.warehouse_route==sim::WarehouseFoodRouteMode::Relay&&relay.relay_target==city.warehouse2,
        "Warehouse relay did not retain the other actual paid identity");
    warehouse(*view,city.warehouse2);const auto before_cycle=view->world().snapshot();
    modified(*view,SDLK_L,SDL_Keymod(SDL_KMOD_CTRL|SDL_KMOD_SHIFT));
    check(view->world().snapshot()==before_cycle,"Reverse relay cycle was not refused atomically");
    shift(*view,SDLK_L);check(view->world().advanced_food_logistics_status(city.warehouse2).warehouse_route==sim::WarehouseFoodRouteMode::Markets,
        "A rejected cyclic request trapped ordinary route selection");
    control(*view,SDLK_K);check(view->selected_building()==city.shop,"Ctrl-K did not select the paid Food Shop");
    shift(*view,SDLK_L);check(view->world().advanced_food_logistics_status(city.shop).shop_route==sim::ShopMealRouteMode::ParentMarket,
        "Shop route did not select physical parent-Market delivery");
    modified(*view,SDLK_L,SDL_Keymod(SDL_KMOD_CTRL|SDL_KMOD_SHIFT));
    check(view->world().advanced_food_logistics_status(city.shop).shop_route==sim::ShopMealRouteMode::DirectHouse,
        "Reverse Shop action did not restore direct House delivery");
    check(view->world().treasury()==funds&&view->world().ticks()==tick&&view->world().couriers().size()==channels,
        "Route controls created funds, time or movement channels");
    select(*view,renderer,city.market);const auto market=document(*view);
    check(market.find("Dinners grade5")!=std::string::npos&&market.find("return")!=std::string::npos,
        "Market inspector omitted its sole full-width meal and commitment status");
    warehouse(*view,city.warehouse1);const auto rows=document(*view);
    check(rows.find("Relay target: paid Warehouse #")!=std::string::npos&&rows.find("no direct House delivery")==std::string::npos,
        "Rule41 Warehouse inspector retained historical forwarding lock");
    key(*view,SDLK_H);std::string help;for(const auto& page:view->agriculture_help().pages())for(const auto& row:page.rows)help+=row.text+" ";
    check(help.find("Ctrl-Shift-L")!=std::string::npos&&help.find("Ctrl-K")!=std::string::npos&&help.find("Market meals keep grades1-5")!=std::string::npos,
        "Rule41 Help omitted real routing controls or graded Market meals");key(*view,SDLK_H);
    const auto house=oe::original_house_ui::section_lines(view->world(),city.homes.front(),oe::original_house_ui::Section::Goods);
    std::string household;for(const auto& row:house)household+=row+" ";
    check(household.find("Dinners28 grade5 House stock")!=std::string::npos&&household.find("grade5 (locked)")==std::string::npos,
        "Rule41 House inspector retained the historical Grade5 label");
    const auto saved=view->world().snapshot();view->save_now();view->tick_once();view->load_now();
    check(view->world().snapshot()==saved&&oe::persistence::read_save(source.root.path/"ui57.save.json").source_schema_version==57,
        "Exact57 F5/F9 altered routing policy, identities or sole Food state");
    const auto prepares=view->agriculture_inspection_prepare_count();const auto refresh=view->world().route_refresh_count();
    oe::performance::set_enabled(true);oe::performance::reset();
    for(unsigned n=0;n<3;++n){view->update(0);check(view->render(),"Pure Rule41 rendered frame failed");(void)view->inspection_lines();}
    for(std::size_t n=0;n<static_cast<std::size_t>(oe::performance::Counter::Count);++n)
        check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Rule41 frame performed World/navigation/resource work");
    oe::performance::set_enabled(false);
    check(view->world().snapshot()==saved&&view->agriculture_inspection_prepare_count()==prepares&&view->world().route_refresh_count()==refresh,
        "Render/inspector rebuilt publication status, route cache or World authority");
    view->shutdown();
}
void loaded_shop_route_mouse(t::Fixture&,SDL_Window*,SDL_Renderer*,sim::World,const t::Scene&);
void earned_grade5_inspection(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    auto view=empty(source,window,renderer);auto earned=view->world();
    const auto city=t::earn_grade5(earned);
    const auto expected=t::mill(earned,city.mill).grade5.completed*5U;
    check(expected>0,"Positive House inspection did not earn any actual Grade5 meals");
    auto initial=view->capture_save_document();initial.world=earned.snapshot();view->shutdown();
    view=empty(source,window,renderer,std::move(initial));
    const auto observed=oe::original_house_ui::inspect_house(view->world(),city.homes.front(),oe::original_house_ui::Section::Goods);
    check(observed.processed_food&&observed.processed_food->city_produced[11]==expected,
        "Rule41 House city-earned Grade5 count omitted actual paid Mill completions");
    const auto before=view->world().snapshot();
    select(*view,renderer,city.market);
    check(document(*view).find("Dinners grade5")!=std::string::npos,"Earned Market inspector lost the fifth typed meal column");
    view->save_now();view->tick_once();view->load_now();
    check(view->world().snapshot()==before,"Earned Grade5/Market-route F5/F9 changed sole Food or recipe history");
    view->shutdown();
    loaded_shop_route_mouse(source,window,renderer,std::move(earned),city);
}

std::string lower(std::string text) {
    std::transform(text.begin(),text.end(),text.begin(),[](unsigned char value){return static_cast<char>(std::tolower(value));});
    return text;
}
void restore_earned(std::unique_ptr<oe::SandboxView>& view,t::Fixture& source,
        SDL_Window* window,SDL_Renderer* renderer,const sim::World& earned) {
    auto document=view->capture_save_document();document.world=earned.snapshot();view->shutdown();
    view=empty(source,window,renderer,std::move(document));
    check(view->world().snapshot()==earned.snapshot(),"Ordinary View restore changed the independently earned paid World");
}
void twelve_food_columns(const oe::SandboxView& view,sim::BuildingId owner) {
    constexpr std::array names{"Wheat","Millet","Rice","Cabbage","Bean Curd (Soy)","Fish","Meat",
        "Dinners grade1","Dinners grade2","Dinners grade3","Dinners grade4","Dinners grade5"};
    const auto text=document(view);const auto& account=t::stock(view.world(),owner);
    for(std::size_t kind=0;kind<names.size();++kind) {
        int incoming=0,returning=0;
        for(const auto& trip:view.world().processed_food_state()->trips) {
            const auto cargo=trip.loaded[kind]-trip.delivered[kind]-trip.returned[kind];
            if(trip.target==owner&&trip.phase==sim::OriginalGoodsTransferPhase::Loaded)incoming+=cargo;
            if(trip.source==owner)returning+=cargo;
        }
        for(const auto& farm:view.world().physical_food_growers_state()->farms)
            if(farm.farm_id==owner&&farm.latest_trip&&!farm.latest_trip->returned_tick&&
                static_cast<std::size_t>(farm.latest_trip->crop)==kind)++returning;
        if(kind==sim::fishing_food_index)for(const auto& boat:view.world().fishing_state()->boats)if(boat.quay_id==owner)returning+=boat.reserved;
        if(kind==sim::hunting_food_index)for(const auto& hunter:view.world().hunting_state()->hunters)if(hunter.tent_id==owner)returning+=hunter.reserved;
        check(text.find(std::string(names[kind])+" stock "+std::to_string(account.amounts[kind])+
            " | incoming "+std::to_string(incoming)+" | return "+std::to_string(returning))!=std::string::npos,
            "Normal Inspector omitted or mirrored a typed stock/incoming/physical-return column");
    }
}
void scroll_inspector(oe::SandboxView& view,SDL_Renderer* renderer) {
    const auto panel=view.layout().panel;float x=0,y=0;
    check(SDL_RenderCoordinatesToWindow(renderer,float(panel.x+12),float(panel.y+50),&x,&y),
        "Convert ordinary Inspector wheel coordinates");
    SDL_Event wheel{};wheel.type=SDL_EVENT_MOUSE_WHEEL;wheel.wheel.y=-2;
    wheel.wheel.mouse_x=x;wheel.wheel.mouse_y=y;event(view,wheel);view.update(0);
}
void normal_farm_status_and_field_links(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize normal production Inspector");
    auto view=empty(source,window,renderer);auto paid=view->world();const auto city=t::build(paid);
    restore_earned(view,source,window,renderer,paid);control(*view,SDLK_O);
    check(view->selected_building()==city.farm,"Ctrl-O did not select the actual paid Food Farm");
    const auto rows=view->inspection_lines();const auto normal=document(*view);
    check(!rows.empty()&&rows.front().find("Farm")!=std::string::npos&&
        rows.front().find("#"+std::to_string(static_cast<unsigned>(city.farm)))!=std::string::npos,
        "Normal Farm Inspector starts with diagnostics rather than its real owner name");
    for(const char* label:{"Operation:","Workers assigned/required","City workers:","Activity:","Next:","Calendar: cycle","section"})
        check(normal.find(label)!=std::string::npos,"Normal Farm Inspector omitted an actionable status/calendar heading");
    check(normal.find("0/"+std::to_string(view->world().workforce_required(city.farm)))!=std::string::npos&&
        normal.find("available "+std::to_string(view->world().workforce_supply()))!=std::string::npos&&
        normal.find("assigned "+std::to_string(view->world().workforce_used()))!=std::string::npos,
        "Farm staffing text does not distinguish its actual zero assignment from city workforce");
    check(normal.find("Subslot")==std::string::npos&&normal.find("quantity callback")==std::string::npos,
        "Normal Farm Inspector still leads with callback/subslot implementation text");
    twelve_food_columns(*view,city.farm);
    const auto before=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    const auto prepares=view->agriculture_inspection_prepare_count();
    toolbar(*view,renderer,oe::sandbox_ui::Action::Speed4);toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);
    check(!view->paused()&&view->simulation_speed()==4,"Set running4x without supplying elapsed simulation time");
    for(const auto field:city.fields) {
        control(*view,SDLK_O);oe::sandbox_ui::Rect link{};
        for(unsigned n=0;n<40&&link.h<=0;++n) {
            check(view->render(),"Render actual compact Farm table before link hit");
            link=view->diagnostic_field_link_rect(field);
            if(link.h<=0)scroll_inspector(*view,renderer);
        }
        check(link.h>0&&link.w>0,"Actual paid Field row never became a complete visible Inspector link");
        click(*view,renderer,{link.x+link.w*.5,link.y+link.h*.5});
        check(view->selected_building()==field,"Visible Farm field row selected another identity or placed a new Field");
        check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes&&
            !view->paused()&&view->simulation_speed()==4,"Field navigation changed authority, routes, ticks or chosen running speed");
    }
    control(*view,SDLK_O);key(*view,SDLK_F1);const auto technical=document(*view);
    check(technical.find("Reconfiguration:")!=std::string::npos&&technical.find("Subslot")!=std::string::npos,
        "Explicit F1 lost the preserved full reconfiguration/calendar diagnostics");
    key(*view,SDLK_F1);check(document(*view)==normal,"Closing F1 did not restore the normal paid Farm status");
    toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);
    check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes&&
        view->agriculture_inspection_prepare_count()==prepares,"Read-only Field/F1/scroll navigation rebuilt authority or epoch status");
    view->shutdown();
}
void actual_food_work_return_status(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    auto view=empty(source,window,renderer);auto earned=view->world();constexpr std::array<std::size_t,1> crops{0};
    const auto city=t::build(earned,crops);
    t::until(earned,[&]{return t::q::active(earned,city.farm)&&
        t::q::worker(earned,city.farm).phase==sim::PhysicalFoodGrowerPhase::Working&&
        t::q::worker(earned,city.farm).work_ticks>0;},"Status needs actual staffed at-field Food work");
    restore_earned(view,source,window,renderer,earned);control(*view,SDLK_O);
    check(lower(document(*view)).find("work")!=std::string::npos&&
        view->world().workers_assigned(city.farm)==view->world().workforce_required(city.farm),
        "Actual fully staffed Grower work is not inspectable");
    t::until(earned,[&]{return t::q::active(earned,city.farm)&&
        sim::physical_food_trip_cargo(t::q::worker(earned,city.farm))==1;},"Status needs actual picked Food before return");
    const auto loaded=t::q::worker(earned,city.farm);const auto returned_before=t::q::receipt_field(earned,loaded.field_id).returned;
    restore_earned(view,source,window,renderer,earned);control(*view,SDLK_O);const auto carrying=lower(document(*view));
    check(carrying.find("return")!=std::string::npos&&carrying.find("cargo 1")!=std::string::npos&&
        t::q::receipt_field(view->world(),loaded.field_id).returned==returned_before,
        "Picked Grower cargo was hidden or presented as a completed Farm receipt");
    const auto loaded_state=view->world().snapshot();view->save_now();view->tick_once();view->load_now();
    check(view->world().snapshot()==loaded_state,"Loaded normal-Inspector F5/F9 changed actor, work, route or Food authority");
    t::until(earned,[&]{return t::q::receipt_field(earned,loaded.field_id).returned>returned_before;},
        "Actual loaded Grower never returned its crop to the paid Farm");
    restore_earned(view,source,window,renderer,earned);control(*view,SDLK_O);twelve_food_columns(*view,city.farm);
    check(t::q::receipt_field(view->world(),loaded.field_id).returned==returned_before+1,
        "Normal production view lost the single actual returned-crop receipt");
    const auto before=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    for(unsigned n=0;n<3;++n){check(view->render(),"Render actual returned status");(void)view->inspection_lines();}
    check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes,"Returned status observation changed paid state");
    view->shutdown();
}
void actual_goods_and_mixed_food_names(t::Fixture& graphics_source,SDL_Window* window,SDL_Renderer* renderer) {
    // These are independent authored model inputs before World creation, not
    // injected residents, goods, staffing, work or saved-state modifications.
    t::Fixture source(28,20);auto model=t::f::read_text(source.root.data/"Model/EmperorBuildingModels.txt");
    for(std::size_t row=0;row<3;++row)for(const unsigned field:{9U,10U})oe_production_fixture::set_house_field(model,row,field,1);
    t::f::write_text(source.root.data/"Model/EmperorBuildingModels.txt",model);
    source.model=oe::persistence::prepare_advanced_food_logistics_rules_model(source.root.data);
    fs::copy(graphics_source.root.data/"DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/t::f::map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    auto view=empty(source,window,renderer);auto earned=view->world();const auto city=t::build(earned);
    for(int y=110;y<=118;++y)t::f::buy(earned,{sim::CommandType::PlaceRoad,{116,y}});
    for(int x=117;x<125;++x)t::f::buy(earned,{sim::CommandType::PlaceRoad,{x,118}});
    for(int y=112;y<=113;++y)t::f::buy(earned,{sim::CommandType::PlaceRoad,{115,y}});
    const auto hemp=t::purchase(earned,sim::CommandType::PlaceOriginalHempFarm,{114,110});
    sim::Command field{sim::CommandType::PlaceOriginalHempField,{114,112}};field.building_id=hemp;t::f::buy(earned,field);
    const auto hemp_field=earned.buildings().back().id;
    (void)t::purchase(earned,sim::CommandType::PlaceClaySource,{114,114});
    (void)t::purchase(earned,sim::CommandType::PlacePottery,{114,117});
    t::operate(earned,city.mill,false);t::operate(earned,city.warehouse2,false);
    t::warehouse_route(earned,city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2);
    bool hemp4=false,pottery=false,empty_return=false,mixed=false,opened=false,hemp_growing=false,hemp_stock=false;
    for(unsigned step=0;step<20000&&!(hemp4&&pottery&&empty_return&&mixed&&hemp_growing&&hemp_stock);++step) {
        earned.tick();
        const auto season=earned.agriculture_season_status(hemp_field);
        const auto goods=std::find_if(earned.original_goods_state()->stocks.begin(),earned.original_goods_state()->stocks.end(),
            [&](const auto& stock){return stock.building_id==hemp;});
        check(goods!=earned.original_goods_state()->stocks.end(),"Paid Hemp source lost its sole Goods account");
        const auto held=goods->amounts[static_cast<std::size_t>(oe::original::Goods::Hemp)];
        const bool inspect_growth=!hemp_growing&&season&&season->growing&&season->operating&&season->staffed&&
            season->road_connected&&!season->burning&&!season->actual_grower_active&&
            season->productive_progress>0&&season->productive_progress<80;
        if(inspect_growth||(!hemp_stock&&held>0)) {
            restore_earned(view,source,window,renderer,earned);control(*view,SDLK_N);
            check(view->selected_building()==hemp,"Ctrl-N did not select the actual paid Hemp source");
            const auto before=view->world().snapshot();const auto routes=view->world().route_refresh_count();
            const auto normal=document(*view);const auto summary=normal.find("Stock: Hemp "+std::to_string(held));
            check(summary!=std::string::npos&&summary<normal.find("Activity:"),
                "Normal Hemp Inspector hid its actual source stock behind activity or calendar details");
            if(inspect_growth) {
                const auto begin=normal.find("Next: "),end=normal.find("Blocker:");
                check(begin!=std::string::npos&&end>begin,"Normal Hemp Inspector lost its next-step/blocker headings");
                const auto next=lower(normal.substr(begin,end-begin));
                check(next.find("growing; wait for crop readiness")!=std::string::npos&&
                    next.find("authored")==std::string::npos&&next.find("no invented")==std::string::npos&&
                    next.find("no time-derived")==std::string::npos&&next.find("tending")==std::string::npos,
                    "Growing Hemp next step leaked implementation provenance or invented physical tending");
                key(*view,SDLK_F1);
                check(document(*view).find("Actual Hemp growth; no invented field work loop")!=std::string::npos,
                    "F1 lost the unchanged technical Hemp visual provenance");
                key(*view,SDLK_F1);check(document(*view)==normal,"Closing Hemp F1 did not restore the normal status");
                hemp_growing=true;
            }
            if(held>0)hemp_stock=true;
            check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes,
                "Hemp stock/next-step inspection changed actual source authority or routes");
        }
        if(!opened&&std::count_if(t::stock(earned,city.warehouse1).amounts.begin(),
            t::stock(earned,city.warehouse1).amounts.begin()+7,[](int n){return n>0;})>=2) {
            t::warehouse_route(earned,city.warehouse1,sim::WarehouseFoodRouteMode::Markets);opened=true;
        }
        for(const auto& courier:earned.couriers()) {
            std::string expected;
            if(courier.role==sim::CourierRole::MarketPotteryDistribution) {
                const auto cargo=earned.original_courier_cargo(courier.id);
                if(!hemp4&&cargo==4&&earned.original_courier_good(courier.id)==oe::original::Goods::Hemp) {
                    expected="Hemp distributor";hemp4=true;
                }else if(!pottery&&cargo>0&&earned.original_courier_good(courier.id)==oe::original::Goods::Ceramics) {
                    expected="Pottery distributor";pottery=true;
                }else if(!empty_return&&courier.phase==sim::CourierPhase::Returning&&cargo==0) {
                    expected="Goods distributor (empty)";empty_return=true;
                }
            }else if(!mixed&&courier.role==sim::CourierRole::OriginalWarehouseFood) {
                for(const auto& trip:earned.processed_food_state()->trips)if(trip.transfer.courier_id==courier.id&&
                    trip.phase==sim::OriginalGoodsTransferPhase::Loaded&&
                    std::count_if(trip.loaded.begin(),trip.loaded.begin()+7,[](int n){return n>0;})>=2) {
                    expected="Physical Food courier";mixed=true;
                }
            }
            if(expected.empty())continue;
            restore_earned(view,source,window,renderer,earned);const auto before=view->world().snapshot();
            const auto routes=view->world().route_refresh_count();
            check(view->courier_inspection_name(courier.id)==expected,
                "Actual earned Goods/Food cargo retained another commodity's user-facing courier name");
            if(expected=="Hemp distributor") {
                control(*view,SDLK_N);check(view->selected_building()==hemp,"Ctrl-N did not select the actual paid Hemp source");
            }
            check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes,
                "Courier naming or source cycling changed goods, targets, reservations or routes");
        }
    }
    check(hemp4&&pottery&&empty_return&&mixed&&hemp_growing&&hemp_stock,
        "Paid source/production/arrival chain did not earn every naming, growing and positive-stock witness");
    t::valid(earned);view->shutdown();
}

void placement_pointer(oe::SandboxView& view,SDL_Renderer* renderer,Point point,Uint32 type) {
    float x=0,y=0;
    check(SDL_RenderCoordinatesToWindow(renderer,float(point.x),float(point.y),&x,&y),
        "Convert actual placement pointer coordinates");
    SDL_Event e{};e.type=type;
    if(type==SDL_EVENT_MOUSE_MOTION){e.motion.x=x;e.motion.y=y;}
    else {e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;}
    event(view,e);
}
Point placement_cell(oe::SandboxView& view,SDL_Renderer* renderer,sim::Cell cell) {
    const auto ground=oe::maps::terrain_ground({unsigned(cell.x),unsigned(cell.y)},1);
    center(view,ground);check(view.render(),"Render actual placement cell after camera movement");
    const auto point=view.camera().world_to_screen(ground);
    check(view.layout().map.contains(point.x,point.y)&&view.pick(point)==cell,
        "Placement witness does not hit its actual source cell");
    placement_pointer(view,renderer,point,SDL_EVENT_MOUSE_MOTION);view.update(0);
    return point;
}
sim::AgriculturePlacementInspection prepared_placement(oe::SandboxView& view,sim::Command command) {
    const auto before=view.world().snapshot();const auto routes=view.world().route_refresh_count();
    const auto* prepared=view.agriculture_placement_inspection();
    check(prepared&&prepared->supported,"Actual field hover lost its prepared World inspection");
    const auto expected=view.world().validate(command);
    check(prepared->validation.accepted==expected.accepted&&prepared->validation.changed==expected.changed&&
        prepared->validation.reason==expected.reason&&prepared->validation.sequence==expected.sequence&&
        prepared->validation.tick==expected.tick&&prepared->validation.diagnostic==expected.diagnostic,
        "Prepared placement disagrees with complete ordinary validation of its actual parent/cell");
    check(prepared->funds==view.world().treasury()&&prepared->cost==view.world().construction_cost(command.type)&&
        prepared->lifetime_bodies==view.world().buildings().size()&&prepared->body_limit==82&&prepared->channel_limit==58,
        "Prepared placement fabricated price, funds or lifetime bounds");
    oe::performance::reset();oe::performance::set_enabled(true);
    for(unsigned n=0;n<3;++n)check(view.agriculture_placement_inspection()==prepared,
        "Prepared read-only getter replaced its observation during an unchanged epoch");
    oe::performance::set_enabled(false);
    for(unsigned n=0;n<static_cast<unsigned>(oe::performance::Counter::Count);++n)
        check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),
            "Prepared placement getter performed World, route or resource work");
    check(view.world().snapshot()==before&&view.world().route_refresh_count()==routes,
        "Reading/comparing placement observations mutated World or routes");
    return *prepared;
}
sim::BuildingId place_food_field(oe::SandboxView& view,SDL_Renderer* renderer,sim::Cell cell,
        sim::BuildingId expected_parent) {
    sim::Command command{sim::CommandType::PlaceOriginalWheatField,cell};
    const auto explicit_parent=view.active_placement_parent();command.building_id=explicit_parent.value_or(sim::BuildingId{});
    const auto point=placement_cell(view,renderer,cell);const auto preview=prepared_placement(view,command);
    check(preview.validation.accepted&&preview.chosen_parent==expected_parent&&preview.requested_parent==explicit_parent,
        "Accepted preview chose another explicit/canonical Food Farm");
    const auto before=view.world().snapshot();const auto children=view.world().agriculture_fields().size();
    click(view,renderer,point);
    const auto id=view.world().building_owner_at(cell);
    check(id&&static_cast<unsigned>(*id)==before.next_building_id&&view.selected_building()==id,
        "Ordinary field click did not publish/select its new paid identity");
    check(view.world().agriculture_fields().size()==children+1&&
        std::any_of(view.world().agriculture_fields().begin(),view.world().agriculture_fields().end(),
            [&](const auto& field){return field.field_id==*id&&field.farm_id==expected_parent;})&&
        view.world().treasury()==before.treasury-preview.cost&&view.world().ticks()==before.ticks&&
        view.world().command_sequence()==before.command_sequence+1&&view.world().couriers().size()==before.couriers.size(),
        "Field click changed its actual parent, price, one-command clock or channel budget");
    check(view.active_placement_parent()==explicit_parent,
        "Programmatic successful field selection silently changed Explicit/Unbound mode");
    return *id;
}
void clear_placement_parent(oe::SandboxView& view,SDL_Renderer* renderer) {
    check(view.render(),"Render real placement parent controls");const auto rect=view.placement_parent_clear_rect();
    check(rect.w>0&&rect.h>0&&view.layout().tool_context.contains(rect.x+rect.w*.5,rect.y+rect.h*.5),
        "Clear parent is not a visible control in the actual tool context");
    click(view,renderer,{rect.x+rect.w*.5,rect.y+rect.h*.5});
    check(!view.active_placement_parent(),"Visible Clear parent did not restore Unbound mode");
}
void explicit_and_unbound_paid_field_context(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize real parent-placement View");
    auto view=empty(source,window,renderer);auto paid=view->world();
    const auto a=t::purchase(paid,sim::CommandType::PlaceOriginalFoodFarm,{90,110});
    const auto b=t::purchase(paid,sim::CommandType::PlaceOriginalFoodFarm,{104,110});
    restore_earned(view,source,window,renderer,paid);control(*view,SDLK_O);view->set_tool(19);
    check(view->active_placement_parent()==a,"User Ctrl-O did not establish the paid Food parent");
    const auto first=place_food_field(*view,renderer,{93,110},a);
    (void)place_food_field(*view,renderer,{93,111},a);
    sim::Command outside{sim::CommandType::PlaceOriginalWheatField,{107,110}};outside.building_id=a;
    const auto point=placement_cell(*view,renderer,outside.cell);const auto preview=prepared_placement(*view,outside);
    check(!preview.validation.accepted&&preview.requested_parent==a&&preview.work_area_count==81&&
        std::find(preview.work_area.begin(),preview.work_area.begin()+preview.work_area_count,sim::Cell{87,107})!=preview.work_area.begin()+preview.work_area_count&&
        std::find(preview.work_area.begin(),preview.work_area.begin()+preview.work_area_count,sim::Cell{95,115})!=preview.work_area.begin()+preview.work_area_count,
        "Explicit refusal lost its true parent or complete neutral Food work area");
    const auto refused=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    click(*view,renderer,point);
    check(view->world().snapshot()==refused&&view->world().route_refresh_count()==routes&&view->active_placement_parent()==a,
        "Rejected placement changed authority, routes or the explicitly selected parent");
    clear_placement_parent(*view,renderer);
    (void)place_food_field(*view,renderer,{93,112},a);
    const auto field_b=place_food_field(*view,renderer,{107,110},b);
    check(!view->active_placement_parent(),"Second canonical placement implicitly bound its auto-selected Field");

    select(*view,renderer,b);oe::sandbox_ui::Rect link{};
    for(unsigned n=0;n<16&&link.h<=0;++n){check(view->render(),"Render genuine Farm Field link");
        link=view->diagnostic_field_link_rect(field_b);if(link.h<=0)scroll_inspector(*view,renderer);}
    check(link.h>0,"Actual paid child link is not visible after bounded Inspector scroll");
    const auto selected=view->world().snapshot();click(*view,renderer,{link.x+link.w*.5,link.y+link.h*.5});view->set_tool(19);
    check(view->selected_building()==field_b&&view->active_placement_parent()==b&&view->world().snapshot()==selected,
        "Genuine user Field-link selection did not bind its own parent neutrally");
    select(*view,renderer,first);view->set_tool(19);
    check(view->active_placement_parent()==a,"User pixel selection of a real child did not select its own parent");
    for(const auto cell:std::array<sim::Cell,5>{{{93,113},{93,114},{93,115},{94,110},{94,111}}})
        (void)place_food_field(*view,renderer,cell,a);
    sim::Command ninth{sim::CommandType::PlaceOriginalWheatField,{94,112}};ninth.building_id=a;
    const auto full_point=placement_cell(*view,renderer,ninth.cell);const auto full=prepared_placement(*view,ninth);
    const auto row=std::find_if(full.parents.begin(),full.parents.begin()+full.parent_count,[&](const auto& parent){return parent.id==a;});
    check(!full.validation.accepted&&full.validation.reason.find("eight")!=std::string::npos&&
        row!=full.parents.begin()+full.parent_count&&row->active_children==8&&row->active_limit==8&&!row->has_capacity,
        "Ninth-field preview hid the actual per-parent8 limit behind a missing-Farm cause");
    const auto full_before=view->world().snapshot();click(*view,renderer,full_point);
    check(view->world().snapshot()==full_before&&view->active_placement_parent()==a,
        "Ninth-field refusal charged funds, changed actors/IDs or lost the explicit full parent");
    clear_placement_parent(*view,renderer);view->set_tool(19);
    (void)placement_cell(*view,renderer,{107,111});
    sim::Command automatic{sim::CommandType::PlaceOriginalWheatField,{107,111}};
    check(prepared_placement(*view,automatic).chosen_parent==b,"Unbound placement did not recover another actual eligible Farm");
    t::valid(view->world());view->shutdown();
}
void placement_families_and_gesture_boundaries(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    auto view=empty(source,window,renderer);auto paid=view->world();
    struct Family {int tool;sim::CommandType owner;sim::Cell cell;sim::BuildingId id{};};
    std::array families{
        Family{19,sim::CommandType::PlaceOriginalFoodFarm,{90,110}},
        Family{17,sim::CommandType::PlaceOriginalHempFarm,{104,110}},
        Family{38,sim::CommandType::PlaceOriginalTeaCuringShed,{114,110}},
        Family{39,sim::CommandType::PlaceOriginalLacquerRefinery,{120,110}},
        Family{40,sim::CommandType::PlaceOriginalSilkwormShed,{126,110}}};
    for(auto& family:families)family.id=t::purchase(paid,family.owner,family.cell);
    const auto second=t::purchase(paid,sim::CommandType::PlaceOriginalFoodFarm,{104,120});
    restore_earned(view,source,window,renderer,paid);const auto before=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    for(const auto& family:families){
        if(family.tool==17)control(*view,SDLK_N);else select(*view,renderer,family.id);
        view->set_tool(family.tool);check(view->active_placement_parent()==family.id,"Real source selection lost its independent tool-family parent");
    }
    for(const auto& family:families){view->set_tool(family.tool);
        const auto point=placement_cell(*view,renderer,{94,120});
        placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_DOWN);key(*view,SDLK_ESCAPE);view->set_tool(family.tool);
        check(view->active_placement_parent()==family.id,"Tool/Escape changed a previously explicit family parent");}
    view->set_tool(17);clear_placement_parent(*view,renderer);
    (void)placement_cell(*view,renderer,{106,110});
    sim::Command hemp{sim::CommandType::PlaceOriginalHempField,{106,110}};
    check(!prepared_placement(*view,hemp).validation.accepted,"Cleared Hemp context silently inferred a Farm from Inspector selection");
    for(const auto& family:families)if(family.tool!=17){view->set_tool(family.tool);
        check(view->active_placement_parent()==family.id,"Clearing Hemp accidentally cleared another field family");}
    view->set_tool(19);check(view->render(),"Render parent cycling control");
    const auto cycle=view->placement_parent_cycle_rect();check(cycle.w>0&&cycle.h>0,"Parent cycle control is not visible");
    click(*view,renderer,{cycle.x+cycle.w*.5,cycle.y+cycle.h*.5});
    check(view->tool()==19&&view->active_placement_parent()==second,"Visible cycle did not retain the tool and choose the next real Farm");
    const sim::Cell cell{107,120};
    for(const double zoom:{1.,2.,4.}){
        for(unsigned n=0;n<3&&view->camera().zoom!=zoom;++n)key(*view,SDLK_Z);
        check(view->camera().zoom==zoom,"Actual placement zoom did not reach1x/2x/4x");
        const auto candidate=placement_cell(*view,renderer,cell);sim::Command command{sim::CommandType::PlaceOriginalWheatField,cell};command.building_id=second;
        check(prepared_placement(*view,command).validation.accepted,"Zoom/pan moved a legal candidate to another source cell");
        for(unsigned boundary=0;boundary<7;++boundary){
            placement_pointer(*view,renderer,candidate,SDL_EVENT_MOUSE_BUTTON_DOWN);
            check(view->input_diagnostic_state().map_pressed,"Actual map press did not arm a field gesture");
            if(boundary==0){const auto ui=view->placement_parent_clear_rect();placement_pointer(*view,renderer,{ui.x+ui.w*.5,ui.y+ui.h*.5},SDL_EVENT_MOUSE_BUTTON_UP);}
            if(boundary==1){SDL_Event focus{};focus.type=SDL_EVENT_WINDOW_FOCUS_LOST;event(*view,focus);focus.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,focus);}
            if(boundary==2){key(*view,SDLK_Z);for(unsigned n=0;n<3&&view->camera().zoom!=zoom;++n)key(*view,SDLK_Z);}
            if(boundary==3){view->set_tool(20);view->set_tool(19);}
            if(boundary==4){oe::SandboxView::PanKeyState pan{};pan.right=true;view->update(.025,pan);}
            if(boundary==5){const auto other=view->camera().world_to_screen(oe::maps::terrain_ground({108,120},1));
                check(view->pick(other)!=cell,"Changed-cell release witness did not move to a different source cell");
                placement_pointer(*view,renderer,other,SDL_EVENT_MOUSE_BUTTON_UP);}
            if(boundary==6){
                float old_x=0,old_y=0;int width=0,height=0;
                check(SDL_RenderCoordinatesToWindow(renderer,float(candidate.x),float(candidate.y),&old_x,&old_y)&&
                    SDL_GetWindowSize(window,&width,&height),"Capture actual pre-resize pointer and window size");
                const auto old_map=view->layout().map;
                check(SDL_SetWindowSize(window,width==1440?1360:1440,height==1000?940:1000),
                    "Resize the actual owned SDL window with a placement press armed");
                // Deliberately do not deliver a resize event: render must discover
                // the real size change and disarm the old pixel-space gesture.
                check(view->render(),"Discover actual window resize through ordinary render");
                check((view->layout().map.w!=old_map.w||view->layout().map.h!=old_map.h)&&
                    !view->input_diagnostic_state().map_pressed&&view->active_placement_parent()==second&&
                    view->world().snapshot()==before&&view->world().route_refresh_count()==routes,
                    "Render-discovered resize retained the press or changed paid authority/parent/routes");
                SDL_Event release{};release.type=SDL_EVENT_MOUSE_BUTTON_UP;release.button.button=SDL_BUTTON_LEFT;
                release.button.x=old_x;release.button.y=old_y;event(*view,release);
            }
            placement_pointer(*view,renderer,candidate,SDL_EVENT_MOUSE_BUTTON_UP);view->update(0);
            check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes&&
                !view->input_diagnostic_state().map_pressed&&view->active_placement_parent()==second&&view->paused(),
                "UI/focus/zoom/tool/pan cancellation placed a Field, changed clock/routes or erased explicit parent");
            (void)placement_cell(*view,renderer,cell);
        }
    }
    toolbar(*view,renderer,oe::sandbox_ui::Action::Speed4);toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);
    for(unsigned n=0;n<3;++n){check(view->render(),"Read prepared field while running without elapsed time");(void)view->agriculture_placement_inspection();}
    check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes&&!view->paused()&&view->simulation_speed()==4,
        "Prepared observations changed the running clock, speed or World authority");
    toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);view->shutdown();
}
void real_grower_claim_revalidates_held_placement(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    auto view=empty(source,window,renderer);auto earned=view->world();constexpr std::array<std::size_t,1> crops{0};
    const auto city=t::build(earned,crops);(void)t::crop(earned,city.farm,0,{95,115});
    const auto channel=t::q::farm(earned,city.farm).courier_id;std::optional<sim::Cell> candidate;
    t::until(earned,[&]{const auto& actor=earned.courier(channel);
        if(actor.phase==sim::CourierPhase::IdleAtWorkshop||actor.route_pending||actor.edge_progress||actor.path_vertex+1>=actor.path.size())return false;
        const auto next=actor.path[actor.path_vertex+1];sim::Command command{sim::CommandType::PlaceOriginalWheatField,next};command.building_id=city.farm;
        if(!earned.validate(command).accepted)return false;candidate=next;return true;
    },"Paid physical Grower never approached a genuinely free admissible Field cell");
    restore_earned(view,source,window,renderer,earned);control(*view,SDLK_O);view->set_tool(19);
    const auto point=placement_cell(*view,renderer,*candidate);sim::Command command{sim::CommandType::PlaceOriginalWheatField,*candidate};command.building_id=city.farm;
    check(prepared_placement(*view,command).validation.accepted,"Pre-edge candidate was not genuinely admissible");
    placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_DOWN);
    view->tick_once();const auto& begun=view->world().courier(channel);
    check(begun.edge_progress>0&&begun.path_vertex+1<begun.path.size()&&begun.path[begun.path_vertex+1]==*candidate,
        "Normal tick did not earn the actual begun-edge claim used by the stale-preview test");
    placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_MOTION);view->update(0);
    const auto blocked=prepared_placement(*view,command);
    check(!blocked.validation.accepted&&blocked.validation.reason.find("Food Grower")!=std::string::npos,
        "Fresh observation ignored a physical Grower claim earned after pointer-down");
    const auto before_release=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_UP);view->update(0);
    check(view->world().snapshot()==before_release&&view->world().route_refresh_count()==routes&&view->active_placement_parent()==city.farm,
        "Held placement used its stale admission, charged funds or rewrote the begun Grower edge");
    for(unsigned n=1;n<5;++n)view->tick_once();
    const auto& current=view->world().courier(channel);
    check(current.path.at(current.path_vertex)==*candidate,"Real five-tick edge did not reach its current-cell claim");
    const auto current_point=placement_cell(*view,renderer,*candidate);
    const auto current_preview=prepared_placement(*view,command);
    check(!current_preview.validation.accepted&&current_preview.validation.reason.find("Food Grower")!=std::string::npos,
        "Current physical Grower cell became available after its begun edge completed");
    const auto current_before=view->world().snapshot();const auto current_routes=view->world().route_refresh_count();
    click(*view,renderer,current_point);
    check(view->world().snapshot()==current_before&&view->world().route_refresh_count()==current_routes&&view->active_placement_parent()==city.farm,
        "Current-cell construction refusal moved or replaced the genuine Grower");
    t::valid(view->world());view->shutdown();
}
void shore_controls_and_real_pump_guidance(t::Fixture& graphics_source,SDL_Window* window,SDL_Renderer* renderer) {
    t::Fixture source;constexpr sim::Cell pump_cell{85,92},quay_cell{100,103};
    // Independent immutable source geography, before World creation. No saved
    // actor, population, inventory, water cache or work is injected.
    for(const auto origin:{pump_cell,quay_cell})for(const auto cell:oe::original::pump_geometry(origin,0).water)
        source.raw.at(std::size_t(cell.y)*228U+std::size_t(cell.x))=4U;
    source.rebind_source();fs::copy(graphics_source.root.data/"DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/t::f::map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    auto view=empty(source,window,renderer);const auto before=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    for(const auto tool:{47,49}){
        const auto origin=tool==47?pump_cell:quay_cell;
        view->set_tool(tool);
        for(std::uint8_t orientation=0;orientation<4;++orientation){
            for(const double zoom:{1.,2.,4.}){
                for(unsigned n=0;n<3&&view->camera().zoom!=zoom;++n)key(*view,SDLK_Z);
                (void)placement_cell(*view,renderer,origin);
                const auto* shown=view->shore_placement_inspection();
                check(shown&&shown->supported&&shown->orientation==orientation,"Normal shore hover lost its actual orientation observation");
                sim::Command c{tool==47?sim::CommandType::PlaceIrrigationPump:sim::CommandType::PlaceOriginalFishingQuay,origin};c.orientation=orientation;
                const auto actual=view->world().validate(c);const auto expected=view->world().inspect_shore_placement(c);
                check(shown->validation.accepted==actual.accepted&&shown->validation.reason==actual.reason&&
                    shown->validation.diagnostic==actual.diagnostic&&shown->cell_count==expected.cell_count&&
                    shown->first_failure_cell==expected.first_failure_cell&&shown->cost==view->world().construction_cost(c.type)&&shown->funds==before.treasury,
                    "Prepared shore preview differs from complete ordinary World validation");
                std::size_t bodies=0,water=0,land=0,dock=0,seeds=0,failed=0;
                for(std::size_t n=0;n<shown->cell_count;++n){const auto& cell=shown->cells[n];const auto& reference=expected.cells[n];
                    check(cell.cell==reference.cell&&cell.roles==reference.roles&&cell.required==reference.required&&
                        cell.evaluated==reference.evaluated&&cell.passed==reference.passed&&cell.failed==reference.failed&&
                        cell.raw==reference.raw&&cell.height==reference.height&&cell.owner==reference.owner,
                        "Prepared shore cell roles/results came from another candidate or camera epoch");
                    bodies+=cell.has_role(sim::ShoreCellRole::Body);water+=cell.has_role(sim::ShoreCellRole::Water);
                    land+=cell.has_role(sim::ShoreCellRole::Land);dock+=cell.has_role(sim::ShoreCellRole::Dock);seeds+=cell.has_role(sim::ShoreCellRole::Seed);failed+=cell.failed!=0;
                    check(!(cell.failed&~cell.evaluated)&&!(cell.passed&cell.failed),"Unknown shore predicate was displayed as a failed or successful evaluation");
                    if(cell.roles==static_cast<std::uint16_t>(sim::ShoreCellRole::Seed))check(!cell.required&&!cell.failed,"Outflow-only cell acquired fake construction requirements");
                }
                check(bodies==4&&water==8&&land==2&&(tool==47?seeds==4&&dock==0:dock==1),"Complete shore role geometry was omitted from the current preview");
                check(orientation?(!actual.accepted&&failed&&shown->first_failure_cell):actual.accepted,
                    "Independent north-water shoreline did not distinguish its legal and invalid rotations");
                std::string context;for(const auto& row:view->tool_context_lines())context+=row+" ";
                check(context.find("Orientation: "+std::to_string(orientation)+"/3")!=std::string::npos,
                    "Normal shore controls do not explain their current orientation");
                oe::performance::reset();oe::performance::set_enabled(true);
                for(unsigned n=0;n<3;++n)check(view->shore_placement_inspection()==shown,"Unchanged shore getter replaced its prepared observation");
                oe::performance::set_enabled(false);
                for(unsigned n=0;n<static_cast<unsigned>(oe::performance::Counter::Count);++n)
                    check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Shore getter performed World, route or resource work");
            }
            key(*view,SDLK_R);
        }
    }
    check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes,"Shore rotation/zoom/pan changed paid World or routes");
    view->set_tool(47);const auto old=placement_cell(*view,renderer,pump_cell);
    placement_pointer(*view,renderer,old,SDL_EVENT_MOUSE_BUTTON_DOWN);key(*view,SDLK_R);
    placement_pointer(*view,renderer,old,SDL_EVENT_MOUSE_BUTTON_UP);view->update(0);
    check(view->world().snapshot()==before&&!view->input_diagnostic_state().map_pressed,"Shore orientation change executed an old armed placement");
    for(unsigned n=0;n<3;++n)key(*view,SDLK_R);
    for(const auto tool:{47,49}){
        view->set_tool(tool);const auto candidate=placement_cell(*view,renderer,tool==47?pump_cell:quay_cell);
        placement_pointer(*view,renderer,candidate,SDL_EVENT_MOUSE_BUTTON_DOWN);
        float old_x=0,old_y=0;int width=0,height=0;
        check(view->input_diagnostic_state().map_pressed&&
            SDL_RenderCoordinatesToWindow(renderer,float(candidate.x),float(candidate.y),&old_x,&old_y)&&
            SDL_GetWindowSize(window,&width,&height),"Capture actual armed shore pointer before resize");
        const auto old_map=view->layout().map;
        check(SDL_SetWindowSize(window,width==1440?1360:1440,height==1000?940:1000),"Resize actual shore placement window");
        // No synthetic resize event: normal render discovers the changed size.
        check(view->render()&&(view->layout().map.w!=old_map.w||view->layout().map.h!=old_map.h)&&
            !view->input_diagnostic_state().map_pressed,"Render-discovered shore resize retained its armed gesture");
        SDL_Event release{};release.type=SDL_EVENT_MOUSE_BUTTON_UP;release.button.button=SDL_BUTTON_LEFT;
        release.button.x=old_x;release.button.y=old_y;event(*view,release);view->update(0);
        check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes&&view->paused()&&
            !view->input_diagnostic_state().map_pressed,"Old shore pointer release after resize changed paid authority/routes/clock");
    }
    view->set_tool(47);
    const auto legal=placement_cell(*view,renderer,pump_cell);const auto cost=view->world().construction_cost(sim::CommandType::PlaceIrrigationPump);
    click(*view,renderer,legal);const auto pump=view->world().building_owner_at(pump_cell);
    check(pump&&view->world().treasury()==before.treasury-cost&&view->world().buildings().size()==before.buildings.size()+1,
        "Actual valid shore preview did not publish exactly one paid complete Pump");
    const auto after_pump=view->world().snapshot();view->set_tool(49);
    const auto legal_quay=placement_cell(*view,renderer,quay_cell);const auto quay_cost=view->world().construction_cost(sim::CommandType::PlaceOriginalFishingQuay);
    check(view->shore_placement_inspection()&&view->shore_placement_inspection()->validation.accepted,
        "Independent actual Quay source geometry was refused after the separate paid Pump");
    click(*view,renderer,legal_quay);const auto quay=view->world().building_owner_at(quay_cell);
    check(quay&&quay!=pump&&view->world().treasury()==after_pump.treasury-quay_cost&&
        view->world().buildings().size()==after_pump.buildings.size()+1&&view->world().fishing_state()->quays.size()==1,
        "Actual valid shore preview did not publish exactly one paid complete Quay");
    view->shutdown();

    view=empty(source,window,renderer);auto earned=view->world();(void)t::build(earned);
    t::until(earned,[&]{return earned.unemployed_workers()>=10;},"Pump guidance needs genuinely earned spare shared workers");
    for(int y=93;y<=109;++y)if(!earned.road_cell({87,y}))t::f::buy(earned,{sim::CommandType::PlaceRoad,{87,y}});
    if(!earned.road_cell({88,109}))t::f::buy(earned,{sim::CommandType::PlaceRoad,{88,109}});
    const auto staffed=t::purchase(earned,sim::CommandType::PlaceIrrigationPump,pump_cell);
    check(earned.workers_assigned(staffed)>0,"Paid Pump guidance case has no actual positive staffing");
    restore_earned(view,source,window,renderer,earned);select(*view,renderer,staffed);
    auto text=lower(document(*view));
    check(text.find("build paid ditches")!=std::string::npos&&text.find("finished output")==std::string::npos,
        "Staffed Pump without outflow ditches gave stock/output guidance");
    std::vector<sim::Cell> network;for(int x=85;x<=106;++x)network.push_back({x,94});
    check(earned.execute_irrigation_batch(network).accepted,"Actual paid guidance ditch batch was refused");
    restore_earned(view,source,window,renderer,earned);select(*view,renderer,staffed);text=lower(document(*view));
    check(text.find("next water update")!=std::string::npos&&text.find("finished output")==std::string::npos,
        "New paid Pump/ditches falsely promised instant water or finished inventory");
    t::until(earned,[&]{return earned.irrigation_ditch_wet(network.front());},"Actual staffed Pump never reached its real supply phase");
    restore_earned(view,source,window,renderer,earned);select(*view,renderer,staffed);text=lower(document(*view));
    check(text.find("keep the pump operating")!=std::string::npos&&text.find("finished output")==std::string::npos,
        "Supplying Pump did not explain its real connected-water operation");
    view->shutdown();
}
using ProductionAction=oe::SandboxView::ProductionAction;
oe::SandboxView::ProductionControl production_control(const oe::SandboxView& view,ProductionAction action,
        std::optional<sim::BuildingId> target={}) {
    const auto controls=view.production_controls();const auto found=std::find_if(controls.begin(),controls.end(),[&](const auto& c){return c.action==action&&c.target==target;});
    check(found!=controls.end(),"Selected paid owner's prepared Inspector action is absent");return *found;
}
oe::sandbox_ui::Rect production_rect(oe::SandboxView& view,SDL_Renderer* renderer,ProductionAction action,
        std::optional<sim::BuildingId> target={}) {
    const auto panel=view.layout().panel;float x=0,y=0;
    check(SDL_RenderCoordinatesToWindow(renderer,float(panel.x+12),float(panel.y+50),&x,&y),"Convert real production Inspector scroll position");
    SDL_Event top{};top.type=SDL_EVENT_MOUSE_WHEEL;top.wheel.y=1000;top.wheel.mouse_x=x;top.wheel.mouse_y=y;event(view,top);view.update(0);
    for(unsigned n=0;n<80;++n){check(view.render(),"Render actual production action row");
        const auto rect=view.production_action_rect(action,target);if(rect.h>0&&rect.w>0){
            check(rect.x>=panel.x&&rect.y>=panel.y&&rect.x+rect.w<=panel.x+panel.w&&rect.y+rect.h<=panel.y+panel.h,
                "Visible production action escapes its real Inspector aperture");return rect;}
        scroll_inspector(view,renderer);
    }
    throw std::runtime_error("Prepared production action never became a complete visible mouse row");
}
void production_click(oe::SandboxView& view,SDL_Renderer* renderer,ProductionAction action,
        std::optional<sim::BuildingId> target={}) {
    (void)production_control(view,action,target);const auto r=production_rect(view,renderer,action,target);
    click(view,renderer,{r.x+r.w*.5,r.y+r.h*.5});
}
void mouse_food_tool(oe::SandboxView& view,SDL_Renderer* renderer,oe::sandbox_ui::Action action) {
    tool_group(view,renderer,action==oe::sandbox_ui::Action::OriginalSaltMine?oe::sandbox_ui::ToolGroup::Materials:
        action==oe::sandbox_ui::Action::OriginalHuntersTent?oe::sandbox_ui::ToolGroup::Agriculture:oe::sandbox_ui::ToolGroup::FoodLogistics);
    for(std::size_t n=0;n<view.layout().tool_pages;++n){
        if(std::any_of(view.layout().buttons.begin(),view.layout().buttons.end(),[&](const auto& b){return b.action==action;})){toolbar(view,renderer,action);return;}
        if(n+1<view.layout().tool_pages)toolbar(view,renderer,oe::sandbox_ui::Action::ToolPageNext);
    }
    throw std::runtime_error("Normal production pages lost their tool");
}
void mouse_recipes_and_owner_routes(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    constexpr std::array grades{ProductionAction::Grade1,ProductionAction::Grade2,ProductionAction::Grade3,ProductionAction::Grade4,ProductionAction::Grade5};
    for(const auto size:std::array<std::array<int,2>,3>{{{900,600},{1680,960},{1920,1080}}}){
        check(SDL_SetWindowSize(window,size[0],size[1]),"Resize real recipe Inspector window");auto view=empty(source,window,renderer);
        auto paid=view->world();const auto city=t::build(paid);restore_earned(view,source,window,renderer,paid);
        select(*view,renderer,city.mill);toolbar(*view,renderer,oe::sandbox_ui::Action::Speed4);toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);
        check(!view->paused()&&view->simulation_speed()==4,"Choose running4x clock before mouse-only recipe navigation");
        for(std::size_t n=0;n<grades.size();++n){const auto before=view->world().snapshot();const auto routes=view->world().route_refresh_count();
            auto expected=view->world();check(expected.execute(sim::set_mill_recipe(city.mill,static_cast<std::uint8_t>(n+1))).accepted,"Ordinary paid Mill refused selected grade");
            check(production_control(*view,grades[n]).enabled,"Paid Rule41 Mill grade control is disabled");production_click(*view,renderer,grades[n]);
            check(view->world().snapshot()==expected.snapshot()&&view->world().processed_food_state()->stocks==before.processed_food->stocks&&
                view->world().snapshot().couriers==before.couriers&&view->world().ticks()==before.ticks&&view->world().route_refresh_count()==routes&&
                !view->paused()&&view->simulation_speed()==4,"Recipe mouse row created Food/work, changed routes/clock, or selected another grade");
            std::vector<oe::sandbox_ui::Rect> visible;
            for(const auto& control:view->production_controls()){const auto r=view->production_action_rect(control.action,control.target);if(r.h<=0)continue;
                for(const auto& other:visible)check(!(r.x<other.x+other.w&&r.x+r.w>other.x&&r.y<other.y+other.h&&r.y+r.h>other.y),"Production mouse rows overlap at actual window density");visible.push_back(r);}
        }
        const auto stale=production_rect(*view,renderer,ProductionAction::Grade1);const auto before_resize=view->world().snapshot();
        float old_x=0,old_y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(stale.x+stale.w*.5),float(stale.y+stale.h*.5),&old_x,&old_y),"Capture actual recipe action pointer");
        placement_pointer(*view,renderer,{stale.x+stale.w*.5,stale.y+stale.h*.5},SDL_EVENT_MOUSE_BUTTON_DOWN);
        check(SDL_SetWindowSize(window,size[0]+16,size[1]+16)&&view->render(),"Discover real resize with an Inspector recipe press held");
        SDL_Event old_release{};old_release.type=SDL_EVENT_MOUSE_BUTTON_UP;old_release.button.button=SDL_BUTTON_LEFT;
        old_release.button.x=old_x;old_release.button.y=old_y;event(*view,old_release);view->update(0);
        check(view->world().snapshot()==before_resize&&!view->paused()&&view->simulation_speed()==4,
            "Old Inspector pointer release after resize executed a recipe or changed chosen clock");
        check(SDL_SetWindowSize(window,size[0],size[1])&&view->render(),"Restore actual recipe test aperture");
        toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);select(*view,renderer,city.warehouse1);auto expected=view->world();
        check(expected.execute(sim::set_warehouse_food_route(city.warehouse1,sim::WarehouseFoodRouteMode::Relay,city.warehouse2)).accepted,"Ordinary acyclic Warehouse policy refused");
        production_click(*view,renderer,ProductionAction::WarehouseRelay,city.warehouse2);
        check(view->world().snapshot()==expected.snapshot(),"Targeted Warehouse mouse action selected another paid relay");
        select(*view,renderer,city.warehouse2);const auto before_cycle=view->world().snapshot();
        const auto cycle=production_control(*view,ProductionAction::WarehouseRelay,city.warehouse1);
        check(!cycle.enabled&&cycle.reason.find("cycle")!=std::string::npos,"Cyclic targeted Warehouse row did not retain the real refusal");
        production_click(*view,renderer,ProductionAction::WarehouseRelay,city.warehouse1);
        check(view->world().snapshot()==before_cycle,"Disabled cyclic Warehouse mouse row changed authority");
        toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);
        const auto stable=view->world().snapshot();const auto routes=view->world().route_refresh_count();
        oe::performance::reset();oe::performance::set_enabled(true);
        for(unsigned n=0;n<3;++n){(void)view->production_controls();(void)view->production_action_rect(ProductionAction::WarehouseMarkets);(void)view->inspection_lines();}
        oe::performance::set_enabled(false);for(unsigned n=0;n<static_cast<unsigned>(oe::performance::Counter::Count);++n)
            check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Prepared production controls performed World or navigation work");
        check(view->world().snapshot()==stable&&view->world().route_refresh_count()==routes&&!view->paused()&&view->simulation_speed()==4,
            "Read-only production layout/getters changed paid state or running speed");view->shutdown();
    }
}
void mouse_shop_binding_and_precise_mine_quota(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize real processing placement window");auto view=empty(source,window,renderer);
    auto paid=view->world();const auto market=t::purchase(paid,sim::CommandType::PlaceMarket,{97,110});restore_earned(view,source,window,renderer,paid);
    select(*view,renderer,market);mouse_food_tool(*view,renderer,oe::sandbox_ui::Action::OriginalFoodShop);
    constexpr std::array<sim::Cell,8> adjacent{{{95,109},{95,110},{98,109},{98,110},{96,108},{97,108},{96,111},{97,111}}};
    const auto before=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    for(const auto cell:adjacent){(void)placement_cell(*view,renderer,cell);const auto* info=view->processing_placement_inspection();
        const sim::Command command{sim::CommandType::PlaceOriginalFoodShop,cell};const auto actual=view->world().validate(command);
        check(info&&info->supported&&info->chosen_parent==market&&info->focused_market==market&&info->adjacent_count==8&&
            info->validation.accepted==actual.accepted&&info->validation.reason==actual.reason,"Shop hover changed actual automatic parent or full validation");
        for(const auto position:adjacent)check(std::find(info->adjacent_positions.begin(),info->adjacent_positions.begin()+info->adjacent_count,position)!=info->adjacent_positions.begin()+info->adjacent_count,
            "Shop preview omitted an actual2x2 cardinal origin around its paid1x1 Market");
    }
    check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes,"Shop origins/parent hover reserved or purchased gameplay");
    auto point=placement_cell(*view,renderer,adjacent.front());placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_DOWN);
    mouse_food_tool(*view,renderer,oe::sandbox_ui::Action::OriginalMill);mouse_food_tool(*view,renderer,oe::sandbox_ui::Action::OriginalFoodShop);
    placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_UP);view->update(0);
    check(view->world().snapshot()==before&&!view->input_diagnostic_state().map_pressed,"Changed processing tool reused a stale Shop press");
    point=placement_cell(*view,renderer,adjacent.front());placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_DOWN);
    float old_x=0,old_y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(point.x),float(point.y),&old_x,&old_y)&&SDL_SetWindowSize(window,1360,940),"Resize armed real Shop gesture");
    check(view->render()&&!view->input_diagnostic_state().map_pressed,"Render-discovered resize retained armed Shop parent");
    SDL_Event release{};release.type=SDL_EVENT_MOUSE_BUTTON_UP;release.button.button=SDL_BUTTON_LEFT;release.button.x=old_x;release.button.y=old_y;event(*view,release);view->update(0);
    check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes,"Old resized Shop release changed funds, IDs or binding");
    point=placement_cell(*view,renderer,adjacent.front());auto expected=view->world();check(expected.execute({sim::CommandType::PlaceOriginalFoodShop,adjacent.front()}).accepted,"Independent paid Shop command refused");
    click(*view,renderer,point);check(view->world().snapshot()==expected.snapshot()&&view->world().food_processing_state()->shops.front().market_id==market,
        "Normal mouse Shop purchase did not retain its displayed actual Market");
    const auto bound=view->world().snapshot();(void)placement_cell(*view,renderer,adjacent.back());const auto* blocked=view->processing_placement_inspection();
    check(blocked&&!blocked->validation.accepted&&!blocked->chosen_parent&&blocked->explanation.find("already bound")!=std::string::npos,
        "Bound Market preview silently changed parents or hid its exact binding refusal");
    click(*view,renderer,view->camera().world_to_screen(oe::maps::terrain_ground({unsigned(adjacent.back().x),unsigned(adjacent.back().y)},1)));
    check(view->world().snapshot()==bound,"Bound Shop refusal changed purchases, funds or immutable Market binding");view->shutdown();
    view=empty(source,window,renderer);mouse_food_tool(*view,renderer,oe::sandbox_ui::Action::OriginalSaltMine);
    for(const sim::Cell cell:std::array<sim::Cell,2>{{{115,110},{115,113}}}){point=placement_cell(*view,renderer,cell);auto purchase=view->world();
        check(purchase.execute({sim::CommandType::PlaceOriginalSaltMine,cell}).accepted,"Ordinary source-qualified Mine purchase refused");
        click(*view,renderer,point);check(view->world().snapshot()==purchase.snapshot(),"Normal mouse Mine purchase lost its exact paid geometry/cost/IDs");}
    const sim::Cell third{115,116};point=placement_cell(*view,renderer,third);
    const auto* mine=view->processing_placement_inspection();const auto unchanged=view->world().snapshot();
    check(mine&&!mine->validation.accepted&&mine->lifetime_purchases==2&&mine->purchase_limit==2&&mine->salt_deposit==16&&mine->funds>mine->cost&&
        mine->explanation.find("Salt Mine lifetime purchase quota reached (2/2)")!=std::string::npos,"Third Mine hid actual lifetime quota behind Funds or finite deposit");
    click(*view,renderer,point);check(view->world().snapshot()==unchanged,"Third Mine mouse refusal changed authority");view->shutdown();
}
void loaded_shop_route_mouse(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer,sim::World earned,const t::Scene& city) {
    const auto actor=t::channel(earned,city.shop,sim::CourierRole::OriginalMealsToHouse);
    t::until(earned,[&]{return std::any_of(earned.processed_food_state()->trips.begin(),earned.processed_food_state()->trips.end(),[&](const auto& trip){
        return trip.source==city.shop&&trip.target==city.market&&trip.phase==sim::OriginalGoodsTransferPhase::Loaded&&
            trip.loaded[11]>trip.delivered[11]+trip.returned[11]&&earned.courier(actor).edge_progress>0;});},"Mouse route test never earned a genuinely begun loaded Shop→Market trip");
    auto view=empty(source,window,renderer);restore_earned(view,source,window,renderer,earned);select(*view,renderer,city.shop);
    const auto before=view->world().snapshot();const auto trip=t::trip(view->world(),actor);
    const auto dispatches=view->world().advanced_food_logistics_state()->dispatches;const auto routes=view->world().route_refresh_count();auto expected=view->world();
    check(expected.execute(sim::set_shop_meal_route(city.shop,sim::ShopMealRouteMode::DirectHouse)).accepted,"Ordinary future Shop policy refused");
    production_click(*view,renderer,ProductionAction::ShopDirectHouse);
    check(view->world().snapshot()==expected.snapshot()&&view->world().snapshot().couriers==before.couriers&&t::trip(view->world(),actor)==trip&&
        view->world().advanced_food_logistics_state()->dispatches==dispatches&&view->world().route_refresh_count()==routes,
        "Future Shop mouse policy rewrote actual loaded cargo, destination, begun edge or return reservation");
    const auto text=document(*view);
    check(text.find("Future meals from Shop #"+std::to_string(static_cast<unsigned>(city.shop))+": direct occupied House")!=std::string::npos&&
        text.find("Permanent parent Market #"+std::to_string(static_cast<unsigned>(city.market)))!=std::string::npos&&
        text.find("Existing trip target #"+std::to_string(static_cast<unsigned>(city.market))+" | carried Dinners grade5 "+
            std::to_string(trip.loaded[11]-trip.delivered[11]-trip.returned[11]))!=std::string::npos,
        "Loaded Shop Inspector failed to distinguish future direct route from permanent parent identity");
    const auto saved=view->world().snapshot();view->save_now();view->tick_once();view->load_now();
    check(view->world().snapshot()==saved,"Loaded Shop future-route F5/F9 changed physical trip or selected future policy");
    auto continued=view->world();const auto received=t::stock(continued,city.market).received[11];
    t::until(continued,[&]{return t::trip(continued,actor).phase==sim::OriginalGoodsTransferPhase::Completed;},"Old loaded Shop trip did not reach its original paid Market");
    check(t::trip(continued,actor).target==city.market&&t::stock(continued,city.market).received[11]==received+static_cast<std::uint64_t>(trip.loaded[11]),
        "New future policy redirected or double-credited the old actual Shop delivery");
    t::until(continued,[&]{const auto& next=t::trip(continued,actor);return next.transfer.sequence>trip.transfer.sequence&&
        next.phase==sim::OriginalGoodsTransferPhase::Loaded&&sim::original_house_kind(continued.building(next.target).kind);},
        "Mouse-selected future Shop policy never applied to a genuine later House trip");t::valid(continued);view->shutdown();
}
void mouse_gateway_prepayment_and_physical_arrival(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize real supplement Inspector window");auto view=empty(source,window,renderer);auto paid=view->world();
    constexpr std::array<std::size_t,3> crops{0,1,3};const auto city=t::p::build(paid,crops);
    const auto mine=t::purchase(paid,sim::CommandType::PlaceOriginalSaltMine,{115,110});
    const auto gateway=t::purchase(paid,sim::CommandType::PlaceWarehouse,{113,1});
    const auto interior=t::purchase(paid,sim::CommandType::PlaceWarehouse,{128,116});
    for(int y=3;y<=105;++y)t::f::buy(paid,{sim::CommandType::PlaceRoad,{114,y}});
    for(int x=95;x<114;++x)t::f::buy(paid,{sim::CommandType::PlaceRoad,{x,105}});
    for(int y=106;y<109;++y)t::f::buy(paid,{sim::CommandType::PlaceRoad,{95,y}});
    for(int x=133;x<=138;++x)t::f::buy(paid,{sim::CommandType::PlaceRoad,{x,109}});
    const auto other_mill=t::purchase(paid,sim::CommandType::PlaceOriginalMill,{137,110});
    check(paid.salt_spices_meals_state()->bindings.empty()&&paid.ticks()==0&&!paid.total_population(),"Gateway fixture granted a license, people or clock");
    restore_earned(view,source,window,renderer,paid);select(*view,renderer,city.mill);
    const auto untouched=view->world().snapshot();production_click(*view,renderer,ProductionAction::ChooseGateway);
    select(*view,renderer,other_mill);select(*view,renderer,gateway);
    for(const auto& control:view->production_controls())check(control.action!=ProductionAction::BindGateway||control.target!=city.mill,
        "Changing the selected Mill retained a stale pending gateway owner");
    check(view->world().snapshot()==untouched,"Choosing a gateway context created a license or changed World authority");
    select(*view,renderer,city.mill);production_click(*view,renderer,ProductionAction::ChooseGateway);select(*view,renderer,interior);
    const auto invalid=production_control(*view,ProductionAction::BindGateway,city.mill);
    const auto actual=view->world().validate(sim::configure_supplement_import(city.mill,interior));
    check(!invalid.enabled&&!actual.accepted&&invalid.reason==actual.reason,"Interior Warehouse row hid its actual source-boundary refusal");
    production_click(*view,renderer,ProductionAction::BindGateway,city.mill);
    check(view->world().snapshot()==untouched,"Disabled interior gateway click spent license Funds or changed binding");
    select(*view,renderer,gateway);auto expected=view->world();
    check(expected.execute(sim::configure_supplement_import(city.mill,gateway)).accepted,"Actual paid boundary gateway was refused");
    production_click(*view,renderer,ProductionAction::BindGateway,city.mill);
    check(view->world().snapshot()==expected.snapshot()&&view->world().treasury()==untouched.treasury-40&&
        view->world().supplement_status(city.mill).gateway==gateway,"Gateway mouse confirmation bound another Mill/Warehouse or skipped40 Funds");
    select(*view,renderer,city.mill);const auto unstaffed=view->world().snapshot();
    check(!production_control(*view,ProductionAction::ImportSpices).enabled,"Unstaffed Mill allowed a prepaid physical order");
    production_click(*view,renderer,ProductionAction::ImportSpices);
    check(view->world().snapshot()==unstaffed,"Disabled unstaffed Spices click created payment, stock or a trip");
    auto earned=view->world();t::until(earned,[&]{return earned.validate(sim::import_spices(city.mill)).accepted;},"Paid immigration never enabled actual source/gateway import");
    restore_earned(view,source,window,renderer,earned);select(*view,renderer,city.mill);const auto before_order=view->world().snapshot();expected=view->world();
    check(expected.execute(sim::import_spices(city.mill)).accepted,"Actual staffed import refused");production_click(*view,renderer,ProductionAction::ImportSpices);
    check(view->world().snapshot()==expected.snapshot()&&view->world().treasury()==before_order.treasury-12&&
        t::supplements(view->world(),city.mill).amounts[1]==0&&view->world().salt_spices_meals_state()->orders.size()==1,
        "Spices mouse order skipped one-time prepayment or credited stock before actual return");
    const auto ordered=view->world().snapshot();check(!production_control(*view,ProductionAction::ImportSpices).enabled,"Live Caravan allowed a duplicate order");
    production_click(*view,renderer,ProductionAction::ImportSpices);check(view->world().snapshot()==ordered,"Disabled live-Caravan click charged twice or discarded its reservation");
    select(*view,renderer,other_mill);const auto global=view->world().supplement_status(other_mill);
    check(global.external_spices_remaining==14&&global.import_funds_spent==12&&!global.gateway&&
        !production_control(*view,ProductionAction::ImportSpices).enabled,"Switching Mill reset global finite Spices offer or borrowed another owner's gateway");
    check(document(*view).find("Citywide Spices offer remaining: 14 portions / 7 orders; citywide prepayments 12 Funds")!=std::string::npos,
        "Second Mill Inspector relabelled the shared finite Spices offer as a fresh private allowance");
    const auto observed=view->world().snapshot();select(*view,renderer,city.mill);
    check(view->world().snapshot()==observed,"Inspecting a second Mill changed paid order or global finite supply");
    earned=view->world();t::until(earned,[&]{return earned.salt_spices_meals_state()->orders.front().boundary_tick.has_value();},"Actual prepaid Caravan never loaded at real boundary arrival");
    check(!earned.salt_spices_meals_state()->orders.front().completed_tick&&t::supplements(earned,city.mill).amounts[1]==0&&
        earned.supplement_status(city.mill).physical_cargo>=2,"Boundary load was presented as accepted Mill stock");
    restore_earned(view,source,window,renderer,earned);select(*view,renderer,city.mill);const auto loaded=view->world().snapshot();view->save_now();view->tick_once();view->load_now();
    check(view->world().snapshot()==loaded,"Loaded actual Caravan Inspector F5/F9 changed cargo, order, reservation or payment");
    t::until(earned,[&]{return earned.salt_spices_meals_state()->orders.front().completed_tick.has_value();},"Loaded Caravan never physically returned to its paid Mill");
    check(t::supplements(earned,city.mill).first_received[1]&&t::supplements(earned,city.mill).received[1]==2&&
        t::supplements(earned,city.mill).amounts[1]==2&&earned.supplement_status(city.mill).gateway==gateway,
        "Actual Spices return did not credit exactly its own paid Mill receipt");
    t::until(earned,[&]{return t::supplements(earned,city.mill).first_received[0].has_value();},"Paid staffed Mine never physically delivered Salt to the licensed Mill");
    check(t::supplements(earned,city.mill).first_received[0]->source==mine,"Salt receipt borrowed a different origin");
    restore_earned(view,source,window,renderer,earned);select(*view,renderer,city.mill);
    const auto final=view->world().snapshot();for(const auto& control:view->production_controls())
        check(control.action!=ProductionAction::BindGateway,"Permanent paid gateway binding exposed reassignment");
    check(document(*view).find("Permanent gateway Warehouse #"+std::to_string(static_cast<unsigned>(gateway)))!=std::string::npos&&
        !view->world().validate(sim::configure_supplement_import(city.mill,interior)).accepted&&view->world().snapshot()==final,
        "Permanent binding inspection lost its owner or changed license, order or received supplements");t::valid(earned);view->shutdown();
}

using VisualDiagnostic=oe::SandboxView::AgricultureVisualDiagnostic;
using VisualSurface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
using VisualColour=std::array<std::uint8_t,4>;
VisualDiagnostic building_visual(const oe::SandboxView& view,sim::BuildingId id) {
    const auto rows=view.agriculture_visual_diagnostics();
    const auto row=std::find_if(rows.begin(),rows.end(),[&](const auto& value){
        return value.domain==VisualDiagnostic::Domain::Building&&value.id==static_cast<std::uint64_t>(id);});
    check(row!=rows.end(),"A paid Rule41 building has no actual cached display diagnostic");return *row;
}
VisualSurface visual_pixels(oe::SandboxView& view,SDL_Renderer* renderer) {
    int w=0,h=0;check(SDL_GetCurrentRenderOutputSize(renderer,&w,&h),"Read current visual-test output aperture");
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> target(
        SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,w,h),SDL_DestroyTexture);
    check(target&&SDL_SetRenderTarget(renderer,target.get())&&view.render(),"Draw the ordinary paid frame to its owned pixel target");
    VisualSurface raw(SDL_RenderReadPixels(renderer,nullptr),SDL_DestroySurface);
    VisualSurface rgba(raw?SDL_ConvertSurface(raw.get(),SDL_PIXELFORMAT_RGBA32):nullptr,SDL_DestroySurface);
    check(bool(rgba)&&SDL_SetRenderTarget(renderer,nullptr),"Read actual paid pixels and restore the ordinary render target");return rgba;
}
VisualColour visual_pixel(SDL_Surface* surface,Point p) {
    VisualColour c{};check(SDL_ReadSurfacePixel(surface,int(p.x),int(p.y),&c[0],&c[1],&c[2],&c[3]),"Read actual building/ghost pixel");return c;
}
bool visual_colour(VisualColour a,VisualColour b) {
    return a[3]>240&&std::abs(int(a[0])-int(b[0]))<=2&&std::abs(int(a[1])-int(b[1]))<=2&&std::abs(int(a[2])-int(b[2]))<=2;
}
std::optional<VisualColour> visual_mesh_colour(const oe::AgricultureMesh& mesh,Point p) {
    const auto cross=[](Point a,Point b,Point c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
    for(std::size_t n=mesh.count;n>0;--n){const auto& t=mesh.triangles[n-1];
        const auto a=cross(t.points[0],t.points[1],p),b=cross(t.points[1],t.points[2],p),c=cross(t.points[2],t.points[0],p);
        if((a>=0&&b>=0&&c>=0)||(a<=0&&b<=0&&c<=0))return t.color;
    }
    return {};
}
Point paid_front(const oe::SandboxView& view,sim::Object kind,sim::Cell cell) {
    const auto front=sim::building_front_cell(view.world().profile(),view.world().rule_version(),kind,cell);
    return oe::maps::terrain_ground({unsigned(front.x),unsigned(front.y)},1);
}
void visual_zoom(oe::SandboxView& view,double scale) {
    for(unsigned n=0;n<5&&view.camera().zoom!=scale;++n)key(view,SDLK_Z);
    check(view.camera().zoom==scale,"Ordinary visual zoom missed1x/2x/4x");
}
void readable_paid_buildings_and_prepared_ghosts(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1680,1050),"Resize real four-building visual aperture");auto view=empty(source,window,renderer);
    auto paid=view->world();const auto city=t::build(paid,{},true);
    for(int y=110;y<=114;++y)t::f::buy(paid,{sim::CommandType::PlaceRoad,{114,y}});
    for(int x=115;x<=118;++x)t::f::buy(paid,{sim::CommandType::PlaceRoad,{x,114}});
    const auto tent=t::purchase(paid,sim::CommandType::PlaceOriginalHuntersTent,{117,112});
    restore_earned(view,source,window,renderer,paid);check(view->paused()&&view->render(),"Submit genuine paid four-building World");
    const std::array ids{tent,city.mine,city.mill,city.shop};const auto before=view->world().snapshot();
    const auto routes=view->world().route_refresh_count();const auto initial=view->agriculture_display_stats();
    check(initial.active&&initial.preview_meshes==4&&initial.preview_cpu_mesh_bytes==4*sizeof(oe::AgricultureMesh)&&
        initial.preview_cpu_allowance==initial.preview_cpu_mesh_bytes&&initial.prepared_meshes<=82+58&&
        initial.cpu_mesh_bytes<=initial.preview_cpu_allowance+(82+58)*sizeof(oe::AgricultureMesh),
        "Rule41 readable bodies/previews expanded fixed CPU/channel budgets or lost the four cached previews");
    for(const double scale:{1.,2.,4.})for(const auto id:ids) {
        visual_zoom(*view,scale);view->set_tool(5);const auto& body=view->world().building(id);
        const auto side=sim::building_footprint(view->world().profile(),41,body.kind).width;
        const auto mesh=oe::prepare_agriculture_building_mesh(body.kind,side,0,false,true);
        const auto ground=paid_front(*view,body.kind,body.cell);
        center(*view,{ground.x+mesh.left+mesh.width*.5,ground.y+mesh.top+mesh.height*.5});
        auto pixels=visual_pixels(*view,renderer);const auto row=building_visual(*view,id);const auto screen=view->camera().world_to_screen(ground);
        // Submitted hit bounds include the existing one displayed-pixel
        // triangle-rounding envelope; mesh geometry and its ground stay exact.
        check(row.submitted&&!row.sprite_drawn&&!row.asset&&row.source==id&&row.object==body.kind&&
            row.art=="AUTHORED procedural fallback"&&mesh.count>0&&mesh.count<=oe::AgricultureMesh::triangle_limit&&
            std::abs(row.screen_ground.x-screen.x)<1e-6&&std::abs(row.screen_ground.y-screen.y)<1e-6&&
            std::abs(row.image_origin.x-screen.x-mesh.left*scale+1)<1e-6&&
            std::abs(row.image_origin.y-screen.y-mesh.top*scale+1)<1e-6&&
            std::abs(row.image_width-mesh.width*scale-2)<1e-6&&std::abs(row.image_height-mesh.height*scale-2)<1e-6&&
            row.key.layer==oe::scene::WorldVisualLayer::SandboxBuilding&&row.key.stable_id==static_cast<std::uint64_t>(id)&&
            std::abs(row.key.depth-ground.y)<1e-6&&std::abs(row.key.ground_x-ground.x)<1e-6,
            "Readable paid building lost its actual authored mesh bounds, front-cell foot, depth, identity or honest art qualification");
        bool opaque=false,air=false;const auto map=view->layout().map;
        for(std::size_t n=mesh.count;n>0&&!opaque;--n) {
            const auto& triangle=mesh.triangles[n-1];Point local{};
            for(const auto p:triangle.points){local.x+=p.x/3;local.y+=p.y/3;}
            const Point point{screen.x+local.x*scale,screen.y+local.y*scale};
            if(!map.contains(point.x,point.y)||!visual_colour(visual_pixel(pixels.get(),point),triangle.color))continue;
            click(*view,renderer,point);opaque=view->selected_building()==id&&!view->selected_agriculture_actor();
        }
        check(opaque,"Actual visible opaque pixels did not select the paid Tent, Salt Mine, Mill or Food Shop");
        for(unsigned y=1;y<16&&!air;++y)for(unsigned x=1;x<16&&!air;++x) {
            const Point local{mesh.left+mesh.width*x/16,mesh.top+mesh.height*y/32};
            const Point point{screen.x+local.x*scale,screen.y+local.y*scale};
            if(!map.contains(point.x,point.y)||oe::hit_agriculture_mesh(mesh,local,1/scale))continue;
            const auto cell=view->pick(point);if(cell&&view->world().building_owner_at(*cell)==id)continue;
            click(*view,renderer,point);check(view->selected_building()!=id,
                "Transparent authored-mesh air inside the bounding box selected its paid building");air=true;
        }
        check(air,"Four-building transparency regression has no actual visible bounding-box air witness");
        if(id==tent) {
            // These two ordinary adjacent paid bodies overlap in projection.
            // Compare a stable interior raster pixel with the front triangle,
            // then use the same normal pointer to inspect that front identity.
            const auto back=building_visual(*view,city.mine);const auto rear=oe::prepare_agriculture_building_mesh(sim::Object::OriginalSaltMine37,2,0,false,true);
            check(back.submitted&&back.key<row.key,"Paid overlap fixture lost its actual front/back painter order");
            bool overlap=false;
            const int left=std::max(map.x,int(std::ceil(std::max(row.image_origin.x,back.image_origin.x))));
            const int top=std::max(map.y,int(std::ceil(std::max(row.image_origin.y,back.image_origin.y))));
            const int right=std::min(map.x+map.w,int(std::floor(std::min(row.image_origin.x+row.image_width,back.image_origin.x+back.image_width))));
            const int bottom=std::min(map.y+map.h,int(std::floor(std::min(row.image_origin.y+row.image_height,back.image_origin.y+back.image_height))));
            for(int y=top;y<bottom&&!overlap;++y)for(int x=left;x<right&&!overlap;++x) {
                const Point point{x+.5,y+.5};const Point local{(point.x-screen.x)/scale,(point.y-screen.y)/scale};
                if(local.y>=-30)continue;
                const Point other{(point.x-back.screen_ground.x)/scale,(point.y-back.screen_ground.y)/scale};
                const auto front_colour=visual_mesh_colour(mesh,local),back_colour=visual_mesh_colour(rear,other);
                if(!front_colour||!back_colour||*front_colour==*back_colour)continue;
                bool interior=true;
                for(const int dx:{-1,1})for(const int dy:{-1,1})
                    interior=interior&&visual_mesh_colour(mesh,{local.x+dx/scale,local.y+dy/scale})==front_colour&&
                        visual_mesh_colour(rear,{other.x+dx/scale,other.y+dy/scale})==back_colour;
                if(!interior)continue;
                check(visual_colour(visual_pixel(pixels.get(),point),*front_colour),"Overlapping paid Tent/Mine raster used the rear building despite its actual draw key");
                click(*view,renderer,point);check(view->selected_building()==tent&&!view->selected_agriculture_actor(),
                    "Overlapping paid silhouettes selected the rear Mine instead of the visible front Tent");overlap=true;
            }
            check(overlap,"Actual paid Tent/Mine overlap has no stable differently coloured opaque pixel witness");
        }
        const auto stable=view->agriculture_display_stats();oe::performance::set_enabled(true);oe::performance::reset();
        for(unsigned frame=0;frame<6;++frame){view->update(.017);check(view->render(),"Render cached readable building");(void)view->inspection_lines();}
        for(unsigned n=0;n<static_cast<unsigned>(oe::performance::Counter::Count);++n)
            check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Readable paid frame performed resource, World or navigation work");
        oe::performance::set_enabled(false);const auto after=view->agriculture_display_stats();
        check(view->world().snapshot()==before&&view->world().route_refresh_count()==routes&&view->paused()&&
            after.prepare_count==initial.prepare_count&&after.prepared_tick==initial.prepared_tick&&after.prepared_sequence==initial.prepared_sequence&&
            after.prepared_meshes==initial.prepared_meshes&&after.preview_meshes==4&&
            after.cpu_mesh_bytes==stable.cpu_mesh_bytes&&after.preview_cpu_mesh_bytes==initial.preview_cpu_mesh_bytes,
            "Pan/zoom/pixel selection or repeated readable frames changed paid state, routes, clock or cached mesh lifetime");
    }
    toolbar(*view,renderer,oe::sandbox_ui::Action::Speed4);toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);
    for(unsigned frame=0;frame<6;++frame){view->update(0);check(view->render(),"Render readable bodies without elapsed running time");}
    check(!view->paused()&&view->simulation_speed()==4&&view->world().snapshot()==before&&view->world().route_refresh_count()==routes,
        "Read-only current building frames changed chosen running speed or advanced World without elapsed time");
    toolbar(*view,renderer,oe::sandbox_ui::Action::Pause);
    check(SDL_SetWindowSize(window,1440,1000)&&view->render(),"Discover actual resize for readable paid meshes");
    select(*view,renderer,city.mine);check(view->world().snapshot()==before&&view->agriculture_display_stats().preview_meshes==4,
        "Resize/pick rebuilding changed a paid identity or discarded prepared ghosts");view->shutdown();

    // Ghosts use the same prepared geometry but never allocate a paid body.
    view=empty(source,window,renderer);auto preview_world=view->world();
    t::purchase(preview_world,sim::CommandType::PlaceMarket,{97,110});restore_earned(view,source,window,renderer,preview_world);
    struct Preview {oe::sandbox_ui::Action action;sim::CommandType command;sim::Object kind;sim::Cell cell;};
    const std::array previews{
        Preview{oe::sandbox_ui::Action::OriginalHuntersTent,sim::CommandType::PlaceOriginalHuntersTent,sim::Object::OriginalHuntersTent,{105,110}},
        Preview{oe::sandbox_ui::Action::OriginalSaltMine,sim::CommandType::PlaceOriginalSaltMine,sim::Object::OriginalSaltMine37,{115,110}},
        Preview{oe::sandbox_ui::Action::OriginalMill,sim::CommandType::PlaceOriginalMill,sim::Object::OriginalMill53,{119,110}},
        Preview{oe::sandbox_ui::Action::OriginalFoodShop,sim::CommandType::PlaceOriginalFoodShop,sim::Object::OriginalFoodShop66,{98,110}}};
    const auto unbuilt=view->world().snapshot();const auto preview_routes=view->world().route_refresh_count();
    const auto preview_stats=view->agriculture_display_stats();
    for(const auto& item:previews)for(const double scale:{1.,2.,4.}) {
        check(view->world().validate({item.command,item.cell}).accepted,"Readable ghost fixture has no actual legal paid candidate");
        visual_zoom(*view,scale);view->set_tool(5);const auto ground=paid_front(*view,item.kind,item.cell);
        const auto side=sim::building_footprint(view->world().profile(),41,item.kind).width;
        const auto mesh=oe::prepare_agriculture_building_mesh(item.kind,side,0,false,true);
        center(*view,{ground.x+mesh.left+mesh.width*.5,ground.y+mesh.top+mesh.height*.5});
        const auto origin=oe::maps::terrain_ground({unsigned(item.cell.x),unsigned(item.cell.y)},1);
        const auto point=view->camera().world_to_screen(origin);check(view->layout().map.contains(point.x,point.y),"Actual ghost pointer escaped map");
        auto background=visual_pixels(*view,renderer);mouse_food_tool(*view,renderer,item.action);
        placement_pointer(*view,renderer,point,SDL_EVENT_MOUSE_MOTION);view->update(0);auto ghost=visual_pixels(*view,renderer);
        const auto screen=view->camera().world_to_screen(ground);unsigned changed=0,clear=0,opaque_samples=0,air_samples=0;
        const auto map=view->layout().map;
        for(int y=map.y;y<map.y+map.h;y+=2)for(int x=map.x;x<map.x+map.w;x+=2) {
            const Point pixel{double(x)+.5,double(y)+.5};const Point local{(pixel.x-screen.x)/scale,(pixel.y-screen.y)/scale};
            if(local.y>=-60||local.x<=mesh.left||local.x>=mesh.left+mesh.width||local.y<=mesh.top||local.y>=mesh.top+mesh.height)continue;
            const bool same=visual_pixel(background.get(),pixel)==visual_pixel(ghost.get(),pixel);
            if(oe::hit_agriculture_mesh(mesh,local)){++opaque_samples;changed+=!same;}
            else if(!oe::hit_agriculture_mesh(mesh,local,1/scale)){++air_samples;clear+=same;}
        }
        if(changed<8||!clear) {
            const auto picked=view->pick(point);
            std::string detail="Actual normal ghost lacked visible authored upper-body pixels or transparent air: kind="+
                std::string(sim::starter_building_name(item.kind))+" zoom="+std::to_string(scale)+" tool="+std::to_string(view->tool())+
                " changed/opaque="+std::to_string(changed)+"/"+std::to_string(opaque_samples)+
                " clear/air="+std::to_string(clear)+"/"+std::to_string(air_samples)+
                " expected_cell="+std::to_string(item.cell.x)+","+std::to_string(item.cell.y)+
                " picked_cell="+(picked?std::to_string(picked->x)+","+std::to_string(picked->y):"none")+
                " pointer="+std::to_string(point.x)+","+std::to_string(point.y)+
                " mesh="+std::to_string(mesh.left)+","+std::to_string(mesh.top)+","+std::to_string(mesh.width)+","+std::to_string(mesh.height)+
                " front="+std::to_string(screen.x)+","+std::to_string(screen.y)+" message="+view->last_message();
            for(const auto& line:view->tool_context_lines())detail+=" | "+line;
            throw std::runtime_error(detail);
        }
        const auto stats=view->agriculture_display_stats();
        check(view->world().snapshot()==unbuilt&&view->world().route_refresh_count()==preview_routes&&view->paused()&&
            stats.preview_meshes==4&&stats.preview_cpu_mesh_bytes==4*sizeof(oe::AgricultureMesh)&&
            stats.preview_cpu_allowance==stats.preview_cpu_mesh_bytes&&stats.prepare_count==preview_stats.prepare_count&&
            stats.cpu_mesh_bytes==preview_stats.cpu_mesh_bytes,
            "Hover/zoom ghost allocated gameplay, refreshed routes, advanced time or rebuilt/grows cached resources");
    }
    view->shutdown();
}

std::optional<Point> supplement_pixel(oe::SandboxView& view,SDL_Renderer* renderer,sim::CourierId id) {
    oe::AgricultureActorPresentationCache cache;cache.prepare(view.world());const auto* actor=cache.find_courier(id);
    if(!actor)return {};
    const auto mesh=oe::prepare_agriculture_actor_mesh(actor->pose);
    const Point ground{(actor->position.x-actor->position.y)*40,(actor->position.x+actor->position.y-2)*20+20};
    center(view,{ground.x+mesh.left+mesh.width*.5,ground.y+mesh.top+mesh.height*.5});view.set_tool(5);
    auto pixels=visual_pixels(view,renderer);const auto diagnostics=view.agriculture_visual_diagnostics();
    const auto shown=std::find_if(diagnostics.begin(),diagnostics.end(),[&](const auto& row){
        return row.domain==VisualDiagnostic::Domain::Courier&&row.id==static_cast<std::uint32_t>(id);});
    if(shown==diagnostics.end()||!shown->submitted)return {};
    const auto screen=view.camera().world_to_screen(ground);const auto zoom=view.camera().zoom;
    check(!shown->sprite_drawn&&!shown->asset&&shown->lifetime_id==actor->lifetime_id&&shown->source==actor->owner&&
        shown->target==actor->target&&shown->cargo==actor->pose.cargo&&
        shown->key.layer==oe::scene::WorldVisualLayer::SandboxWalker&&
        std::abs(shown->screen_ground.x-screen.x)<1e-6&&std::abs(shown->screen_ground.y-screen.y)<1e-6&&
        std::abs(shown->image_origin.x-screen.x-mesh.left*zoom+1)<1e-6&&
        std::abs(shown->image_origin.y-screen.y-mesh.top*zoom+1)<1e-6,
        "Actual supplement actor lost its lifetime, current leg, cargo, World feet or submitted authored silhouette");
    const auto map=view.layout().map;
    for(std::size_t n=mesh.count;n>0;--n){const auto& triangle=mesh.triangles[n-1];Point local{};
        for(const auto p:triangle.points){local.x+=p.x/3;local.y+=p.y/3;}
        const Point point{screen.x+local.x*zoom,screen.y+local.y*zoom};
        if(!map.contains(point.x,point.y)||!visual_colour(visual_pixel(pixels.get(),point),triangle.color))continue;
        click(view,renderer,point);const auto selected=view.selected_agriculture_actor();
        if(selected&&selected->first==VisualDiagnostic::Domain::Courier&&selected->second==static_cast<std::uint32_t>(id))return point;
    }
    return {};
}
template<class Predicate>Point seek_supplement_pixel(oe::SandboxView& view,SDL_Renderer* renderer,sim::CourierId id,
        Predicate eligible,const char* why,unsigned limit=2500) {
    for(unsigned tick=0;tick<limit;++tick) {
        if(eligible(view.world()))if(const auto point=supplement_pixel(view,renderer,id))return *point;
        key(view,SDLK_PERIOD);view.update(0);
    }
    throw std::runtime_error(why);
}
Point inspect_supplement_at_all_zooms(oe::SandboxView& view,SDL_Renderer* renderer,sim::CourierId id,const char* name) {
    const auto before=view.world().snapshot();const auto routes=view.world().route_refresh_count();
    oe::AgricultureActorPresentationCache cache;cache.prepare(view.world());const auto* prepared=cache.find_courier(id);
    check(prepared&&prepared->lifetime_id>0,"Supplement UI test requires a genuine dispatched lifetime");const auto actor=*prepared;
    Point selected_pixel{};
    for(const double zoom:{1.,2.,4.}) {
        visual_zoom(view,zoom);const auto point=supplement_pixel(view,renderer,id);
        check(point.has_value(),"Visible supplement actor lost normal opaque-pixel selection at1x/2x/4x");selected_pixel=*point;
        const auto text=document(view);const auto& physical=view.world().courier(id);
        check(text.find(std::string(name)+" #"+std::to_string(static_cast<std::uint32_t>(id))+" / lifetime "+std::to_string(actor.lifetime_id))!=std::string::npos&&
            text.find("Owner: ")!=std::string::npos&&text.find("Current leg destination: #"+std::to_string(static_cast<std::uint32_t>(*actor.target)))!=std::string::npos&&
            text.find("Retained target: #"+std::to_string(static_cast<std::uint32_t>(physical.target)))!=std::string::npos&&
            text.find(actor.pose.cargo?std::string("Cargo: ")+(physical.role==sim::CourierRole::SaltMineCourier?"Salt ":"Spices ")+std::to_string(actor.pose.cargo):"Cargo: empty")!=std::string::npos&&
            text.find("Blocker: ")!=std::string::npos,
            "Normal supplement Inspector lost actual owner/lifetime/current leg/retained target/cargo/blocker facts");
        const auto selected=view.input_diagnostic_state().selected_actor;
        check(selected&&selected->id==static_cast<std::uint32_t>(id)&&selected->lifetime_id==actor.lifetime_id&&
            selected->source==static_cast<std::uint32_t>(actor.owner)&&selected->target==static_cast<std::uint32_t>(*actor.target),
            "Normal actor selection boundary retained another channel, lifetime or leg destination");
        const auto mesh=oe::prepare_agriculture_actor_mesh(actor.pose);
        const Point ground{(actor.position.x-actor.position.y)*40,(actor.position.x+actor.position.y-2)*20+20};
        const auto screen=view.camera().world_to_screen(ground);bool air=false;
        for(unsigned y=1;y<16&&!air;++y)for(unsigned x=1;x<16&&!air;++x) {
            const Point local{mesh.left+mesh.width*x/16,mesh.top+mesh.height*y/16};
            const Point empty{screen.x+local.x*zoom,screen.y+local.y*zoom};
            if(!view.layout().map.contains(empty.x,empty.y)||oe::hit_agriculture_mesh(mesh,local,1/zoom))continue;
            click(view,renderer,empty);const auto picked=view.selected_agriculture_actor();
            check(!picked||picked->first!=VisualDiagnostic::Domain::Courier||picked->second!=static_cast<std::uint32_t>(id),
                "Transparent air inside a supplement bounding box selected the invisible actor rectangle");air=true;
        }
        check(air&&supplement_pixel(view,renderer,id).has_value(),"Supplement silhouette has no visible transparent-air witness or could not be reselected");
        const auto stats=view.agriculture_display_stats();oe::performance::set_enabled(true);oe::performance::reset();
        for(unsigned frame=0;frame<6;++frame){view.update(.017);check(view.render(),"Render actual paused supplement actor");(void)view.inspection_lines();}
        for(unsigned n=0;n<static_cast<unsigned>(oe::performance::Counter::Count);++n)
            check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Supplement frame/Inspector performed resource, World or navigator work");
        oe::performance::set_enabled(false);const auto after=view.agriculture_display_stats();
        check(view.world().snapshot()==before&&view.world().route_refresh_count()==routes&&view.paused()&&
            after.prepare_count==stats.prepare_count&&after.cpu_mesh_bytes==stats.cpu_mesh_bytes&&after.preview_meshes==4&&
            after.prepared_meshes<=82+58&&after.cpu_mesh_bytes<=4*sizeof(oe::AgricultureMesh)+(82+58)*sizeof(oe::AgricultureMesh),
            "Supplement selection/pan/zoom/paused frames advanced authority, routes, poses or unbounded cached resources");
    }
    toolbar(view,renderer,oe::sandbox_ui::Action::Speed4);toolbar(view,renderer,oe::sandbox_ui::Action::Pause);
    for(unsigned frame=0;frame<4;++frame){view.update(0);check(view.render(),"Render actual supplement at running4x without elapsed time");}
    check(!view.paused()&&view.simulation_speed()==4&&view.world().snapshot()==before,
        "Supplement read-only frames changed running speed or advanced time without elapsed input");
    toolbar(view,renderer,oe::sandbox_ui::Action::Pause);return selected_pixel;
}
void actual_supplement_actor_pixels_loaded_saves_and_reused_channel(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize ordinary supplement actor test window");auto view=empty(source,window,renderer);
    auto paid=view->world();const auto city=t::s::build(paid,false,false);
    for(int y=110;y<=126;++y)t::f::buy(paid,{sim::CommandType::PlaceRoad,{114,y}});
    const auto mine=t::purchase(paid,sim::CommandType::PlaceOriginalSaltMine,{115,125});t::operate(paid,mine,false);
    t::until(paid,[&]{return paid.validate(sim::import_spices(city.mill)).accepted;},"Paid immigration never enabled the actual Caravan source/gateway");
    t::f::buy(paid,sim::import_spices(city.mill));t::operate(paid,mine,true);
    const auto salt=t::channel(paid,mine,sim::CourierRole::SaltMineCourier);
    const auto caravan=t::channel(paid,city.mill,sim::CourierRole::SupplementCaravan);
    restore_earned(view,source,window,renderer,paid);
    const auto first_caravan=static_cast<std::uint32_t>(view->world().salt_spices_meals_state()->orders.back().caravan_id);
    seek_supplement_pixel(*view,renderer,caravan,[&](const sim::World& world){return world.courier(caravan).phase==sim::CourierPhase::ToWarehouse&&
        !world.salt_spices_meals_state()->orders.back().boundary_tick&&!world.courier(caravan).cargo;},"Real prepaid empty Caravan never exposed visible pixels");
    inspect_supplement_at_all_zooms(*view,renderer,caravan,"Spices caravan");
    seek_supplement_pixel(*view,renderer,salt,[&](const sim::World& world){return world.courier(salt).phase==sim::CourierPhase::ToWarehouse&&
        world.courier(salt).cargo>0&&world.courier(salt).edge_progress>0;},"Actual paid Mine never exposed a genuinely loaded Salt actor");
    inspect_supplement_at_all_zooms(*view,renderer,salt,"Salt courier");
    const auto first_salt=view->input_diagnostic_state().selected_actor->lifetime_id;const auto loaded=view->world().snapshot();
    const auto saved=view->save_generation();key(*view,SDLK_F5);check(view->save_generation()==saved+1,"Loaded Salt F5 did not publish its actual state");
    const auto bytes=t::f::read_text(view->save_path());key(*view,SDLK_PERIOD);check(view->world().ticks()==loaded.ticks+1,"Single Step did not advance exactly one actual loaded-trip tick");
    key(*view,SDLK_F9);check(view->world().snapshot()==loaded&&t::f::read_text(view->save_path())==bytes,
        "Loaded Salt F5/F9 changed channel/lifetime/cargo/current and begun edge or canonical save bytes");
    // Re-submit and retain the actual first-lifetime hit while real World
    // steps settle it and start another trip on the same paid channel.
    const auto old_pixel=supplement_pixel(*view,renderer,salt);check(old_pixel.has_value(),"Restored loaded Salt was not selectable");
    bool empty_return=false,retired=false,new_lifetime=false;
    for(unsigned step=0;step<1500&&!new_lifetime;++step) {
        key(*view,SDLK_PERIOD);oe::AgricultureActorPresentationCache current;current.prepare(view->world());const auto* actor=current.find_courier(salt);
        if(actor&&actor->lifetime_id==first_salt&&view->world().courier(salt).phase==sim::CourierPhase::Returning) {
            check(actor->pose.cargo==0&&actor->target==mine,"Accepted Salt empty return hid its real source destination or retained delivered cargo");empty_return=true;
        }
        if(!actor){check(!view->selected_agriculture_actor(),"Retired supplement selection remained attached to its old lifetime");retired=true;}
        new_lifetime=actor&&actor->lifetime_id>first_salt&&view->world().courier(salt).edge_progress>0;
    }
    check(empty_return&&retired&&new_lifetime,"Actual Salt did not settle empty and reuse its paid channel with a new lifetime");
    const auto before_stale=view->world().snapshot();click(*view,renderer,*old_pixel);const auto stale=view->selected_agriculture_actor();
    check((!stale||stale->first!=VisualDiagnostic::Domain::Courier||stale->second!=static_cast<std::uint32_t>(salt))&&view->world().snapshot()==before_stale,
        "Old submitted Salt pixels selected a successor lifetime or changed paid World state");
    check(supplement_pixel(*view,renderer,salt).has_value(),"Fresh actual Salt successor pixels were not selectable");
    check(view->input_diagnostic_state().selected_actor->lifetime_id>first_salt,"Fresh Salt pixels reopened the retired trip identity");
    seek_supplement_pixel(*view,renderer,caravan,[&](const sim::World& world){return world.courier(caravan).phase==sim::CourierPhase::Returning&&
        world.courier(caravan).cargo==2&&world.courier(caravan).edge_progress>0;},"Real boundary-loaded Caravan never exposed its two-portion return pixels");
    inspect_supplement_at_all_zooms(*view,renderer,caravan,"Spices caravan");
    check(view->input_diagnostic_state().selected_actor->lifetime_id==first_caravan&&t::supplements(view->world(),city.mill).received[1]==0,
        "Boundary Caravan changed lifetime or prematurely credited accepted Mill Spices");
    const auto loaded_spices=view->world().snapshot();key(*view,SDLK_F5);const auto spices_bytes=t::f::read_text(view->save_path());
    key(*view,SDLK_PERIOD);key(*view,SDLK_F9);check(view->world().snapshot()==loaded_spices&&t::f::read_text(view->save_path())==spices_bytes,
        "Loaded Spices F5/F9 changed its paid order/lifetime/cargo/reservation/real return edge");
    check(supplement_pixel(*view,renderer,caravan).has_value(),"Restored loaded Caravan has no actual selectable pixels");
    for(unsigned step=0;step<1500&&!view->world().salt_spices_meals_state()->orders.back().completed_tick;++step)key(*view,SDLK_PERIOD);
    check(view->world().salt_spices_meals_state()->orders.back().completed_tick&&t::supplements(view->world(),city.mill).received[1]==2&&
        !view->selected_agriculture_actor(),"Actual Caravan return did not credit exactly2 once and retire its selected lifetime");
    const auto settled=view->world().snapshot();for(unsigned frame=0;frame<8;++frame){view->update(.017);check(view->render(),"Render retired actual Caravan");}
    check(view->world().snapshot()==settled&&t::supplements(view->world(),city.mill).received[1]==2,
        "Retired Caravan rendering credited a duplicate arrival or advanced World");t::valid(view->world());view->shutdown();
}
} // namespace
int main(){SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;try{
    check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy")&&SDL_Init(SDL_INIT_VIDEO),"Initialize ordinary dummy SDL");
    check(SDL_CreateWindowAndRenderer("Advanced Food scripted View",900,600,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE,&window,&renderer),"Create actual minimum menu window");
    t::Fixture source;art::Temp graphics;fs::copy(graphics.root/"data/DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/t::f::map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    generation_menu(source,window,renderer);grouped_tools_and_read_only_input(source,window,renderer);
    paid_controls(source,window,renderer);earned_grade5_inspection(source,window,renderer);
    normal_farm_status_and_field_links(source,window,renderer);
    actual_food_work_return_status(source,window,renderer);actual_goods_and_mixed_food_names(source,window,renderer);
    explicit_and_unbound_paid_field_context(source,window,renderer);
    placement_families_and_gesture_boundaries(source,window,renderer);
    real_grower_claim_revalidates_held_placement(source,window,renderer);
    shore_controls_and_real_pump_guidance(source,window,renderer);
    mouse_recipes_and_owner_routes(source,window,renderer);
    mouse_shop_binding_and_precise_mine_quota(source,window,renderer);
    mouse_gateway_prepayment_and_physical_arrival(source,window,renderer);
    readable_paid_buildings_and_prepared_ghosts(source,window,renderer);
    actual_supplement_actor_pixels_loaded_saves_and_reused_channel(source,window,renderer);
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::cout<<"Rule41 menu57, paid routing controls, full-width inspectors, pure frames and exact saves passed\n";return 0;
}catch(const std::exception& e){oe::performance::set_enabled(false);std::cerr<<e.what()<<'\n';
    if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}}
