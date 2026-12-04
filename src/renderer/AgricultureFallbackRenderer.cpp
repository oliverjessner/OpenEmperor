#include "renderer/AgricultureFallbackRenderer.h"
#include "simulation/OriginalIndustryGoodsContext.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace openemperor {
namespace {
using P=scene::Point;
using Color=std::array<std::uint8_t,4>;
constexpr Color ink{51,43,35,255},skin{220,176,124,255},straw{209,180,105,255};
constexpr Color wood{136,91,51,255},wood_light{188,140,82,255},wood_dark{86,58,38,255};
constexpr Color leaf{82,128,67,255},earth{128,103,67,255},water{67,135,153,255};
Color rear_tone(Color color,bool rear) {
    if(rear)for(std::size_t i=0;i<3;++i)color[i]=static_cast<std::uint8_t>(std::max(0,int(color[i])-16));
    return color;
}
struct Builder {
    AgricultureMesh mesh;
    void triangle(P a,P b,P c,Color color) {
        if(mesh.count==mesh.triangles.size()) throw std::logic_error("Agriculture mesh exceeds bounded geometry");
        mesh.triangles[mesh.count++]={{a,b,c},color};
    }
    void quad(P a,P b,P c,P d,Color color) {triangle(a,b,c,color);triangle(a,c,d,color);}
    void rect(double x,double y,double w,double h,Color color) {
        quad({x,y},{x+w,y},{x+w,y+h},{x,y+h},color);
    }
    void line(P a,P b,double width,Color color) {
        const auto dx=b.x-a.x,dy=b.y-a.y,length=std::hypot(dx,dy);
        if(length==0)return;
        const auto x=-dy*width*.5/length,y=dx*width*.5/length;
        quad({a.x+x,a.y+y},{b.x+x,b.y+y},{b.x-x,b.y-y},{a.x-x,a.y-y},color);
    }
    void oval(double x,double y,double rx,double ry,Color color,unsigned sides=8) {
        constexpr double tau=6.28318530717958647692;
        for(unsigned i=0;i<sides;++i) {
            const auto a=tau*i/sides,b=tau*(i+1)/sides;
            triangle({x,y},{x+std::cos(a)*rx,y+std::sin(a)*ry},
                {x+std::cos(b)*rx,y+std::sin(b)*ry},color);
        }
    }
    AgricultureMesh finish() {
        if(!mesh.count)return mesh;
        double right=-std::numeric_limits<double>::infinity(),bottom=right;
        mesh.left=mesh.top=std::numeric_limits<double>::infinity();
        for(std::size_t i=0;i<mesh.count;++i)for(const auto p:mesh.triangles[i].points) {
            mesh.left=std::min(mesh.left,p.x);mesh.top=std::min(mesh.top,p.y);
            right=std::max(right,p.x);bottom=std::max(bottom,p.y);
        }
        mesh.width=right-mesh.left;mesh.height=bottom-mesh.top;return mesh;
    }
};
double cross(P a,P b,P c) {return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
void person(Builder& b,const AgricultureActorPose& pose,double origin_x=0,double origin_y=0) {
    const double facing=pose.dx-pose.dy<0 ? -1:1;
    const bool rear=pose.dx+pose.dy<0;
    const double stride=pose.moving ? std::array<double,4>{-2,0,2,0}[pose.phase%4]:0;
    const bool unloading=pose.action==AgricultureActorAction::Unloading;
    const bool working=pose.working && pose.action==AgricultureActorAction::Working;
    const double reach=unloading ? std::array<double,4>{1,4,2,0}[pose.phase%4]:
        working ? std::array<double,4>{3,7,5,1}[pose.phase%4]:1;
    const auto p=[&](double x,double y){return P{origin_x+x*facing,origin_y+y};};
    const Color coat=rear_tone(pose.kind==AgricultureActorKind::HempGrower ? Color{155,125,76,255}:
        pose.kind==AgricultureActorKind::PlantationGrower ? Color{111,115,163,255}:
        pose.kind==AgricultureActorKind::Hunter ? Color{150,106,58,255}:Color{76,141,102,255},rear);
    b.line(p(-2,-8),p(-3-stride,0),2.5,wood_dark);
    b.line(p(2,-8),p(3+stride,0),2.5,wood_dark);
    b.line(p(-3-stride,0),p(-1-stride,0),2,ink);
    b.line(p(3+stride,0),p(5+stride,0),2,ink);
    b.quad(p(-4,-18),p(4,-18),p(5,-7),p(-5,-7),coat);
    b.line(p(-4,-16),p(-6,-9-stride*.4),2.5,coat);
    b.line(p(4,-16),p(7+reach,-12-reach*.5),2.5,skin);
    b.oval(origin_x,origin_y-22,3.6,4,rear ? Color{113,83,55,255}:skin);
    b.triangle(p(-7,-24),p(0,-29),p(7,-24),straw);
    b.line(p(-7,-24),p(7,-24),1.5,wood_dark);
    if(!rear)b.rect(origin_x+facing*2-.6,origin_y-22,.9,1.1,ink);
    if(pose.kind==AgricultureActorKind::Hunter && !unloading) {
        b.line(p(8,-20),p(12,-13),1,wood_light);b.line(p(12,-13),p(8,-6),1,wood_light);
        b.line(p(8,-20),p(8,-6),.8,ink);
    } else if(working) {
        b.line(p(6+reach,-20),p(12+reach,-1),1.5,wood_light);
        b.line(p(10+reach,-2),p(16+reach,-2),2,ink);
    }
    if(pose.cargo>0 && pose.kind!=AgricultureActorKind::FoodCourier) {
        b.quad(p(-7,-17),p(-3,-16),p(-3,-8),p(-8,-9),wood_light);
        b.line(p(-8,-12),p(-3,-11),1,wood_dark);
    }
}
void animal(Builder& b,const AgricultureActorPose& pose) {
    const double facing=pose.dx-pose.dy<0 ? -1:1;
    const bool rear=pose.dx+pose.dy<0;
    const auto p=[&](double x,double y){return P{x*facing,y};};
    const auto stride=pose.moving ? std::array<double,4>{-2,0,2,0}[pose.phase%4]:0;
    const bool bird=pose.kind==AgricultureActorKind::Pheasant;
    const bool antelope=pose.kind==AgricultureActorKind::Antelope;
    const Color hide=rear_tone(bird ? Color{151,91,58,255}:antelope ? Color{185,149,91,255}:Color{119,92,73,255},rear);
    const double body_y=antelope ? -12:-6;
    for(const double x:{-5.0,5.0}) {
        b.line(p(x,body_y),p(x+stride,0),bird ? 1:1.8,wood_dark);
        if(!bird)b.line(p(x+2,body_y),p(x+2-stride,1),1.4,ink);
    }
    b.oval(0,body_y,bird ? 6:10,bird ? 4:5,hide,10);
    if(bird) {
        b.triangle(p(-4,-7),p(-17,-13),p(-8,-3),Color{71,109,96,255});
        b.line(p(4,-8),p(7,-13),3,Color{111,135,79,255});
        b.oval(facing*7,-13,2.8,2.8,Color{159,72,51,255});
        b.triangle(p(9,-13),p(13,-12),p(9,-11),straw);
    } else if(antelope) {
        b.line(p(7,-13),p(10,-22),5,hide);b.oval(facing*12,-23,4.5,3,hide);
        b.line(p(10,-25),p(8,-34),1.3,wood_dark);
        b.line(p(13,-25),p(13,-35),1.3,wood_dark);
        b.triangle(p(7,-23),p(3,-27),p(8,-25),hide);
    } else {
        b.oval(facing*9,-8,5,4,hide);b.rect(facing*13-1,-8,3,3,Color{164,121,104,255});
        b.triangle(p(7,-10),p(7,-16),p(11,-11),hide);
        b.line(p(-9,-7),p(-13,-10),1.5,hide);
    }
    if(!rear)b.rect(facing*(bird ? 8:antelope ? 14:10)-.5,bird ? -14:antelope ? -24:-9,1,1,ink);
}
void trade_person(Builder& b,const AgricultureActorPose& pose,bool spices) {
    // Both new professions share their cart's complete facing transform. The
    // only moving detail comes from an actual saved edge phase supplied here.
    const bool rear=pose.dx+pose.dy<0;
    const double stride=pose.moving ? std::array<double,4>{-2,0,2,0}[pose.phase%4]:0;
    const Color coat=rear_tone(spices ? Color{159,74,60,255}:Color{82,122,151,255},rear);
    const double x=-14;
    b.line({x-2,-8},{x-4-stride,0},2.5,wood_dark);
    b.line({x+2,-8},{x+3+stride,0},2.5,wood_dark);
    b.line({x-4-stride,0},{x-1-stride,0},2,ink);
    b.line({x+3+stride,0},{x+6+stride,0},2,ink);
    b.quad({x-4,-20},{x+4,-20},{x+5,-7},{x-5,-7},coat);
    b.line({x-4,-17},{x-6,-10-stride*.4},2.5,coat);
    b.line({x+4,-17},{x+9,-11},2.3,skin);
    b.line({x-4,-9},{x+4,-9},1.6,spices ? straw:Color{218,222,204,255});
    b.oval(x,-25,3.8,4,rear ? Color{113,83,55,255}:skin);
    if(spices) {
        b.quad({x-5,-28},{x+4,-30},{x+5,-34},{x-4,-35},Color{224,205,158,255});
        b.line({x-5,-29},{x+5,-31},1.6,Color{127,70,53,255});
        b.quad({x-5,-29},{x-2,-29},{x-1,-18},{x-4,-20},Color{211,184,127,255});
        b.line({x-3,-19},{x+2,-8},1.6,wood_dark);
    } else {
        b.quad({x-5,-28},{x+5,-28},{x+3,-33},{x-3,-33},Color{218,225,209,255});
        b.line({x-5,-28},{x+5,-28},1.5,Color{122,147,153,255});
        b.quad({x-5,-28},{x-2,-28},{x-3,-19},{x-6,-21},Color{198,213,203,255});
    }
    if(!rear) {
        b.rect(x+2,-25.5,1,1.2,ink);
        b.triangle({x+3,-25},{x+6,-23.5},{x+3,-22.5},skin);
    }
}
void trade_wheel(Builder& b,double x,double y,const AgricultureActorPose& pose) {
    b.oval(x,y,4,4,wood_dark,8);
    b.oval(x,y,2.4,2.4,wood_light,6);
    const double phase=pose.moving ? double(pose.phase%4):0;
    constexpr double quarter_turn=1.57079632679489661923;
    const double a=phase*quarter_turn/2;
    b.line({x-2.5*std::cos(a),y-2.5*std::sin(a)},
           {x+2.5*std::cos(a),y+2.5*std::sin(a)},1,wood_dark);
}
AgricultureMesh trade_actor(const AgricultureActorPose& pose,bool spices) {
    Builder b;auto local=pose;const bool reflect=pose.dx-pose.dy<0;
    if(reflect)std::swap(local.dx,local.dy);
    trade_person(b,local,spices);
    b.line({-6,-11},{8,-8},1.7,wood_light);
    b.line({-5,-8},{10,-5},1.5,wood_dark);
    trade_wheel(b,7,0,local);trade_wheel(b,25,-4,local);
    if(spices) {
        // A bare merchant's rack on the outward journey. Only real held cargo
        // adds tied spice sacks; the frame/cloth never invents stock portions.
        b.quad({3,-10},{22,-16},{30,-8},{11,-2},wood_dark);
        b.quad({3,-10},{11,-2},{11,-6},{3,-14},wood);
        b.quad({11,-2},{30,-8},{30,-12},{11,-6},wood_light);
        b.line({4,-13},{4,-25},2,wood_dark);b.line({25,-15},{25,-28},2,wood_dark);
        b.line({4,-25},{25,-28},2,wood_light);
        b.line({5,-14},{24,-17},1.5,wood_light);
        for(int n=0;n<std::clamp(pose.cargo,0,2);++n) {
            const double x=12+9.0*n,y=-18-4.0*n;
            b.oval(x,y,6,9,n ? Color{153,103,63,255}:Color{196,149,77,255},8);
            b.line({x-3,y-7},{x+3,y-7},2,Color{151,58,48,255});
            b.line({x,y-6},{x,y+6},1.4,Color{232,205,141,255});
            b.triangle({x-3,y-8},{x,y-12},{x+3,y-8},Color{177,122,62,255});
        }
    } else {
        // Shallow slatted Salt trolley, distinct from the existing Food cart.
        b.quad({2,-10},{23,-16},{30,-10},{9,-4},Color{129,140,132,255});
        b.quad({2,-10},{9,-4},{9,-8},{2,-14},wood_dark);
        b.quad({9,-4},{30,-10},{30,-14},{9,-8},wood);
        for(int n=0;n<3;++n)b.line({6+7.0*n,-11-2.0*n},{11+7.0*n,-7-2.0*n},1.1,wood_light);
        b.line({2,-14},{23,-20},1.5,wood_light);b.line({9,-8},{30,-14},1.5,wood_light);
        for(int n=0;n<std::clamp(pose.cargo,0,2);++n) {
            const double x=11+10.0*n,y=-16-3.0*n;
            b.quad({x-5,y-3},{x+3,y-5},{x+5,y+5},{x-3,y+7},Color{210,217,201,255});
            b.line({x-3,y-2},{x+3,y-3},1.6,Color{122,147,153,255});
            b.triangle({x-4,y-4},{x,y-8},{x+4,y-5},Color{242,243,216,255});
            b.line({x,y-3},{x+1,y+5},1.2,Color{157,167,145,255});
        }
    }
    if(reflect)for(std::size_t n=0;n<b.mesh.count;++n)for(auto& point:b.mesh.triangles[n].points)point.x=-point.x;
    return b.finish();
}
void site_floor(Builder& b,int side,Color color) {
    const double s=side,cy=-20*(s-1);
    b.quad({0,cy-20*s},{40*s,cy},{0,20},{-40*s,cy},color);
}
AgricultureMesh readable_tent() {
    Builder b;site_floor(b,2,Color{129,112,78,255});
    // A ridge tent with separate canvas slopes, an open dark entrance and
    // fixed camp equipment. None of these props represent inventory or actors.
    b.quad({-14,-104},{38,-78},{66,-15},{7,15},Color{203,172,111,255});
    b.triangle({-14,-104},{7,15},{-62,-19},Color{159,129,79,255});
    b.triangle({-15,-60},{-33,-3},{0,8},Color{48,45,34,255});
    b.triangle({-15,-60},{-46,-9},{-33,-3},Color{186,153,95,255});
    b.triangle({-15,-60},{0,8},{7,15},Color{224,193,129,255});
    b.line({-14,-104},{38,-78},3,wood_dark);
    b.line({-14,-104},{-62,-19},2,wood_dark);
    b.line({-62,-19},{7,15},2,wood_dark);
    b.line({-14,-104},{7,15},2,wood_light);
    for(int n=1;n<4;++n)b.line({-14+12.0*n,-104+6.0*n},{7+14.0*n,15-7.0*n},1,Color{165,132,79,255});
    b.line({-14,-104},{-76,-19},1.2,Color{218,199,147,255});
    b.line({38,-78},{76,-15},1.2,Color{218,199,147,255});
    b.rect(-77,-22,3,8,wood_dark);b.rect(75,-18,3,8,wood_dark);
    b.quad({-54,-9},{-30,3},{-24,-1},{-48,-13},wood_dark);
    b.oval(-40,-4,12,4,Color{91,111,83,255});
    b.line({-49,-7},{-46,0},1.5,wood_light);b.line({-37,-2},{-33,1},1.5,wood_light);
    b.line({51,-52},{60,-40},1.8,wood_light);b.line({60,-40},{51,-28},1.8,wood_light);
    b.line({51,-52},{51,-28},.8,Color{227,207,156,255});
    return b.finish();
}
AgricultureMesh readable_salt_mine() {
    Builder b;site_floor(b,2,Color{151,147,119,255});
    // A stone-lined extraction pit and fixed timber lifting frame. The pale
    // mineral surfaces are authored building detail, never a Salt stock count.
    b.quad({0,-54},{58,-26},{0,5},{-57,-23},Color{93,96,83,255});
    b.quad({0,-42},{39,-24},{0,-5},{-38,-24},Color{46,62,61,255});
    b.quad({0,-54},{58,-26},{39,-24},{0,-42},Color{181,180,146,255});
    b.quad({58,-26},{0,5},{0,-5},{39,-24},Color{126,134,118,255});
    b.quad({0,5},{-57,-23},{-38,-24},{0,-5},Color{150,156,132,255});
    b.quad({-57,-23},{0,-54},{0,-42},{-38,-24},Color{200,196,156,255});
    for(int n=1;n<4;++n) {
        b.line({-57+14.25*n,-23-7.75*n},{-38+9.5*n,-24-4.5*n},1,Color{103,111,98,255});
        b.line({58-14.5*n,-26+7.75*n},{39-9.75*n,-24+4.75*n},1,Color{89,103,94,255});
    }
    b.line({-43,-17},{-43,-104},6,wood_dark);b.line({-8,-2},{-8,-86},6,wood);
    b.line({-47,-108},{-4,-88},7,wood_light);
    b.line({-43,-69},{-8,-44},3,wood_light);b.line({-8,-68},{-43,-43},3,wood_light);
    b.oval(-20,-83,6,6,wood_dark);b.oval(-20,-83,3,3,wood_light,6);
    b.line({-20,-83},{-20,-29},1.2,Color{221,200,143,255});
    b.quad({-27,-38},{-15,-32},{-16,-19},{-28,-25},wood_dark);
    b.line({-27,-33},{-15,-27},2,Color{164,159,128,255});
    b.triangle({21,-8},{47,-23},{64,-7},Color{232,230,193,255});
    b.triangle({47,-23},{71,-13},{64,-7},Color{181,191,169,255});
    b.triangle({21,-8},{64,-7},{43,4},Color{208,217,187,255});
    b.triangle({-30,-1},{-13,-15},{7,2},Color{226,226,194,255});
    return b.finish();
}
AgricultureMesh readable_mill(unsigned phase) {
    Builder b;site_floor(b,5,Color{128,116,85,255});
    b.quad({-155,-80},{0,-4},{0,-69},{-155,-145},Color{189,164,119,255});
    b.quad({0,-4},{155,-80},{155,-145},{0,-69},Color{139,119,87,255});
    b.quad({-164,-145},{0,-230},{164,-145},{0,-61},Color{103,98,77,255});
    b.line({-164,-145},{0,-61},3,wood_dark);b.line({0,-61},{164,-145},3,wood_dark);
    for(int n=1;n<5;++n)b.line({-164+32.8*n,-145-17.0*n},{32.8*n,-61-16.8*n},1.5,Color{135,126,91,255});
    b.quad({-39,-19},{-7,-3},{-7,-55},{-39,-71},wood_dark);
    b.line({-20,-12},{-20,-58},2,wood_light);
    for(const double x:{-115.,-75.}) {
        const double y=-80+(x+155)*76/155;
        b.quad({x,y-24},{x+23,y-13},{x+23,y-38},{x,y-49},Color{62,78,69,255});
        b.line({x+11,y-19},{x+11,y-44},2,wood_light);
        b.line({x,y-36},{x+23,y-25},2,wood_light);
    }
    b.quad({49,-45},{74,-57},{74,-83},{49,-71},Color{63,77,66,255});
    b.line({61,-51},{61,-77},2,wood_light);b.line({49,-58},{74,-70},2,wood_light);
    // This wheel uses the caller's actual prepared work phase only. Static
    // frames, camera changes and pauses supply no new animation clock.
    const P centre{116,-74};constexpr double radius=27,tau=6.28318530717958647692;
    b.oval(centre.x,centre.y,radius,radius,wood_dark,12);
    b.oval(centre.x,centre.y,radius-4,radius-4,Color{183,144,82,255},12);
    for(unsigned n=0;n<6;++n) {
        const auto angle=tau*(n+double(phase%4)/4)/6;
        b.line(centre,{centre.x+(radius-4)*std::cos(angle),centre.y+(radius-4)*std::sin(angle)},2.5,wood_dark);
    }
    b.oval(centre.x,centre.y,4,4,Color{76,83,72,255},6);
    for(const double x:{-101.,-79.}) {
        b.oval(x,-20,11,16,Color{213,189,129,255});
        b.line({x-5,-31},{x+5,-30},2,wood_dark);
    }
    return b.finish();
}
AgricultureMesh readable_shop() {
    Builder b;site_floor(b,2,Color{139,120,88,255});
    b.quad({-61,-20},{0,10},{0,-25},{-61,-55},Color{190,156,111,255});
    b.quad({0,10},{61,-20},{61,-55},{0,-25},Color{143,112,78,255});
    b.quad({-67,-55},{0,-92},{67,-55},{0,-20},Color{82,112,98,255});
    b.line({-67,-55},{0,-20},2,wood_dark);b.line({0,-20},{67,-55},2,wood_dark);
    for(int n=1;n<4;++n)b.line({-67+16.75*n,-55-9.25*n},{16.75*n,-20-8.75*n},1,Color{119,146,120,255});
    b.quad({14,1},{31,-7},{31,-36},{14,-28},wood_dark);
    b.quad({40,-19},{55,-26},{55,-43},{40,-36},Color{60,77,64,255});
    b.line({47,-22},{47,-39},1.5,wood_light);b.line({40,-28},{55,-35},1.5,wood_light);
    for(int n=0;n<5;++n) {
        const double a=n/5.0,c=(n+1)/5.0;
        b.quad({-59+59*a,-38+30*a},{-59+59*c,-38+30*c},{-67+59*c,-18+30*c},{-67+59*a,-18+30*a},
            n%2 ? Color{227,208,156,255}:Color{170,76,58,255});
    }
    b.line({-67,-18},{-8,12},2,wood_dark);
    b.line({-67,-18},{-67,0},2,wood_dark);b.line({-8,12},{-8,18},2,wood_dark);
    b.quad({-52,-12},{-11,9},{-11,17},{-52,-4},wood_dark);
    b.quad({-56,-16},{-10,7},{-14,12},{-60,-11},wood_light);
    b.line({-39,-5},{-39,2},1.5,wood);b.line({-25,2},{-25,9},1.5,wood);
    b.oval(-42,-15,6,7,Color{180,147,91,255});b.oval(-42,-21,6,2,straw,6);
    b.oval(-23,-5,6,7,Color{152,101,64,255});b.oval(-23,-11,6,2,wood_light,6);
    return b.finish();
}
} // namespace

AgricultureMesh prepare_agriculture_actor_mesh(const AgricultureActorPose& pose) {
    if(pose.kind==AgricultureActorKind::SaltCourier)return trade_actor(pose,false);
    if(pose.kind==AgricultureActorKind::SpicesCaravan)return trade_actor(pose,true);
    Builder b;
    if(pose.kind==AgricultureActorKind::WildPig || pose.kind==AgricultureActorKind::Pheasant ||
       pose.kind==AgricultureActorKind::Antelope) animal(b,pose);
    else if(pose.kind==AgricultureActorKind::Boat) {
        double dx=double(pose.dx-pose.dy),dy=double(pose.dx+pose.dy)*.5;
        const auto length=std::hypot(dx,dy);if(length==0){dx=1;dy=0;}else{dx/=length;dy/=length;}
        const auto p=[&](double u,double v,double h=0){return P{u*dx-v*dy,u*dy+v*dx-h};};
        b.quad(p(-19,-3),p(14,-5),p(21,0),p(-14,6),wood_dark);
        b.quad(p(-17,-4,3),p(14,-5,3),p(20,0,3),p(-13,5,3),wood);
        b.line(p(-16,-4,3),p(14,-5,3),1.5,wood_light);
        b.line(p(-13,5,3),p(20,0,3),1.5,wood_light);
        const bool fishing=pose.action==AgricultureActorAction::Working;
        const bool unloading=pose.action==AgricultureActorAction::Unloading;
        const double reach=(pose.working && fishing) || pose.moving ? std::array<double,4>{0,3,5,2}[pose.phase%4]:0;
        b.line(p(-2,0,3),p(-4,0,16),4,leaf);b.oval(p(-4,0,19).x,p(-4,0,19).y,3,3,skin);
        b.triangle(p(-9,0,21),p(-4,0,25),p(1,0,21),straw);
        if(unloading) {
            const auto hand=std::array<double,4>{0,2,4,1}[pose.phase%4];
            b.line(p(-3,0,13),p(4,-1,7+hand),2,skin);
            b.line(p(-12,2,4),p(13,2,4),1.3,wood_light);
        } else b.line(p(-2,-1,13),p(10,-10-reach,0),1.3,wood_light);
        if(fishing)b.line(p(10,-10-reach,0),p(10,-10-reach,-4),.8,Color{193,211,210,255});
        for(int i=0;i<std::clamp(pose.cargo,0,4);++i) {
            const auto c=p(4+(i%2)*4,-1+(i/2)*3,5);
            b.oval(c.x,c.y,2.5,1.3,Color{112,180,194,255},4);
        }
    } else {
        const bool cart=pose.kind==AgricultureActorKind::FoodCourier;
        const bool reflect_cart=cart && pose.dx-pose.dy<0;
        auto local_pose=pose;
        // Person, hitch, wheels and physical load share one facing transform.
        // Retain the actual front/rear direction while preparing its local pose.
        if(reflect_cart)std::swap(local_pose.dx,local_pose.dy);
        person(b,local_pose,cart ? -9:0,0);
        if(cart) {
            b.line({-4,-10},{9,-7},1.5,wood_light);
            b.quad({0,-9},{15,-11},{19,-5},{4,-3},wood);
            b.line({4,-3},{4,-10},2,wood_light);b.line({18,-5},{18,-12},2,wood_light);
            b.oval(5,-1,3,3,wood_dark);b.oval(16,-3,3,3,wood_dark);
            for(int i=0;i<std::clamp(pose.cargo,0,4);++i)
                b.rect(4+(i%2)*5,-14-(i/2)*4,4,4,straw);
            if(reflect_cart)for(std::size_t i=0;i<b.mesh.count;++i)
                for(auto& point:b.mesh.triangles[i].points)point.x=-point.x;
        }
    }
    return b.finish();
}

AgricultureMesh prepare_agriculture_building_mesh(simulation::Object kind,int side,unsigned phase,bool supplied,bool readable_authored) {
    if(side<1 || side>5)throw std::logic_error("Agriculture fallback footprint outside supported geometry");
    if(readable_authored) {
        if(side==2&&kind==simulation::Object::OriginalHuntersTent)return readable_tent();
        if(side==2&&kind==simulation::Object::OriginalSaltMine37)return readable_salt_mine();
        if(side==5&&kind==simulation::Object::OriginalMill53)return readable_mill(phase);
        if(side==2&&kind==simulation::Object::OriginalFoodShop66)return readable_shop();
    }
    Builder b;const bool mill=kind==simulation::Object::OriginalMill53;
    const bool shop=kind==simulation::Object::OriginalFoodShop66;
    const bool pump=kind==simulation::Object::OriginalIrrigationPump;
    const double s=side,cy=-20*(s-1),w=33*s,d=16*s,h=mill ? 58:shop ? 33:38;
    b.quad({0,cy-20*s},{40*s,cy},{0,20},{-40*s,cy},earth);
    b.quad({-w,cy},{0,cy+d},{0,cy+d-h},{-w,cy-h},Color{184,152,104,255});
    b.quad({0,cy+d},{w,cy},{w,cy-h},{0,cy+d-h},Color{145,111,77,255});
    b.quad({-w-4,cy-h},{0,cy-d-h-20},{w+4,cy-h},{0,cy+d-h},
        shop ? Color{92,132,108,255}:Color{112,100,84,255});
    b.line({-w,cy-h},{0,cy+d-h},3,wood_dark);b.line({0,cy+d-h},{w,cy-h},3,wood_dark);
    b.quad({-14,cy+d-1},{4,cy+d-10},{4,cy+d-31},{-14,cy+d-22},wood_dark);
    if(shop) {
        b.quad({-w+5,cy+8},{0,cy+d+3},{18,cy+d-8},{-w+23,cy-3},Color{184,83,60,255});
        for(int i=0;i<3;++i)b.oval(-w+18+i*16,cy+10+i*7,6,3,straw);
    } else if(mill || pump) {
        const P centre{w*.64,cy-h*.36};
        const double radius=pump ? 14:22;
        b.oval(centre.x,centre.y,radius,radius,wood_dark,12);
        b.oval(centre.x,centre.y,radius-4,radius-4,wood_light,12);
        constexpr double tau=6.28318530717958647692;
        for(unsigned i=0;i<6;++i) {
            const auto a=tau*(i+double(phase%4)/4)/6;
            b.line(centre,{centre.x+(radius-4)*std::cos(a),centre.y+(radius-4)*std::sin(a)},2,wood_dark);
        }
        b.oval(centre.x,centre.y,4,4,wood_dark,6);
        if(pump)b.quad({-w,cy+3},{-w+22,cy+14},{-w+29,cy+10},{-w+7,cy-1},supplied ? water:earth);
    } else {
        for(int i=0;i<3;++i)b.rect(-w*.5+i*9,cy+d*.2-14,6,9,wood_light);
    }
    return b.finish();
}

AgricultureMesh prepare_agriculture_crop_mesh(simulation::Object kind,unsigned progress,unsigned target,bool wet) {
    Builder b;b.quad({0,-19},{38,0},{0,19},{-38,0},wet ? Color{84,113,83,255}:earth);
    const double growth=target ? std::clamp(double(progress)/target,0.0,1.0):0;
    const bool rice=kind==simulation::Object::OriginalRiceField;
    const bool cabbage=kind==simulation::Object::OriginalCabbageField;
    if(simulation::original_industry_plant(kind)) {
        const bool tea=kind==simulation::Object::OriginalTeaBush26;
        if(tea)for(const double x:{-13.,0.,13.})b.oval(x,-2-8*growth,6+growth*5,3+growth*4,leaf,8);
        else {
            const auto height=12+growth*22;
            b.line({0,3},{0,-height},3,wood);
            b.line({0,-height*.6},{-8,-height*.9},2,wood);
            b.line({0,-height*.6},{9,-height*.95},2,wood);
            const auto crown=kind==simulation::Object::OriginalMulberryTree28 ? Color{89,143,81,255}:Color{107,125,64,255};
            b.oval(-7,-height,5+growth*6,4+growth*6,crown,8);
            b.oval(7,-height-2,5+growth*6,4+growth*6,crown,8);
        }
        return b.finish();
    }
    if(rice)b.quad({0,-15},{31,0},{0,15},{-31,0},water);
    for(int row=0;row<3;++row)for(int col=0;col<3;++col) {
        const double x=(col-row)*10,y=(row+col)*5-10,h=2+growth*16;
        const Color crop=progress>=target && target ? straw:leaf;
        if(cabbage)b.oval(x,y-h*.25,2+growth*4,2+growth*2,crop,6);
        else {b.line({x,y},{x,y-h},1.5,crop);b.line({x,y-h*.5},{x-3,y-h*.7},1,crop);}
    }
    return b.finish();
}

bool draw_agriculture_mesh(SDL_Renderer* renderer,const AgricultureMesh& mesh,P ground,double zoom,bool preview) {
    if(mesh.count>mesh.triangles.size())return false;
    if(!renderer || !std::isfinite(zoom) || zoom<=0 || !std::isfinite(ground.x) || !std::isfinite(ground.y))return false;
    std::array<SDL_Vertex,AgricultureMesh::triangle_limit*3> vertices{};
    for(std::size_t i=0;i<mesh.count;++i)for(std::size_t v=0;v<3;++v) {
        const auto& t=mesh.triangles[i];const auto p=t.points[v];
        vertices[i*3+v]={{float(ground.x+p.x*zoom),float(ground.y+p.y*zoom)},
            {t.color[0]/255.F,t.color[1]/255.F,t.color[2]/255.F,t.color[3]/255.F*(preview ? .45F:1.F)},{}};
    }
    if(!mesh.count)return true;
    SDL_BlendMode previous; if(!SDL_GetRenderDrawBlendMode(renderer,&previous))return false;
    const bool drawn=SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND) &&
        SDL_RenderGeometry(renderer,nullptr,vertices.data(),static_cast<int>(mesh.count*3),nullptr,0);
    const bool restored=SDL_SetRenderDrawBlendMode(renderer,previous);return drawn && restored;
}
bool hit_agriculture_mesh(const AgricultureMesh& mesh,P p,double tolerance) {
    if(mesh.count>mesh.triangles.size())return false;
    if(!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(tolerance) || tolerance<0 || tolerance>1)return false;
    if(p.x<mesh.left-tolerance || p.y<mesh.top-tolerance ||
       p.x>mesh.left+mesh.width+tolerance || p.y>mesh.top+mesh.height+tolerance)return false;
    for(std::size_t i=mesh.count;i>0;--i) {
        const auto& t=mesh.triangles[i-1];if(!t.color[3])continue;
        const auto a=cross(t.points[0],t.points[1],p),b=cross(t.points[1],t.points[2],p),c=cross(t.points[2],t.points[0],p);
        if((a>=0 && b>=0 && c>=0) || (a<=0 && b<=0 && c<=0))return true;
        if(tolerance>0)for(std::size_t edge=0;edge<3;++edge) {
            // Intersect the already prepared edge with the displayed pixel's
            // axis-aligned rounding envelope. SDL software can round both
            // coordinates; a circular radius incorrectly omits diagonal edges.
            const auto u=t.points[edge],v=t.points[(edge+1)%3];double begin=0,end=1;
            const auto clip=[&](double origin,double delta,double centre){
                if(delta==0)return std::abs(origin-centre)<=tolerance;
                auto first=(centre-tolerance-origin)/delta,last=(centre+tolerance-origin)/delta;
                if(first>last)std::swap(first,last);
                begin=std::max(begin,first);end=std::min(end,last);return begin<=end;
            };
            if(clip(u.x,v.x-u.x,p.x) && clip(u.y,v.y-u.y,p.y))return true;
        }
    }
    return false;
}
} // namespace openemperor
