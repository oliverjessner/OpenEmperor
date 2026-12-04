#pragma once

#include "app/SandboxUiLayout.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace openemperor::sandbox_ui {

struct AgricultureHelpRow {
    std::string text;
    Rect rect;
};

struct AgricultureHelpPage {
    AgricultureHelpRow heading;
    std::vector<AgricultureHelpRow> rows;
    AgricultureHelpRow footer;
};

enum class AgricultureHelpAction { Previous, Next, Close };

// Prepare on Help open or layout change. Drawing and paging only read the
// prepared strings/complete rectangles; navigation never wraps or allocates.
class AgricultureHelp {
public:
    const Rect& panel() const { return panel_; }
    int scale() const { return scale_; }
    const std::vector<AgricultureHelpPage>& pages() const { return pages_; }
    const AgricultureHelpPage* page() const;
    std::size_t page_index() const { return selected_; }
    bool select_page(std::size_t index);
    bool previous_page();
    bool next_page();
    const Rect& previous_button() const { return previous_; }
    const Rect& next_button() const { return next_; }
    const Rect& close_button() const { return close_; }
    std::optional<AgricultureHelpAction> button_at(double x,double y) const;
private:
    friend AgricultureHelp prepare_agriculture_help(Rect available_map,int scale,bool quality_aware,bool complete_reconfiguration,bool salt_spices_meals,bool advanced_food_logistics,bool hemp_reconfiguration);
    Rect panel_,previous_,next_,close_;
    int scale_=1;
    std::vector<AgricultureHelpPage> pages_;
    std::size_t selected_=0;
};

// Rules36/37/38/39/40/41/42 controls only. An unavailable/tiny viewport produces no rectangles or
// pages instead of partially drawn text or invisible control hits.
// Explicit38 adds quality guidance; explicit39 adds owner closure guidance.
// Explicit40 adds finite supplements and grade5 guidance; earlier text stays exact.
// Explicit41 adds physical relays, Market meals and player routing controls.
// Explicit42 adds safe Hemp source/field retirement; earlier text stays exact.
AgricultureHelp prepare_agriculture_help(Rect available_map,int scale,bool quality_aware=false,bool complete_reconfiguration=false,bool salt_spices_meals=false,bool advanced_food_logistics=false,bool hemp_reconfiguration=false);

} // namespace openemperor::sandbox_ui
