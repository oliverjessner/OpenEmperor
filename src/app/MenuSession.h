#pragma once
#include "app/MenuDialog.h"
#include "app/MenuStorage.h"
#include "app/SandboxView.h"
#include "app/VisualSelection.h"
#include "app/AutosaveController.h"
#include "app/MapRulesPreflight.h"
#include <SDL3/SDL.h>
#include <deque>
#include <memory>
#include <mutex>

namespace openemperor::menu {
class MenuSession {
public:
    enum class State { DataSetup, MainMenu, NewSandbox, LoadSandbox, Loading, Playing,
                       ConfirmLeave, ConfirmUpgrade, ConfirmDeleteRecovery, StarterUnavailable };
    MenuSession(std::filesystem::path explicit_data={},std::filesystem::path app_root={},
                std::unique_ptr<DialogAdapter> dialog=std::make_unique<NativeDialog>(),
                std::filesystem::path resource_root={},
                maps::GreatWallPresentationMode great_wall=maps::GreatWallPresentationMode::Automatic,
                MapRulesPreflight::Checker map_checker=maps::check_map_rules);
    ~MenuSession();
    void initialize(SDL_Window* window,SDL_Renderer* renderer);
    void shutdown();
    void handle_event(const SDL_Event& event);
    void advance();
    bool render();
    void update(double seconds);
    bool running() const { return running_; }
    State state() const { return state_; }
    const SandboxView* sandbox() const { return sandbox_.get(); }
    SandboxView* sandbox() { return sandbox_.get(); }
    const Settings& settings() const { return settings_; }
    const std::string& message() const { return message_; }
    const std::filesystem::path& app_root() const { return app_root_; }
    const assets::CompatibilityResult& compatibility() const { return compatibility_; }
    VisualSelection visual_selection() const;
    const maps::MapRulesResult& map_rules_result() const { return map_preflight_.result(); }
    bool map_rules_can_start() const;
    bool authored_land_trade_setup() const { return authored_land_trade_new_game_; }
    bool original_setup() const { return original_rule_version_.has_value(); }
    bool original_fire_protection_setup() const { return original_rule_version_==simulation::kOriginalFireProtectionRuleVersion; }
    bool original_sustainable_economy_setup() const { return original_rule_version_==simulation::kOriginalSustainableRuleVersion; }
    bool original_cardinal_water_setup() const { return original_rule_version_==simulation::kOriginalCardinalWaterRuleVersion; }
    bool original_deadline_service_dispatch_setup() const { return original_rule_version_==simulation::kOriginalDeadlineServiceDispatchRuleVersion; }
    bool original_deadline_food_dispatch_setup() const { return original_rule_version_==simulation::kOriginalDeadlineFoodDispatchRuleVersion; }
    bool original_music_venues_setup() const { return original_rule_version_==simulation::kOriginalMusicVenuesRuleVersion; }
    bool original_venue_house_service_setup() const { return original_rule_version_==simulation::kOriginalVenueHouseServiceRuleVersion; }
    bool original_agriculture_setup() const { return original_rule_version_==simulation::kOriginalAgricultureRuleVersion ||
        original_rule_version_==simulation::kOriginalPlantationsRuleVersion ||
        original_rule_version_==simulation::kOriginalIrrigationRuleVersion ||
        original_rule_version_==simulation::kPlayableAgricultureRuleVersion ||
        original_rule_version_==simulation::kPlayableFishingRuleVersion ||
        original_rule_version_==simulation::kPlayableHuntingRuleVersion ||
        original_rule_version_==simulation::kMultiFieldAgricultureRuleVersion ||
        original_rule_version_==simulation::kPhysicalFoodGrowersRuleVersion ||
        original_rule_version_==simulation::kSeasonalAgricultureRuleVersion ||
        original_rule_version_==simulation::kIrrigationProductivityRuleVersion ||
        original_rule_version_==simulation::kFoodProcessingRuleVersion ||
        original_rule_version_==simulation::kFoodWarehousesRuleVersion ||
        original_rule_version_==simulation::kAgricultureReconfigurationRuleVersion ||
        original_rule_version_==simulation::kIrrigatedHarvestRuleVersion ||
        original_rule_version_==simulation::kQualityAwareFoodDispatchRuleVersion ||
        original_rule_version_==simulation::kCompleteAgricultureReconfigurationRuleVersion ||
        original_rule_version_==simulation::kSaltSpicesMealsRuleVersion ||
        original_rule_version_==simulation::kAdvancedFoodLogisticsRuleVersion ||
        original_rule_version_==simulation::kHempReconfigurationRuleVersion; }
    bool hemp_reconfiguration_setup() const { return original_rule_version_==simulation::kHempReconfigurationRuleVersion; }
    bool advanced_food_logistics_setup() const { return original_rule_version_==simulation::kAdvancedFoodLogisticsRuleVersion; }
    bool salt_spices_meals_setup() const { return original_rule_version_==simulation::kSaltSpicesMealsRuleVersion; }
    bool complete_agriculture_reconfiguration_setup() const { return original_rule_version_==simulation::kCompleteAgricultureReconfigurationRuleVersion; }
    bool quality_aware_food_dispatch_setup() const { return original_rule_version_==simulation::kQualityAwareFoodDispatchRuleVersion; }
    bool irrigated_harvest_setup() const { return original_rule_version_==simulation::kIrrigatedHarvestRuleVersion; }
    bool agriculture_reconfiguration_setup() const { return original_rule_version_==simulation::kAgricultureReconfigurationRuleVersion; }
    bool food_warehouses_setup() const { return original_rule_version_==simulation::kFoodWarehousesRuleVersion; }
    bool food_processing_setup() const { return original_rule_version_==simulation::kFoodProcessingRuleVersion; }
    bool irrigation_productivity_setup() const { return original_rule_version_==simulation::kIrrigationProductivityRuleVersion; }
    bool seasonal_agriculture_setup() const { return original_rule_version_==simulation::kSeasonalAgricultureRuleVersion; }
    bool playable_agriculture_setup() const { return original_rule_version_==simulation::kPlayableAgricultureRuleVersion; }
    bool physical_food_growers_setup() const { return original_rule_version_==simulation::kPhysicalFoodGrowersRuleVersion; }
    bool multi_field_agriculture_setup() const { return original_rule_version_==simulation::kMultiFieldAgricultureRuleVersion; }
    bool playable_hunting_setup() const { return original_rule_version_==simulation::kPlayableHuntingRuleVersion; }
    bool playable_fishing_setup() const { return original_rule_version_==simulation::kPlayableFishingRuleVersion; }
    bool original_safe_demolition_setup() const { return original_rule_version_==simulation::kOriginalSafeDemolitionRuleVersion; }
    bool original_deadline_fire_dispatch_setup() const { return original_rule_version_==simulation::kOriginalDeadlineFireDispatchRuleVersion; }
    bool original_inspector_coordination_setup() const { return original_rule_version_==simulation::kOriginalInspectorCoordinationRuleVersion; }
    bool original_market_logistics_setup() const { return original_rule_version_==simulation::kOriginalMarketLogisticsRuleVersion; }
    original::Difficulty original_difficulty() const { return original_difficulty_; }
    bool original_paid_starter() const { return original_paid_starter_; }
    // The same read-only selection summary drawn before an Agriculture start.
    // Empty outside the applicable setup; never constructs a candidate World.
    std::vector<std::string> start_summary_lines() const;
    std::string recovery_history_id() const { return autosave_ ? autosave_->history_id():std::string{}; }
    struct DiagnosticButtonHit {
        int action;
        bool enabled;
        SDL_FPoint logical_point;
    };
    std::optional<SDL_FPoint> diagnostic_render_point(float window_x,float window_y) const;
    std::optional<DiagnosticButtonHit> diagnostic_button_hit(float window_x,float window_y) const;
    std::optional<SDL_FRect> diagnostic_button_rect(const std::string& label) const;
    int diagnostic_pressed_action() const { return pressed_action_; }
    int diagnostic_pending_action() const { return pending_action_.value_or(-1); }
private:
    struct Inbox { std::mutex mutex; std::deque<std::pair<std::uint64_t,DialogResult>> results; };
    enum class DialogKind { None, Folder, SaveFile, VisualsFile, BuildingVisualsFile, RoadVisualsFile };
    enum class AfterConfirm { None, Quit, Replace, ChangeData };
    struct Button { SDL_FRect rect; std::string label; int action; bool enabled=true; };
    void open_dialog(DialogKind kind);
    void accept_data(const std::filesystem::path& path);
    void refresh_saves();
    std::optional<maps::MapRulesRequest> selected_map_request() const;
    void check_selected_map();
    void start_new();
    void start_load(const std::filesystem::path& path);
    void finish_loading();
    void commit_candidate();
    void confirm_or(AfterConfirm next);
    void perform(int action);
    void persist_settings();
    void record_save();
    void record_load();
    AutosaveResult begin_original_autosave(std::optional<persistence::RecoveryParent> parent=std::nullopt);
    void report_autosave(const AutosaveResult& result);
    void activate_button(int action);
    void rebuild_buttons();
    void set_state(State state);
    std::optional<SDL_FPoint> point(float x,float y) const;
    float menu_scale() const;
    std::filesystem::path explicit_data_,app_root_,pending_save_path_,resource_root_;
    std::filesystem::path candidate_map_;
    std::filesystem::path visual_profile_path_; // Session-only, never saved.
    std::filesystem::path building_profile_path_; // Session-only, never saved.
    std::filesystem::path road_profile_path_; // Session-only, never saved.
    simulation::RulesProfile candidate_profile_=simulation::RulesProfile::CityV11;
    std::unique_ptr<DialogAdapter> dialog_;
    std::shared_ptr<Inbox> inbox_=std::make_shared<Inbox>();
    std::uint64_t dialog_generation_=0,seen_save_generation_=0;
    std::uint64_t seen_load_generation_=0;
    DialogKind dialog_kind_=DialogKind::None;
    State state_=State::DataSetup,return_state_=State::MainMenu;
    State confirm_return_state_=State::MainMenu;
    AfterConfirm after_confirm_=AfterConfirm::None;
    Settings settings_;
    bool authored_land_trade_new_game_=false; // Explicit rule21; never a saved default.
    bool source_cell_ramps_new_game_=false; // Explicit rule20; never a default or migration.
    bool ramps_new_game_=false; // Explicit rule6 setup, never a saved default or migration.
    bool bridges_new_game_=false; // Explicit setup choice, never a default/save upgrade.
    // Session-only explicit selection; simulation constants and MapRulesRequest own the contract.
    std::optional<std::uint32_t> original_rule_version_;
    bool advanced_modes_open_=false;
    original::Difficulty original_difficulty_=original::Difficulty::Normal;
    bool original_paid_starter_=true;
    MapRulesPreflight map_preflight_;
    std::optional<maps::MapRulesResult> starting_map_check_;
    assets::CompatibilityResult compatibility_;
    maps::MapCatalog catalog_;
    SaveList saves_;
    persistence::RecoveryCatalog recoveries_;
    std::vector<persistence::RecoveryEntry> recovery_entries_;
    std::unique_ptr<SandboxView> sandbox_,candidate_;
    std::unique_ptr<AutosaveController> autosave_,candidate_autosave_;
    std::optional<persistence::RecoveryParent> pending_recovery_parent_;
    std::size_t map_index_=0,save_index_=0,map_scroll_=0,save_scroll_=0;
    bool demo_=true,running_=true,initialized_=false,loading_drawn_=false,settings_reset_required_=false;
    bool upgrade_copy_=false;
    std::uint32_t upgrade_target_version_=3;
    bool recovery_view_=false,candidate_sets_last_save_=false;
    bool advanced_visuals_open_=false;
    maps::GreatWallPresentationMode great_wall_mode_=maps::GreatWallPresentationMode::Automatic;
    int pressed_action_=-1;
    std::optional<int> pending_action_;
    std::vector<Button> buttons_;
    std::string message_;
    SDL_Window* window_=nullptr;
    SDL_Renderer* renderer_=nullptr;
};
}
