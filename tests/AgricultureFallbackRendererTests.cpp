#include "renderer/AgricultureFallbackRenderer.h"
#include "core/PerformanceDiagnostics.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>

namespace {
using namespace openemperor;
void check(bool value,const char* text){if(!value)throw std::runtime_error(text);}
using Surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
using Renderer=std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)>;
constexpr std::array<std::uint8_t,4> background{27,39,48,255};
std::array<std::uint8_t,4> pixel(SDL_Surface* image,int x,int y){
    std::array<std::uint8_t,4> p{};check(SDL_ReadSurfacePixel(image,x,y,&p[0],&p[1],&p[2],&p[3]),"Read actual rendered pixel");return p;
}
void clear(SDL_Renderer* renderer){check(SDL_SetRenderDrawColor(renderer,background[0],background[1],background[2],255)&&SDL_RenderClear(renderer),"Clear synthetic scene");}
std::uint64_t pixels_hash(SDL_Surface* image){
    std::uint64_t hash=UINT64_C(1469598103934665603);
    for(int y=0;y<image->h;++y)for(int x=0;x<image->w;++x)for(const auto value:pixel(image,x,y))hash=(hash^value)*UINT64_C(1099511628211);
    return hash;
}
std::filesystem::path fresh_failure_directory() {
    const auto parent=std::filesystem::path(".local/agri-mac12/pixel-failures");
    std::filesystem::create_directories(parent);
    const auto stamp=std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    for(unsigned attempt=0;attempt<64;++attempt) {
        const auto path=parent/("run-"+stamp+"-"+std::to_string(attempt));
        if(std::filesystem::create_directory(path))return path;
    }
    throw std::runtime_error("Cannot reserve fresh private pixel failure output");
}
bool same_mesh(const AgricultureMesh& a,const AgricultureMesh& b) {
    if(a.count!=b.count||a.left!=b.left||a.top!=b.top||a.width!=b.width||a.height!=b.height)return false;
    for(std::size_t n=0;n<a.count;++n) {
        if(a.triangles[n].color!=b.triangles[n].color)return false;
        for(std::size_t p=0;p<3;++p)if(a.triangles[n].points[p].x!=b.triangles[n].points[p].x||
            a.triangles[n].points[p].y!=b.triangles[n].points[p].y)return false;
    }
    return true;
}
struct ReadableBuilding {simulation::Object kind;int side;std::size_t legacy_count,count;double legacy_top;scene::Point opaque;};
constexpr std::array<ReadableBuilding,4> readable_buildings{{
    {simulation::Object::OriginalHuntersTent,2,20,50,-110,{-17,-20}},
    {simulation::Object::OriginalSaltMine37,2,20,60,-110,{-43,-60}},
    {simulation::Object::OriginalMill53,5,56,104,-238,{116,-74}},
    {simulation::Object::OriginalFoodShop66,2,40,78,-105,{-42,-21}}
}};
unsigned readable_building_pixels() {
    unsigned checked=0;std::set<std::size_t> silhouettes;
    for(const auto& building:readable_buildings) {
        const auto initial=prepare_agriculture_building_mesh(building.kind,building.side,0,false,true);
        check(initial.count==building.count&&initial.count<=AgricultureMesh::triangle_limit,
            "Readable building lost its distinct bounded construction geometry");
        silhouettes.insert(initial.count);
        for(unsigned phase=0;phase<4;++phase) {
            const auto legacy=prepare_agriculture_building_mesh(building.kind,building.side,phase);
            check(legacy.count==building.legacy_count&&legacy.top==building.legacy_top&&legacy.left==-40*building.side&&
                legacy.width==80*building.side&&legacy.top+legacy.height==20&&
                same_mesh(legacy,prepare_agriculture_building_mesh(building.kind,building.side,phase,false,false)),
                "Opt-in building style changed historical default geometry or its paid ground anchor");
            const auto mesh=prepare_agriculture_building_mesh(building.kind,building.side,phase,false,true);
            check(!same_mesh(mesh,legacy)&&same_mesh(mesh,prepare_agriculture_building_mesh(building.kind,building.side,phase,true,true)),
                "Readable building reused the old generic box or invented a supply-dependent appearance");
            check(mesh.left>=-40*building.side&&mesh.left+mesh.width<=40*building.side&&std::abs(mesh.top+mesh.height-20)<1e-9,
                "Readable body escaped its paid horizontal envelope or moved its front-ground anchor");
            for(std::size_t n=0;n<mesh.count;++n)for(const auto p:mesh.triangles[n].points)
                check(std::isfinite(p.x)&&std::isfinite(p.y)&&std::abs(p.x)<=40*building.side&&p.y<=20,
                    "Readable detail escaped bounded finite paid footprint geometry");
            if(building.kind==simulation::Object::OriginalMill53) {
                check((phase==0)==same_mesh(mesh,initial),"Actual Mill work phase did not change its prepared wheel pose");
                check(same_mesh(mesh,prepare_agriculture_building_mesh(building.kind,building.side,phase+4,false,true)),
                    "Mill wheel introduced a new clock outside the explicit four actual work phases");
            } else check(same_mesh(mesh,initial),"Static Tent/Salt/Shop artwork invented an external work/frame clock");
            for(const int zoom:{1,2,4}) {
                const int width=static_cast<int>(std::ceil(mesh.width*zoom))+32;
                const int height=static_cast<int>(std::ceil(mesh.height*zoom))+32;
                Surface image(SDL_CreateSurface(width,height,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);
                check(bool(image),"Create readable building pixel surface");
                Renderer renderer(SDL_CreateSoftwareRenderer(image.get()),SDL_DestroyRenderer);check(bool(renderer),"Create readable building renderer");
                const scene::Point ground{16-mesh.left*zoom,16-mesh.top*zoom};clear(renderer.get());
                check(SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_NONE)&&
                    draw_agriculture_mesh(renderer.get(),mesh,ground,zoom)&&SDL_FlushRenderer(renderer.get()),
                    "Draw actual readable building geometry at the requested display scale");
                SDL_BlendMode blend{};check(SDL_GetRenderDrawBlendMode(renderer.get(),&blend)&&blend==SDL_BLENDMODE_NONE,
                    "Readable geometry did not restore caller blend state");
                unsigned opaque=0,missed=0;
                // One sample per logical pixel at every actual display scale.
                // This covers the complete body without a zoom-squared test cost.
                for(int y=0;y<height;y+=zoom)for(int x=0;x<width;x+=zoom)if(pixel(image.get(),x,y)!=background) {
                    ++opaque;const scene::Point local{(x+.5-ground.x)/zoom,(y+.5-ground.y)/zoom};
                    missed+=!hit_agriculture_mesh(mesh,local,1.0/zoom);
                }
                if(missed>2)std::cerr<<"Readable building pixel miss object="<<static_cast<unsigned>(building.kind)
                    <<" phase="<<phase<<" zoom="<<zoom<<" opaque="<<opaque<<" missed="<<missed<<'\n';
                check(opaque>1000&&missed<=2,"Readable opaque pixels disagree with the actual immutable picking triangles");
                const int hit_x=static_cast<int>(std::floor(ground.x+building.opaque.x*zoom));
                const int hit_y=static_cast<int>(std::floor(ground.y+building.opaque.y*zoom));
                check(pixel(image.get(),hit_x,hit_y)!=background&&hit_agriculture_mesh(mesh,building.opaque),
                    "Distinctive visible building detail has no exact pixel/mesh hit");
                for(const scene::Point air:std::array<scene::Point,4>{{{mesh.left+8,mesh.top+8},{mesh.left+mesh.width-8,mesh.top+8},
                    {mesh.left+8,mesh.top+24},{mesh.left+mesh.width-8,mesh.top+24}}}) {
                    const int x=static_cast<int>(std::floor(ground.x+air.x*zoom)),y=static_cast<int>(std::floor(ground.y+air.y*zoom));
                    check(pixel(image.get(),x,y)==background&&!hit_agriculture_mesh(mesh,air,1.0/zoom),
                        "Transparent air inside a readable building bounding box became an invisible rectangular hit");
                }
                const auto before=pixels_hash(image.get());clear(renderer.get());
                check(draw_agriculture_mesh(renderer.get(),mesh,ground,zoom)&&SDL_FlushRenderer(renderer.get())&&pixels_hash(image.get())==before,
                    "Repeated immutable building drawing advanced its phase or changed pixels");
                ++checked;
            }
        }
        check(same_mesh(prepare_agriculture_building_mesh(building.kind,1,2,false,true),prepare_agriculture_building_mesh(building.kind,1,2)),
            "Readable flag expanded an unsupported footprint to its own preferred paid size");
    }
    check(silhouettes.size()==4,"Four readable building kinds collapsed into one generic body");
    for(const auto [kind,side]:std::array<std::pair<simulation::Object,int>,4>{{{simulation::Object::OriginalFoodFarm,3},
        {simulation::Object::OriginalIrrigationPump,2},{simulation::Object::OriginalHempFarm,2},{simulation::Object::OriginalTeaCuringShed237,2}}})
        for(const bool supplied:{false,true})check(same_mesh(prepare_agriculture_building_mesh(kind,side,3,supplied,true),
            prepare_agriculture_building_mesh(kind,side,3,supplied)),"Readable flag changed another historical building kind");
    return checked;
}
constexpr std::array<std::pair<int,int>,4> transport_directions{{{1,0},{0,1},{-1,0},{0,-1}}};
AgricultureActorPose transport_pose(AgricultureActorKind kind,int cargo,int dx,int dy,unsigned phase) {
    AgricultureActorPose pose;pose.kind=kind;pose.cargo=cargo;pose.dx=static_cast<std::int8_t>(dx);
    pose.dy=static_cast<std::int8_t>(dy);pose.phase=static_cast<std::uint8_t>(phase);pose.moving=true;
    pose.action=cargo ? AgricultureActorAction::Returning:AgricultureActorAction::Walking;return pose;
}
unsigned transport_actor_pixels() {
    static_assert(static_cast<unsigned>(AgricultureActorKind::Antelope)==8&&
        static_cast<unsigned>(AgricultureActorKind::SaltCourier)==9&&
        static_cast<unsigned>(AgricultureActorKind::SpicesCaravan)==10);
    unsigned checked=0;
    for(const auto kind:{AgricultureActorKind::SaltCourier,AgricultureActorKind::SpicesCaravan}) {
        for(const int cargo:{0,1,2})for(const auto [dx,dy]:transport_directions)for(unsigned phase=0;phase<4;++phase) {
            const auto pose=transport_pose(kind,cargo,dx,dy,phase);const auto mesh=prepare_agriculture_actor_mesh(pose);
            check(mesh.count>0&&mesh.count<=AgricultureMesh::triangle_limit&&mesh.width>20&&mesh.height>25,
                "Salt/Spices transport lost its bounded substantial authored silhouette");
            for(std::size_t n=0;n<mesh.count;++n)for(const auto point:mesh.triangles[n].points)
                check(std::isfinite(point.x)&&std::isfinite(point.y)&&std::abs(point.x)<=36&&point.y>=-40&&point.y<=5,
                    "Transport detail escaped its finite local ground envelope");
            auto repeated=pose;repeated.phase=static_cast<std::uint8_t>(phase+4);
            check(same_mesh(mesh,prepare_agriculture_actor_mesh(repeated)),"Transport introduced a phase beyond its actual modulo-four saved edge input");
            for(const int zoom:{1,2,4}) {
                const int width=static_cast<int>(std::ceil(mesh.width*zoom))+32;
                const int height=static_cast<int>(std::ceil(mesh.height*zoom))+32;
                Surface image(SDL_CreateSurface(width,height,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);check(bool(image),"Create transport pixel surface");
                Renderer renderer(SDL_CreateSoftwareRenderer(image.get()),SDL_DestroyRenderer);check(bool(renderer),"Create actual transport software renderer");
                const scene::Point ground{16-mesh.left*zoom,16-mesh.top*zoom};clear(renderer.get());
                check(SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_NONE)&&
                    draw_agriculture_mesh(renderer.get(),mesh,ground,zoom)&&SDL_FlushRenderer(renderer.get()),
                    "Draw actual Salt/Spices actor pixels at requested display scale");
                SDL_BlendMode blend{};check(SDL_GetRenderDrawBlendMode(renderer.get(),&blend)&&blend==SDL_BLENDMODE_NONE,
                    "Transport drawing changed caller blend state");
                unsigned opaque=0,missed=0;
                for(int y=0;y<height;++y)for(int x=0;x<width;++x)if(pixel(image.get(),x,y)!=background) {
                    ++opaque;missed+=!hit_agriculture_mesh(mesh,{(x+.5-ground.x)/zoom,(y+.5-ground.y)/zoom},1.0/zoom);
                }
                if(missed>2) {
                    const auto output=fresh_failure_directory();
                    const auto file=output/("transport-"+std::to_string(static_cast<unsigned>(kind))+"-cargo"+std::to_string(cargo)+
                        "-dx"+std::to_string(dx)+"-dy"+std::to_string(dy)+"-phase"+std::to_string(phase)+"-zoom"+std::to_string(zoom)+".png");
                    check(SDL_SavePNG(image.get(),file.string().c_str()),"Preserve unique actual transport failure pixels");
                    std::cerr<<"Transport opaque/hit mismatch count="<<missed<<" image="<<std::filesystem::absolute(file)<<'\n';
                }
                check(opaque>100U*static_cast<unsigned>(zoom*zoom)&&missed<=2,
                    "Drawn Salt/Spices opaque pixels cannot be picked from the same immutable triangles");
                // Find actual transparent air strictly inside the submitted
                // bounds, then exercise the production one-display-pixel rule.
                bool air=false;
                for(int y=17;y<height-17&&!air;++y)for(int x=17;x<width-17&&!air;++x) {
                    const scene::Point local{(x+.5-ground.x)/zoom,(y+.5-ground.y)/zoom};
                    if(local.x<=mesh.left||local.y<=mesh.top||local.x>=mesh.left+mesh.width||local.y>=mesh.top+mesh.height||
                       pixel(image.get(),x,y)!=background||hit_agriculture_mesh(mesh,local,1.0/zoom))continue;
                    air=true;
                }
                check(air&&!hit_agriculture_mesh(mesh,{mesh.left-1,mesh.top-1}),
                    "Salt/Spices bounds have no real transparent-air picking witness");
                const auto before=pixels_hash(image.get());clear(renderer.get());
                check(draw_agriculture_mesh(renderer.get(),mesh,ground,zoom)&&SDL_FlushRenderer(renderer.get())&&pixels_hash(image.get())==before,
                    "Repeated prepared transport drawing advanced an ambient clock or changed the actual cargo");
                ++checked;
            }
        }
        for(const int cargo:{0,1,2}) {
            auto pose=transport_pose(kind,cargo,1,0,0);pose.moving=false;
            const auto frozen=prepare_agriculture_actor_mesh(pose);
            for(unsigned phase=0;phase<4;++phase) {
                pose.phase=static_cast<std::uint8_t>(phase);pose.working=true;pose.action=AgricultureActorAction::Waiting;
                check(same_mesh(frozen,prepare_agriculture_actor_mesh(pose)),
                    "Stationary Salt/Spices actor invented movement/work from an unrelated retained phase");
            }
            pose=transport_pose(kind,cargo,1,0,2);auto mirror=pose;mirror.dx=0;mirror.dy=1;
            const auto forward=prepare_agriculture_actor_mesh(pose),turned=prepare_agriculture_actor_mesh(mirror);
            check(forward.count==turned.count,"Turning transport lost the person's hitch, cart or actual cargo");
            for(std::size_t n=0;n<forward.count;++n)for(std::size_t v=0;v<3;++v)
                check(forward.triangles[n].points[v].x==-turned.triangles[n].points[v].x&&
                    forward.triangles[n].points[v].y==turned.triangles[n].points[v].y&&
                    forward.triangles[n].color==turned.triangles[n].color,
                    "Turning Salt/Spices transport left part of its complete silhouette facing the old direction");
            std::set<std::uint64_t> directions;
            Surface image(SDL_CreateSurface(160,128,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);check(bool(image),"Create four-direction transport aperture");
            Renderer renderer(SDL_CreateSoftwareRenderer(image.get()),SDL_DestroyRenderer);check(bool(renderer),"Create direction renderer");
            for(const auto [dx,dy]:transport_directions) {
                pose=transport_pose(kind,cargo,dx,dy,2);clear(renderer.get());
                check(draw_agriculture_mesh(renderer.get(),prepare_agriculture_actor_mesh(pose),{80,100},2)&&SDL_FlushRenderer(renderer.get()),"Draw four actual Salt/Spices directions");
                directions.insert(pixels_hash(image.get()));
            }
            check(directions.size()==4,"Transport artwork collapsed front/rear or reflected saved land directions");
            std::set<std::uint64_t> phases;
            for(unsigned phase=0;phase<4;++phase) {
                pose=transport_pose(kind,cargo,1,0,phase);clear(renderer.get());
                check(draw_agriculture_mesh(renderer.get(),prepare_agriculture_actor_mesh(pose),{80,100},2)&&SDL_FlushRenderer(renderer.get()),
                    "Draw actual saved transport edge phases");phases.insert(pixels_hash(image.get()));
            }
            check(phases.size()==4,"Moving transport ignored actual saved edge phases");
        }
        const auto empty=transport_pose(kind,0,1,0,2),one=transport_pose(kind,1,1,0,2),two=transport_pose(kind,2,1,0,2);
        check(!same_mesh(prepare_agriculture_actor_mesh(empty),prepare_agriculture_actor_mesh(one))&&
            !same_mesh(prepare_agriculture_actor_mesh(one),prepare_agriculture_actor_mesh(two)),
            "Actual empty/one/two-unit transport cargo collapsed into the same sack/cart load");
        auto negative=empty;negative.cargo=-1;auto bounded=two;bounded.cargo=INT32_MAX;
        check(same_mesh(prepare_agriculture_actor_mesh(negative),prepare_agriculture_actor_mesh(empty))&&
            same_mesh(prepare_agriculture_actor_mesh(bounded),prepare_agriculture_actor_mesh(two)),
            "Transport cargo artwork escaped its bounded two-sack geometry");
    }
    check(!same_mesh(prepare_agriculture_actor_mesh(transport_pose(AgricultureActorKind::SaltCourier,0,1,0,2)),
        prepare_agriculture_actor_mesh(transport_pose(AgricultureActorKind::SpicesCaravan,0,1,0,2))),
        "Empty Salt Courier and Spices Caravan lost their distinct profession silhouettes");
    return checked;
}
void transport_contact_sheets(const std::filesystem::path& output) {
    for(const int zoom:{1,2,4}) {
        Surface sheet(SDL_CreateSurface(384*zoom,220*zoom,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);check(bool(sheet),"Create transport contact sheet");
        Renderer renderer(SDL_CreateSoftwareRenderer(sheet.get()),SDL_DestroyRenderer);check(bool(renderer),"Create transport contact renderer");clear(renderer.get());
        for(std::size_t row=0;row<transport_directions.size();++row)for(unsigned column=0;column<6;++column) {
            const auto [dx,dy]=transport_directions[row];
            const auto kind=column<3?AgricultureActorKind::SaltCourier:AgricultureActorKind::SpicesCaravan;
            const auto pose=transport_pose(kind,static_cast<int>(column%3),dx,dy,2);
            check(draw_agriculture_mesh(renderer.get(),prepare_agriculture_actor_mesh(pose),
                {double(32+64*column)*zoom,double(48+52*row)*zoom},zoom),"Draw authored empty/loaded transport contact");
        }
        check(SDL_FlushRenderer(renderer.get())&&SDL_SavePNG(sheet.get(),(output/("transport-actors-"+std::to_string(zoom)+"x.png")).string().c_str()),
            "Write private authored Salt/Spices transport capture");
    }
}
void readable_contact_sheets(const std::filesystem::path& output) {
    for(const int zoom:{1,2,4}) {
        Surface sheet(SDL_CreateSurface(1008*zoom,280*zoom,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);
        check(bool(sheet),"Create own readable building contact sheet");
        Renderer renderer(SDL_CreateSoftwareRenderer(sheet.get()),SDL_DestroyRenderer);check(bool(renderer),"Create readable contact renderer");
        clear(renderer.get());double left=16;
        for(const auto& building:readable_buildings) {
            const auto mesh=prepare_agriculture_building_mesh(building.kind,building.side,2,false,true);
            check(draw_agriculture_mesh(renderer.get(),mesh,{(left+40*building.side)*zoom,250.0*zoom},zoom),
                "Draw own readable building contact sheet");left+=80*building.side+32;
        }
        check(SDL_FlushRenderer(renderer.get())&&SDL_SavePNG(sheet.get(),(output/("buildings-readable-"+std::to_string(zoom)+"x.png")).string().c_str()),
            "Write private independently authored building contact capture");
    }
}
}
int main(){try {
    using namespace openemperor;
    Surface image(SDL_CreateSurface(256,256,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);
    check(bool(image),"Create pixel surface");Renderer renderer(SDL_CreateSoftwareRenderer(image.get()),SDL_DestroyRenderer);
    check(bool(renderer),"Create actual software renderer");
    constexpr std::array<std::pair<int,int>,4> directions{{{1,0},{0,1},{-1,0},{0,-1}}};
    std::size_t checked=0;
    for(unsigned kind=0;kind<9;++kind)for(const auto [dx,dy]:directions)for(unsigned phase=0;phase<4;++phase) {
        AgricultureActorPose pose;pose.kind=static_cast<AgricultureActorKind>(kind);pose.dx=static_cast<std::int8_t>(dx);pose.dy=static_cast<std::int8_t>(dy);
        pose.phase=static_cast<std::uint8_t>(phase);pose.moving=true;pose.cargo=kind<6?2:0;
        const auto mesh=prepare_agriculture_actor_mesh(pose);check(mesh.count>0&&mesh.count<=AgricultureMesh::triangle_limit,"Bounded prepared authored actor");
        for(const double zoom:{1.,2.,4.}) {
            clear(renderer.get());check(SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_NONE),"Set caller blend");
            check(draw_agriculture_mesh(renderer.get(),mesh,{128,176},zoom)&&SDL_FlushRenderer(renderer.get()),"Draw real authored actor pixels");
            SDL_BlendMode blend;check(SDL_GetRenderDrawBlendMode(renderer.get(),&blend)&&blend==SDL_BLENDMODE_NONE,"Draw restored caller blend");
            unsigned visible=0,missed=0;
            for(int y=20;y<215;++y)for(int x=25;x<231;++x)if(pixel(image.get(),x,y)!=background) {
                ++visible;
                // SDL's rasterized boundary has subpixel vertex rounding.
                // Use the production envelope: one displayed pixel per axis.
                const scene::Point local{(x+.5-128)/zoom,(y+.5-176)/zoom};
                const bool hit=hit_agriculture_mesh(mesh,local,1./zoom);
                if(!hit) {
                    ++missed;
                    if(missed<=8) {
                        bool diagonal=false;
                        for(const int ox:{-1,1})for(const int oy:{-1,1})
                            diagonal=diagonal||hit_agriculture_mesh(mesh,{local.x+ox*.6/zoom,local.y+oy*.6/zoom});
                        std::cerr<<"Opaque edge miss pixel="<<x<<','<<y<<" local="<<local.x<<','<<local.y<<" diagonal_pixel_neighborhood="<<diagonal<<'\n';
                    }
                }
            }
            check(visible>25*zoom*zoom,"No substantial visible actor silhouette");
            if(missed>2) {
                const auto dir=fresh_failure_directory();
                const auto name="kind-"+std::to_string(kind)+"-dx"+std::to_string(dx)+"-dy"+std::to_string(dy)+"-phase"+std::to_string(phase)+"-zoom"+std::to_string(int(zoom))+"-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".png";
                const auto path=dir/name;check(!std::filesystem::exists(path)&&SDL_SavePNG(image.get(),path.string().c_str()),"Preserve first private failure pixels");
                std::cerr<<"Mismatch kind="<<kind<<" direction="<<dx<<','<<dy<<" phase="<<phase<<" zoom="<<zoom<<" visible="<<visible<<" missed="<<missed<<" image="<<std::filesystem::absolute(path)<<'\n';
            }
            check(missed<=2,"Drawn opaque pixels cannot be picked from their actual mesh");
            check(!hit_agriculture_mesh(mesh,{mesh.left-1,mesh.top-1}),"Transparent outside mesh selected actor");
            ++checked;
        }
    }
    // Stationary actors keep the exact same rendered pose despite arbitrary
    // external frame numbers; real edge/work inputs are the only animation.
    for(unsigned kind=0;kind<9;++kind) {
        AgricultureActorPose pose;pose.kind=static_cast<AgricultureActorKind>(kind);
        std::set<std::uint64_t> frozen;
        for(unsigned phase=0;phase<4;++phase){pose.phase=static_cast<std::uint8_t>(phase);clear(renderer.get());
            check(draw_agriculture_mesh(renderer.get(),prepare_agriculture_actor_mesh(pose),{128,176},2)&&SDL_FlushRenderer(renderer.get()),"Draw stationary actor");frozen.insert(pixels_hash(image.get()));}
        check(frozen.size()==1,"Stationary actor falsely animated an untravelled route or harvest");
        std::set<std::uint64_t> facing;
        for(const auto [dx,dy]:directions) {
            pose.dx=static_cast<std::int8_t>(dx);pose.dy=static_cast<std::int8_t>(dy);pose.phase=2;pose.moving=true;
            clear(renderer.get());check(draw_agriculture_mesh(renderer.get(),prepare_agriculture_actor_mesh(pose),{128,176},4)&&SDL_FlushRenderer(renderer.get()),"Draw actual four-direction facing");
            facing.insert(pixels_hash(image.get()));
        }
        check(facing.size()==4,"Authored actor art collapses distinct actual land/water directions");
    }
    {
        AgricultureActorPose right;right.kind=AgricultureActorKind::FoodCourier;
        right.dx=1;right.dy=0;right.moving=true;right.phase=2;right.cargo=4;
        auto left=right;left.dx=0;left.dy=1;
        const auto east=prepare_agriculture_actor_mesh(right),west=prepare_agriculture_actor_mesh(left);
        check(east.count==west.count,"Turning cart lost body/load geometry");
        for(std::size_t i=0;i<east.count;++i)for(std::size_t v=0;v<3;++v) {
            const auto a=east.triangles[i].points[v],b=west.triangles[i].points[v];
            check(a.x==-b.x&&a.y==b.y,"Turning courier left its hitch, wheels or cargo facing the old direction");
        }
    }
    for(const auto kind:{AgricultureActorKind::Boat,AgricultureActorKind::Hunter}) {
        AgricultureActorPose pose;pose.kind=kind;pose.working=true;pose.phase=2;pose.cargo=1;
        pose.action=AgricultureActorAction::Working;clear(renderer.get());
        check(draw_agriculture_mesh(renderer.get(),prepare_agriculture_actor_mesh(pose),{128,176},4)&&SDL_FlushRenderer(renderer.get()),"Draw actual working phase");
        const auto working=pixels_hash(image.get());pose.action=AgricultureActorAction::Unloading;clear(renderer.get());
        check(draw_agriculture_mesh(renderer.get(),prepare_agriculture_actor_mesh(pose),{128,176},4)&&SDL_FlushRenderer(renderer.get()),"Draw distinct actual unloading phase");
        check(working!=pixels_hash(image.get()),"Dock/Tent unloading falsely depicted fishing or hunting work");
    }
    for(const auto [kind,side]:std::array<std::pair<simulation::Object,int>,4>{{{simulation::Object::OriginalMill53,5},{simulation::Object::OriginalFoodShop66,2},{simulation::Object::OriginalFoodFarm,3},{simulation::Object::OriginalIrrigationPump,2}}}) {
        const auto mesh=prepare_agriculture_building_mesh(kind,side,2);
        check(mesh.count>0&&mesh.count<=AgricultureMesh::triangle_limit,"Bounded authored building mesh");
        check(mesh.left>=-40*side&&mesh.left+mesh.width<=40*side,"Building body escaped paid horizontal footprint envelope");
        check(mesh.top+mesh.height<=20,"Building feet moved forward of complete footprint");
        bool roof=false;for(double y=mesh.top;y<mesh.top+25;y+=1)for(double x=mesh.left;x<mesh.left+mesh.width;x+=1)roof=roof||hit_agriculture_mesh(mesh,{x,y});
        check(roof,"Raised authored roof has no exact picking geometry");
    }
    const auto building_cases=readable_building_pixels();const auto transport_cases=transport_actor_pixels();
    const auto output=std::filesystem::path(".local/agri-mac12")/("mesh-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(std::filesystem::create_directories(output),"Use fresh private visual output");
    readable_contact_sheets(output);
    transport_contact_sheets(output);
    for(const int z:{1,2,4}) {
        Surface sheet(SDL_CreateSurface(9*62*z,70*z,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);
        Renderer sheet_renderer(SDL_CreateSoftwareRenderer(sheet.get()),SDL_DestroyRenderer);check(bool(sheet)&&bool(sheet_renderer),"Create authored contact sheet");clear(sheet_renderer.get());
        for(unsigned kind=0;kind<9;++kind) {
            AgricultureActorPose pose;pose.kind=static_cast<AgricultureActorKind>(kind);pose.phase=2;pose.dx=1;pose.dy=0;
            pose.moving=true;pose.cargo=kind<6?2:0;
            check(draw_agriculture_mesh(sheet_renderer.get(),prepare_agriculture_actor_mesh(pose),{double(31+kind*62)*z,double(48*z)},z),"Draw contact sheet actor");
        }
        check(SDL_FlushRenderer(sheet_renderer.get())&&SDL_SavePNG(sheet.get(),(output/("actors-"+std::to_string(z)+"x.png")).string().c_str()),"Write private authored visual capture");
    }
    const auto mesh=prepare_agriculture_actor_mesh({});
    const std::array transports{prepare_agriculture_actor_mesh(transport_pose(AgricultureActorKind::SaltCourier,2,1,0,2)),
        prepare_agriculture_actor_mesh(transport_pose(AgricultureActorKind::SpicesCaravan,2,0,-1,2))};
    std::array<AgricultureMesh,4> prepared_buildings;
    for(std::size_t n=0;n<readable_buildings.size();++n) {
        const auto& building=readable_buildings[n];prepared_buildings[n]=prepare_agriculture_building_mesh(building.kind,building.side,2,false,true);
    }
    performance::set_enabled(true);performance::reset();
    for(unsigned i=0;i<3000;++i) {
        check(draw_agriculture_mesh(renderer.get(),mesh,{128,176},1),"Pure prepared actor mesh frame");
        check(draw_agriculture_mesh(renderer.get(),transports[i%transports.size()],{128,176},1),"Pure prepared Salt/Spices transport frame");
        check(draw_agriculture_mesh(renderer.get(),prepared_buildings[i%prepared_buildings.size()],{128,176},1),"Pure prepared readable building mesh frame");
    }
    for(std::size_t i=0;i<static_cast<std::size_t>(performance::Counter::Count);++i)
        check(performance::counter(static_cast<performance::Counter>(i))==0,"Mesh draw performed forbidden World, route, decode, upload or file work");
    performance::set_enabled(false);
    std::cout<<"PASS "<<checked<<" historical actor/direction/phase/zoom, "<<transport_cases<<" Salt/Spices cargo/direction/phase/zoom and "<<building_cases<<" readable building/phase/zoom pixel cases; exact legacy defaults, shared-mesh raster picking, transparent air, frozen poses, bounded roofs and3000 pure mesh frames; captures="<<std::filesystem::absolute(output)<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<"Agriculture mesh pixels FAIL: "<<e.what()<<'\n';return 1;}}
