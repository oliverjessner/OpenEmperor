#pragma once

#include "simulation/World.h"
#include "simulation/original/IrrigationRules.h"
#include "simulation/original/FishingRules.h"

#include <initializer_list>
#include <stdexcept>

namespace openemperor::simulation::shore_placement_diagnostics {

inline std::uint32_t mask(std::initializer_list<ShoreCellCheck> checks) {
    std::uint32_t result=0;for(const auto check:checks)result|=static_cast<std::uint32_t>(check);return result;
}
// No predicate lives in this collector. It records only the values evaluated
// by the existing validator, preserving its original short-circuit order.
class Collector {
public:
    explicit Collector(ShorePlacementInspection* output):output_(output) {}
    explicit operator bool() const noexcept {return output_!=nullptr;}
    ShorePlacementCell& row(Cell cell) {
        for(std::size_t n=0;n<output_->cell_count;++n)if(output_->cells[n].cell==cell)return output_->cells[n];
        if(output_->cell_count==output_->cells.size())throw std::logic_error("Shore diagnostic exceeds existing bounded geometry");
        auto& result=output_->cells[output_->cell_count++];result.cell=cell;return result;
    }
    void role(Cell cell,ShoreCellRole role,std::uint32_t checks=0) {
        if(!output_)return;auto& value=row(cell);value.roles|=static_cast<std::uint16_t>(role);value.required|=checks;
    }
    bool test(Cell cell,ShoreCellCheck check,bool passed,const char* reason) {
        if(output_) {
            auto& value=row(cell);const auto bit=static_cast<std::uint32_t>(check);value.evaluated|=bit;
            (passed?value.passed:value.failed)|=bit;
            if(!passed&&!output_->first_failure_cell) {
                output_->first_failure_cell=cell;
                output_->explanation=std::string(reason)+" at "+std::to_string(cell.x)+","+std::to_string(cell.y);
            }
        }
        return passed;
    }
    void raw(Cell cell,std::uint32_t value) {if(output_)row(cell).raw=value;}
    void height(Cell cell,std::int8_t value) {if(output_)row(cell).height=value;}
    void owner(Cell cell,std::optional<BuildingId> value) {if(output_)row(cell).owner=value;}
    void pump(const original::PumpGeometry& shape) {
        if(!output_)return;
        const auto claims=mask({ShoreCellCheck::InBounds,ShoreCellCheck::NoInfrastructure,ShoreCellCheck::NoOwner,
            ShoreCellCheck::Empty,ShoreCellCheck::NoDitch,ShoreCellCheck::NoActor,ShoreCellCheck::NoWorker});
        for(const auto cell:shape.footprint)role(cell,ShoreCellRole::Body,claims);
        for(const auto cell:shape.water)role(cell,ShoreCellRole::Water,
            mask({ShoreCellCheck::InBounds,ShoreCellCheck::WaterPermission,ShoreCellCheck::RawTerrain}));
        for(const auto cell:shape.land)role(cell,ShoreCellRole::Land,
            mask({ShoreCellCheck::InBounds,ShoreCellCheck::LandPermission,ShoreCellCheck::RawTerrain,
                ShoreCellCheck::NoInfrastructure,ShoreCellCheck::NoOwner,ShoreCellCheck::Empty}));
        for(const auto cell:shape.seeds)role(cell,ShoreCellRole::Seed);
    }
    void quay(const original::FishingQuayGeometry& shape) {
        if(!output_)return;
        const auto claims=mask({ShoreCellCheck::InBounds,ShoreCellCheck::NoInfrastructure,ShoreCellCheck::NoOwner,
            ShoreCellCheck::Empty,ShoreCellCheck::NoDitch,ShoreCellCheck::NoActor,ShoreCellCheck::NoWorker});
        for(const auto cell:shape.body)role(cell,ShoreCellRole::Body,claims);
        role(shape.dock,ShoreCellRole::Dock,claims);
        for(const auto cell:shape.water)role(cell,ShoreCellRole::Water,
            mask({ShoreCellCheck::InBounds,ShoreCellCheck::Boundary,ShoreCellCheck::WaterPermission,
                ShoreCellCheck::Unprotected,ShoreCellCheck::ZeroHeight,ShoreCellCheck::RawTerrain,ShoreCellCheck::NoFixedPassage}));
        for(const auto cell:shape.land)role(cell,ShoreCellRole::Land,
            mask({ShoreCellCheck::InBounds,ShoreCellCheck::LandPermission,ShoreCellCheck::Unprotected,
                ShoreCellCheck::ZeroHeight,ShoreCellCheck::RawTerrain}));
    }
private:
    ShorePlacementInspection* output_;
};

} // namespace openemperor::simulation::shore_placement_diagnostics
