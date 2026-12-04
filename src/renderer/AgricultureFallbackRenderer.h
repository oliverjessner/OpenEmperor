#pragma once

#include "app/AgricultureActorPresentation.h"
#include "scene/IsoProjection.h"
#include "simulation/World.h"
#include <array>
#include <cstddef>
#include <cstdint>

struct SDL_Renderer;

namespace openemperor {

// Independently authored geometry. Build only at a World publication boundary;
// rendering and picking consume the same immutable triangles without assets.
struct AgricultureTriangle {
    std::array<scene::Point,3> points{};
    std::array<std::uint8_t,4> color{};
};
struct AgricultureMesh {
    static constexpr std::size_t triangle_limit=128;
    std::array<AgricultureTriangle,triangle_limit> triangles{};
    std::size_t count=0;
    double left=0,top=0,width=0,height=0;
};
// Salt/Spices transports use only actual held cargo and the saved moving-edge
// phase. All historical actor kinds keep their existing exact geometry.
AgricultureMesh prepare_agriculture_actor_mesh(const AgricultureActorPose&);
// The opt-in readable style is independently authored for the paid Tent2x2,
// Salt Mine2x2, Mill5x5 and FoodShop2x2 only. Legacy/default geometry stays exact.
AgricultureMesh prepare_agriculture_building_mesh(simulation::Object,int footprint_side,
                                                 unsigned actual_work_phase=0,bool supplied=false,
                                                 bool readable_authored=false);
AgricultureMesh prepare_agriculture_crop_mesh(simulation::Object,unsigned progress,
                                             unsigned target,bool wet);
bool draw_agriculture_mesh(SDL_Renderer*,const AgricultureMesh&,scene::Point ground,
                           double zoom,bool preview=false);
// Optional local tolerance represents at most one displayed pixel per axis, not
// a camera/anchor offset. Native image alpha picking is independent and exact.
bool hit_agriculture_mesh(const AgricultureMesh&,scene::Point local,double tolerance=0);

} // namespace openemperor
