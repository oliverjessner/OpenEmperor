#include "app/SandboxUiLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace openemperor::sandbox_ui {

std::span<const Action> tool_group_actions(ToolGroup group) {
    static constexpr Action city[]={Action::Road,Action::RemoveRoad,Action::Household,Action::OriginalElitePlot,
        Action::OriginalWaterWell,Action::Well,Action::FireWatch,Action::HealthPost,Action::ServicePost,
        Action::OriginalAncestorShrine,Action::OriginalDaoistShrine,Action::OriginalBuddhistShrine,
        Action::OriginalConfucianAcademy,Action::OriginalMusicSchool,Action::OriginalAcrobatSchool,
        Action::OriginalDramaSchool,Action::Desirability,Action::Bridge,Action::Ramp,Action::Reset};
    static constexpr Action agriculture[]={Action::OriginalFoodFarm,Action::OriginalWheatField,Action::OriginalMilletField,
        Action::OriginalRiceField,Action::OriginalCabbageField,Action::OriginalSoybeanField,
        Action::OriginalHempFarm,Action::OriginalHempField,Action::IrrigationDitch,Action::IrrigationPump,
        Action::RotateIrrigationPump,Action::RemoveIrrigationDitch,Action::IrrigationOverlay,
        Action::OriginalFishingQuay,Action::RotateFishingQuay,Action::OriginalHuntersTent};
    static constexpr Action food[]={Action::Market,Action::Warehouse,Action::OriginalMill,Action::OriginalFoodShop,
        Action::CycleMillRecipe,Action::ConfigureSupplementImport,Action::ImportSpices,
        Action::CycleFoodRoute,Action::PreviousFoodRoute};
    static constexpr Action materials[]={Action::Clay,Action::Pottery,Action::OriginalLoggingShed,
        Action::OriginalBronzeSmelter,Action::OriginalBronzewareMaker,Action::OriginalLacquerwareMaker,
        Action::OriginalPaperMaker,Action::OriginalWeaver,Action::OriginalTeaCuringShed,
        Action::OriginalLacquerRefinery,Action::OriginalSilkwormShed,Action::OriginalTeaBush,
        Action::OriginalLacquerTree,Action::OriginalMulberryTree,Action::OriginalSaltMine};
    switch(group) {
    case ToolGroup::City:return city;case ToolGroup::Agriculture:return agriculture;
    case ToolGroup::FoodLogistics:return food;case ToolGroup::Materials:return materials;
    }
    return {};
}
const char* tool_group_name(ToolGroup group) {
    switch(group) {
    case ToolGroup::City:return "City / services";case ToolGroup::Agriculture:return "Agriculture";
    case ToolGroup::FoodLogistics:return "Food / logistics";case ToolGroup::Materials:return "Materials";
    }
    return "Tools";
}
std::optional<ToolGroup> tool_group_for_action(Action action) {
    for(const auto group:{ToolGroup::City,ToolGroup::Agriculture,ToolGroup::FoodLogistics,ToolGroup::Materials})
        if(std::find(tool_group_actions(group).begin(),tool_group_actions(group).end(),action)!=tool_group_actions(group).end())return group;
    return std::nullopt;
}

std::vector<std::string> wrap_text(const std::vector<std::string>& lines,std::size_t columns) {
    columns=std::max<std::size_t>(1,columns);
    std::vector<std::string> result;
    for (auto remaining:lines) {
        while (remaining.size()>columns) {
            auto end=remaining.rfind(' ',columns);
            if (end==std::string::npos || end==0) end=columns;
            result.push_back(remaining.substr(0,end));
            remaining.erase(0,end);
            if (!remaining.empty() && remaining.front()==' ') remaining.erase(0,1);
        }
        result.push_back(std::move(remaining));
    }
    return result;
}

std::optional<Action> Layout::button_at(double x,double y) const {
    for (const auto& button:buttons)
        if (button.rect.contains(x,y)) return button.action;
    return std::nullopt;
}

bool Layout::ui_at(double x,double y) const {
    return top.contains(x,y) || toolbar.contains(x,y) || status.contains(x,y) ||
        panel.contains(x,y);
}

namespace {
int bounded_int(std::int64_t value) {
    return static_cast<int>(std::clamp(value,std::int64_t{0},
        std::int64_t{std::numeric_limits<int>::max()}));
}
int row_height(std::size_t rows,int stride) {
    const auto limit=static_cast<std::size_t>(std::numeric_limits<int>::max()/stride);
    return rows>limit ? std::numeric_limits<int>::max():static_cast<int>(rows)*stride;
}
Rect contained_rect(Rect rect,Rect panel) {
    if (rect.w<=0 || rect.h<=0 || rect.x<panel.x || rect.y<panel.y ||
        std::int64_t{rect.x}+rect.w>std::int64_t{panel.x}+panel.w ||
        std::int64_t{rect.y}+rect.h>std::int64_t{panel.y}+panel.h) return {};
    return rect;
}
Rect inspector_row(std::size_t index,std::size_t count,int origin,int stride,
                   int scroll,Rect viewport) {
    if (index>=count || index>static_cast<std::size_t>(std::numeric_limits<int>::max()/stride))
        return {};
    const auto y=std::int64_t{origin}+static_cast<int>(index)*stride-scroll;
    if (y<std::numeric_limits<int>::min() || y>std::numeric_limits<int>::max()) return {};
    return visible_text_row(static_cast<int>(y),stride,viewport);
}
} // namespace

Rect visible_text_row(int y,int height,Rect viewport) {
    if (height<=0 || viewport.w<=0 || viewport.h<=0 || y<viewport.y ||
        std::int64_t{y}+height>std::int64_t{viewport.y}+viewport.h) return {};
    return {viewport.x,y,viewport.w,height};
}

Rect InspectorLayout::list_row_rect(std::size_t index) const {
    return inspector_row(index,list_rows,list_y-2*scale,18*scale,scroll,content);
}
Rect InspectorLayout::detail_row_rect(std::size_t index) const {
    return inspector_row(index,detail_rows,detail_y,17*scale,scroll,content);
}
Rect InspectorLayout::hint_row_rect(std::size_t index) const {
    return inspector_row(index,hint_rows,hint_y,17*scale,hint_scroll,hints);
}
std::optional<std::size_t> InspectorLayout::list_row_at(double x,double y) const {
    if (!std::isfinite(x) || !std::isfinite(y) || !content.contains(x,y)) return std::nullopt;
    const double relative=y-list_y+2*scale+scroll;
    if (relative<0 || relative>=static_cast<double>(list_rows)*18*scale) return std::nullopt;
    const auto index=static_cast<std::size_t>(relative/(18*scale));
    if (list_row_rect(index).contains(x,y)) return index;
    return std::nullopt;
}

InspectorLayout make_inspector_layout(Rect panel,int scale,std::size_t buildings,
    std::size_t details,std::size_t hint_rows,bool status_first,bool operations,
    bool demolition,int scroll,int hint_scroll,bool compact_reconfiguration) {
    InspectorLayout out;
    // Actual UI scales are small; this also keeps every fixed offset bounded.
    out.scale=std::clamp(scale,1,std::numeric_limits<int>::max()/1024);
    const int unit=out.scale;
    out.list_rows=buildings;out.detail_rows=details;
    out.hint_rows=demolition ? hint_rows:0;
    panel.w=std::max(0,panel.w);panel.h=std::max(0,panel.h);
    const int bottom=bounded_int(std::int64_t{panel.y}+panel.h);
    const int fixed_top=std::min(bottom,bounded_int(std::int64_t{panel.y}+44*unit));
    const Rect fixed_bounds{panel.x,fixed_top,panel.w,std::max(0,bottom-fixed_top)};
    const int text_width=std::max(0,panel.w-20*unit);
    const int text_x=bounded_int(std::int64_t{panel.x}+10*unit);
    // Preserve the historical two-line footer and its control positions. Long
    // hints may use at most four rows / one quarter of the panel; the remainder
    // is a separate bounded scroll document instead of displacing all details.
    const int hint_budget=std::min(68*unit,panel.h/4);
    const int hint_height=demolition ? std::min(compact_reconfiguration ? 34*unit:hint_budget,
        std::max(34*unit,row_height(hint_rows,17*unit))):0;
    const int extra=std::max(0,hint_height-34*unit);
    int content_bottom=bottom-8*unit;
    if (demolition) {
        out.demolition=contained_rect({text_x,bottom-78*unit-extra,text_width,28*unit},fixed_bounds);
        out.hints=contained_rect({text_x,bottom-42*unit-extra,text_width,hint_height},fixed_bounds);
        out.hint_y=out.hints.y;
        content_bottom=bottom-(operations ? 180:90)*unit-extra;
    } else if (operations) content_bottom=bottom-104*unit;
    if (operations) {
        out.operation_toggle=contained_rect({text_x,
            bottom-(demolition ? 168:92)*unit-extra,text_width,28*unit},fixed_bounds);
        const int gap=4*unit,width=std::max(0,(text_width-2*gap)/3);
        for (int i=0;i<3;++i) out.operation_priorities[static_cast<std::size_t>(i)]=
            contained_rect({text_x+i*(width+gap),bottom-(demolition ? 124:48)*unit-extra,
                width,28*unit},fixed_bounds);
    }
    if (demolition && compact_reconfiguration) {
        // Rule36 shares the existing action path, with two control rows so the
        // inherited 900x600 agriculture viewport keeps three complete details.
        const int gap=4*unit,half=std::max(0,(text_width-gap)/2);
        out.hints=contained_rect({text_x,bottom-38*unit,text_width,hint_height},fixed_bounds);
        out.hint_y=out.hints.y;
        if (operations) {
            out.operation_toggle=contained_rect({text_x,bottom-105*unit,half,28*unit},fixed_bounds);
            out.demolition=contained_rect({text_x+half+gap,bottom-105*unit,text_width-half-gap,28*unit},fixed_bounds);
            const int priority_width=std::max(0,(text_width-2*gap)/3);
            for (int i=0;i<3;++i) out.operation_priorities[static_cast<std::size_t>(i)]=
                contained_rect({text_x+i*(priority_width+gap),bottom-71*unit,priority_width,28*unit},fixed_bounds);
            content_bottom=bottom-111*unit;
        } else {
            out.demolition=contained_rect({text_x,bottom-71*unit,text_width,28*unit},fixed_bounds);
            content_bottom=bottom-77*unit;
        }
    }
    const int content_top=std::min(bottom,bounded_int(std::int64_t{panel.y}+40*unit));
    out.content={text_x,content_top,text_width,std::max(0,content_bottom-content_top)};
    const int list_height=row_height(buildings,18*unit);
    const int detail_height=row_height(details,17*unit);
    out.list_y=bounded_int(std::int64_t{content_top}+(status_first ?
        std::int64_t{12*unit}+detail_height:6*unit));
    out.detail_y=bounded_int(std::int64_t{content_top}+(status_first ?
        6*unit:std::int64_t{12*unit}+list_height));
    const int document_bottom=std::max(
        buildings ? bounded_int(std::int64_t{out.list_y}+list_height):content_top,
        details ? bounded_int(std::int64_t{out.detail_y}+detail_height):content_top);
    out.scroll_limit=std::max(0,document_bottom-content_top-out.content.h);
    out.hint_scroll_limit=std::max(0,row_height(out.hint_rows,17*unit)-out.hints.h);
    out.scroll=std::clamp(scroll,0,out.scroll_limit);
    out.hint_scroll=std::clamp(hint_scroll,0,out.hint_scroll_limit);
    return out;
}

Layout make_layout(int width,int height,int window_width,int window_height,bool open,bool fire_watch,bool desirability,bool water,bool health,bool income,bool service,bool bridges,bool ramps,bool original_production,bool industry_page,bool original_fire_protection,bool original_music_venues,bool original_agriculture,bool original_irrigation,bool playable_fishing,bool playable_hunting,bool food_processing,bool salt_spices_meals,bool advanced_food_logistics,ToolGroup tool_group,std::size_t tool_page) {
    Layout out;
    out.scale=std::max(1,static_cast<int>(std::lround(std::min(
        width/static_cast<double>(std::max(1,window_width)),
        height/static_cast<double>(std::max(1,window_height))))));
    const int unit=out.scale;
    const int top=std::min(height,(income ? 80:52)*unit);
    const int status=std::min(std::max(0,height-top),24*unit);
    if(advanced_food_logistics) {
        // A fixed two-row tool aperture. Group/page changes never resize the map
        // or move permanent controls. This is View state, not World authority.
        const int toolbar=std::min(std::max(0,height-top-status),206*unit);
        out.top={0,0,width,top};out.status={0,height-status,width,status};
        out.toolbar={0,height-status-toolbar,width,toolbar};
        out.panel_open=open&&width>=680*unit&&height>=440*unit;
        const int panel_width=out.panel_open?std::min(340*unit,width/3):0;
        out.panel={width-panel_width,top,panel_width,std::max(0,height-top-status-toolbar)};
        out.map={0,top,std::max(0,width-panel_width),out.panel.h};
        out.panel_toggle={std::max(0,width-96*unit),8*unit,88*unit,32*unit};
        out.tool_group=tool_group;const auto tools=tool_group_actions(tool_group);
        out.tool_pages=std::max<std::size_t>(1,(tools.size()+tool_page_size-1)/tool_page_size);
        out.tool_page=std::min(tool_page,out.tool_pages-1);
        const int pad=4*unit,tab_width=std::max(0,(width-180*unit)/4);
        const auto add=[&](Action action,Rect rect,bool enabled=true) {
            // No invisible or partly clipped hit rectangles on a tiny surface.
            rect=contained_rect(rect,out.toolbar);
            if(rect.w>0&&rect.h>0)out.buttons.push_back({action,rect,enabled});
        };
        constexpr Action tabs[]={Action::ToolGroupCity,Action::ToolGroupAgriculture,Action::ToolGroupFood,Action::ToolGroupMaterials};
        for(int i=0;i<4;++i)add(tabs[i],{pad+i*tab_width,out.toolbar.y+pad,std::max(0,tab_width-pad),32*unit});
        add(Action::ToolPagePrevious,{width-172*unit,out.toolbar.y+pad,80*unit,32*unit},out.tool_page>0);
        add(Action::ToolPageNext,{width-88*unit,out.toolbar.y+pad,84*unit,32*unit},out.tool_page+1<out.tool_pages);
        const int tool_width=std::max(0,(width-2*pad)/5);
        for(std::size_t i=0;i<tool_page_size&&out.tool_page*tool_page_size+i<tools.size();++i)
            add(tools[out.tool_page*tool_page_size+i],{pad+static_cast<int>(i%5)*tool_width,
                out.toolbar.y+(40+static_cast<int>(i/5)*36)*unit,std::max(0,tool_width-pad),32*unit});
        out.tool_context=contained_rect({8*unit,out.toolbar.y+114*unit,std::max(0,width-16*unit),50*unit},out.toolbar);
        constexpr Action controls[]={Action::Select,Action::Pause,Action::Step,Action::Speed1,Action::Speed2,Action::Speed4,Action::Save,Action::Load};
        const int control_width=std::max(0,(width-2*pad)/8);
        for(int i=0;i<8;++i)add(controls[i],{pad+i*control_width,out.toolbar.y+170*unit,std::max(0,control_width-pad),32*unit});
        out.buttons.push_back({Action::TogglePanel,out.panel_toggle,true});
        out.buttons.push_back({Action::ToggleHelp,{std::max(0,width-186*unit),8*unit,84*unit,32*unit},true});
        if(income)out.buttons.push_back({Action::ToggleIncome,{std::max(0,width-298*unit),8*unit,106*unit,32*unit},true});
        return out;
    }
    const bool wrapped_tools=width<(health ? 2440:water ? 2180:fire_watch ? 1980:1800)*unit;
    std::vector<Action> tools={Action::Select,Action::Road,Action::Clay,
        Action::Pottery,Action::Warehouse,Action::RemoveRoad,Action::Household,Action::Farm,
        Action::ServicePost,Action::Market};
    if (original_production) tools[7]=Action::OriginalAncestorShrine;
    if (fire_watch) tools.push_back(original_production ? Action::OriginalWaterWell:Action::FireWatch);
    if (desirability) tools.push_back(Action::Desirability);
    if (water) { tools.push_back(Action::Well); tools.push_back(original_production ? Action::OriginalDaoistShrine:Action::Water); }
    if (health) { tools.push_back(Action::HealthPost); tools.push_back(original_production ? Action::OriginalBuddhistShrine:Action::Health); }
    if (service) tools.push_back(original_production ? Action::OriginalConfucianAcademy:Action::ServiceOverlay);
    if (bridges) tools.push_back(Action::Bridge);
    if (ramps) tools.push_back(Action::Ramp);
    if (original_production) {
        tools.push_back(Action::OriginalHempFarm);tools.push_back(Action::OriginalHempField);
        tools.push_back(Action::OriginalFoodFarm);tools.push_back(Action::OriginalWheatField);tools.push_back(Action::OriginalMilletField);
        if (original_agriculture) { tools.push_back(Action::OriginalRiceField);tools.push_back(Action::OriginalCabbageField);tools.push_back(Action::OriginalSoybeanField); }
        tools.push_back(Action::OriginalMusicSchool);tools.push_back(Action::OriginalAcrobatSchool);tools.push_back(Action::OriginalDramaSchool);
    }
    if (original_production) {
        if (original_fire_protection) tools.push_back(Action::FireWatch);
        tools.push_back(Action::ToggleIndustryPage);
        if (industry_page) tools={Action::Select,Action::Road,Action::RemoveRoad,Action::Household,Action::Warehouse,Action::Market,
            Action::OriginalLoggingShed,Action::OriginalBronzeSmelter,Action::OriginalBronzewareMaker,
            Action::OriginalLacquerwareMaker,Action::OriginalPaperMaker,Action::OriginalWeaver,
            Action::OriginalTeaCuringShed,Action::OriginalLacquerRefinery,Action::OriginalSilkwormShed,
            Action::OriginalTeaBush,Action::OriginalLacquerTree,Action::OriginalMulberryTree,
            Action::OriginalElitePlot,Action::ToggleIndustryPage};
    }
    if (original_music_venues) tools.push_back(Action::OriginalTheatre);
    if (original_irrigation) {
        tools.push_back(Action::IrrigationDitch);tools.push_back(Action::IrrigationPump);
        tools.push_back(Action::RotateIrrigationPump);tools.push_back(Action::RemoveIrrigationDitch);
        tools.push_back(Action::IrrigationOverlay);
    }
    if (playable_fishing) { tools.push_back(Action::OriginalFishingQuay);tools.push_back(Action::RotateFishingQuay); }
    if (playable_hunting) tools.push_back(Action::OriginalHuntersTent);
    if (food_processing) {
        tools.push_back(Action::OriginalMill);tools.push_back(Action::OriginalFoodShop);
    }
    if (salt_spices_meals) {
        tools.push_back(Action::OriginalSaltMine);
        tools.push_back(Action::ConfigureSupplementImport);tools.push_back(Action::ImportSpices);
    }
    if (advanced_food_logistics) tools.push_back(Action::CycleFoodRoute);
    const int tool_count=static_cast<int>(tools.size());
    const int tool_columns=wrapped_tools ? (food_processing ? 6:original_production ? 5:health ? 4:5):tool_count;
    const int tool_rows=wrapped_tools ? ((service || original_production) ? (tool_count+tool_columns-1)/tool_columns:
        (health ? 4:fire_watch ? 3:2)):1;
    const int toolbar=std::min(std::max(0,height-top-status),(tool_rows+1)*36*unit);
    out.top={0,0,width,top};
    out.status={0,height-status,width,status};
    out.toolbar={0,height-status-toolbar,width,toolbar};
    out.panel_open=open && width>=680*unit && height>=440*unit;
    const int panel_width=out.panel_open ? std::min(304*unit,width/3) : 0;
    out.panel={width-panel_width,top,panel_width,std::max(0,height-top-status-toolbar)};
    out.map={0,top,std::max(0,width-panel_width),out.panel.h};
    out.panel_toggle={std::max(0,width-96*unit),8*unit,88*unit,32*unit};
    const std::size_t control_count=food_processing ? 9U:8U;
    out.buttons.resize(tools.size()+control_count+(income ? 3U:2U));
    constexpr std::array<Action,9> controls={Action::Pause,Action::Step,Action::Speed1,
        Action::Speed2,Action::Speed4,Action::Reset,Action::Save,Action::Load,Action::CycleMillRecipe};
    const int pad=4*unit;
    const int usable=std::max(0,width-2*pad);
    const int tool_w=usable/tool_columns;
    const int control_w=usable/static_cast<int>(control_count);
    for (std::size_t i=0;i<tools.size();++i) {
        const int row=wrapped_tools ? static_cast<int>(i)/tool_columns:0;
        const int column=wrapped_tools ? static_cast<int>(i)%tool_columns:static_cast<int>(i);
        out.buttons[i]={tools[i],{pad+column*tool_w,
            out.toolbar.y+pad+row*36*unit,std::max(0,tool_w-pad),28*unit},true};
    }
    for (std::size_t i=0;i<control_count;++i)
        out.buttons[tools.size()+i]={controls[i],{pad+static_cast<int>(i)*control_w,
            out.toolbar.y+tool_rows*36*unit,
            std::max(0,control_w-pad),28*unit},true};
    out.buttons[tools.size()+control_count]={Action::TogglePanel,out.panel_toggle,true};
    out.buttons[tools.size()+control_count+1]={Action::ToggleHelp,{std::max(0,width-186*unit),8*unit,
        84*unit,32*unit},true};
    if (income) out.buttons[tools.size()+control_count+2]={Action::ToggleIncome,
        {std::max(0,width-298*unit),8*unit,106*unit,32*unit},true};
    return out;
}

} // namespace openemperor::sandbox_ui
