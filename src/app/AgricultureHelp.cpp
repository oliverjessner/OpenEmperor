#include "app/AgricultureHelp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace openemperor::sandbox_ui {
namespace {
struct Topic {
    const char* title;
    std::vector<std::string> lines;
};

std::array<Topic,9> topics(bool quality_aware,bool complete_reconfiguration,bool salt_spices_meals,bool advanced_food_logistics,bool hemp_reconfiguration) {
    std::array<Topic,9> result{{
        {"Controls",{
            "5 Select: visible-pixel inspection; construction picks ground.",
            "F1: read-only visual diagnostics; not a construction tool.",
            "Arrows pan | Wheel zoom | Z: 1x / 2x / 4x.",
            "Space pause | . single step | + / - speed.",
            "F5 save | F9 load exact state | Esc menu.",
            "H or ? closes Help | PageUp / PageDown changes Help page.",
            "Focus loss, resize or release over UI cancels a placement."}},
        {"Food fields",{
            "1 Road | 7 House | 0 Market | 4 Warehouse.",
            "Q Water Well | Y Ancestor Shrine | F Fire Watch.",
            "O Food Farm | W Wheat | L Millet.",
            "Select a paid Food Farm before placing nearby Food Fields.",
            "Shift-R Rice | Shift-C Cabbage | Shift-S Soy.",
            "Up to eight active fields share each Farm's labor.",
            "Rice needs source fertility 100; Soy produces Bean Curd.",
            "N Hemp Farm | M Hemp Field; select the paid source first."}},
        {"Work and seasons",{
            "Select Food/Hemp/plantation Growers to inspect their real work.",
            "Read source, lifetime ID, phase, cargo and physical route.",
            "A crop inspector shows its growing window and next opportunity.",
            "Growth needs staff, road access, operation and an active season.",
            "Ready crops still need actual harvest or pickup before expiry.",
            "Field harvest, picked cargo and source return are distinct.",
            "Paused sources still settle genuinely loaded returns."}},
        {"Water",{
            "Shift-D Ditch | Shift-P Pump | R rotates the Pump tool.",
            "Shift-X removes Ditch | Shift-V shows supplied water.",
            "A Pump needs legal shore/intake geometry and real staff.",
            "Operating Pumps refill connected paid Ditches on the water phase.",
            "Eligible wet growth earns one bonus per four actual work ticks.",
            "Water creates no work by itself and does not boost harvest cargo.",
            "Inspect wet status, bonus carry and concrete supply blockers."}},
        {"Fish and hunting",{
            "Shift-F Fishing Quay | R rotates the Quay tool.",
            "A Quay needs legal shore/dock geometry and real staff.",
            "Select a Boat: fishing work, actual cargo and dock unload.",
            "Shift-H Hunters Tent; select Hunter or living wildlife.",
            "Fishing grounds and prey are finite and recover through time.",
            "Fish and Meat enter Food only after real return and unload."}},
        {"Food processing",{
            "Shift-M Mill | Shift-K Food Shop | Shift-G changes recipe.",
            "A Food Shop binds an earlier cardinal-adjacent paid Market.",
            "Ingredients commit once; staffed work completes prepared meals.",
            "4 Warehouse: shared Food 32, at most four portions per kind.",
            "Inspect seven raw Foods and five Dinners grade columns.",
            "Recipes use grades 1-4; grade 5 remains unavailable.",
            "Actual trips connect producers, Mill, Market and Food Shop.",
            "A dispatch or reserved slot is not a delivered meal."}},
        {"Materials",{
            "Industry toolbar opens material buildings and plantations.",
            "Choose Tea Shed / Tea Bush, Refinery / Lacquer Tree,",
            "or Silkworm Shed / Mulberry, then select the paid source.",
            "Paid plants share source staff, seasonal work and supplied water.",
            "Tea, Lacquer and Raw Silk require real source return.",
            "Industry recipes process materials into household Goods.",
            "Inspect source inputs, outputs, workers and actual cargo."}},
        {"Inspect and needs",{
            "Select Farm, Field, Quay, Tent, Mill, Shop or Warehouse.",
            "Panel wheel scrolls actual inventory, work and blockers.",
            "Read incoming/outgoing trips; a planned route is no arrival.",
            "House sections: State / Needs / Goods / Visits.",
            "PageUp/Down changes House section; F10 cycles overlays.",
            "Check current/next House needs and luxury consumption witnesses.",
            "Tea, Silk and Lacquerware receipts differ from consumption.",
            "The selected actor's identity, cargo and route stay separate."}},
        {"Reconfigure",{
            "Select a paid Food Field, plantation plant or Pump.",
            "Choose Drain: stop new cycles; settle actual work and cargo.",
            "When settled, confirm Demolish for that selected leaf.",
            "Farms and other stock owners remain protected.",
            "A rebuild pays full price and receives a new identity.",
            "There is no refund, stock transfer or erased work history.",
            "Paused, burning, unstaffed or disconnected? Read the blocker."}}
    }};
    if(quality_aware) {
        result[7].lines.push_back("Raw Food deliveries consider an occupied House's quality needs.");
        result[7].lines.push_back("Read House quality and needs; Food still arrives by physical courier.");
    }
    if(complete_reconfiguration) {
        result[8].lines={
            "Select a paid Farm, plantation shed, Quay, Tent, Mill,",
            "Food Shop, Warehouse, Food Field, plant or Pump.",
            "Choose Drain: stop new work; settle real cargo and deliveries.",
            "Remove active child buildings before removing their source.",
            "Read remaining stock, recipe, actor and delivery blockers.",
            "When Safe to remove, confirm Demolish for that owner.",
            "Stock that cannot leave physically prevents removal.",
            "A rebuild pays full price and receives a new identity.",
            "No refund; paid histories and lifetime limits remain."};
    }
    if(salt_spices_meals) {
        result[5].lines={
            "Shift-M Mill | Shift-K Food Shop | Shift-G recipes 1-5.",
            "Shift-J Salt Mine: authored2x2 flat permitted land.",
            "Full staff works80 ticks per Salt, finite16; Mine stores8.",
            "Salt reaches Mills only through physical courier arrivals.",
            "Ctrl-M cycles paid Mills; Ctrl-W cycles Warehouses.",
            "Ctrl-J cycles paid Salt Mines; selection spends nothing.",
            "Shift-B: Mill, then Warehouse, Bind again to confirm.",
            "Shift-I orders Spices for the selected licensed Mill.",
            "Gateway license costs40; Spices order2 costs12 Funds.",
            "Finite external16; eight orders; boundary then real return.",
            "Each Mill holds at most2 Salt and2 Spices.",
            "Grade5: four distinct raw Foods+Spices, or three+both.",
            "100 staffed ticks make five grade5 meals, quality100.",
            "Food Shop -> House needs physical delivery and consumption."};
        result[8].lines.push_back("Salt Mine stays protected; gateways wait for bound Mill closure.");
    }
    if(advanced_food_logistics) {
        result[3].lines.insert(result[3].lines.begin(),{
            "Pump tool: Shift-P; R cycles the actual orientation0..3.",
            "B body / W water / L land / S outflow; ! failed, ? not checked, + local rules passed.",
            "Read the exact failed cell in tool details; F1 adds source facts.",
            "Outflow seeds are neutral positions: build paid Ditches from a seed to crops.",
            "External intake water is context, not six extra occupied body cells.",
            "An eligible Pump waits for the water update; pause/cuts dry the affected network."});
        result[4].lines.insert(result[4].lines.begin(),{
            "Quay tool: Shift-F; R cycles the actual orientation0..3.",
            "D marks the exterior Dock: it is the fifth occupied cell, not scenery.",
            "Water, land, protection and height use the actual supplied map facts.",
            "Local + marks do not replace the complete paid-command check.",
            "Wait for staffed departure, catch, return and real dock unload before Fish is stock."});
        result[1].lines.insert(result[1].lines.begin(),{
            "Select a paid Farm/source or its real child to bind that family explicitly.",
            "Explicit parents survive repeated placements, refusals, Escape and camera changes.",
            "Cycle parent chooses an existing source; Auto / clear removes only this binding.",
            "Ctrl-Backspace also clears. Hemp then requires a selected paid Hemp Farm.",
            "Automatic Food choice stays automatic after a new Field is selected.",
            "Blue range is geometry only; occupied terrain and actor claims remain blocked.",
            "Only the current candidate's complete World validation controls green/red.",
            "Wheel over tool details for active/lifetime child, body/channel and Funds limits.",
            "Rice needs source fertility100; a dry legal site does not require a Pump.",
            "Loading a World clears this temporary parent choice; paid relationships stay exact."});
        result[2].lines.insert(result[2].lines.begin(),{
            "Normal production view leads with operation, assigned/required staff and current stock.",
            "Ctrl-O selects paid Food Farms; Ctrl-N selects paid Hemp Farms without buying.",
            "Click a Farm's compact Field row to inspect that actual Field.",
            "Main blocker and other active facts describe new work; real loaded returns remain separate.",
            "Calendar sections use simulation ticks, not promised wall-clock seconds.",
            "F1 shows the retained technical, callback/model and reconfiguration provenance."});
        result[0].lines.insert(result[0].lines.begin(),{
            "Tool groups: City / services, Agriculture, Food / logistics, Materials.",
            "< tools / tools > changes page; the map and play controls stay fixed.",
            "Select, Pause, Step, 1x/2x/4x, Save and Load stay on the bottom row.",
            "Gray actions explain their actual prerequisite when clicked.",
            "Tool details show price/quota, required parent and placement reason.",
            "Wheel over tool details to read long explanations; map zoom leaves UI text unchanged."});
        result[6].lines[0]="Materials group pages expose every industry building and plantation.";
        result[8].lines.push_back("Pause work is separate from Drain and Demolish; No removal does not disable Pause.");
        result[0].lines.push_back("Ctrl-W selects Warehouses | Ctrl-K selects Food Shops.");
        result[5].lines.push_back("Shift-L changes the selected Warehouse or Food Shop route.");
        result[5].lines.push_back("Ctrl-Shift-L cycles Warehouse routes backwards.");
        result[5].lines.push_back("Warehouse: Automatic / Markets / Houses / Relay to the other Warehouse.");
        result[5].lines.push_back("Shop: direct House delivery or physical delivery to its parent Market.");
        result[5].lines.push_back("Market meals keep grades1-5; one ordinary House portion is consumed.");
        result[5].lines.push_back("Mill inspector: click Set grade 1-5; the active paid batch keeps its ingredients and work.");
        result[5].lines.push_back("Shop preview shows its actual Market and 8 adjacent origin positions; blue is geometry, not permission.");
        result[5].lines.push_back("Click an owner's Future route row for a specific choice; existing loaded trips keep cargo, target and return room.");
        result[5].lines.push_back("Mill inspector binds a named boundary Warehouse for 40 Funds, then prepays 12 for 2 Spices.");
        result[5].lines.push_back("The finite citywide offer is 8 orders / 16 Spices; payment and boundary cargo are not Mill stock.");
        result[6].lines.push_back("Tea Shed + Tea Bush -> Tea; Refinery + Lacquer Tree -> Lacquer; Silkworm + Mulberry -> Raw Silk.");
        result[6].lines.push_back("Weaver turns returned Raw Silk into Silk; Logging Wood + returned Lacquer supply Lacquerware.");
        result[6].lines.push_back("Salt Mine: at most 2 lifetime purchases, each a separate finite 16-portion deposit; no replenishment.");
        result[7].lines.push_back("Inspect current route, actual cargo, reservations and qualified Food shortages.");
        result[7].lines.push_back("A changed route controls future loads; real loaded cargo keeps its commitment.");
    }
    if(hemp_reconfiguration) {
        result[0].lines.insert(result[0].lines.begin(),{
            "T: actual Funds, installed upkeep and the contextual city start plan.",
            "Start with four connected Houses, then staffed Well and Ancestor visits.",
            "Buy two Fire Watches early (F), connect them and prioritize their four jobs.",
            "One fully staffed Food Farm, Wheat and Market earn the first real Food chain.",
            "A new House grants no workers; wait for actual immigration before adding optional jobs."});
        result[2].lines.insert(result[2].lines.begin(),{
            "Fire: current risk, actual protection and the next unvisited fire boundary.",
            "Incoming Inspector is not protection; only accepted arrival grants the existing timer.",
            "ETA uses a real saved physical path in simulation ticks; interrupted paths have no ETA.",
            "Inspect Watch / target / Inspector links select and centre actual objects without dispatching.",
            "Paused production still risks fire and pays installed upkeep.",
            "Natural fire expiry is not evidence that a Watch extinguished it."});
        result[8].lines.insert(result[8].lines.begin(),{
            "Rule42: Hemp Farms and Hemp Fields can also drain and retire.",
            "Drain each live Hemp Field before its Farm; remove children first.",
            "Earned growth, ready pickup, loaded Grower returns and Goods delivery settle normally.",
            "Keep operation, staff and roads usable until retained stock physically leaves.",
            "Removal type support is separate from fire, work, stock and active visits.",
            "An empty Fire Inspector is a service visit, including its real return.",
            "Wheel over removal details; Inspect blocker selects and centres the actual actor.",
            "A moving actor keeps its trip identity; a settled or new trip invalidates an old link.",
            "Two lifetime Hemp Farm and two lifetime Field purchases remain; no ID reuse or refund.",
            "A new Field has its own work/water history; earlier receipts stay with the closed Field."});
    }
    return result;
}

bool valid_bounds(Rect rect) {
    return rect.w>0 && rect.h>0 &&
        std::int64_t{rect.x}+rect.w<=std::numeric_limits<int>::max() &&
        std::int64_t{rect.y}+rect.h<=std::numeric_limits<int>::max();
}
} // namespace

const AgricultureHelpPage* AgricultureHelp::page() const {
    return selected_<pages_.size() ? &pages_[selected_] : nullptr;
}

bool AgricultureHelp::select_page(std::size_t index) {
    if (index>=pages_.size() || index==selected_) return false;
    selected_=index;
    return true;
}

bool AgricultureHelp::previous_page() {
    return selected_>0 && select_page(selected_-1);
}

bool AgricultureHelp::next_page() {
    return selected_<pages_.size() && select_page(selected_+1);
}

std::optional<AgricultureHelpAction> AgricultureHelp::button_at(double x,double y) const {
    if (!std::isfinite(x) || !std::isfinite(y) || !page()) return std::nullopt;
    if (close_.contains(x,y)) return AgricultureHelpAction::Close;
    if (selected_>0 && previous_.contains(x,y)) return AgricultureHelpAction::Previous;
    if (selected_+1<pages_.size() && next_.contains(x,y)) return AgricultureHelpAction::Next;
    return std::nullopt;
}

AgricultureHelp prepare_agriculture_help(Rect available_map,int scale,bool quality_aware,bool complete_reconfiguration,bool salt_spices_meals,bool advanced_food_logistics,bool hemp_reconfiguration) {
    AgricultureHelp out;
    out.scale_=std::clamp(scale,1,1024);
    if (!valid_bounds(available_map)) return out;
    const int unit=out.scale_;
    const int margin=12*unit,pad=12*unit,stride=17*unit;
    const int width=std::min(760*unit,std::max(0,available_map.w-2*margin));
    const int height=std::min(640*unit,std::max(0,available_map.h-2*margin));
    const int text_width=width-2*pad;
    // Three real 80-unit controls plus gaps must fit. All headings and the
    // prepared page counter also fit these26 complete character columns.
    if (text_width<260*unit || height<132*unit) return out;
    const int x=available_map.x+(available_map.w-width)/2;
    const int y=available_map.y+margin;
    const int body_y=y+pad+24*unit;
    const int button_y=y+height-pad-28*unit;
    const int footer_y=button_y-24*unit;
    const int body_height=footer_y-6*unit-body_y;
    const int rows=body_height/stride;
    if (rows<=0) return out;
    out.panel_={x,y,width,height};
    out.previous_={x+pad,button_y,80*unit,28*unit};
    out.next_={x+pad+88*unit,button_y,80*unit,28*unit};
    out.close_={x+width-pad-80*unit,button_y,80*unit,28*unit};
    const auto columns=static_cast<std::size_t>(text_width/(10*unit));
    for (auto& topic:topics(quality_aware,complete_reconfiguration,salt_spices_meals,advanced_food_logistics,hemp_reconfiguration)) {
        auto lines=wrap_text(topic.lines,columns);
        for (std::size_t first=0;first<lines.size();first+=static_cast<std::size_t>(rows)) {
            AgricultureHelpPage page;
            page.heading={std::string("Help - ")+topic.title,{x+pad,y+pad,text_width,stride}};
            const auto end=std::min(lines.size(),first+static_cast<std::size_t>(rows));
            page.rows.reserve(end-first);
            for (std::size_t i=first;i<end;++i) {
                const int row=static_cast<int>(i-first);
                const auto rect=visible_text_row(body_y+row*stride,stride,
                    {x+pad,body_y,text_width,body_height});
                page.rows.push_back({std::move(lines[i]),rect});
            }
            page.footer.rect={x+pad,footer_y,text_width,stride};
            out.pages_.push_back(std::move(page));
        }
    }
    for (std::size_t i=0;i<out.pages_.size();++i)
        out.pages_[i].footer.text="Page "+std::to_string(i+1)+"/"+
            std::to_string(out.pages_.size())+" | PgUp/PgDn";
    return out;
}

} // namespace openemperor::sandbox_ui
