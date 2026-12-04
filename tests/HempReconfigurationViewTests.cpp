// Independently authored map/model inputs and ordinary SDL controls. This is
// scripted View evidence, not native mouse delivery or human acceptance.
#include "EconomyStartViewFixture.h"
#include "HempReconfigurationFixture.h"
#include "core/PerformanceDiagnostics.h"
#include "persistence/RecoveryStore.h"

#include <cmath>
#include <memory>
#include <thread>

namespace {
namespace oe=openemperor;namespace sim=oe::simulation;namespace save=oe::persistence;
namespace h=oe_hemp_reconfiguration_fixture;namespace a=oe_advanced_food_logistics_fixture;
namespace art=oe::testing::economy;namespace fs=std::filesystem;
using Menu=oe::menu::MenuSession;using a::check;using Point=oe::scene::Point;
void event(Menu& menu,SDL_Event e){check(SDL_PushEvent(&e),"Queue normal menu input");while(SDL_PollEvent(&e))menu.handle_event(e);}
void key(Menu& menu,SDL_Keycode code){SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=code;event(menu,e);menu.advance();}
void event(oe::SandboxView& view,SDL_Event e){bool running=true;view.handle_event(e,running);check(running,"Ordinary View input closed its session");}
void key(oe::SandboxView& view,SDL_Keycode code){SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=code;event(view,e);}
void control(oe::SandboxView& view,SDL_Keycode code){SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=code;e.key.mod=SDL_KMOD_CTRL;event(view,e);}
void click(Menu& menu,SDL_Window* window,SDL_Renderer* renderer,const char* label){
    check(menu.render(),"Render normal menu control");const auto rect=menu.diagnostic_button_rect(label);check(rect.has_value(),"Missing explicit menu control");
    const float scale=1.5F*std::max(1.F,SDL_GetWindowPixelDensity(window));float x=0,y=0;
    check(SDL_RenderCoordinatesToWindow(renderer,(rect->x+rect->w/2)*scale,(rect->y+rect->h/2)*scale,&x,&y),"Invert actual menu coordinates");
    const auto hit=menu.diagnostic_button_hit(x,y);check(hit&&hit->enabled,"Visible menu control is not hittable");
    SDL_Event e{};e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;
    event(menu,e);e.type=SDL_EVENT_MOUSE_BUTTON_UP;event(menu,e);menu.advance();
}
void pointer(oe::SandboxView& view,SDL_Renderer* renderer,Point point,Uint32 type){
    float x=0,y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(point.x),float(point.y),&x,&y),"Invert View pointer coordinates");
    SDL_Event e{};e.type=type;
    if(type==SDL_EVENT_MOUSE_MOTION){e.motion.x=x;e.motion.y=y;}else{e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;}
    event(view,e);
}
void click(oe::SandboxView& view,SDL_Renderer* renderer,const oe::sandbox_ui::Rect& rect){
    check(rect.w>0&&rect.h>0,"Actual visible action has no full hit rectangle");const Point p{rect.x+rect.w*.5,rect.y+rect.h*.5};
    pointer(view,renderer,p,SDL_EVENT_MOUSE_MOTION);pointer(view,renderer,p,SDL_EVENT_MOUSE_BUTTON_DOWN);pointer(view,renderer,p,SDL_EVENT_MOUSE_BUTTON_UP);
}
void wheel(oe::SandboxView& view,SDL_Renderer* renderer,const oe::sandbox_ui::Rect& rect,float amount){
    check(rect.w>0&&rect.h>0,"Scroll document is not visible");pointer(view,renderer,{rect.x+rect.w*.5,rect.y+rect.h*.5},SDL_EVENT_MOUSE_MOTION);
    float x=0,y=0;check(SDL_RenderCoordinatesToWindow(renderer,float(rect.x+rect.w*.5),float(rect.y+rect.h*.5),&x,&y),"Invert actual scroll document coordinates");
    SDL_Event e{};e.type=SDL_EVENT_MOUSE_WHEEL;e.wheel.y=amount;e.wheel.mouse_x=x;e.wheel.mouse_y=y;event(view,e);
}
std::string text(const std::vector<std::string>& rows){std::string result;for(const auto& row:rows)result+=row+" ";return result;}
void wait_map(Menu& menu,unsigned rule){
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(menu.map_rules_result().status==oe::maps::MapRulesStatus::Checking&&std::chrono::steady_clock::now()<end){menu.advance();std::this_thread::yield();}
    check(menu.map_rules_can_start()&&menu.map_rules_result().request.rule_version==rule&&menu.map_rules_result().request.policy_version==3,"Wrong source-bound setup generation");
}
void start(Menu& menu){key(menu,SDLK_RETURN);check(menu.state()==Menu::State::Loading,"Start bypassed normal deferred load");check(menu.render(),"Render normal Loading");menu.advance();check(menu.state()==Menu::State::Playing,"Normal candidate did not publish");}
void bounds(Menu& menu,bool retained){
    constexpr std::array labels{"Play Original economy","X Irrigation yields (33)","L Load Save","Advanced / Legacy","Original Data Folder",
        "R Reconfigure (36)","Quit","Autosave: ON","Q Food processing (34)","G Agriculture Irrigation (rule 26)","V Food warehouses (35)",
        "P Playable Agriculture (rule 27)","E Physical Growers (31)","F Playable Fishing (rule 28)","Z Seasons (32)","Y Playable Hunting (rule 29)",
        "C Multi-field Agriculture (30)","J Irrigated harvest (37)","8 Quality-aware Food (38)","9 Reconfigure owners (39)","0 Salt & Spices (40)",
        "7 Food logistics (41)","6 Hemp reconfiguration (42)"};
    std::vector<SDL_FRect> all;const auto add=[&](const char* label){const auto r=menu.diagnostic_button_rect(label);
        check(r&&r->x>=0&&r->y>=0&&r->x+r->w<=600&&r->y+r->h<=366,"Eleven-row menu escapes600x400 or overlaps its explanatory footer");
        for(const auto& old:all)check(!SDL_HasRectIntersectionFloat(&*r,&old),"New or historical menu controls overlap");all.push_back(*r);};
    for(const auto* label:labels)add(label);if(retained)add("Enter Continue");
}
void exact_save(oe::SandboxView& view,unsigned rule,unsigned schema){
    const auto before=view.world().snapshot();key(view,SDLK_F5);const auto bytes=a::f::read_text(view.save_path());const auto document=save::read_save(view.save_path());
    check(document.source_schema_version==schema&&document.world.rule_version==rule&&document.world==before,"F5 changed exact generation or paid World");
    key(view,SDLK_PERIOD);key(view,SDLK_F9);check(view.world().snapshot()==before&&a::f::read_text(view.save_path())==bytes,"F9 changed authority or supplied canonical bytes");
}
void exact_save(Menu& menu,unsigned rule,unsigned schema){
    const auto before=menu.sandbox()->world().snapshot();key(menu,SDLK_F5);const auto path=menu.settings().last_save;
    const auto bytes=a::f::read_text(path);const auto document=save::read_save(path);
    check(document.source_schema_version==schema&&document.world.rule_version==rule&&document.world==before,"Menu F5 changed exact generation or paid World");
    menu.sandbox()->tick_once();key(menu,SDLK_F9);
    check(menu.sandbox()->world().snapshot()==before&&a::f::read_text(path)==bytes,"Menu F9 changed full authority or supplied canonical save bytes");
}
std::unique_ptr<oe::SandboxView> view_for(h::Fixture& source,SDL_Window* window,SDL_Renderer* renderer,const sim::World& world,const char* name){
    auto session=oe::maps::load_stored_map_session(source.root.data,a::f::map_relative,oe::maps::FootprintPolicy::EdgeByte4x4Preview,
        oe::maps::StoredGraphicsProfile::Slot8,oe::maps::GreatWallPresentationMode::Automatic,{},true);
    auto view=oe::SandboxView::create_hemp_reconfiguration(std::move(session),std::nullopt,false);
    view->configure_save(source.root.data,a::f::map_relative,source.root.path/name,source.document(world));view->initialize(window,renderer);
    SDL_Event e{};e.type=SDL_EVENT_WINDOW_FOCUS_GAINED;event(*view,e);return view;
}
void pure(oe::SandboxView& view){
    const auto before=view.world().snapshot();const auto routes=view.world().route_refresh_count();const auto speed=view.simulation_speed();const auto paused=view.paused();
    oe::performance::set_enabled(true);oe::performance::reset();
    for(unsigned frame=0;frame<12;++frame){(void)view.inspection_lines();(void)view.inspector_layout();(void)view.demolition_focus_controls();view.update(0);check(view.render(),"Render prepared removal inspection");}
    for(const auto count:{oe::performance::Counter::WorldCopies,oe::performance::Counter::WorldRestores,oe::performance::Counter::WorldExecutes,
        oe::performance::Counter::BfsCalls,oe::performance::Counter::RouteRefreshes,oe::performance::Counter::SimulationTicks,oe::performance::Counter::FileReads,
        oe::performance::Counter::FileWrites,oe::performance::Counter::AssetDecodes,oe::performance::Counter::TextureUploads})
        check(oe::performance::counter(count)==0,"Display/focus getter performed World/navigation/file/asset work");
    oe::performance::set_enabled(false);check(view.world().snapshot()==before&&view.world().route_refresh_count()==routes&&view.simulation_speed()==speed&&view.paused()==paused,"Prepared UI changed paid authority or clock");
}
void center(oe::SandboxView& view,Point ground){
    const auto map=view.layout().map;const auto zoom=view.camera().zoom;
    const Point wanted{map.x+map.w*.5-ground.x*zoom,map.y+map.h*.5-ground.y*zoom};
    for(unsigned n=0;n<1000;++n){const auto now=view.camera().offset;const auto dx=wanted.x-now.x,dy=wanted.y-now.y;
        if(std::abs(dx)<1e-6&&std::abs(dy)<1e-6)return;
        oe::SandboxView::PanKeyState held{};
        if(std::abs(dx)>1e-6){held.left=dx>0;held.right=dx<0;view.update(std::min(.05,std::abs(dx)/400),held);}
        else{held.up=dy>0;held.down=dy<0;view.update(std::min(.05,std::abs(dy)/400),held);}}
    throw std::runtime_error("Normal paused camera did not reach actual paid body");
}
void select(oe::SandboxView& view,SDL_Renderer* renderer,sim::BuildingId id){
    const auto& body=view.world().building(id);const auto front=sim::building_front_cell(view.world().profile(),view.world().rule_version(),body.kind,body.cell);
    const auto ground=oe::maps::terrain_ground({unsigned(front.x),unsigned(front.y)},1);
    view.set_tool(5);center(view,ground);check(view.render(),"Render actual body before pointer selection");
    const auto screen=view.camera().world_to_screen(ground);
    for(int dy:{-4,-12,-24,-40,-64,4,12})for(int dx:{0,-4,4,-12,12,-24,24}){
        const Point point{screen.x+dx*view.camera().zoom,screen.y+dy*view.camera().zoom};
        const auto picked=view.pick(point);if(!picked||view.world().building_owner_at(*picked)!=id)continue;
        pointer(view,renderer,point,SDL_EVENT_MOUSE_MOTION);pointer(view,renderer,point,SDL_EVENT_MOUSE_BUTTON_DOWN);pointer(view,renderer,point,SDL_EVENT_MOUSE_BUTTON_UP);
        if(view.selected_building()==id&&!view.input_diagnostic_state().selected_walker)return;
    }
    throw std::runtime_error("Normal actual body pixels were not selectable");
}
void field_link(oe::SandboxView& view,SDL_Renderer* renderer,sim::BuildingId field){
    for(unsigned n=0;n<100;++n){const auto rect=view.diagnostic_field_link_rect(field);if(rect.h>0){click(view,renderer,rect);check(view.selected_building()==field,"Visible Hemp field link did not select its real paid child");return;}
        wheel(view,renderer,view.inspector_layout().content,-2);}
    const auto panel=view.inspector_layout();const auto selected=view.selected_building();
    throw std::runtime_error("Actual Hemp field row never became visible: field="+std::to_string(static_cast<unsigned>(field))+
        " selected="+(selected?std::to_string(static_cast<unsigned>(*selected)):"none")+
        " scroll="+std::to_string(panel.scroll)+"/"+std::to_string(panel.scroll_limit)+" rows="+std::to_string(panel.detail_rows));
}
void remove(oe::SandboxView& view,SDL_Renderer* renderer,sim::BuildingId id){
    const auto before=view.world().snapshot();click(view,renderer,view.inspector_layout().demolition);check(view.demolition_pending(),"Settled paid body did not open existing confirmation");
    key(view,SDLK_RETURN);check(!view.world().building(id).placed&&view.world().treasury()==before.treasury&&view.world().ticks()==before.ticks&&
        view.world().buildings().size()==before.buildings.size()&&view.world().couriers().size()==before.couriers.size(),"Confirmed removal refunded, erased identities or advanced time");
}
oe::SandboxView::DemolitionFocusControl focus_link(oe::SandboxView& view,SDL_Renderer* renderer,sim::CourierId courier){
    for(unsigned n=0;n<120;++n){for(const auto& row:view.demolition_focus_controls())if(row.courier==courier)return row;
        wheel(view,renderer,view.inspector_layout().hints,-2);}
    throw std::runtime_error("Actual blocker link never became visible in its clipped removal document");
}
void hemp_parent_capacity(oe::SandboxView& view,SDL_Renderer* renderer,sim::BuildingId farm,sim::Cell at,std::size_t lifetime,bool capacity){
    const auto before=view.world().snapshot();const auto routes=view.world().route_refresh_count();
    control(view,SDLK_N);view.set_tool(17);const auto ground=oe::maps::terrain_ground({unsigned(at.x),unsigned(at.y)},1);
    const auto point=view.camera().world_to_screen(ground);pointer(view,renderer,point,SDL_EVENT_MOUSE_MOTION);view.update(0);
    const auto* facts=view.agriculture_placement_inspection();const auto selected=view.selected_building();const auto parent_id=view.active_placement_parent();const auto map=view.layout().map;
    std::optional<sim::AgriculturePlacementInspection> exhausted;
    if(!capacity){
        check(!facts&&view.tool()==5&&selected==farm&&
            view.action_disabled_reason(oe::sandbox_ui::Action::OriginalHempField).find("Lifetime Hemp Field quota")!=std::string::npos,
            "Exhausted Hemp card selected an unavailable placement tool or lost its precise lifetime quota reason");
        // A disabled build tool has no hover preview. Check the same explicit
        // paid-parent request through World's const diagnostic, without enabling it.
        sim::Command command{sim::CommandType::PlaceOriginalHempField,at};command.building_id=farm;
        exhausted=view.world().inspect_agriculture_placement(command);facts=&*exhausted;
        check(!facts->validation.accepted&&!facts->validation.changed,"Exhausted explicit Hemp parent admitted another lifetime Field");
    }else check(view.tool()==17&&facts,"Available replacement Hemp Field lost its actual normal placement preview");
    check(facts&&facts->requested_parent==farm&&facts->lifetime_children==lifetime,
        "Explicit closed-field preview lost actual global lifetime count: expected="+std::to_string(lifetime)+
        " actual="+(facts?std::to_string(facts->lifetime_children):"no-preview")+
        " farm="+std::to_string(static_cast<unsigned>(farm))+" requested="+(facts&&facts->requested_parent?std::to_string(static_cast<unsigned>(*facts->requested_parent)):"none")+
        " retained="+(parent_id?std::to_string(static_cast<unsigned>(*parent_id)):"none")+
        " selected="+(selected?std::to_string(static_cast<unsigned>(*selected)):"none")+" tool="+std::to_string(view.tool())+
        " point="+std::to_string(point.x)+","+std::to_string(point.y)+" in-map="+std::to_string(map.contains(point.x,point.y))+
        " map="+std::to_string(map.x)+","+std::to_string(map.y)+","+std::to_string(map.w)+","+std::to_string(map.h)+
        " reason="+view.action_disabled_reason(oe::sandbox_ui::Action::OriginalHempField));
    const auto parent=std::find_if(facts->parents.begin(),facts->parents.begin()+static_cast<std::ptrdiff_t>(facts->parent_count),[&](const auto& row){return row.id==farm;});
    check(parent!=facts->parents.begin()+static_cast<std::ptrdiff_t>(facts->parent_count)&&parent->active_children==0&&parent->active_limit==1&&
        parent->lifetime_children==lifetime&&parent->has_capacity==capacity,"Hemp preview confused active0/1 with retained lifetime1/2 or global exhaustion");
    control(view,SDLK_N);
    check(view.world().snapshot()==before&&view.world().route_refresh_count()==routes,
        "Hemp capacity inspection changed paid Funds, identities, actions, routes or World time");
}
void unused_and_real_loaded_drain(h::Fixture& source,SDL_Window* window,SDL_Renderer* renderer){
    auto empty=source.world();const auto farm=h::purchase(empty,sim::CommandType::PlaceOriginalHempFarm,{90,110});
    sim::Command field{sim::CommandType::PlaceOriginalHempField,{92,110}};field.building_id=farm;a::f::buy(empty,field);const auto child=*empty.building_owner_at(field.cell);
    auto view=view_for(source,window,renderer,empty,"unused-hemp58.save.json");control(*view,SDLK_N);
    check(view->selected_building()==farm&&text(view->demolition_hint_lines()).starts_with("Removal supported")&&
        view->world().demolition_status(farm).blocker==sim::DemolitionBlocker::DependentField,"Empty Hemp parent did not explain its real live child");
    const auto before=view->world().snapshot();click(*view,renderer,view->inspector_layout().demolition);
    check(view->world().snapshot()==before&&!view->demolition_pending(),"Parent Drain bypassed its undrained live child");
    field_link(*view,renderer,child);remove(*view,renderer,child);control(*view,SDLK_N);
    hemp_parent_capacity(*view,renderer,farm,field.cell,1,true);
    const auto second=view->execute(field);check(second.accepted&&second.changed,"Real second lifetime Field purchase was unavailable after closure");
    const auto child2=*view->world().building_owner_at(field.cell);check(child2>child,"Second paid Field reused the closed ID");
    field_link(*view,renderer,child2);remove(*view,renderer,child2);control(*view,SDLK_N);
    hemp_parent_capacity(*view,renderer,farm,field.cell,2,false);
    check(view->world().demolition_status(farm).allowed,"Genuinely unused and child-free Hemp Farm remained blocked");remove(*view,renderer,farm);
    const auto count=view->world().buildings().size();const auto funds=view->world().treasury();const auto cost=view->world().construction_cost(sim::CommandType::PlaceOriginalHempFarm);
    const auto bought=view->execute({sim::CommandType::PlaceOriginalHempFarm,{90,110}});const auto replacement=*view->world().building_owner_at({90,110});
    check(bought.accepted&&bought.changed&&replacement>child2&&view->world().buildings().size()==count+1&&view->world().treasury()==funds-cost,
        "Ordinary rebuilt Farm reused/refunded a closed identity");exact_save(*view,42,58);pure(*view);view->shutdown();
    auto earned=source.world();const auto scene=h::build(earned);h::earn_loaded_return(earned,scene);
    view=view_for(source,window,renderer,earned,"loaded-hemp58.save.json");control(*view,SDLK_N);field_link(*view,renderer,scene.field1);
    check(!view->world().demolition_status(scene.field1).allowed&&view->world().seasonal_hemp_grower_cargo(scene.grower)==1,"Loaded scene lost actual cargo or prematurely allows removal");
    click(*view,renderer,view->inspector_layout().demolition);check(view->world().agriculture_draining(scene.field1)&&!view->demolition_pending(),"Drain failed to retain actual loaded Hemp return");
    exact_save(*view,42,58);pure(*view);
    for(unsigned n=0;n<4000&&!view->world().demolition_status(scene.field1).allowed;++n)key(*view,SDLK_PERIOD);
    check(view->world().demolition_status(scene.field1).allowed&&h::origin(view->world(),scene.farm).harvested>0,"Loaded Grower never physically settled before field removal");
    remove(*view,renderer,scene.field1);control(*view,SDLK_N);
    if(!view->world().demolition_status(scene.farm).allowed){click(*view,renderer,view->inspector_layout().demolition);check(view->world().agriculture_draining(scene.farm),"Settled child did not permit real Farm Drain");}
    for(unsigned n=0;n<4000&&!view->world().demolition_status(scene.farm).allowed;++n)key(*view,SDLK_PERIOD);
    check(view->world().demolition_status(scene.farm).allowed,"Retained source stock or Goods trip never actually evacuated");remove(*view,renderer,scene.farm);exact_save(*view,42,58);view->shutdown();
}
void rebuilt_history_inspection(h::Fixture& source,SDL_Window* window,SDL_Renderer* renderer){
    auto world=source.world();const auto scene=h::earn_rebuilt_partial(world);
    auto view=view_for(source,window,renderer,world,"rebuilt-hemp58.save.json");control(*view,SDLK_N);
    const auto rows=text(view->inspection_lines());check(rows.find("Field #"+std::to_string(static_cast<unsigned>(scene.field1))+" closed")!=std::string::npos&&
        rows.find("Field #"+std::to_string(static_cast<unsigned>(scene.field2))+" active")!=std::string::npos&&rows.find("Reconfiguration: BLOCKED")==std::string::npos,
        "Normal Hemp inspection lost separate closed/active Field work or mislabeled removal as a production failure");
    check(h::hemp(view->world(),scene.farm).last_receipt->field_id==scene.field1,"UI reassigned an old actual receipt to its new Field");pure(*view);exact_save(*view,42,58);view->shutdown();
}
void actual_empty_inspector_focus(h::Fixture& source,SDL_Window* window,SDL_Renderer* renderer){
    auto world=source.world();const auto scene=h::build(world);h::remove(world,scene.field1);h::operate(world,scene.farm,false);
    sim::CourierId inspector{};
    h::until(world,[&]{for(const auto& courier:world.couriers())if(courier.role==sim::CourierRole::FireInspector&&courier.target==scene.farm&&
        courier.phase==sim::CourierPhase::ToWarehouse&&courier.path_vertex+4<courier.path.size()){inspector=courier.id;return true;}return false;},
        "Real empty Inspector never began a sufficiently long Hemp visit");
    const auto outward=world.snapshot();auto view=view_for(source,window,renderer,world,"inspector-hemp58.save.json");control(*view,SDLK_N);
    check(!world.courier(inspector).cargo&&!world.courier(inspector).reserved&&text(view->demolition_hint_lines()).find("Fire Inspector service visit")!=std::string::npos&&
        !view->world().demolition_status(scene.farm).allowed,"Empty real service visit was mislabeled as material settlement");
    select(*view,renderer,world.courier(inspector).owner);
    check(text(view->demolition_hint_lines()).starts_with("Removal unavailable for this building type")&&
        text(view->demolition_hint_lines()).find("Fire Inspector service visit")!=std::string::npos,
        "Unsupported Watch type was hidden behind its temporary empty service obligation");
    check(text(view->inspection_lines()).find("Reconfiguration: BLOCKED")==std::string::npos,
        "Unsupported removal was shown as a general production failure");
    control(*view,SDLK_N);
    auto link=focus_link(*view,renderer,inspector);check(link.identity_domain!=0,"Actual Inspector visit lost its stable dispatch identity");pure(*view);
    key(*view,SDLK_SPACE);check(!view->paused(),"Choose normal running clock before focus press");const Point p{link.rect.x+link.rect.w*.5,link.rect.y+link.rect.h*.5};
    pointer(*view,renderer,p,SDL_EVENT_MOUSE_BUTTON_DOWN);const auto tick=view->world().ticks();view->update(.15);check(view->world().ticks()>tick,"Held ordinary running click did not span actual World ticks");
    const auto moving=view->world().snapshot();pointer(*view,renderer,p,SDL_EVENT_MOUSE_BUTTON_UP);
    check(view->input_diagnostic_state().selected_walker==static_cast<unsigned>(inspector)&&view->world().snapshot()==moving&&!view->paused(),
        "Moving same-visit blocker could not be focused or focus changed World/clock");key(*view,SDLK_SPACE);exact_save(*view,42,58);view->shutdown();
    // The identical outbound press must not select a later leg/trip on that channel.
    world=source.restore(outward);view=view_for(source,window,renderer,world,"stale-inspector-hemp58.save.json");control(*view,SDLK_N);link=focus_link(*view,renderer,inspector);
    const Point old{link.rect.x+link.rect.w*.5,link.rect.y+link.rect.h*.5};key(*view,SDLK_SPACE);pointer(*view,renderer,old,SDL_EVENT_MOUSE_BUTTON_DOWN);
    for(unsigned n=0;n<4000&&view->world().courier(inspector).phase==sim::CourierPhase::ToWarehouse;++n)view->update(.05);
    check(view->world().courier(inspector).phase!=sim::CourierPhase::ToWarehouse,"Real Inspector never completed its outbound leg");
    const auto settled=view->world().snapshot();pointer(*view,renderer,old,SDL_EVENT_MOUSE_BUTTON_UP);
    check(!view->input_diagnostic_state().selected_walker&&view->world().snapshot()==settled,"Old outgoing link selected a different real leg or changed authority");
    key(*view,SDLK_SPACE);view->shutdown();
    h::until(world,[&]{const auto& courier=world.courier(inspector);return courier.phase==sim::CourierPhase::Returning&&courier.path_vertex+4<courier.path.size();},
        "Actual Inspector never exposed its empty real return");
    view=view_for(source,window,renderer,world,"returning-inspector-hemp58.save.json");control(*view,SDLK_N);link=focus_link(*view,renderer,inspector);
    check(text(view->demolition_hint_lines()).find("Returning")!=std::string::npos&&link.identity_domain!=0&&!view->world().demolition_status(scene.farm).allowed,
        "Returning empty Inspector vanished, lost its actual arrival identity or granted early removal");
    exact_save(*view,42,58);click(*view,renderer,link.rect);check(view->input_diagnostic_state().selected_walker==static_cast<unsigned>(inspector),"Real returning service visit could not be selected");view->shutdown();
}

void menu_generation(h::Fixture& source,SDL_Window* window,SDL_Renderer* renderer){
    const auto app=source.root.path/"hemp-menu";oe::menu::Settings settings;settings.data_root=source.root.data;settings.last_map=a::f::map_relative;oe::menu::write_settings(app,settings);
    Menu menu({},app);menu.initialize(window,renderer);bounds(menu,false);click(menu,window,renderer,"6 Hemp reconfiguration (42)");wait_map(menu,42);
    check(menu.hemp_reconfiguration_setup()&&!menu.advanced_food_logistics_setup()&&menu.original_agriculture_setup(),"New setup silently selected inherited41");
    check(menu.start_summary_lines().at(0)=="Rule42 / policy3 / schema58","Prestart summary lost exact42 identity");start(menu);
    check(menu.sandbox()->world().hemp_reconfiguration_state()&&menu.sandbox()->world().ticks()==0&&!menu.sandbox()->world().buildings().empty()&&
        !menu.sandbox()->world().total_population()&&menu.sandbox()->world().construction_spent_total()>0,"Paid42 starter granted population/time or bypassed real purchases");
    check(std::string(SDL_GetWindowTitle(window)).find("save schema 58")!=std::string::npos,"42 title lost exact58");exact_save(menu,42,58);
    check(!menu.recovery_history_id().empty(),"New42 start/F9 failed its normal Recovery58 history");
    save::RecoveryStore recovery(app,source.root.data,save::recovery_storage_budget_bytes,save::RecoveryAccess::OriginalProduction);
    const auto catalog=recovery.catalog();bool bound=false;
    for(const auto& history:catalog.histories)if(history.history_id==menu.recovery_history_id())for(const auto& entry:history.entries)
        if(entry.loadable()){check(entry.rule_version==42&&entry.schema==58,"Recovery history selected inherited57 instead of58");bound=true;}
    check(bound,"Normal42 Recovery history has no actual loadable58 payload");
    const auto saved=menu.sandbox()->world().snapshot();key(menu,SDLK_ESCAPE);bounds(menu,true);key(menu,SDLK_L);start(menu);
    check(menu.sandbox()->world().snapshot()==saved,"Listed58 load changed exact paid state");key(menu,SDLK_ESCAPE);key(menu,SDLK_6);wait_map(menu,42);
    click(menu,window,renderer,"P Paid four-house starter");start(menu);
    check(menu.sandbox()->world().ticks()==0&&menu.sandbox()->world().buildings().empty()&&menu.sandbox()->world().couriers().empty()&&
        menu.sandbox()->world().treasury()==12000&&menu.sandbox()->world().hemp_reconfiguration_state()->epochs.empty(),"Explicit Empty42 invented construction, stock or epoch history");
    exact_save(menu,42,58);key(menu,SDLK_ESCAPE);key(menu,SDLK_9);wait_map(menu,39);start(menu);
    check(menu.sandbox()->world().rule_version()==39&&!menu.sandbox()->world().hemp_reconfiguration_state(),"Historical9 gained42authority");
    exact_save(menu,39,55);key(menu,SDLK_ESCAPE);key(menu,SDLK_7);wait_map(menu,41);start(menu);
    check(menu.sandbox()->world().rule_version()==41&&!menu.sandbox()->world().hemp_reconfiguration_state(),"Historical7 gained42authority");
    check(menu.settings().profile==sim::RulesProfile::CityV11&&sim::current_rule_version(sim::RulesProfile::CityV11)==3&&sim::current_rule_version(sim::RulesProfile::CityV16)==4,
        "New opt-in changed general rule defaults");menu.shutdown();
}
} // namespace
int main(){SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;try{
    check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy")&&SDL_Init(SDL_INIT_VIDEO),"Initialize scripted SDL");
    check(SDL_CreateWindowAndRenderer("Hemp reconfiguration scripted View",900,600,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE,&window,&renderer),"Create600x400 logical menu");
    h::Fixture source;art::Temp graphics;fs::copy(graphics.root/"data/DATA",source.root.data/"DATA",fs::copy_options::recursive);
    art::write(source.root.data/a::f::map_relative,oe_fishing_fixture::encoded_map(source.raw,source.fertility,true));
    // Presentation tiles change the complete source-map bytes. Bind every
    // immutable map context to those final bytes before creating any World.
    source.terrain=save::prepare_playable_hunting_terrain_facts(source.root.data,a::f::map_relative);
    source.boundary=save::prepare_land_trade_boundary_facts(source.root.data,a::f::map_relative);
    {
        auto session=oe::maps::load_stored_map_session(source.root.data,a::f::map_relative,oe::maps::FootprintPolicy::EdgeByte4x4Preview,
            oe::maps::StoredGraphicsProfile::Slot8,oe::maps::GreatWallPresentationMode::Automatic,{},true);
        auto empty=oe::SandboxView::create_hemp_reconfiguration(std::move(session),std::nullopt,false);
        empty->configure_save(source.root.data,a::f::map_relative,source.root.path/"source-binding58.save.json");
        empty->initialize(window,renderer);
        // Earn the later fixture Worlds under the same complete source-derived
        // permissions used by normal loading, rather than a handmade land mask.
        source.policy=empty->world().map_permissions();
        check(source.policy&&source.mask()==empty->buildable_mask()&&empty->world().buildings().empty()&&
            !empty->world().ticks()&&!empty->world().total_population(),"View fixture did not bind the exact empty source policy and buildable mask");
        empty->shutdown();
    }
    menu_generation(source,window,renderer);
    unused_and_real_loaded_drain(source,window,renderer);
    rebuilt_history_inspection(source,window,renderer);
    actual_empty_inspector_focus(source,window,renderer);
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();std::cout<<"Exact42/58 menu, paid/empty paths and prepared removal UI passed\n";return 0;
}catch(const std::exception& e){oe::performance::set_enabled(false);std::cerr<<e.what()<<'\n';if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}}
