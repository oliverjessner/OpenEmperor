// Independently authored inputs and scripted SDL. This does not claim native
// pointer delivery, Original artwork parity or human acceptance.
#include "EconomyStartViewFixture.h"
#include "SaltSpicesMealsFixture.h"
#include "app/WalkerPose.h"
#include "core/PerformanceDiagnostics.h"

#include <cmath>
#include <memory>

namespace {
namespace oe=openemperor;namespace sim=oe::simulation;
namespace t=oe_salt_spices_meals_fixture;namespace art=oe::testing::economy;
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
void generation_menu(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    const auto app=source.root.path/"salt-menu-app";
    oe::menu::Settings preferences;preferences.data_root=source.root.data;preferences.last_map=t::f::map_relative;
    oe::menu::write_settings(app,preferences);Menu menu({},app);menu.initialize(window,renderer);
    check(menu.state()==Menu::State::MainMenu,"Independent sources did not reach normal menu");
    bounds(menu,false);unchanged_defaults(menu);
    click(menu,window,renderer,"0 Salt & Spices (40)");wait_map(menu,40);
    check(menu.salt_spices_meals_setup()&&menu.original_agriculture_setup()&&
        !menu.complete_agriculture_reconfiguration_setup(),"Pointer0 selected inherited39 setup");
    key(menu,SDLK_ESCAPE);key(menu,SDLK_0);wait_map(menu,40);start(menu);
    check(menu.sandbox()->world().rule_version()==40&&menu.sandbox()->world().salt_spices_meals_state()&&
        menu.sandbox()->world().ticks()==0&&menu.sandbox()->world().total_population()==0,
        "Key0 failed exact40 without giving population or time");
    check(std::string(SDL_GetWindowTitle(window)).find("save schema 56")!=std::string::npos,"Rule40 title selected older schema");
    save_restore(menu,40,56);const auto saved=oe::persistence::read_save(menu.settings().last_save);
    key(menu,SDLK_ESCAPE);bounds(menu,true);unchanged_defaults(menu);key(menu,SDLK_L);start(menu);
    check(menu.sandbox()->world().snapshot()==saved.world,"Ordinary save-list load altered Rule40");
    key(menu,SDLK_ESCAPE);key(menu,SDLK_9);wait_map(menu,39);start(menu);
    check(menu.sandbox()->world().rule_version()==39&&!menu.sandbox()->world().salt_spices_meals_state(),
        "Historical9 silently gained supplements");save_restore(menu,39,55);
    key(menu,SDLK_ESCAPE);click(menu,window,renderer,"Play Original economy");wait_map(menu,18);
    check(menu.original_deadline_food_dispatch_setup(),"Recommended play changed from18");
    key(menu,SDLK_ESCAPE);menu.shutdown();
}
std::unique_ptr<oe::SandboxView> empty(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer,
        std::optional<oe::persistence::SaveDocument> initial={}) {
    auto session=oe::maps::load_stored_map_session(source.root.data,t::f::map_relative,oe::maps::FootprintPolicy::EdgeByte4x4Preview,
        oe::maps::StoredGraphicsProfile::Slot8,oe::maps::GreatWallPresentationMode::Automatic,{},true);
    auto view=oe::SandboxView::create_salt_spices_meals(std::move(session),std::nullopt,false);
    view->configure_save(source.root.data,t::f::map_relative,source.root.path/"ui56.save.json",std::move(initial));
    view->initialize(window,renderer);SDL_Event focus{};focus.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,focus);
    for(unsigned n=0;n<3&&view->camera().zoom!=1.;++n)key(*view,SDLK_Z);
    return view;
}
void paid_controls(t::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize owned scripted View");
    auto view=empty(source,window,renderer);
    // Every positive row below comes from ordinary paid commands in this exact
    // freshly prepared World. Loading the snapshot supplies no invented stock.
    auto paid=view->world();constexpr std::array<std::size_t,4> crops{0,1,2,3};
    const auto city=t::p::build(paid,std::span<const std::size_t>(crops));
    const auto gateway=t::purchase(paid,sim::CommandType::PlaceWarehouse,{113,1});
    for(int y=3;y<=105;++y)t::f::buy(paid,{sim::CommandType::PlaceRoad,{114,y}});
    for(int x=95;x<114;++x)t::f::buy(paid,{sim::CommandType::PlaceRoad,{x,105}});
    for(int y=106;y<109;++y)t::f::buy(paid,{sim::CommandType::PlaceRoad,{95,y}});
    auto initial=view->capture_save_document();initial.world=paid.snapshot();view->shutdown();
    view=empty(source,window,renderer,std::move(initial));
    key(*view,SDLK_H);std::string help;
    for(const auto& page:view->agriculture_help().pages())for(const auto& row:page.rows)help+=row.text+" ";
    check(help.find("Shift-J Salt Mine")!=std::string::npos&&help.find("four distinct raw Foods+Spices")!=std::string::npos&&
        help.find("grade 5 remains unavailable")==std::string::npos,"Rule40 Help omitted actual controls/recipes");key(*view,SDLK_H);
    const sim::Cell cell{115,110};const auto ground=oe::maps::terrain_ground({unsigned(cell.x),unsigned(cell.y)},1);
    center(*view,ground);shift(*view,SDLK_J);check(view->tool()==53,"Shift-J did not select paid Mine tool");
    check(view->preview(cell).accepted,"Qualified authored Mine footprint refused");
    const auto funds=view->world().treasury();const auto next=view->world().next_building_id();
    check(view->render(),"Submit Mine placement preview");click(*view,renderer,view->camera().world_to_screen(ground));
    if(view->budget_warning_pending())check(view->resolve_budget_warning(true),"Confirm actual purchase reserve");
    const auto mine=view->world().building_owner_at(cell);
    check(mine&&*mine==static_cast<sim::BuildingId>(next)&&view->world().building(*mine).kind==sim::Object::OriginalSaltMine37&&
        view->world().treasury()==funds-73,"Pointer Mine placement ignored prepared source price/identity");
    for(const auto& actor:view->world().couriers())if(actor.role==sim::CourierRole::SaltMineCourier)
        check(!oe::walker_live_visible(actor)&&!oe::walker_visual_role(actor.role),
            "Idle Salt channel invented a visible actor or Original sprite admission");
    select(*view,renderer,*mine);const auto mine_text=document(*view);
    check(mine_text.find("16")!=std::string::npos&&mine_text.find("80")!=std::string::npos&&mine_text.find("UNKNOWN")!=std::string::npos,
        "Mine inspector omitted finite actual work/source evidence limits");
    const auto before_selection=view->world().snapshot();control(*view,SDLK_J);
    check(view->selected_building()==mine&&view->world().snapshot()==before_selection,
        "Ctrl-J changed Mine identity or paid state");
    control(*view,SDLK_M);
    check(view->selected_building()==city.mill&&view->world().snapshot()==before_selection,
        "Ctrl-M selected another paid identity or mutated gameplay");
    for(unsigned n=0;n<3;++n)shift(*view,SDLK_G);
    check(t::mill(view->world(),city.mill).requested_grade==5,"Rule40 recipe control did not reach5");
    check(document(*view).find("Grade5 unavailable")==std::string::npos,"Mill retained locked-grade5 guidance");
    const auto before=view->world().snapshot();shift(*view,SDLK_B);
    check(view->world().snapshot()==before,"First gateway selection purchased or mutated gameplay");
    for(std::size_t n=0;n<=view->world().buildings().size()&&view->selected_building()!=gateway;++n)control(*view,SDLK_W);
    check(view->selected_building()==gateway&&view->world().snapshot()==before,
        "Ctrl-W failed explicit gateway selection or mutated paid state");
    const auto license_funds=view->world().treasury();shift(*view,SDLK_B);
    check(view->world().salt_spices_meals_state()->bindings.size()==1&&
        view->world().salt_spices_meals_state()->bindings.front().mill_id==city.mill&&
        view->world().salt_spices_meals_state()->bindings.front().gateway_id==gateway&&
        view->world().treasury()==license_funds-40,"Explicit gateway confirmation did not bind/pay exactly");
    for(const auto& actor:view->world().couriers())if(actor.role==sim::CourierRole::SupplementCaravan)
        check(!oe::walker_live_visible(actor)&&!oe::walker_visual_role(actor.role),
            "Idle import channel invented a visible actor or Original sprite admission");
    control(*view,SDLK_M);check(view->selected_building()==city.mill,"Ctrl-M failed return to licensed Mill");
    // The license permits construction before immigration. An actual order
    // still waits for real residents, full staff and its physical route.
    for(unsigned n=0;n<5000&&!view->world().validate(sim::import_spices(city.mill)).accepted;++n)view->tick_once();
    const auto ready=view->world().validate(sim::import_spices(city.mill));
    check(ready.accepted,"Paid import never reached actual staffing/route readiness: "+ready.reason);
    const auto order_funds=view->world().treasury();shift(*view,SDLK_I);
    check(view->world().salt_spices_meals_state()->orders.size()==1&&view->world().treasury()==order_funds-12&&
        t::supplements(view->world(),city.mill).amounts[1]==0,"Import UI skipped payment, physical travel or actual order identity");
    const auto saved=view->world().snapshot();view->save_now();view->tick_once();view->load_now();
    check(view->world().snapshot()==saved&&oe::persistence::read_save(source.root.path/"ui56.save.json").source_schema_version==56,
        "Exact F5/F9 path lost live import/supplement history");
    const auto prepares=view->agriculture_inspection_prepare_count();oe::performance::set_enabled(true);oe::performance::reset();
    for(unsigned n=0;n<3;++n){view->update(0);check(view->render(),"Pure Rule40 render");}
    for(std::size_t n=0;n<static_cast<std::size_t>(oe::performance::Counter::Count);++n)
        check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Rule40 frame performed World/resource/navigation work");
    oe::performance::set_enabled(false);check(view->world().snapshot()==saved&&view->agriculture_inspection_prepare_count()==prepares,
        "Rule40 frame changed state or prepared inspection again");view->shutdown();
}
} // namespace
int main(){SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;try{
    check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy")&&SDL_Init(SDL_INIT_VIDEO),"Initialize dummy SDL");
    check(SDL_CreateWindowAndRenderer("Salt Spices scripted View",900,600,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE,&window,&renderer),"Create actual minimum menu");
    t::Fixture source;art::Temp graphics;fs::copy(graphics.root/"data/DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/t::f::map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    generation_menu(source,window,renderer);paid_controls(source,window,renderer);
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::cout<<"Rule40 menu56, paid Mine/gateway/import controls and exact saves passed\n";return 0;
}catch(const std::exception& e){oe::performance::set_enabled(false);std::cerr<<e.what()<<'\n';
    if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}}
