// Scripted ordinary SDL input and genuine paid Worlds. This is not native
// pointer delivery or unassisted human acceptance.
#include "EconomyStartViewFixture.h"
#include "FireBootstrapFixture.h"
#include "core/PerformanceDiagnostics.h"

#include <cmath>
#include <iostream>
#include <memory>

namespace {
namespace oe=openemperor;namespace f=oe_fire_bootstrap_fixture;namespace sim=f::sim;
namespace save=f::h::save;namespace art=oe::testing::economy;namespace fs=std::filesystem;
using f::check;using Point=oe::scene::Point;using View=oe::SandboxView;using Focus=View::FireFocusControl;
void event(View& view,SDL_Event e){bool running=true;view.handle_event(e,running);check(running,"Ordinary fire UI closed the View");}
void key(View& view,SDL_Keycode code){SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=code;event(view,e);}
void pointer(View& view,SDL_Renderer* renderer,Point point,Uint32 type){
    float x=0,y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(point.x),float(point.y),&x,&y),"Invert actual renderer pointer");
    SDL_Event e{};e.type=type;if(type==SDL_EVENT_MOUSE_MOTION){e.motion.x=x;e.motion.y=y;}
    else{e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;}event(view,e);
}
Point middle(const oe::sandbox_ui::Rect& rect){check(rect.w>0&&rect.h>0,"Actual visible control has no complete rectangle");return {rect.x+rect.w*.5,rect.y+rect.h*.5};}
void click(View& view,SDL_Renderer* renderer,const oe::sandbox_ui::Rect& rect){const auto p=middle(rect);
    pointer(view,renderer,p,SDL_EVENT_MOUSE_MOTION);pointer(view,renderer,p,SDL_EVENT_MOUSE_BUTTON_DOWN);pointer(view,renderer,p,SDL_EVENT_MOUSE_BUTTON_UP);}
void wheel(View& view,SDL_Renderer* renderer,const oe::sandbox_ui::Rect& rect,float amount){
    const auto p=middle(rect);float x=0,y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(p.x),float(p.y),&x,&y),"Invert actual wheel document coordinates");
    SDL_Event e{};e.type=SDL_EVENT_MOUSE_WHEEL;e.wheel.y=amount;e.wheel.mouse_x=x;e.wheel.mouse_y=y;event(view,e);
}
std::string text(const std::vector<std::string>& rows){std::string result;for(const auto& row:rows)result+=row+" ";return result;}
std::string owner_text(const View& view){const auto id=view.selected_building();return id&&sim::original_house_kind(view.world().building(*id).kind)?
    text(view.original_house_section_lines()):text(view.inspection_lines());}
std::unique_ptr<View> view_for(f::Fixture& source,SDL_Window* window,SDL_Renderer* renderer,const sim::World* world,const char* name){
    auto session=oe::maps::load_stored_map_session(source.root.data,source.map_relative,oe::maps::FootprintPolicy::EdgeByte4x4Preview,
        oe::maps::StoredGraphicsProfile::Slot8,oe::maps::GreatWallPresentationMode::Automatic,{},true);
    auto view=View::create_hemp_reconfiguration(std::move(session),std::nullopt,false);
    view->configure_save(source.root.data,source.map_relative,source.root.path/name,world?std::optional{source.document(*world)}:std::nullopt);
    view->initialize(window,renderer);SDL_Event focused{};focused.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,focused);
    for(unsigned n=0;n<3&&view->camera().zoom!=1.;++n)key(*view,SDLK_Z);check(view->paused(),"Fresh View advanced its running clock");return view;
}
void center(View& view,Point ground){
    check(view.paused(),"Camera-neutral test requires the ordinary paused clock");const auto map=view.layout().map;const auto zoom=view.camera().zoom;
    const Point wanted{map.x+map.w*.5-ground.x*zoom,map.y+map.h*.5-ground.y*zoom};
    for(unsigned n=0;n<1000;++n){const auto now=view.camera().offset;const auto dx=wanted.x-now.x,dy=wanted.y-now.y;
        if(std::abs(dx)<1e-6&&std::abs(dy)<1e-6)return;
        View::PanKeyState held{};double seconds=.05;
        if(std::abs(dx)>=1e-6){held.left=dx>0;held.right=dx<0;seconds=std::min(seconds,std::abs(dx)/400);}
        if(std::abs(dy)>=1e-6){held.up=dy>0;held.down=dy<0;seconds=std::min(seconds,std::abs(dy)/400);}view.update(seconds,held);}
    throw std::runtime_error("Ordinary paused camera failed its bounded dual-axis pan");
}
void select(View& view,SDL_Renderer* renderer,sim::BuildingId id){
    const auto& body=view.world().building(id);const auto front=sim::building_front_cell(view.world().profile(),view.world().rule_version(),body.kind,body.cell);
    const auto ground=oe::maps::terrain_ground({unsigned(front.x),unsigned(front.y)},1);view.set_tool(5);center(view,ground);check(view.render(),"Render actual paid owner before selection");
    const auto screen=view.camera().world_to_screen(ground);
    for(int y:{-4,-12,-24,-40,-64,4,12})for(int x:{0,-4,4,-12,12,-24,24}){
        const Point point{screen.x+x*view.camera().zoom,screen.y+y*view.camera().zoom};const auto picked=view.pick(point);
        if(!picked||view.world().building_owner_at(*picked)!=id)continue;
        pointer(view,renderer,point,SDL_EVENT_MOUSE_MOTION);pointer(view,renderer,point,SDL_EVENT_MOUSE_BUTTON_DOWN);pointer(view,renderer,point,SDL_EVENT_MOUSE_BUTTON_UP);
        if(view.selected_building()==id&&!view.input_diagnostic_state().selected_walker)return;
    }
    throw std::runtime_error("Actual paid owner pixels were not selectable id="+std::to_string(static_cast<unsigned>(id)));
}
void pure(View& view){
    view.update(0);check(view.render()&&view.render(),"Warm actual prepared fire frame");const auto before=view.world().snapshot();
    const auto routes=view.world().route_refresh_count();const auto paused=view.paused();const auto speed=view.simulation_speed();
    oe::performance::set_enabled(true);oe::performance::reset();
    for(unsigned n=0;n<12;++n){check(view.city_start_guidance()!=nullptr,"Current prepared fire cache became stale during read-only frames");
        (void)view.fire_focus_controls();(void)view.inspection_lines();(void)view.original_house_section_lines();
        (void)view.income_summary_lines();(void)view.income_lines();view.update(0);check(view.render(),"Render pure normal fire guidance");}
    for(const auto counter:{oe::performance::Counter::WorldCopies,oe::performance::Counter::WorldRestores,oe::performance::Counter::WorldExecutes,
        oe::performance::Counter::BfsCalls,oe::performance::Counter::RouteRefreshes,oe::performance::Counter::SimulationTicks,
        oe::performance::Counter::FileReads,oe::performance::Counter::FileWrites,oe::performance::Counter::AssetDecodes,oe::performance::Counter::TextureUploads})
        check(oe::performance::counter(counter)==0,"Prepared fire display queried World/navigation/files/assets");
    oe::performance::set_enabled(false);check(view.world().snapshot()==before&&view.world().route_refresh_count()==routes&&view.paused()==paused&&
        view.simulation_speed()==speed,"Pure fire guidance changed paid authority, routes, clock or speed");
}
void exact_save(View& view){
    const auto before=view.world().snapshot();key(view,SDLK_F5);const auto bytes=f::h::f::read_text(view.save_path());
    const auto document=save::read_save(view.save_path());check(document.source_schema_version==58&&document.world==before,"Normal fire F5 changed complete58 state");
    key(view,SDLK_PERIOD);key(view,SDLK_F9);check(view.paused()&&view.world().snapshot()==before&&f::h::f::read_text(view.save_path())==bytes,
        "Normal fire F9 failed whole canonical state/bytes or paused restore");
    const auto* prepared=view.city_start_guidance();check(prepared&&prepared->tick==before.ticks&&prepared->command_sequence==before.command_sequence,
        "F9 retained another World/tick fire guidance cache");
}
Focus link(View& view,SDL_Renderer* renderer,Focus::Kind kind,sim::BuildingId destination={},sim::CourierId actor={}){
    for(unsigned n=0;n<100;++n){for(const auto& row:view.fire_focus_controls())if(row.kind==kind&&
        (kind==Focus::Kind::Building?row.destination==destination:row.actor.courier==actor))return row;
        const auto selected=view.selected_building();const auto region=selected&&sim::original_house_kind(view.world().building(*selected).kind)?
            view.original_house_content_rect():view.inspector_layout().content;wheel(view,renderer,region,-1);}
    throw std::runtime_error("Actual prepared fire focus row never became visible");
}
void header_income_and_owners(f::Fixture& source,SDL_Window* window,SDL_Renderer* renderer){
    auto world=source.world();const auto scene=f::build(world,false);f::operate(world,scene.farm,false);
    for(const auto tick:{0ULL,19ULL,20ULL,1999ULL,2000ULL}){
        f::through(world,tick);auto view=view_for(source,window,renderer,&world,("boundary-"+std::to_string(tick)+".json").c_str());
        const auto* facts=view->city_start_guidance();check(facts&&facts->tick==tick&&facts->fire_watches.empty(),"Normal View lost current no-Watch fire facts");
        const auto summary=text(view->income_summary_lines());check(summary.find("Fire:")!=std::string::npos&&summary.find("protected 0/")!=std::string::npos&&
            summary.find("Watch")!=std::string::npos,"Normal header omitted early fire/protection/action guidance");
        key(*view,SDLK_T);check(view->income_open(),"Normal T did not open Income/start plan");const auto plan=text(view->income_lines());
        for(const char* item:{"FIRE AND CITY START","Next:","Active workers required:","installed:","immigration","paused"})
            check(plan.find(item)!=std::string::npos,"Normal Income/start plan omitted actual staffing, liability or construction guidance");
        check(view->fire_focus_controls().empty(),"Income document inherited hidden owner focus hitboxes");pure(*view);key(*view,SDLK_T);
        for(const auto owner:{scene.homes.front(),scene.farm}){select(*view,renderer,owner);const auto rows=owner_text(*view);
            for(const char* item:{"Fire:","risk ","Protection:","Next unvisited fire:"})check(rows.find(item)!=std::string::npos,"Normal House/producer omitted prepared risk or protection");
            if(owner==scene.farm)check(rows.find("Paused work still faces fire risk")!=std::string::npos,"Paused producer promised fire immunity");
            if(tick==2000)check(rows.find("Natural expiry is not evidence")!=std::string::npos,"Active-fire owner failed to distinguish expiry from extinguishing");
            pure(*view);}
        if(tick==2000)exact_save(*view);view->shutdown();
    }
}
void actual_links_and_lifetimes(f::Fixture& source,SDL_Window* window,SDL_Renderer* renderer){
    auto world=source.world();const auto scene=f::build(world);for(std::size_t n=1;n<scene.watches.size();++n)f::operate(world,scene.watches[n],false);
    const auto id=f::earn_outward(world,scene);const auto owner=world.courier(id).owner,target=world.courier(id).target;f::operate(world,owner,false);
    auto view=view_for(source,window,renderer,&world,"outward-ui.json");
    select(*view,renderer,target);auto rows=owner_text(*view);check(rows.find("Inspector incoming:")!=std::string::npos&&rows.find("ETA tick ")!=std::string::npos&&
        rows.find("nearby or incoming Watches grant no protection")!=std::string::npos,"Actual incoming visit was hidden or labelled protection");
    const auto snapshot=view->world().snapshot();const auto routes=view->world().route_refresh_count();
    auto source_link=link(*view,renderer,Focus::Kind::Building,owner);click(*view,renderer,source_link.rect);
    check(view->selected_building()==owner&&view->world().snapshot()==snapshot&&view->world().route_refresh_count()==routes,
        "Normal source link dispatched, mutated World or selected another owner");
    rows=owner_text(*view);for(const char* item:{"Watch staff:","Inspector task:","Inspector incoming:","Route:","ETA tick "})
        check(rows.find(item)!=std::string::npos,"Normal paused Watch lost its genuinely dispatched task/path/ETA");
    for(double zoom:{1.,2.,4.}){for(unsigned n=0;n<3&&view->camera().zoom!=zoom;++n)key(*view,SDLK_Z);
        check(view->camera().zoom==zoom,"Ordinary Z failed actual map zoom");pure(*view);}
    key(*view,SDLK_F1);check(view->fire_focus_controls().empty(),"F1 exposed hidden normal fire controls");key(*view,SDLK_F1);
    auto target_link=link(*view,renderer,Focus::Kind::Building,target);click(*view,renderer,target_link.rect);
    check(view->selected_building()==target&&view->world().snapshot()==snapshot,"Normal retained-target link changed paid authority");
    auto actor_link=link(*view,renderer,Focus::Kind::Inspector,{},id);click(*view,renderer,actor_link.rect);
    check(view->input_diagnostic_state().selected_walker==static_cast<unsigned>(id)&&view->world().snapshot()==snapshot,
        "Actual Inspector link selected another lifetime or changed World");pure(*view);exact_save(*view);view->shutdown();
    // A real running press survives motion on the same saved dispatch.
    view=view_for(source,window,renderer,&world,"same-leg-ui.json");select(*view,renderer,owner);actor_link=link(*view,renderer,Focus::Kind::Inspector,{},id);
    const auto point=middle(actor_link.rect);key(*view,SDLK_PLUS);key(*view,SDLK_PLUS);key(*view,SDLK_SPACE);
    check(!view->paused()&&view->simulation_speed()==4,"Choose actual running4x clock before the ordinary focus press");
    pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_DOWN);view->update(.15);check(view->world().ticks()>world.ticks(),"Held focus did not span real World ticks");
    const auto moving=view->world().snapshot();pointer(*view,renderer,point,SDL_EVENT_MOUSE_BUTTON_UP);
    check(view->input_diagnostic_state().selected_walker==static_cast<unsigned>(id)&&view->world().snapshot()==moving&&!view->paused()&&view->simulation_speed()==4,
        "Same-dispatch motion cancelled focus or focus changed the selected running clock");key(*view,SDLK_SPACE);view->shutdown();
    // A later actual return leg on the same channel must reject the old press.
    view=view_for(source,window,renderer,&world,"stale-leg-ui.json");select(*view,renderer,owner);actor_link=link(*view,renderer,Focus::Kind::Inspector,{},id);
    const auto old=middle(actor_link.rect);key(*view,SDLK_SPACE);pointer(*view,renderer,old,SDL_EVENT_MOUSE_BUTTON_DOWN);
    for(unsigned n=0;n<4000&&view->world().courier(id).phase==sim::CourierPhase::ToWarehouse;++n)view->update(.05);
    check(view->world().courier(id).phase!=sim::CourierPhase::ToWarehouse,"Actual Inspector did not finish its outward leg");
    const auto returned=view->world().snapshot();pointer(*view,renderer,old,SDL_EVENT_MOUSE_BUTTON_UP);
    check(!view->input_diagnostic_state().selected_walker&&view->world().snapshot()==returned,"Old fire press selected another actual leg");key(*view,SDLK_SPACE);view->shutdown();
    for(unsigned boundary=0;boundary<3;++boundary){view=view_for(source,window,renderer,&world,("cancel-"+std::to_string(boundary)+".json").c_str());
        select(*view,renderer,owner);actor_link=link(*view,renderer,Focus::Kind::Inspector,{},id);const auto old_point=middle(actor_link.rect);
        const auto before=view->world().snapshot();pointer(*view,renderer,old_point,SDL_EVENT_MOUSE_BUTTON_DOWN);
        if(boundary==0){SDL_Event loss{};loss.type=SDL_EVENT_WINDOW_FOCUS_LOST;event(*view,loss);loss.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,loss);}
        else if(boundary==1)wheel(*view,renderer,view->inspector_layout().content,-1);
        else{check(SDL_SetWindowSize(window,1100,700),"Resize actual SDL window");check(view->render(),"Discover actual changed window size before resize event");}
        pointer(*view,renderer,old_point,SDL_EVENT_MOUSE_BUTTON_UP);const auto input=view->input_diagnostic_state();
        check(!input.selected_walker&&!input.map_pressed&&view->world().snapshot()==before,"Focus/scroll/real-resize boundary retained an armed fire selection or changed World");
        pure(*view);view->shutdown();}
}
void real_fire_and_historical(f::Fixture& source,SDL_Window* window,SDL_Renderer* renderer){
    auto world=source.world();const auto scene=f::delayed_watch(world);f::operate(world,scene.watches.front(),true);
    const auto id=f::earn_outward(world,scene);const auto target=world.courier(id).target;f::operate(world,scene.watches.front(),false);
    auto view=view_for(source,window,renderer,&world,"burning-outward-ui.json");select(*view,renderer,target);
    check(owner_text(*view).find("Natural expiry is not evidence")!=std::string::npos,"Burning House lacked honest extinguishing explanation");
    exact_save(*view);pure(*view);view->shutdown();f::until(world,[&]{return world.courier(id).phase==sim::CourierPhase::Returning;},"Actual fire visit never reached its burning target");
    check(world.building_fire_protected(target)&&!world.building_on_fire(target)&&world.fire_protection_remaining(target)==2400,
        "Actual UI fire control failed its real protection arrival");
    view=view_for(source,window,renderer,&world,"extinguished-return-ui.json");select(*view,renderer,scene.watches.front());
    const auto rows=owner_text(*view);check(rows.find("Inspector returning:")!=std::string::npos&&rows.find("Current leg destination: #"+
        std::to_string(static_cast<unsigned>(scene.watches.front())))!=std::string::npos,"Watch return used retained House as current leg destination");
    exact_save(*view);pure(*view);view->shutdown();
    auto session=oe::maps::load_stored_map_session(source.root.data,source.map_relative,oe::maps::FootprintPolicy::EdgeByte4x4Preview,
        oe::maps::StoredGraphicsProfile::Slot8,oe::maps::GreatWallPresentationMode::Automatic,{},true);
    auto old=View::create_advanced_food_logistics(std::move(session),std::nullopt,false);old->configure_save(source.root.data,source.map_relative,source.root.path/"old41.json");old->initialize(window,renderer);
    check(old->world().rule_version()==41&&!old->city_start_guidance()&&old->fire_focus_controls().empty(),"Rule42 fire presentation leaked into historical41");old->shutdown();
}
} // namespace
int main(){SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;try{
    check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy")&&SDL_Init(SDL_INIT_VIDEO),"Initialize ordinary scripted SDL");
    check(SDL_CreateWindowAndRenderer("Fire bootstrap scripted View",900,600,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE,&window,&renderer),"Create actual scripted SDL window");
    f::Fixture source;art::Temp graphics;fs::copy(graphics.root/"data/DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/source.map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    source.terrain=save::prepare_playable_hunting_terrain_facts(source.root.data,source.map_relative);
    source.boundary=save::prepare_land_trade_boundary_facts(source.root.data,source.map_relative);
    auto empty=view_for(source,window,renderer,nullptr,"source-binding.json");source.policy=empty->world().map_permissions();
    check(source.mask()==empty->buildable_mask()&&!empty->world().ticks()&&!empty->world().total_population()&&empty->world().buildings().empty(),
        "Fire View fixture source policy differs from the real Empty42 View");empty->shutdown();empty.reset();
    header_income_and_owners(source,window,renderer);actual_links_and_lifetimes(source,window,renderer);real_fire_and_historical(source,window,renderer);
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();std::cout<<"Actual paid fire/start guidance and ordinary View controls passed\n";return 0;
}catch(const std::exception& error){oe::performance::set_enabled(false);std::cerr<<error.what()<<'\n';if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}}
