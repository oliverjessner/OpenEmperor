// Independently authored inputs and scripted SDL. This does not claim native
// pointer delivery, Original artwork parity or human acceptance.
#include "EconomyStartViewFixture.h"
#include "QualityAwareFoodDispatchFixture.h"
#include "core/PerformanceDiagnostics.h"

#include <cmath>
#include <memory>

namespace {
namespace oe=openemperor;namespace sim=oe::simulation;
namespace t=oe_irrigated_harvest_fixture;namespace source=oe_quality_aware_food_dispatch_fixture;namespace art=oe::testing::economy;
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
        "Explicit39 changed general profile, starter, autosave or rule defaults");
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

void complete_generation_menu(source::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    const auto app=source.root.path/"complete-menu-app";
    oe::menu::Settings preferences;preferences.data_root=source.root.data;preferences.last_map=t::f::map_relative;
    oe::menu::write_settings(app,preferences);Menu menu({},app);menu.initialize(window,renderer);
    check(menu.state()==Menu::State::MainMenu,"Independent sources did not reach normal menu");
    bounds(menu,false);unchanged_defaults(menu);
    click(menu,window,renderer,"9 Reconfigure owners (39)");wait_map(menu,39);
    check(menu.complete_agriculture_reconfiguration_setup()&&menu.original_agriculture_setup()&&
        !menu.quality_aware_food_dispatch_setup(),"Rule39 pointer selection changed to an inherited factory");
    key(menu,SDLK_ESCAPE);key(menu,SDLK_9);wait_map(menu,39);start(menu);
    check(menu.sandbox()->world().rule_version()==39&&menu.sandbox()->world().ticks()==0&&
        menu.sandbox()->world().total_population()==0&&menu.sandbox()->world().construction_spent_total()>0,
        "Key9 failed exact paid Rule39 starter");
    check(std::string(SDL_GetWindowTitle(window)).find("save schema 55")!=std::string::npos,
        "Rule39 title selected inherited schema54");
    save_restore(menu,39,55);const auto saved=oe::persistence::read_save(menu.settings().last_save);
    key(menu,SDLK_ESCAPE);bounds(menu,true);unchanged_defaults(menu);
    key(menu,SDLK_L);start(menu);
    check(menu.sandbox()->world().snapshot()==saved.world,"Ordinary save-list load changed exact Rule39 World");
    key(menu,SDLK_ESCAPE);key(menu,SDLK_8);wait_map(menu,38);start(menu);
    check(menu.sandbox()->world().rule_version()==38&&!menu.sandbox()->world().complete_agriculture_reconfiguration_enabled(),
        "Historical8 silently selected complete reconfiguration");
    save_restore(menu,38,54);key(menu,SDLK_ESCAPE);bounds(menu,true);unchanged_defaults(menu);
    click(menu,window,renderer,"Play Original economy");wait_map(menu,18);
    check(menu.original_deadline_food_dispatch_setup()&&!menu.complete_agriculture_reconfiguration_setup(),
        "Recommended play changed from Rule18");
    key(menu,SDLK_ESCAPE);menu.shutdown();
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
void action(oe::SandboxView& view,SDL_Renderer* renderer) {
    const auto rect=view.inspector_layout().demolition;
    check(rect.w>0&&rect.h>0,"Owner inspector omitted shared paid action");
    click(view,renderer,{rect.x+rect.w*.5,rect.y+rect.h*.5});
}
void save_restore(oe::SandboxView& view,const fs::path& path) {
    const auto before=view.world().snapshot();const auto saved=view.save_generation();key(view,SDLK_F5);
    check(view.save_generation()==saved+1&&oe::persistence::read_save(path).source_schema_version==55,
        "Rule39 F5 failed exact schema55 publication");
    const auto bytes=t::f::read_text(path);view.tick_once();const auto loaded=view.load_generation();key(view,SDLK_F9);
    check(view.load_generation()==loaded+1&&view.world().snapshot()==before&&t::f::read_text(path)==bytes,
        "Rule39 F9 changed owner closure or source save bytes");
}
void paid_owner_confirmation(source::Fixture& source,SDL_Window* window,SDL_Renderer* renderer) {
    check(SDL_SetWindowSize(window,1440,1000),"Resize owned scripted View");
    auto session=oe::maps::load_stored_map_session(source.root.data,t::f::map_relative,oe::maps::FootprintPolicy::EdgeByte4x4Preview,
        oe::maps::StoredGraphicsProfile::Slot8,oe::maps::GreatWallPresentationMode::Automatic,{},true);
    auto view=oe::SandboxView::create_complete_agriculture_reconfiguration(std::move(session),std::nullopt,false);
    const auto path=source.root.path/"owner55.save.json";
    view->configure_save(source.root.data,t::f::map_relative,path);view->initialize(window,renderer);
    SDL_Event focus{};focus.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,focus);
    for(unsigned n=0;n<3&&view->camera().zoom!=1.;++n)key(*view,SDLK_Z);
    key(*view,SDLK_H);std::string help;
    for(const auto& page:view->agriculture_help().pages())for(const auto& row:page.rows)help+=row.text+" ";
    check(help.find("Safe to remove")!=std::string::npos&&help.find("plantation shed")!=std::string::npos&&
        help.find("stock owners remain protected")==std::string::npos,"Actual Rule39 Help retained leaf-only refusal");
    key(*view,SDLK_H);
    const auto command=sim::Command{sim::CommandType::PlaceOriginalFoodFarm,{90,110}};
    const auto bought=view->execute(command);check(bought.accepted&&bought.changed,"Paid empty Farm construction failed");
    const auto old=*view->world().building_owner_at(command.cell);save_restore(*view,path);select(*view,renderer,old);
    auto status=view->world().demolition_status(old);
    if(!status.allowed) {
        check(status.drain_supported&&!status.draining,"Empty owner has no safe lifecycle");action(*view,renderer);
        check(!view->demolition_pending(),"Drain bypassed shared confirmation semantics");
        save_restore(*view,path);select(*view,renderer,old);status=view->world().demolition_status(old);
    }
    check(status.allowed,"Settled empty Farm did not become removable");
    const auto before=view->world().snapshot();action(*view,renderer);
    check(view->demolition_pending()&&!view->recovery_safe_point(),"Owner removal bypassed blocking confirmation");
    key(*view,SDLK_ESCAPE);check(!view->demolition_pending()&&view->world().snapshot()==before,"Cancel removed paid owner");
    action(*view,renderer);key(*view,SDLK_RETURN);
    check(!view->world().building(old).placed&&view->world().agriculture_retired(old)&&
        view->world().treasury()==before.treasury&&view->world().next_building_id()==before.next_building_id&&
        !view->world().building_owner_at(command.cell),"Confirmed owner removal discarded history, refunded or retained claims");
    save_restore(*view,path);
    const auto funds=view->world().treasury();const auto price=view->world().construction_cost(command.type);
    const auto rebuild=view->execute(command);check(rebuild.accepted&&rebuild.changed,"Paid Farm rebuild on cleared footprint failed");
    const auto fresh=*view->world().building_owner_at(command.cell);
    check(old<fresh&&view->world().treasury()==funds-price&&!view->world().building(old).placed,
        "Farm rebuild reused identity, revived owner or bypassed ordinary price");
    save_restore(*view,path);check(view->render(),"Render restored rebuilt owner");
    const auto frozen=view->world().snapshot();const auto prepares=view->agriculture_inspection_prepare_count();
    oe::performance::set_enabled(true);oe::performance::reset();
    for(unsigned n=0;n<3;++n){view->update(0);check(view->render(),"Render pure Rule39 frame");}
    for(std::size_t n=0;n<static_cast<std::size_t>(oe::performance::Counter::Count);++n)
        check(!oe::performance::counter(static_cast<oe::performance::Counter>(n)),"Rule39 frame performed World/resource/navigation work");
    oe::performance::set_enabled(false);
    check(view->world().snapshot()==frozen&&view->agriculture_inspection_prepare_count()==prepares,
        "Rule39 render mutated owner state or rebuilt inspection");view->shutdown();
}
} // namespace
int main(){SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;try{
    check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy")&&SDL_Init(SDL_INIT_VIDEO),"Initialize scripted dummy SDL");
    check(SDL_CreateWindowAndRenderer("Complete reconfiguration scripted View",900,600,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE,&window,&renderer),
        "Create minimum owned menu aperture");
    source::Fixture source;art::Temp graphics;
    fs::copy(graphics.root/"data/DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/t::f::map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    complete_generation_menu(source,window,renderer);paid_owner_confirmation(source,window,renderer);
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::cout<<"Rule39 scripted menu55/F5/F9 and paid owner confirmation/rebuild passed\n";return 0;
}catch(const std::exception& e){oe::performance::set_enabled(false);std::cerr<<e.what()<<'\n';
    if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}}
