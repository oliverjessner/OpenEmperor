#include "app/AgricultureHelp.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace ui=openemperor::sandbox_ui;
void check(bool value,const char* message) {
    if (!value) throw std::runtime_error(message);
}
bool contains(ui::Rect outer,ui::Rect inner) {
    return inner.w>0 && inner.h>0 && inner.x>=outer.x && inner.y>=outer.y &&
        std::int64_t{inner.x}+inner.w<=std::int64_t{outer.x}+outer.w &&
        std::int64_t{inner.y}+inner.h<=std::int64_t{outer.y}+outer.h;
}
bool overlaps(ui::Rect a,ui::Rect b) {
    return a.w>0 && a.h>0 && b.w>0 && b.h>0 &&
        std::int64_t{a.x}<std::int64_t{b.x}+b.w &&
        std::int64_t{b.x}<std::int64_t{a.x}+a.w &&
        std::int64_t{a.y}<std::int64_t{b.y}+b.h &&
        std::int64_t{b.y}<std::int64_t{a.y}+a.h;
}
ui::Layout agriculture_layout(int width,int height,int density,bool industry=false,bool supplements=false,bool advanced=false) {
    return ui::make_layout(width*density,height*density,width,height,true,
        true,true,true,true,true,true,false,false,true,industry,true,false,
        true,true,true,true,true,supplements,advanced);
}
std::string document(const ui::AgricultureHelp& help) {
    std::string text;
    for (const auto& page:help.pages())
        for (const auto& row:page.rows) { text+=row.text; text+=' '; }
    return text;
}
void bounded_page(const ui::AgricultureHelp& help,const ui::AgricultureHelpPage& page,ui::Rect available) {
    check(contains(available,help.panel()),"Help panel escapes the actual map viewport");
    check(contains(help.panel(),page.heading.rect) && contains(help.panel(),page.footer.rect),
        "Help heading/footer is clipped");
    check(!overlaps(page.heading.rect,page.footer.rect),"Help heading overlaps footer");
    check(!page.rows.empty(),"Prepared Help page has no body text");
    const std::array controls{help.previous_button(),help.next_button(),help.close_button()};
    for (std::size_t i=0;i<controls.size();++i) {
        check(contains(help.panel(),controls[i]),"Help button has no contained visible rectangle");
        check(!overlaps(controls[i],page.heading.rect) && !overlaps(controls[i],page.footer.rect),
            "Help button overlaps heading/footer text");
        for (std::size_t j=i+1;j<controls.size();++j)
            check(!overlaps(controls[i],controls[j]),"Prepared Help controls overlap");
    }
    check(page.heading.text.size()*static_cast<std::size_t>(10*help.scale())<=
            static_cast<std::size_t>(page.heading.rect.w),"Help heading would be ellipsized");
    check(page.footer.text.size()*static_cast<std::size_t>(10*help.scale())<=
            static_cast<std::size_t>(page.footer.rect.w),"Page counter would be ellipsized");
    for (std::size_t i=0;i<page.rows.size();++i) {
        const auto& row=page.rows[i];
        check(contains(help.panel(),row.rect),"Help retained a partial text row");
        check(row.rect.h==17*help.scale(),"Help body row does not retain its complete line height");
        check(row.text.size()*static_cast<std::size_t>(10*help.scale())<=
            static_cast<std::size_t>(row.rect.w),"Help body text would be silently ellipsized");
        check(!overlaps(row.rect,page.heading.rect) && !overlaps(row.rect,page.footer.rect),
            "Help body overlaps heading/footer");
        for (const auto control:controls)
            check(!overlaps(row.rect,control),"Help body overlaps a control");
        if (i) check(!overlaps(row.rect,page.rows[i-1].rect),"Help body rows overlap");
    }
}
void layouts_and_paging() {
    for (const auto size:std::array<std::array<int,2>,4>{{{900,600},{1100,700},{1280,800},{1920,1080}}})
        for (const int density:{1,2}) for (const bool industry:{false,true}) {
            const auto layout=agriculture_layout(size[0],size[1],density,industry);
            auto help=ui::prepare_agriculture_help(layout.map,layout.scale);
            check(help.page()!=nullptr && help.pages().size()>=9,"Latest Agriculture Help is unavailable at supported window dimensions");
            check(!help.previous_page() && help.page_index()==0,"First Help page wrapped backwards");
            const auto* storage=help.pages().data();
            const auto count=help.pages().size();
            for (std::size_t i=0;i<count;++i) {
                check(help.page_index()==i && help.page()==&help.pages()[i],"Help skipped a prepared page");
                bounded_page(help,*help.page(),layout.map);
                check(help.page()->footer.text=="Page "+std::to_string(i+1)+"/"+
                    std::to_string(count)+" | PgUp/PgDn","Prepared counter differs from reachable page");
                check(help.pages().data()==storage,"Read-only Help paging rebuilt its prepared pages");
                if (i+1<count) check(help.next_page(),"Help body page is unreachable by Next");
            }
            check(!help.next_page() && help.page_index()==count-1,"Last Help page wrapped forwards");
            check(!help.select_page(std::numeric_limits<std::size_t>::max()) && help.page_index()==count-1,
                "Out-of-range Help selection changed the current page");
            while (help.page_index()) check(help.previous_page(),"Previous cannot reach an earlier prepared page");
            check(help.pages().data()==storage && help.pages().size()==count,"Navigation rebuilt Help preparation");
        }
}
void hits_are_visible_and_bounded() {
    const auto layout=agriculture_layout(900,600,1);
    auto help=ui::prepare_agriculture_help(layout.map,layout.scale);
    const auto hit=[&](ui::Rect r){return help.button_at(r.x+r.w*.5,r.y+r.h*.5);};
    check(!hit(help.previous_button()) && hit(help.next_button())==ui::AgricultureHelpAction::Next &&
        hit(help.close_button())==ui::AgricultureHelpAction::Close,"First-page Help button enablement disagrees with its visible bounds");
    check(help.next_page() && hit(help.previous_button())==ui::AgricultureHelpAction::Previous,
        "Second-page Previous control cannot act");
    check(help.select_page(help.pages().size()-1) && !hit(help.next_button()),"Last-page Next remains active");
    for (const auto& page:help.pages()) for (const auto& row:page.rows)
        check(!help.button_at(row.rect.x+.5,row.rect.y+.5),"Help body text acts as a navigation button");
    const auto close=help.close_button();
    check(!help.button_at(close.x+close.w,close.y+close.h*.5) &&
        !help.button_at(close.x+close.w*.5,close.y+close.h),"Help button includes its outside half-open boundary");
    check(!help.button_at(layout.map.x-1,layout.map.y) &&
        !help.button_at(layout.map.x+layout.map.w,layout.map.y),"Outside map input reached Help controls");
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    const auto infinity=std::numeric_limits<double>::infinity();
    check(!help.button_at(nan,close.y) && !help.button_at(close.x,nan) &&
        !help.button_at(infinity,close.y),"Nonfinite input hit Help navigation");
}
void content_survives_wrapping() {
    const auto small_layout=agriculture_layout(900,600,1);
    const auto large_layout=agriculture_layout(1920,1080,1);
    const auto small=ui::prepare_agriculture_help(small_layout.map,1);
    const auto large=ui::prepare_agriculture_help(large_layout.map,1);
    const auto text=document(small);
    // Space-delimited wrapping may introduce a space only when a long token
    // was split. Every control/token below fits even the minimum26 columns.
    for (const char* essential:{"5 Select","F1:","Wheel zoom","Z: 1x / 2x / 4x","Space pause","single step","F5 save","F9 load","Esc menu",
        "O Food Farm","W Wheat","L Millet","Shift-R Rice","Shift-C Cabbage","Shift-S Soy","eight active fields",
        "N Hemp Farm","M Hemp Field","lifetime ID","growing window","Shift-D Ditch","Shift-P Pump","R rotates",
        "Shift-X","Shift-V","one bonus per four","Shift-F Fishing Quay","Shift-H Hunters Tent","Shift-M Mill",
        "Shift-K Food Shop","Shift-G","Food 32","seven raw Foods","five Dinners","Industry toolbar","Tea Bush",
        "Lacquer Tree","Mulberry","current/next House needs","luxury consumption","Drain:","Demolish","new identity"})
        check(text.find(essential)!=std::string::npos,"Latest Help lost an essential control or gameplay explanation");
    check(text==document(large),"Responsive Help wrapping or pagination discarded/reordered content");
    check(small.pages().size()>large.pages().size(),"Short viewport did not paginate instead of clipping");
}
void complete_owner_help_keeps_historical_controls_exact() {
    const auto historical=ui::prepare_agriculture_help({0,0,1200,800},1,true);
    const auto complete=ui::prepare_agriculture_help({0,0,1200,800},1,true,true);
    check(document(historical).find("stock owners remain protected")!=std::string::npos,
        "Rule38 Help lost its historical owner refusal");
    const auto text=document(complete);
    for(const char* required:{"plantation shed","Quay","Tent","Mill","Food Shop","Warehouse",
        "child buildings","Safe to remove","physically prevents removal","lifetime limits"})
        check(text.find(required)!=std::string::npos,"Rule39 Help lost an actionable owner closure condition");
    for(const auto& page:complete.pages())bounded_page(complete,page,{0,0,1200,800});
    check(text.find("stock owners remain protected")==std::string::npos,
        "Rule39 Help retained obsolete blanket owner protection");
}
void supplements_help_is_bounded_and_generation_specific() {
    for (const auto size:std::array<std::array<int,2>,4>{{{900,600},{1100,700},{1280,800},{1920,1080}}})
        for (const int density:{1,2}) for (const bool industry:{false,true}) {
            const auto layout=agriculture_layout(size[0],size[1],density,industry,true);
            const auto help=ui::prepare_agriculture_help(layout.map,layout.scale,true,true,true);
            check(help.page()!=nullptr,"Rule40 Help unavailable at its supported native aperture");
            const auto text=document(help);
            for(const char* control:{"Shift-J Salt Mine","Ctrl-M","Ctrl-W","Ctrl-J","Shift-B","Shift-I",
                "40","12","eight orders","Grade5:","100 staffed ticks","physical delivery"})
                check(text.find(control)!=std::string::npos,"Rule40 Help lost an actual paid control or physical condition");
            check(text.find("grade 5 remains unavailable")==std::string::npos,"Rule40 Help retained historical Grade5 lock");
            for(const auto& page:help.pages())bounded_page(help,page,layout.map);
        }
    const auto older=document(ui::prepare_agriculture_help({0,0,1200,800},1,true,true));
    check(older.find("grade 5 remains unavailable")!=std::string::npos&&older.find("Ctrl-M")==std::string::npos,
        "Rule39 Help gained Rule40 supplements or controls");
}
void advanced_food_help_is_bounded_and_historical_text_stays_exact() {
    for(const auto size:std::array<std::array<int,2>,4>{{{900,600},{1100,700},{1280,800},{1920,1080}}})
        for(const int density:{1,2})for(const bool industry:{false,true}) {
            const auto layout=agriculture_layout(size[0],size[1],density,industry,true,true);
            const auto help=ui::prepare_agriculture_help(layout.map,layout.scale,true,true,true,true);
            check(help.page()!=nullptr,"Rule41 Help unavailable at supported viewport");
            const auto text=document(help);
            for(const char* phrase:{"Ctrl-K","Shift-L","Ctrl-Shift-L","Automatic / Markets / Houses / Relay", "parent Market", "grades1-5"})
                check(text.find(phrase)!=std::string::npos,"Rule41 Help omitted actual routing or meal guidance");
            for(const auto& page:help.pages())bounded_page(help,page,layout.map);
        }
    const auto older=document(ui::prepare_agriculture_help({0,0,1200,800},1,true,true,true));
    check(older.find("Shift-L")==std::string::npos&&older.find("Ctrl-K")==std::string::npos,
        "Historical40 Help gained41 routing controls");
}
bool same_rect(ui::Rect a,ui::Rect b) {
    return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h;
}
const ui::Button& button(const ui::Layout& layout,ui::Action action) {
    const auto at=std::find_if(layout.buttons.begin(),layout.buttons.end(),
        [=](const auto& value){return value.action==action;});
    check(at!=layout.buttons.end(),"Grouped toolbar lost a required visible action");
    return *at;
}
ui::Layout grouped_layout(int width,int height,int density,bool panel,ui::ToolGroup group,
        std::size_t page=0,bool advanced=true) {
    return ui::make_layout(width*density,height*density,width,height,panel,
        true,true,true,true,true,true,true,true,true,false,true,false,
        true,true,true,true,true,true,advanced,group,page);
}
constexpr std::array groups{ui::ToolGroup::City,ui::ToolGroup::Agriculture,
    ui::ToolGroup::FoodLogistics,ui::ToolGroup::Materials};
constexpr std::array permanent{ui::Action::Select,ui::Action::Pause,ui::Action::Step,
    ui::Action::Speed1,ui::Action::Speed2,ui::Action::Speed4,ui::Action::Save,ui::Action::Load};
constexpr std::array navigation{ui::Action::ToolGroupCity,ui::Action::ToolGroupAgriculture,
    ui::Action::ToolGroupFood,ui::Action::ToolGroupMaterials,
    ui::Action::ToolPagePrevious,ui::Action::ToolPageNext};
constexpr std::array top_controls{ui::Action::TogglePanel,ui::Action::ToggleHelp,ui::Action::ToggleIncome};
template<class Values>bool has(const Values& values,ui::Action action) {
    return std::find(values.begin(),values.end(),action)!=values.end();
}
void grouped_catalog_keeps_the_complete_paid_tool_contract() {
    // Independent inventory of the existing Rule41 construction/inspection
    // commands and recipe/route controls. Select stays permanent; the old
    // Industry-page switch is replaced by the Materials group.
    const std::set expected{ui::Action::Road,ui::Action::Clay,ui::Action::Pottery,
        ui::Action::Warehouse,ui::Action::RemoveRoad,ui::Action::Household,ui::Action::ServicePost,
        ui::Action::Market,ui::Action::Reset,ui::Action::FireWatch,ui::Action::Desirability,
        ui::Action::Well,ui::Action::HealthPost,ui::Action::Bridge,ui::Action::Ramp,
        ui::Action::OriginalHempFarm,ui::Action::OriginalHempField,ui::Action::OriginalFoodFarm,
        ui::Action::OriginalWheatField,ui::Action::OriginalMilletField,
        ui::Action::OriginalAncestorShrine,ui::Action::OriginalWaterWell,
        ui::Action::OriginalDaoistShrine,ui::Action::OriginalBuddhistShrine,
        ui::Action::OriginalConfucianAcademy,ui::Action::OriginalMusicSchool,
        ui::Action::OriginalAcrobatSchool,ui::Action::OriginalDramaSchool,
        ui::Action::OriginalLoggingShed,ui::Action::OriginalBronzeSmelter,
        ui::Action::OriginalBronzewareMaker,ui::Action::OriginalLacquerwareMaker,
        ui::Action::OriginalPaperMaker,ui::Action::OriginalWeaver,
        ui::Action::OriginalTeaCuringShed,ui::Action::OriginalLacquerRefinery,
        ui::Action::OriginalSilkwormShed,ui::Action::OriginalTeaBush,
        ui::Action::OriginalLacquerTree,ui::Action::OriginalMulberryTree,
        ui::Action::OriginalElitePlot,ui::Action::OriginalRiceField,
        ui::Action::OriginalCabbageField,ui::Action::OriginalSoybeanField,
        ui::Action::IrrigationDitch,ui::Action::IrrigationPump,ui::Action::RemoveIrrigationDitch,
        ui::Action::RotateIrrigationPump,ui::Action::IrrigationOverlay,
        ui::Action::OriginalFishingQuay,ui::Action::RotateFishingQuay,
        ui::Action::OriginalHuntersTent,ui::Action::OriginalMill,ui::Action::OriginalFoodShop,
        ui::Action::CycleMillRecipe,ui::Action::OriginalSaltMine,
        ui::Action::ConfigureSupplementImport,ui::Action::ImportSpices,
        ui::Action::CycleFoodRoute,ui::Action::PreviousFoodRoute};
    std::set<ui::Action> catalog;
    std::set<std::string> names;
    for(const auto group:groups) {
        const auto actions=ui::tool_group_actions(group);
        const auto* name=ui::tool_group_name(group);
        check(name&&*name&&names.insert(name).second,"Tool groups need distinct visible names");
        check(!actions.empty(),"A regular tool group is empty");
        for(const auto action:actions) {
            check(!has(permanent,action)&&!has(navigation,action)&&!has(top_controls,action),
                "Group catalog duplicated a permanent or navigation control");
            check(catalog.insert(action).second,"A paid tool occurs in more than one group or slot");
        }
    }
    check(catalog==expected,"Grouped Rule41 toolbar omitted or invented an existing paid tool/control");
}
void grouped_pages_keep_geometry_hits_and_permanent_controls_stable() {
    check(ui::tool_page_size==10,"Tool page widened beyond its bounded two-by-five aperture");
    for(const auto size:std::array<std::array<int,2>,4>{{{900,600},{1100,700},{1680,960},{1920,1080}}})
        for(const int density:{1,2})for(const bool panel:{false,true}) {
            const auto baseline=grouped_layout(size[0],size[1],density,panel,ui::ToolGroup::City);
            const ui::Rect output{0,0,size[0]*density,size[1]*density};
            check(baseline.scale==density&&baseline.panel_open==panel,
                "Grouped toolbar changed the supported display-density/panel contract");
            check(contains(output,baseline.map)&&contains(output,baseline.top)&&
                contains(output,baseline.toolbar)&&contains(output,baseline.status),
                "Grouped layout contains an unavailable main viewport");
            const auto full_page=ui::tool_group_actions(ui::ToolGroup::City);
            check(full_page.size()>=ui::tool_page_size,"Full tool aperture control is unavailable");
            std::array<ui::Rect,ui::tool_page_size> tool_slots{};
            for(std::size_t i=0;i<tool_slots.size();++i)tool_slots[i]=button(baseline,full_page[i]).rect;
            std::set<ui::Action> reachable;
            for(const auto group:groups) {
                const auto catalog=ui::tool_group_actions(group);
                const auto pages=(catalog.size()+ui::tool_page_size-1)/ui::tool_page_size;
                for(std::size_t page=0;page<pages;++page) {
                    const auto layout=grouped_layout(size[0],size[1],density,panel,group,page);
                    check(layout.tool_group==group&&layout.tool_page==page&&layout.tool_pages==pages,
                        "Tool pagination lost the selected group/page or reachable page count");
                    check(same_rect(layout.map,baseline.map)&&same_rect(layout.panel,baseline.panel)&&
                        same_rect(layout.top,baseline.top)&&same_rect(layout.toolbar,baseline.toolbar)&&
                        same_rect(layout.status,baseline.status)&&same_rect(layout.tool_context,baseline.tool_context),
                        "Changing tool group/page moved the map, inspector or fixed toolbar");
                    check(contains(layout.toolbar,layout.tool_context)&&layout.tool_context.h>=48*density,
                        "Active-tool context cannot contain three complete bounded text lines");
                    for(const auto action:permanent)
                        check(same_rect(button(layout,action).rect,button(baseline,action).rect),
                            "Tool paging moved or hid a permanent game control");
                    for(const auto action:navigation)
                        check(same_rect(button(layout,action).rect,button(baseline,action).rect),
                            "Tool paging moved or hid group/page navigation");
                    for(const auto action:top_controls)
                        check(same_rect(button(layout,action).rect,button(baseline,action).rect),
                            "Tool paging moved Help or another fixed top control");
                    check(button(layout,ui::Action::ToolPagePrevious).enabled==(page>0)&&
                        button(layout,ui::Action::ToolPageNext).enabled==(page+1<pages),
                        "Page navigation enablement permits an unreachable page");
                    std::vector<ui::Action> visible;
                    std::set<ui::Action> unique;
                    for(std::size_t i=0;i<layout.buttons.size();++i) {
                        const auto& b=layout.buttons[i];
                        check(unique.insert(b.action).second,"Toolbar submits a duplicate action/hit target");
                        check(contains(has(top_controls,b.action)?layout.top:layout.toolbar,b.rect),
                            "Tool control has no complete positive rectangle in its visible surface");
                        check(!overlaps(b.rect,layout.tool_context),"Active-tool explanation overlaps a control");
                        const auto x=b.rect.x+b.rect.w*.5,y=b.rect.y+b.rect.h*.5;
                        check(layout.ui_at(x,y)&&layout.button_at(x,y)==b.action,
                            "Drawn control and actual hit testing disagree");
                        check(!layout.button_at(b.rect.x+b.rect.w,y)&&
                            !layout.button_at(x,b.rect.y+b.rect.h),
                            "Control hit extends beyond its visible half-open bounds");
                        for(std::size_t j=i+1;j<layout.buttons.size();++j)
                            check(!overlaps(b.rect,layout.buttons[j].rect),"Grouped toolbar hit rectangles overlap");
                        if(!has(permanent,b.action)&&!has(navigation,b.action)&&!has(top_controls,b.action)) {
                            visible.push_back(b.action);
                            check(reachable.insert(b.action).second,"One paid tool is reachable on multiple group/pages");
                        }
                    }
                    const auto first=page*ui::tool_page_size;
                    const auto count=std::min(ui::tool_page_size,catalog.size()-first);
                    check(visible.size()==count&&std::equal(visible.begin(),visible.end(),catalog.begin()+first),
                        "Displayed tool page skipped, repeated or reordered its selected catalog slice");
                    for(std::size_t i=count;i<tool_slots.size();++i) {
                        const auto blank=tool_slots[i];
                        check(!layout.button_at(blank.x+blank.w*.5,blank.y+blank.h*.5),
                            "An empty page slot retained an invisible hit target");
                    }
                    check(!layout.button_at(layout.tool_context.x+layout.tool_context.w*.5,
                        layout.tool_context.y+layout.tool_context.h*.5),
                        "Active-tool context text acts as an invisible button");
                    const auto nan=std::numeric_limits<double>::quiet_NaN();
                    check(!layout.button_at(nan,layout.toolbar.y)&&!layout.button_at(-1,-1)&&
                        !layout.button_at(output.w,output.h),"Invalid/outside input reached a toolbar action");
                }
                const auto last=grouped_layout(size[0],size[1],density,panel,group,pages-1);
                const auto clamped=grouped_layout(size[0],size[1],density,panel,group,
                    std::numeric_limits<std::size_t>::max());
                check(clamped.tool_page==last.tool_page&&clamped.buttons.size()==last.buttons.size(),
                    "Out-of-range tool page was not bounded to its last reachable page");
                for(std::size_t i=0;i<last.buttons.size();++i)
                    check(clamped.buttons[i].action==last.buttons[i].action&&
                        same_rect(clamped.buttons[i].rect,last.buttons[i].rect)&&
                        clamped.buttons[i].enabled==last.buttons[i].enabled,
                        "Clamped tool page retained foreign controls or hit rectangles");
            }
            std::set<ui::Action> catalog_union;
            for(const auto group:groups)for(const auto action:ui::tool_group_actions(group))catalog_union.insert(action);
            check(reachable==catalog_union,"A paid tool cannot be reached through visible group/page controls");
        }
}
void grouped_selection_does_not_change_historical_layouts() {
    const auto old=grouped_layout(1100,700,1,true,ui::ToolGroup::City,0,false);
    const auto ignored=grouped_layout(1100,700,1,true,ui::ToolGroup::Materials,
        std::numeric_limits<std::size_t>::max(),false);
    check(same_rect(old.map,ignored.map)&&same_rect(old.panel,ignored.panel)&&
        same_rect(old.toolbar,ignored.toolbar)&&old.buttons.size()==ignored.buttons.size()&&
        old.tool_context.w==0&&ignored.tool_context.w==0,
        "Historical layout gained grouped-tool geometry or lost its old aperture");
    for(std::size_t i=0;i<old.buttons.size();++i)
        check(old.buttons[i].action==ignored.buttons[i].action&&
            same_rect(old.buttons[i].rect,ignored.buttons[i].rect)&&
            old.buttons[i].enabled==ignored.buttons[i].enabled,
            "Historical layout changed through a newer group/page selection");
}
void unavailable_layouts() {
    for (const auto map:std::array<ui::Rect,8>{{{}, {0,0,900,0}, {0,0,0,600}, {0,0,-1,600},
        {0,0,200,600}, {0,0,900,100},
        {std::numeric_limits<int>::max()-10,0,900,600},
        {0,std::numeric_limits<int>::max()-10,900,10}}}) {
        const auto help=ui::prepare_agriculture_help(map,1);
        check(help.pages().empty() && !help.page() && help.panel().w==0 &&
            help.previous_button().w==0 && help.next_button().w==0 && help.close_button().w==0 &&
            !help.button_at(0,0),"Unavailable viewport retained clipped Help or invisible controls");
    }
    const auto invalid_scale=ui::prepare_agriculture_help({0,0,900,600},std::numeric_limits<int>::max());
    check(invalid_scale.pages().empty(),"Extreme scale overflows Help geometry");
    check(ui::prepare_agriculture_help({0,0,900,600},0).scale()==1,"Zero scale was not bounded");
}
} // namespace

int main() {
    try {
        layouts_and_paging();hits_are_visible_and_bounded();content_survives_wrapping();complete_owner_help_keeps_historical_controls_exact();supplements_help_is_bounded_and_generation_specific();advanced_food_help_is_bounded_and_historical_text_stays_exact();grouped_catalog_keeps_the_complete_paid_tool_contract();grouped_pages_keep_geometry_hits_and_permanent_controls_stable();grouped_selection_does_not_change_historical_layouts();unavailable_layouts();
        std::cout<<"Agriculture Help: all controls/content reachable; complete contained rows/buttons at900x600 through1920x1080,1x/2x density; navigation reuses prepared pages PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n';return 1;
    }
}
