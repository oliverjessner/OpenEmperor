// Independently authored inputs and scripted SDL. This does not claim native
// pointer delivery, Original artwork parity or human acceptance.
#include "EconomyStartViewFixture.h"
#include "AdvancedFoodLogisticsFixture.h"
#include "app/WalkerPose.h"
#include "core/PerformanceDiagnostics.h"

#include <cmath>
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
    for(unsigned n=0;n<1000;++n){const auto now=view.camera().offset;const auto dx=wanted.x-now.x,dy=wanted.y-now.y;
        if(std::abs(dx)<1e-6&&std::abs(dy)<1e-6)return;oe::SandboxView::PanKeyState held{};
        if(std::abs(dx)>1e-6){held.left=dx>0;held.right=dx<0;view.update(std::min(.05,std::abs(dx)/400),held);}
        else{held.up=dy>0;held.down=dy<0;view.update(std::min(.05,std::abs(dy)/400),held);}}
    throw std::runtime_error("Paused normal camera did not reach paid construction");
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
void route_button(oe::SandboxView& view,SDL_Renderer* renderer) {
    const auto& buttons=view.layout().buttons;
    const auto found=std::find_if(buttons.begin(),buttons.end(),[](const auto& b){return b.action==oe::sandbox_ui::Action::CycleFoodRoute;});
    check(found!=buttons.end(),"Rule41 route action missing from ordinary toolbar");
    click(view,renderer,{found->rect.x+found->rect.w*.5,found->rect.y+found->rect.h*.5});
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
}
} // namespace
int main(){SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;try{
    check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy")&&SDL_Init(SDL_INIT_VIDEO),"Initialize ordinary dummy SDL");
    check(SDL_CreateWindowAndRenderer("Advanced Food scripted View",900,600,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE,&window,&renderer),"Create actual minimum menu window");
    t::Fixture source;art::Temp graphics;fs::copy(graphics.root/"data/DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/t::f::map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    generation_menu(source,window,renderer);paid_controls(source,window,renderer);earned_grade5_inspection(source,window,renderer);
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::cout<<"Rule41 menu57, paid routing controls, full-width inspectors, pure frames and exact saves passed\n";return 0;
}catch(const std::exception& e){oe::performance::set_enabled(false);std::cerr<<e.what()<<'\n';
    if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}}
