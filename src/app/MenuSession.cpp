#include "app/MenuSession.h"
#include "maps/StoredMapSession.h"
#include "persistence/SandboxSave.h"
#include "core/Version.h"
#include "app/ResourceLocator.h"
#include "simulation/OriginalEconomyStarter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace openemperor::menu {
namespace fs=std::filesystem;
namespace {
enum Action { ChooseFolder=1, NewGame, LoadGame, Resume, DataFolder, Quit,
    MapPrev, MapNext, ProfilePrev, ProfileNext, Demo, Start, Back,
    SavePrev, SaveNext, OpenSave, ExternalSave, ConfirmSave, ConfirmDiscard, ConfirmCancel,
    ResetSettings, OpenMenu, VisualsFile, VisualsClear, BuildingVisualsFile, BuildingVisualsClear,
    RoadVisualsFile, RoadVisualsClear, AdvancedVisuals, UpgradeCopy, ConfirmUpgradeCopy,
    CancelUpgrade, ToggleAutosave, ToggleSaveView, DeleteRecovery, ConfirmDeleteRecovery,
    CancelDeleteRecovery, GreatWallChoice, RecheckMap, BridgesChoice, RampsChoice,
    OriginalNewGame, OriginalDifficulty, OriginalStarter, OriginalFireProtectionNewGame, OriginalSustainableEconomyNewGame,
    OriginalMarketLogisticsNewGame, OriginalCardinalWaterNewGame, OriginalInspectorCoordinationNewGame, OriginalDeadlineFireDispatchNewGame, OriginalDeadlineServiceDispatchNewGame, OriginalDeadlineFoodDispatchNewGame, OriginalSafeDemolitionNewGame, RecommendedOriginalNewGame, AdvancedModes, SourceCellRampsChoice, AuthoredLandTradeNewGame,
    OriginalMusicVenuesNewGame, OriginalVenueHouseServiceNewGame, StarterEmptyCity, StarterChooseMap, OriginalAgricultureNewGame, OriginalIrrigationNewGame, PlayableAgricultureNewGame, PlayableFishingNewGame, PlayableHuntingNewGame, MultiFieldAgricultureNewGame, PhysicalFoodGrowersNewGame,
    SeasonalAgricultureNewGame, IrrigationProductivityNewGame, FoodProcessingNewGame, FoodWarehousesNewGame, AgricultureReconfigurationNewGame, IrrigatedHarvestNewGame, QualityAwareFoodDispatchNewGame, CompleteAgricultureReconfigurationNewGame, SaltSpicesMealsNewGame, AdvancedFoodLogisticsNewGame, HempReconfigurationNewGame, MapSelectBase=1000, SaveSelectBase=2000, RecoverySelectBase=3000 };
// Presentation and explicit selection only; no new rule/save authority.
struct OriginalChoice {
    int action;
    std::uint32_t rule;
    SDL_Keycode shortcut;
    const char* label;
    const char* detail;
    std::uint32_t save_schema=0; // Frozen display identity, not save authority.
};
constexpr OriginalChoice original_choices[]={
    {HempReconfigurationNewGame,simulation::kHempReconfigurationRuleVersion,SDLK_6,"6 Hemp reconfiguration (42)","Safely drain and retire Hemp sources and fields | AUTHORED",58},
    {AdvancedFoodLogisticsNewGame,simulation::kAdvancedFoodLogisticsRuleVersion,SDLK_7,"7 Food logistics (41)","Physical Warehouse relays, direct House Food and Market meals | AUTHORED",57},
    {SaltSpicesMealsNewGame,simulation::kSaltSpicesMealsRuleVersion,SDLK_0,"0 Salt & Spices (40)","Finite Salt, paid Spices imports and physical grade5 meals | AUTHORED",56},
    {CompleteAgricultureReconfigurationNewGame,simulation::kCompleteAgricultureReconfigurationRuleVersion,SDLK_9,"9 Reconfigure owners (39)","Drain and retire settled agriculture owners | AUTHORED",55},
    {QualityAwareFoodDispatchNewGame,simulation::kQualityAwareFoodDispatchRuleVersion,SDLK_8,"8 Quality-aware Food (38)","Physical raw Food deliveries consider occupied House quality needs | AUTHORED",54},
    {IrrigatedHarvestNewGame,simulation::kIrrigatedHarvestRuleVersion,SDLK_J,"J Irrigated harvest (37)","Earned wet growth, physical harvest and safe reconfiguration | AUTHORED",53},
    {AgricultureReconfigurationNewGame,simulation::kAgricultureReconfigurationRuleVersion,SDLK_R,"R Reconfigure (36)","Drain, remove and rebuild paid agriculture | AUTHORED",52},
    {FoodWarehousesNewGame,simulation::kFoodWarehousesRuleVersion,SDLK_V,"V Food warehouses (35)","Paid Food storage and physical redistribution | AUTHORED",51},
    {FoodProcessingNewGame,simulation::kFoodProcessingRuleVersion,SDLK_Q,"Q Food processing (34)","Paid Mill -> Food Shop -> House; graded meals | AUTHORED",50},
    {IrrigationProductivityNewGame,simulation::kIrrigationProductivityRuleVersion,SDLK_X,"X Irrigation yields (33)","Actual wet work earns +25% progress | Physical harvest and return | AUTHORED",49},
    {SeasonalAgricultureNewGame,simulation::kSeasonalAgricultureRuleVersion,SDLK_Z,"Z Seasons (32)","Seasonal field work | Physical Food and Hemp return | AUTHORED",48},
    {PhysicalFoodGrowersNewGame,simulation::kPhysicalFoodGrowersRuleVersion,SDLK_E,"E Physical Growers (31)","Field work | Real crop return | AUTHORED",47},
    {MultiFieldAgricultureNewGame,simulation::kMultiFieldAgricultureRuleVersion,SDLK_C,"C Multi-field Agriculture (30)","Shared Farm labor | 8 fields/Farm | AUTHORED",46},
    {PlayableHuntingNewGame,simulation::kPlayableHuntingRuleVersion,SDLK_Y,"Y Playable Hunting (rule 29)","Seven Foods | Physical hunters and animals | AUTHORED finite ecology",45},
    {PlayableFishingNewGame,simulation::kPlayableFishingRuleVersion,SDLK_F,"F Playable Fishing (rule 28)","Six Foods | Physical fishing boats | AUTHORED finite fishing grounds",44},
    {PlayableAgricultureNewGame,simulation::kPlayableAgricultureRuleVersion,SDLK_P,"P Playable Agriculture (rule 27)","Five crops | AUTHORED80-tick harvests | Physical Food deliveries",43},
    {OriginalIrrigationNewGame,simulation::kOriginalIrrigationRuleVersion,SDLK_G,"G Agriculture Irrigation (26)","Paid pumps and ditch networks; unchanged harvest adapters; yield bonuses PARTIAL",42},
    {OriginalAgricultureNewGame,simulation::kOriginalPlantationsRuleVersion,SDLK_A,"A Agriculture (rule 25)","Paid plantations; AUTHORED Wheat/Millet; Rice/Cabbage/Soy locked",41},
    {OriginalVenueHouseServiceNewGame,simulation::kOriginalVenueHouseServiceRuleVersion,SDLK_K,"K Venue House music (23)","Paid School to Theatre to physical House Music visits"},
    {OriginalMusicVenuesNewGame,simulation::kOriginalMusicVenuesRuleVersion,SDLK_B,"B Music venues (rule 22)","Paid Music School to Theatre; no House effect"},
    {OriginalNewGame,simulation::kOriginalProductionRuleVersion,SDLK_O,"O Original economy","Original model economy"},
    {OriginalFireProtectionNewGame,simulation::kOriginalFireProtectionRuleVersion,SDLK_F,"F Original fire protection","Paid fire protection"},
    {OriginalSustainableEconomyNewGame,simulation::kOriginalSustainableRuleVersion,SDLK_S,"S Sustainable economy","Three Food chains and upkeep"},
    {OriginalMarketLogisticsNewGame,simulation::kOriginalMarketLogisticsRuleVersion,SDLK_M,"M Needs-aware logistics","Needs-aware goods distribution"},
    {OriginalCardinalWaterNewGame,simulation::kOriginalCardinalWaterRuleVersion,SDLK_W,"W Cardinal-water economy","Cardinal-water House desirability"},
    {OriginalInspectorCoordinationNewGame,simulation::kOriginalInspectorCoordinationRuleVersion,SDLK_I,"I Inspector coordination","Coordinated Inspector dispatch"},
    {OriginalDeadlineFireDispatchNewGame,simulation::kOriginalDeadlineFireDispatchRuleVersion,SDLK_D,"D Deadline-aware fire dispatch","Deadline-aware fire dispatch"},
    {OriginalDeadlineServiceDispatchNewGame,simulation::kOriginalDeadlineServiceDispatchRuleVersion,SDLK_T,"T Deadline-aware services","Deadline-aware services"},
    {OriginalDeadlineFoodDispatchNewGame,simulation::kOriginalDeadlineFoodDispatchRuleVersion,SDLK_U,"U Deadline-aware food","Recommended experimental economy"},
    {OriginalSafeDemolitionNewGame,simulation::kOriginalSafeDemolitionRuleVersion,SDLK_V,"V Safe demolition economy","Empty House and drained ClaySource demolition"},
};
const OriginalChoice* original_choice(int action) {
    if (action==RecommendedOriginalNewGame) action=OriginalDeadlineFoodDispatchNewGame;
    const auto it=std::find_if(std::begin(original_choices),std::end(original_choices),
        [action](const auto& choice){return choice.action==action;});
    return it==std::end(original_choices) ? nullptr:it;
}
const OriginalChoice* original_key_choice(SDL_Keycode key,bool advanced) {
    const auto it=std::find_if(std::begin(original_choices),std::end(original_choices),
        [key,advanced](const auto& choice){
            return choice.shortcut==key && !(advanced &&
                (choice.action==PlayableFishingNewGame || choice.action==FoodWarehousesNewGame));
        });
    return it==std::end(original_choices) ? nullptr:it;
}
const char* original_detail(std::uint32_t rule) {
    for (const auto& choice:original_choices) if (choice.rule==rule) return choice.detail;
    return "Original economy";
}
constexpr const char* difficulty_names[]={"Very Easy","Easy","Normal","Hard","Very Hard"};
std::string original_save_status(bool enabled) {
    return enabled ? "F5/F9 saves | Autosave ON (60s simulated)":"F5/F9 saves | Autosave OFF";
}
constexpr simulation::RulesProfile profiles[]={simulation::RulesProfile::LogisticsV1,
    simulation::RulesProfile::ProductionV2,simulation::RulesProfile::HouseholdV3,
    simulation::RulesProfile::SettlementV4,simulation::RulesProfile::IndustryV5,
    simulation::RulesProfile::CityV6,simulation::RulesProfile::CityV7,
    simulation::RulesProfile::CityV8,simulation::RulesProfile::CityV9,
    simulation::RulesProfile::CityV10,simulation::RulesProfile::CityV11,simulation::RulesProfile::CityV12,simulation::RulesProfile::CityV13,simulation::RulesProfile::CityV14,simulation::RulesProfile::CityV15,simulation::RulesProfile::CityV16};
const char* description(simulation::RulesProfile p) {
    switch (p) {
    case simulation::RulesProfile::LogisticsV1: return "Older sandbox: goods delivery";
    case simulation::RulesProfile::ProductionV2: return "Older sandbox: clay and pottery";
    case simulation::RulesProfile::HouseholdV3: return "Older sandbox: one household";
    case simulation::RulesProfile::SettlementV4: return "Older sandbox: four households";
    case simulation::RulesProfile::IndustryV5: return "Older sandbox: industry alpha";
    case simulation::RulesProfile::CityV6: return "Older city: money, workers and taxes";
    case simulation::RulesProfile::CityV7: return "Older city: food and developing households";
    case simulation::RulesProfile::CityV8: return "Older city: food and services";
    case simulation::RulesProfile::CityV9: return "Older city: population and workforce";
    case simulation::RulesProfile::CityV10: return "Older city: scalable independent districts";
    case simulation::RulesProfile::CityV11: return "City - markets, population and workforce controls";
    case simulation::RulesProfile::CityV12: return "Fire safety and city services";
    case simulation::RulesProfile::CityV16: return "City v16 - Budget and original roads";
    case simulation::RulesProfile::CityV15: return "City v15 - Water, road-based health services and deterministic illness";
    case simulation::RulesProfile::CityV14: return "City v14 - Water and residential infrastructure";
    case simulation::RulesProfile::CityV13: return "City v13 - Residential quality and zoning";
    }
    return "";
}
std::string selection_label(const char* kind,const fs::path& path) {
    std::string value=path.empty()?"AUTO":path.filename().string();
    if (value.size()>18) value=value.substr(0,15)+"...";
    return std::string(kind)+": "+value;
}
std::string data_error(const std::exception& error) {
    return "That folder is not an installed or extracted Emperor data folder. "
           "Select the game folder, not the GOG installer file. Details: "+std::string(error.what());
}
}
MenuSession::MenuSession(fs::path explicit_data,fs::path app_root,std::unique_ptr<DialogAdapter> dialog,
                         fs::path resource_root,maps::GreatWallPresentationMode great_wall,
                         MapRulesPreflight::Checker map_checker)
    : explicit_data_(std::move(explicit_data)),app_root_(std::move(app_root)),
      resource_root_(std::move(resource_root)),dialog_(std::move(dialog)),
      map_preflight_(std::move(map_checker)),great_wall_mode_(great_wall) {}
MenuSession::~MenuSession() { shutdown(); }
void MenuSession::initialize(SDL_Window* window,SDL_Renderer* renderer) {
    window_=window; renderer_=renderer;
    if (resource_root_.empty()) {
        const char* base=SDL_GetBasePath();
        if (base) resource_root_=locate_resource_root(base);
    }
    if (app_root_.empty()) {
        char* pref=SDL_GetPrefPath("OpenEmperor","OpenEmperor");
        if (!pref) throw std::runtime_error(std::string("SDL_GetPrefPath: ")+SDL_GetError());
        app_root_=pref; SDL_free(pref);
    }
    const auto read=read_settings(app_root_);
    settings_=read.value; settings_reset_required_=read.needs_reset;
    demo_=settings_.prepared_starter;
    if (read.needs_reset) message_="Settings unavailable: "+read.message+". Confirm reset to save new settings.";
    const auto wanted=explicit_data_.empty()?settings_.data_root:explicit_data_;
    if (!wanted.empty()) {
        try { accept_data(wanted); }
        catch (const std::exception& e) { state_=State::DataSetup; message_=data_error(e); }
    }
    rebuild_buttons(); initialized_=true;
}
void MenuSession::shutdown() {
    map_preflight_.shutdown(); starting_map_check_.reset();
    if (dialog_) dialog_->cancel_pending();
    ++dialog_generation_; dialog_kind_=DialogKind::None;
    inbox_.reset();
    if (candidate_) { candidate_->shutdown(); candidate_.reset(); }
    if (sandbox_) { sandbox_->shutdown(); sandbox_.reset(); }
    window_=nullptr; renderer_=nullptr; initialized_=false;
}
void MenuSession::set_state(State state) {
    const bool entering_setup=state==State::NewSandbox && state_!=state;
    if (state_==State::NewSandbox && state_!=state) map_preflight_.invalidate();
    if (state_!=state && dialog_kind_!=DialogKind::None) {
        ++dialog_generation_; dialog_->cancel_pending(); dialog_kind_=DialogKind::None;
    }
    if (state==State::MainMenu && state_!=state) advanced_modes_open_=false;
    state_=state; pressed_action_=-1; pending_action_.reset();
    if (entering_setup) check_selected_map();
    rebuild_buttons();
}
void MenuSession::persist_settings() {
    if (settings_reset_required_) { message_="Confirm settings reset before saving preferences"; return; }
    try { write_settings(app_root_,settings_); }
    catch (const std::exception& e) { message_=std::string("Preferences could not be saved: ")+e.what(); }
}
void MenuSession::accept_data(const fs::path& path) {
    const auto found=validate_data_root(path);
    if (!settings_.data_root.empty() && settings_.data_root!=found.data_root) {
        visual_profile_path_.clear();building_profile_path_.clear();road_profile_path_.clear();
    }
    catalog_=found; settings_.data_root=found.data_root;
    compatibility_=assets::detect_compatibility(settings_.data_root,
        resource_root_.empty() ? fs::path{} : resource_root_/"Compatibility");
    auto it=std::find_if(catalog_.entries.begin(),catalog_.entries.end(),[&](const auto& e){
        return e.map_profile && e.relative_path==settings_.last_map; });
    if (it==catalog_.entries.end()) it=std::find_if(catalog_.entries.begin(),catalog_.entries.end(),
        [](const auto& e){return e.map_profile;});
    map_index_=static_cast<std::size_t>(it-catalog_.entries.begin());
    map_scroll_=0; set_state(State::MainMenu);
    const auto invalid=std::count_if(catalog_.entries.begin(),catalog_.entries.end(),
        [](const auto& e){return !e.map_profile;});
    message_=invalid ? std::to_string(invalid)+" map entries unreadable or unsupported" :
        compatibility_.compatible() ? "Compatible original data detected" :
        "Built-in visual preview unavailable for this data version";
    persist_settings();
}
VisualSelection MenuSession::visual_selection() const {
    return select_visual_profiles(compatibility_,visual_profile_path_,building_profile_path_,
                                  road_profile_path_);
}
void MenuSession::refresh_saves() {
    saves_={};recoveries_={};recovery_entries_.clear();save_index_=0;save_scroll_=0;
    try { saves_=list_saves(app_root_); }
    catch (const std::exception& e) {
        message_="Manual save list could not be read: "+std::string(e.what());
    }
    try {
        persistence::RecoveryStore store(app_root_,settings_.data_root,
            persistence::recovery_storage_budget_bytes,persistence::RecoveryAccess::OriginalProduction);
        recoveries_=store.catalog();
        for (const auto& history:recoveries_.histories) {
            if (!history.error.empty()) {
                persistence::RecoveryEntry broken; broken.history_id=history.history_id;
                broken.filename="Invalid history";broken.error=history.error;
                recovery_entries_.push_back(std::move(broken));
            } else for (const auto& entry:history.entries) recovery_entries_.push_back(entry);
        }
        message_="Manual saves "+std::to_string(saves_.entries.size())+" | recovery points "+
            std::to_string(recovery_entries_.size());
        for (const auto& entry:saves_.entries)
            if (!entry.error.empty()) message_+=" | invalid "+entry.name+": "+entry.error;
    }
    catch (const std::exception& e) {
        message_="Recovery list could not be read: "+std::string(e.what())+
            "; manual saves remain available";
    }
}
void MenuSession::open_dialog(DialogKind kind) {
    if (dialog_kind_!=DialogKind::None) return;
    dialog_kind_=kind; const auto id=++dialog_generation_;
    std::weak_ptr<Inbox> weak=inbox_;
    auto callback=[weak,id](DialogResult result) {
        if (const auto inbox=weak.lock()) {
            std::lock_guard lock(inbox->mutex); inbox->results.emplace_back(id,std::move(result));
        }
    };
    try {
        if (kind==DialogKind::Folder) dialog_->open_folder(window_,std::move(callback));
        else if (kind==DialogKind::VisualsFile || kind==DialogKind::BuildingVisualsFile ||
                 kind==DialogKind::RoadVisualsFile)
            dialog_->open_visual_profile(window_,std::move(callback));
        else dialog_->open_file(window_,std::move(callback));
    } catch (const std::exception& e) { dialog_kind_=DialogKind::None; message_="File chooser could not open: "+std::string(e.what()); }
}
std::optional<maps::MapRulesRequest> MenuSession::selected_map_request() const {
    if (map_index_>=catalog_.entries.size() || catalog_.data_root.empty()) return std::nullopt;
    const auto profile=(original_setup() || authored_land_trade_new_game_) ? simulation::RulesProfile::CityV16:settings_.profile;
    const auto version=original_rule_version_.value_or(
        authored_land_trade_new_game_ ? simulation::kAuthoredLandTradeRuleVersion:
        source_cell_ramps_new_game_ && settings_.profile==simulation::RulesProfile::CityV16 ? simulation::kAuthoredSourceCellRampRuleVersion:
        ramps_new_game_ && settings_.profile==simulation::RulesProfile::CityV16 ? 6U:
        bridges_new_game_ && settings_.profile==simulation::RulesProfile::CityV16 ? 5U:
        simulation::current_rule_version(settings_.profile));
    return maps::MapRulesRequest{catalog_.data_root,catalog_.entries[map_index_].relative_path,
        profile,version,maps::map_rules_policy_version(profile,version)};
}
void MenuSession::check_selected_map() {
    if (state_!=State::NewSandbox) return;
    pressed_action_=-1; pending_action_.reset(); starting_map_check_.reset();
    if (const auto request=selected_map_request()) map_preflight_.select(*request);
    else map_preflight_.invalidate();
}
bool MenuSession::map_rules_can_start() const {
    const auto request=selected_map_request();
    return state_==State::NewSandbox && request && map_preflight_.can_start() &&
        map_preflight_.result().request==*request;
}
std::vector<std::string> MenuSession::start_summary_lines() const {
    if (state_!=State::NewSandbox || !original_agriculture_setup()) return {};
    const auto request=selected_map_request();
    if (!request) return {};
    const auto choice=std::find_if(std::begin(original_choices),std::end(original_choices),
        [&](const auto& entry){return entry.rule==request->rule_version;});
    if (choice==std::end(original_choices) || !choice->save_schema) return {};
    return {"Rule"+std::to_string(request->rule_version)+" / policy"+
            std::to_string(request->policy_version)+" / schema"+std::to_string(choice->save_schema),
        "Map: "+request->map_relative.generic_string(),
        std::string(difficulty_names[static_cast<std::size_t>(original_difficulty_)])+" | "+
            (original_paid_starter_ ? "Paid four-house starter: real purchases":
                "Empty city: no paid buildings/people/stock")};
}
void MenuSession::start_new() {
    if (!map_rules_can_start()) {
        const auto& result=map_preflight_.result();
        message_=result.status==maps::MapRulesStatus::Checking ? "Wait for the map rules check." :
            result.reason.empty() ? "Check the selected map rules before starting." : result.reason;
        return;
    }
    starting_map_check_=map_preflight_.result();
    pending_save_path_.clear();
    pending_recovery_parent_.reset();
    return_state_=State::NewSandbox; set_state(State::Loading); loading_drawn_=false;
}
void MenuSession::start_load(const fs::path& path) {
    starting_map_check_.reset();
    std::error_code error;
    const auto resolved=fs::canonical(path,error);
    pending_save_path_=error ? path : resolved;
    pending_recovery_parent_.reset();
    return_state_=State::LoadSandbox; set_state(State::Loading); loading_drawn_=false;
}
void MenuSession::finish_loading() {
    if (state_!=State::Loading || !loading_drawn_) return;
    try {
        fs::path map; simulation::RulesProfile profile=(original_setup() || authored_land_trade_new_game_) ?
            simulation::RulesProfile::CityV16:settings_.profile;
        std::optional<persistence::SaveDocument> document;
        fs::path save_path=pending_save_path_;
        bool recovery_load=pending_recovery_parent_.has_value();
        if (!save_path.empty()) {
            persistence::validate_save_target(save_path,settings_.data_root);
            document=persistence::read_save(save_path);
            // A managed checkpoint selected through the file chooser is still a
            // recovery source. Give it a new manual target so F5 cannot overwrite it.
            if (!recovery_load && (simulation::original_production_enabled(
                    document->world.profile,document->world.rule_version) ||
                    simulation::source_cell_ramps_enabled(document->world.profile,document->world.rule_version) ||
                    document->world.rule_version==simulation::kAuthoredLandTradeRuleVersion)) {
                const auto resolved=fs::canonical(save_path);
                const auto recovery_root=fs::weakly_canonical(app_root_/"recovery");
                const auto relative=resolved.lexically_relative(recovery_root);
                if (!relative.empty() && *relative.begin()!="..") {
                    persistence::RecoveryStore store(app_root_,settings_.data_root,
                        persistence::recovery_storage_budget_bytes,
                        (simulation::source_cell_ramps_enabled(document->world.profile,document->world.rule_version) ||
                         document->world.rule_version==simulation::kAuthoredLandTradeRuleVersion) ?
                            persistence::RecoveryAccess::LegacyOnly:persistence::RecoveryAccess::OriginalProduction);
                    const auto catalog=store.catalog();
                    for (const auto& history:catalog.histories) {
                        if (!history.error.empty()) continue;
                        for (const auto& entry:history.entries)
                            if (entry.loadable() && fs::canonical(entry.path)==resolved)
                                pending_recovery_parent_=persistence::RecoveryParent{entry.history_id,entry.sequence};
                    }
                    if (!pending_recovery_parent_)
                        throw std::runtime_error("Selected recovery checkpoint is unavailable or is not owned by a valid history");
                    recovery_load=true;
                }
            }
            if (upgrade_copy_) document=upgrade_target_version_==4 ?
                persistence::upgrade_city_v11_v3_to_v4(*document):
                persistence::upgrade_city_v11_v2_to_v3(*document);
            map=document->map_relative; profile=document->world.profile;
        } else {
            map=catalog_.entries.at(map_index_).relative_path;
            save_path=new_save_target(app_root_,settings_.data_root);
        }
        if (!document && !starting_map_check_)
            throw std::runtime_error("Check the selected map rules before starting.");
        const auto version=document ? document->world.rule_version:starting_map_check_->request.rule_version;
        const bool original=simulation::original_production_enabled(profile,version);
        auto loaded=maps::load_stored_map_session(settings_.data_root,map,
            maps::FootprintPolicy::EdgeByte4x4Preview,maps::StoredGraphicsProfile::Slot8,great_wall_mode_,
            starting_map_check_ && !document ? starting_map_check_->input_sha256:std::string{},
            version==simulation::kAuthoredLandTradeRuleVersion ||
                simulation::original_cardinal_terrain_enabled(profile,version));
        if (upgrade_copy_ || recovery_load) {
            save_path=new_save_target(app_root_,settings_.data_root);
        }
        auto view=version==simulation::kAuthoredLandTradeRuleVersion ?
            SandboxView::create_authored_land_trade(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_}) :
            simulation::hemp_reconfiguration_enabled(profile,version) ?
            SandboxView::create_hemp_reconfiguration(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::advanced_food_logistics_enabled(profile,version) ?
            SandboxView::create_advanced_food_logistics(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::salt_spices_meals_enabled(profile,version) ?
            SandboxView::create_salt_spices_meals(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::complete_agriculture_reconfiguration_enabled(profile,version) ?
            SandboxView::create_complete_agriculture_reconfiguration(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::quality_aware_food_dispatch_enabled(profile,version) ?
            SandboxView::create_quality_aware_food_dispatch(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::irrigated_harvest_enabled(profile,version) ?
            SandboxView::create_irrigated_harvest(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::agriculture_reconfiguration_enabled(profile,version) ?
            SandboxView::create_agriculture_reconfiguration(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::food_warehouses_enabled(profile,version) ?
            SandboxView::create_food_warehouses(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::food_processing_enabled(profile,version) ?
            SandboxView::create_food_processing(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::irrigation_productivity_enabled(profile,version) ?
            SandboxView::create_irrigation_productivity(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::seasonal_agriculture_enabled(profile,version) ?
            SandboxView::create_seasonal_agriculture(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::physical_food_growers_enabled(profile,version) ?
            SandboxView::create_physical_food_growers(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::multi_field_agriculture_enabled(profile,version) ?
            SandboxView::create_multi_field_agriculture(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::playable_hunting_enabled(profile,version) ?
            SandboxView::create_playable_hunting(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::playable_fishing_enabled(profile,version) ?
            SandboxView::create_playable_fishing(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::playable_agriculture_enabled(profile,version) ?
            SandboxView::create_playable_agriculture(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::original_irrigation_enabled(profile,version) ?
            SandboxView::create_original_irrigation(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::original_plantations_enabled(profile,version) ?
            SandboxView::create_original_plantations(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::original_agriculture_enabled(profile,version) ?
            SandboxView::create_original_agriculture(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::original_venue_house_service_enabled(profile,version) ?
            SandboxView::create_original_venue_house_service(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::original_music_venues_enabled(profile,version) ?
            SandboxView::create_original_music_venues(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::original_safe_demolition_enabled(profile,version) ?
            SandboxView::create_original_safe_demolition(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_) :
            simulation::original_deadline_food_dispatch_enabled(profile,version) ?
            SandboxView::create_original_deadline_food_dispatch(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            simulation::original_deadline_service_dispatch_enabled(profile,version) ?
            SandboxView::create_original_deadline_service_dispatch(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            simulation::original_deadline_fire_dispatch_enabled(profile,version) ?
            SandboxView::create_original_deadline_fire_dispatch(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            simulation::original_inspector_coordination_enabled(profile,version) ?
            SandboxView::create_original_inspector_coordination(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            simulation::original_cardinal_water_enabled(profile,version) ?
            SandboxView::create_original_cardinal_water(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            simulation::original_market_logistics_enabled(profile,version) ?
            SandboxView::create_original_market_logistics(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            simulation::original_sustainable_economy_enabled(profile,version) ?
            SandboxView::create_original_sustainable_economy(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            simulation::original_fire_protection_enabled(profile,version) ?
            SandboxView::create_original_fire_protection(std::move(loaded),
                document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            original ? SandboxView::create_original_production(std::move(loaded),
            document ? std::nullopt:std::optional{original_difficulty_},!document && original_paid_starter_):
            std::make_unique<SandboxView>(std::move(loaded),document ? false:demo_,profile,version);
        view->set_managed(true);
        const auto upgraded_document=upgrade_copy_ ? document:
            std::optional<persistence::SaveDocument>{};
        view->configure_save(settings_.data_root,map,save_path,std::move(document));
        const auto visuals=visual_selection();
        view->set_compatibility(visuals.compatibility.compatible() ?
            visuals.compatibility.profile->id:"unknown");
        if (!visuals.walker.empty()) view->set_walker_visuals(visuals.walker,visuals.walker_source);
        if (!visuals.building.empty()) view->set_building_visuals(visuals.building,visuals.building_source);
        if (!visuals.road.empty()) view->set_road_visuals(visuals.road,visuals.road_source);
        view->set_fire_visuals(visuals.fire,visuals.fire_source,visuals.fire_fallback_reason);
        view->set_fire_inspector_visuals(visuals.fire_inspector,visuals.fire_inspector_source,
            visuals.fire_inspector_fallback_reason);
        view->set_market_walker_visuals(visuals.market_walker,visuals.market_walker_source,
            visuals.market_walker_fallback_reason);
        view->set_service_walker_visuals(visuals.service_walker,visuals.service_walker_source,
            visuals.service_walker_fallback_reason);
        view->set_health_walker_visuals(visuals.health_walker,visuals.health_walker_source,
            visuals.health_walker_fallback_reason);
        view->set_walker_animation_visuals(visuals.walker_animation,visuals.walker_animation_source,
            visuals.walker_animation_fallback_reason);
        view->set_original_house_visuals(visuals.original_house,visuals.original_house_source,
            visuals.original_house_fallback_reason);
        view->set_original_building_visuals(visuals.original_building,visuals.original_building_source,
            visuals.original_building_fallback_reason);
        view->initialize(window_,renderer_);
        if (starting_map_check_ && !document &&
            view->capture_save_document().map_sha256!=starting_map_check_->input_sha256)
            throw std::runtime_error("Original map changed after its rules check. Check the map again.");
        if (upgrade_copy_)
            persistence::write_save(save_path,*upgraded_document,settings_.data_root,
                                    view->buildable_mask());
        candidate_autosave_=std::make_unique<AutosaveController>(app_root_,settings_.data_root,
            settings_.autosave_enabled,persistence::recovery_storage_budget_bytes,
            original ? persistence::RecoveryAccess::OriginalProduction:persistence::RecoveryAccess::LegacyOnly);
        if (original && !settings_.autosave_enabled) view->set_recovery_status("Autosave off");
        candidate_=std::move(view); candidate_map_=map; candidate_profile_=profile;
        candidate_sets_last_save_=!pending_save_path_.empty() && !recovery_load;
        const bool upgraded=upgrade_copy_;
        upgrade_copy_=false;
        if (sandbox_ && sandbox_->dirty()) confirm_or(AfterConfirm::Replace);
        else commit_candidate();
        if (upgraded) message_=upgrade_target_version_==4 ?
            "Demolition enabled in a new City-v11-v4 copy; original save unchanged.":
            "Operation controls enabled in a new City-v11-v3 copy; original save unchanged.";
    } catch (const simulation::OriginalStarterPlacementError& e) {
        candidate_.reset();candidate_autosave_.reset();pending_recovery_parent_.reset();
        upgrade_copy_=false;
        message_=e.what();
        set_state(State::StarterUnavailable);
    } catch (const std::exception& e) {
        candidate_.reset();
        candidate_autosave_.reset(); pending_recovery_parent_.reset();
        upgrade_copy_=false;
        const auto subject=pending_save_path_.empty()?"Map or optional visual preview":"Save";
        message_=std::string(subject)+" could not be loaded: "+e.what()+". Check the selected file and try again.";
        set_state(return_state_);
    }
}
void MenuSession::commit_candidate() {
    if (!candidate_) return;
    starting_map_check_.reset();
    if (sandbox_) { sandbox_->shutdown(); sandbox_.reset(); }
    sandbox_=std::move(candidate_); seen_save_generation_=sandbox_->save_generation();
    seen_load_generation_=sandbox_->load_generation();
    autosave_=std::move(candidate_autosave_);
    if (autosave_) {
        const auto result=sandbox_->world().original_production_enabled() ? begin_original_autosave(pending_recovery_parent_):
            autosave_->begin(sandbox_->capture_save_document(),sandbox_->buildable_mask(),pending_recovery_parent_);
        if (result.kind!=AutosaveResult::Kind::None) {
            sandbox_->set_recovery_status(result.message+" ("+
                std::to_string(result.duration.count())+" ms)");
            if (result.kind==AutosaveResult::Kind::Failed) message_=result.message;
        }
    }
    settings_.last_map=candidate_map_;
    if (!sandbox_->world().original_production_enabled()) settings_.profile=candidate_profile_;
    if (candidate_sets_last_save_) settings_.last_save=sandbox_->save_path();
    candidate_sets_last_save_=false; pending_recovery_parent_.reset();
    persist_settings();
    set_state(State::Playing);
    if (sandbox_->world().original_production_enabled() && autosave_ && autosave_->last_error().empty())
        message_=original_save_status(settings_.autosave_enabled);
}
void MenuSession::confirm_or(AfterConfirm next) {
    if (sandbox_ && (sandbox_->dirty() || next==AfterConfirm::ChangeData)) {
        confirm_return_state_=state_==State::Playing ? State::Playing:State::MainMenu;
        after_confirm_=next; set_state(State::ConfirmLeave);
        message_=sandbox_->dirty() ? "Unsaved world progress. Save, discard, or cancel." :
            "Changing data folder discards this session. Save, discard, or cancel.";
    } else {
        after_confirm_=next; perform(ConfirmDiscard);
    }
}
void MenuSession::record_save() {
    if (!sandbox_) return;
    settings_.last_save=sandbox_->save_path();
    message_="Saved tick "+std::to_string(sandbox_->world().ticks());
    if (sandbox_->world().original_production_enabled()) message_+="; "+original_save_status(settings_.autosave_enabled);
    if (!settings_reset_required_) {
        try { write_settings(app_root_,settings_); }
        catch (const std::exception& e) { message_+="; preferences update failed: "+std::string(e.what()); }
    } else message_+="; preferences not saved until reset";
    seen_save_generation_=sandbox_->save_generation();
}
void MenuSession::record_load() {
    seen_load_generation_=sandbox_->load_generation();
    if (!sandbox_->world().original_production_enabled()) return;
    autosave_=std::make_unique<AutosaveController>(app_root_,settings_.data_root,
        settings_.autosave_enabled,persistence::recovery_storage_budget_bytes,
        persistence::RecoveryAccess::OriginalProduction);
    const auto result=begin_original_autosave();
    report_autosave(result);
    if (!settings_.autosave_enabled) sandbox_->set_recovery_status("Autosave off");
    if (result.kind!=AutosaveResult::Kind::Failed)
        message_="Loaded original save; "+original_save_status(settings_.autosave_enabled);
}
AutosaveResult MenuSession::begin_original_autosave(std::optional<persistence::RecoveryParent> parent) {
    if (!autosave_->enabled()) return {};
    try {
        return autosave_->begin(sandbox_->capture_save_document(),sandbox_->buildable_mask(),std::move(parent));
    } catch (const std::exception& error) {
        return autosave_->capture_failed(sandbox_->world().ticks(),error.what());
    }
}
void MenuSession::report_autosave(const AutosaveResult& result) {
    if (!sandbox_ || result.kind==AutosaveResult::Kind::None) return;
    const auto detail=result.message+" ("+std::to_string(result.duration.count())+" ms)";
    sandbox_->set_recovery_status(detail);
    if (result.kind==AutosaveResult::Kind::Failed) message_=result.message;
}
void MenuSession::perform(int action) {
    try {
        if (action>=RecoverySelectBase) {
            const auto index=save_scroll_+static_cast<std::size_t>(action-RecoverySelectBase);
            if (index<recovery_entries_.size()) { save_index_=index; rebuild_buttons(); }
            return;
        }
        if (action>=SaveSelectBase) {
            const auto index=save_scroll_+static_cast<std::size_t>(action-SaveSelectBase);
            if (index<saves_.entries.size()) { save_index_=index; rebuild_buttons(); }
            return;
        }
        if (action>=MapSelectBase) {
            const auto index=map_scroll_+static_cast<std::size_t>(action-MapSelectBase);
            if (index<catalog_.entries.size() && index!=map_index_) {
                map_index_=index; check_selected_map(); rebuild_buttons();
            }
            return;
        }
        if (const auto* choice=original_choice(action)) {
            authored_land_trade_new_game_=false;
            original_rule_version_=choice->rule;
            advanced_visuals_open_=false;
            set_state(State::NewSandbox);
            message_=std::string(choice->detail)+"; "+original_save_status(settings_.autosave_enabled);
            return;
        }
        switch (action) {
        case ChooseFolder: open_dialog(DialogKind::Folder); break;
        case AuthoredLandTradeNewGame:
            authored_land_trade_new_game_=true;original_rule_version_.reset();advanced_visuals_open_=false;
            set_state(State::NewSandbox);
            message_="Authored finite Pottery trade; buy two Warehouses, connect roads, select city Warehouse and G bind.";
            break;
        case NewGame:
            authored_land_trade_new_game_=false;original_rule_version_.reset();advanced_visuals_open_=false;
            set_state(State::NewSandbox);break;
        case AdvancedModes:
            advanced_modes_open_=!advanced_modes_open_;
            pressed_action_=-1;rebuild_buttons();break;
        case OriginalDifficulty:
            if (state_==State::NewSandbox && (original_setup() || authored_land_trade_new_game_)) {
                original_difficulty_=static_cast<original::Difficulty>(
                    (static_cast<std::size_t>(original_difficulty_)+1U)%original::difficulty_count);
                rebuild_buttons();
            }
            break;
        case OriginalStarter:
            if (state_==State::NewSandbox && original_setup()) {
                original_paid_starter_=!original_paid_starter_;rebuild_buttons();
            }
            break;
        case StarterEmptyCity:
            if (state_==State::StarterUnavailable) {
                original_paid_starter_=false;
                set_state(State::NewSandbox);
                message_="Empty city selected on the same map. Check map rules, then Start.";
            }
            break;
        case StarterChooseMap:
            if (state_==State::StarterUnavailable) {
                set_state(State::NewSandbox);
                message_="Choose another map with Previous map or Next map, then Start.";
            }
            break;
        case LoadGame:
            original_rule_version_.reset();advanced_visuals_open_=false;
            refresh_saves();set_state(State::LoadSandbox);break;
        case ToggleAutosave: {
            AutosaveResult result;
            settings_.autosave_enabled=!settings_.autosave_enabled;
            persist_settings();
            if (sandbox_) {
                autosave_=std::make_unique<AutosaveController>(app_root_,settings_.data_root,
                    settings_.autosave_enabled,persistence::recovery_storage_budget_bytes,
                    sandbox_->world().original_production_enabled() ? persistence::RecoveryAccess::OriginalProduction:
                        persistence::RecoveryAccess::LegacyOnly);
                if (settings_.autosave_enabled) {
                    if (sandbox_->world().original_production_enabled()) {
                        result=begin_original_autosave();report_autosave(result);
                    } else report_autosave(autosave_->begin(sandbox_->capture_save_document(),
                                                     sandbox_->buildable_mask()));
                }
                else sandbox_->set_recovery_status("Autosave off");
            }
            if (!sandbox_ || !sandbox_->world().original_production_enabled() || result.kind!=AutosaveResult::Kind::Failed)
                message_=settings_.autosave_enabled?"Autosave enabled":"Autosave disabled";
            rebuild_buttons(); break;
        }
        case ToggleSaveView:
            recovery_view_=!recovery_view_;save_index_=0;save_scroll_=0;rebuild_buttons();break;
        case Resume: if (sandbox_) set_state(State::Playing); break;
        case DataFolder: confirm_or(AfterConfirm::ChangeData); break;
        case Quit: confirm_or(AfterConfirm::Quit); break;
        case MapPrev: if (map_index_>0) { --map_index_; check_selected_map(); } rebuild_buttons(); break;
        case MapNext: if (map_index_+1<catalog_.entries.size()) { ++map_index_; check_selected_map(); } rebuild_buttons(); break;
        case ProfilePrev: case ProfileNext: {
            auto it=std::find(std::begin(profiles),std::end(profiles),settings_.profile);
            int index=static_cast<int>(it-std::begin(profiles));
            index=std::clamp(index+(action==ProfileNext?1:-1),0,
                static_cast<int>(std::size(profiles))-1);
            if (settings_.profile!=profiles[index]) {
                settings_.profile=profiles[index]; check_selected_map();
            }
            rebuild_buttons(); break;
        }
        case Demo: demo_=!demo_; settings_.prepared_starter=demo_; rebuild_buttons(); break;
        case SourceCellRampsChoice:
            if(settings_.profile==simulation::RulesProfile::CityV16) {
                source_cell_ramps_new_game_=!source_cell_ramps_new_game_;
                ramps_new_game_=false;bridges_new_game_=false;check_selected_map();rebuild_buttons();
            }
            break;
        case RampsChoice:
            if(settings_.profile==simulation::RulesProfile::CityV16) {
                ramps_new_game_=!ramps_new_game_;source_cell_ramps_new_game_=false;check_selected_map();rebuild_buttons();
            }
            break;
        case BridgesChoice:
            if(settings_.profile==simulation::RulesProfile::CityV16) {
                bridges_new_game_=!bridges_new_game_;source_cell_ramps_new_game_=false;check_selected_map();rebuild_buttons();
            }
            break;
        case GreatWallChoice:
            great_wall_mode_=static_cast<maps::GreatWallPresentationMode>(
                (static_cast<unsigned>(great_wall_mode_)+1U)%5U);
            rebuild_buttons(); break;
        case Start: start_new(); break;
        case RecheckMap: check_selected_map(); message_.clear(); rebuild_buttons(); break;
        case Back: set_state(State::MainMenu); break;
        case SavePrev: if (save_index_>0) --save_index_; rebuild_buttons(); break;
        case SaveNext:
            if (save_index_+1<(recovery_view_?recovery_entries_.size():saves_.entries.size()))
                ++save_index_;
            rebuild_buttons(); break;
        case OpenSave:
            if (recovery_view_) {
                if (!recovery_entries_.empty() && recovery_entries_.at(save_index_).loadable()) {
                    const auto& entry=recovery_entries_.at(save_index_);
                    pending_recovery_parent_=persistence::RecoveryParent{entry.history_id,entry.sequence};
                    std::error_code error; const auto resolved=fs::canonical(entry.path,error);
                    pending_save_path_=error?entry.path:resolved;
                    return_state_=State::LoadSandbox;set_state(State::Loading);loading_drawn_=false;
                }
            } else if (!saves_.entries.empty())
                start_load(saves_.entries.at(save_index_).path);
            break;
        case DeleteRecovery:
            if (recovery_view_ && !recovery_entries_.empty()) {
                set_state(State::ConfirmDeleteRecovery);
                message_="Delete the selected recovery history and its checked checkpoints?";
            }
            break;
        case ConfirmDeleteRecovery:
            if (save_index_<recovery_entries_.size()) {
                persistence::RecoveryStore store(app_root_,settings_.data_root,
                    persistence::recovery_storage_budget_bytes,persistence::RecoveryAccess::OriginalProduction);
                store.delete_history(recovery_entries_[save_index_].history_id);
            }
            refresh_saves();recovery_view_=true;set_state(State::LoadSandbox);
            message_="Checked files in the recovery history were deleted";break;
        case CancelDeleteRecovery: set_state(State::LoadSandbox);message_="Deletion cancelled";break;
        case UpgradeCopy:
            if (!recovery_view_ && !saves_.entries.empty()) {
                const auto& selected=saves_.entries.at(save_index_);
                if (!selected.error.empty() || selected.profile!=simulation::city_v11_profile_name ||
                    (selected.rule_version!=2 && selected.rule_version!=3)) break;
                pending_save_path_=selected.path;
                upgrade_target_version_=selected.rule_version+1;
                set_state(State::ConfirmUpgrade);
                message_="The original save stays unchanged.";
            }
            break;
        case ConfirmUpgradeCopy:
            upgrade_copy_=true; return_state_=State::LoadSandbox;
            set_state(State::Loading); loading_drawn_=false; break;
        case CancelUpgrade:
            pending_save_path_.clear(); upgrade_copy_=false; set_state(State::LoadSandbox);
            message_="Upgrade copy cancelled"; break;
        case ExternalSave: open_dialog(DialogKind::SaveFile); break;
        case VisualsFile: open_dialog(DialogKind::VisualsFile); break;
        case VisualsClear: visual_profile_path_.clear(); message_="Walker override cleared; automatic visuals selected";
            rebuild_buttons(); break;
        case BuildingVisualsFile: open_dialog(DialogKind::BuildingVisualsFile); break;
        case BuildingVisualsClear: building_profile_path_.clear();
            message_="Building override cleared; automatic visuals selected";rebuild_buttons();break;
        case RoadVisualsFile: open_dialog(DialogKind::RoadVisualsFile);break;
        case RoadVisualsClear: road_profile_path_.clear();
            message_="Road override cleared; automatic visuals selected";rebuild_buttons();break;
        case AdvancedVisuals: advanced_visuals_open_=!advanced_visuals_open_;rebuild_buttons();break;
        case ConfirmSave:
            if (sandbox_) { sandbox_->save_now(); record_save(); }
            [[fallthrough]];
        case ConfirmDiscard:
            if (after_confirm_==AfterConfirm::Quit) {
                map_preflight_.invalidate(); running_=false;
            }
            else if (after_confirm_==AfterConfirm::Replace) commit_candidate();
            else if (after_confirm_==AfterConfirm::ChangeData) {
                if (sandbox_) { sandbox_->shutdown(); sandbox_.reset(); }
                set_state(State::DataSetup); message_="Choose your original data directory";
            }
            after_confirm_=AfterConfirm::None; break;
        case ConfirmCancel:
            if (candidate_) { candidate_->shutdown(); candidate_.reset(); }
            candidate_autosave_.reset();pending_recovery_parent_.reset();
            after_confirm_=AfterConfirm::None; set_state(sandbox_?confirm_return_state_:State::DataSetup); break;
        case ResetSettings:
            settings_reset_required_=false; write_settings(app_root_,settings_);
            message_="Preferences reset"; rebuild_buttons(); break;
        case OpenMenu: set_state(State::MainMenu); message_="Session retained in memory"; break;
        }
    } catch (const std::exception& e) {
        message_=(action==ConfirmSave ? "Save failed: ":"Action failed: ")+std::string(e.what());
    }
}
void MenuSession::activate_button(int action) { pending_action_=action; }
std::optional<SDL_FPoint> MenuSession::diagnostic_render_point(float x,float y) const {
    if (!window_ || !renderer_ || !std::isfinite(x) || !std::isfinite(y)) return std::nullopt;
    int window_width=0,window_height=0,output_width=0,output_height=0;
    if (!SDL_GetWindowSize(window_,&window_width,&window_height) ||
        !SDL_GetCurrentRenderOutputSize(renderer_,&output_width,&output_height) ||
        x<0 || y<0 || x>=static_cast<float>(window_width) || y>=static_cast<float>(window_height))
        return std::nullopt;
    float rx=0,ry=0;
    if (!SDL_RenderCoordinatesFromWindow(renderer_,x,y,&rx,&ry) ||
        !std::isfinite(rx) || !std::isfinite(ry) || rx<0 || ry<0 ||
        rx>=static_cast<float>(output_width) || ry>=static_cast<float>(output_height)) return std::nullopt;
    return SDL_FPoint{rx,ry};
}
std::optional<SDL_FPoint> MenuSession::point(float x,float y) const {
    const auto p=diagnostic_render_point(x,y);
    if (!p) return std::nullopt;
    const auto scale=menu_scale();
    return SDL_FPoint{p->x/scale,p->y/scale};
}
std::optional<MenuSession::DiagnosticButtonHit> MenuSession::diagnostic_button_hit(float x,float y) const {
    const auto p=point(x,y);
    if (p)
        for (const auto& b:buttons_)
            if (SDL_PointInRectFloat(&*p,&b.rect)) return DiagnosticButtonHit{b.action,b.enabled,*p};
    return std::nullopt;
}
std::optional<SDL_FRect> MenuSession::diagnostic_button_rect(const std::string& label) const {
    for (const auto& button:buttons_) if (button.label==label) return button.rect;
    return std::nullopt;
}
float MenuSession::menu_scale() const {
    return 1.5f*std::max(1.0f,SDL_GetWindowPixelDensity(window_));
}
void MenuSession::handle_event(const SDL_Event& event) {
    switch (event.type) {
    case SDL_EVENT_WINDOW_FOCUS_LOST: case SDL_EVENT_WINDOW_MOUSE_LEAVE:
    case SDL_EVENT_WINDOW_HIDDEN: case SDL_EVENT_WINDOW_MINIMIZED:
    case SDL_EVENT_WINDOW_RESIZED: case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED: case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        pressed_action_=-1;
        break;
    default: break;
    }
    if (state_==State::Playing && sandbox_) {
        bool direct_running=true; sandbox_->handle_event(event,direct_running);
        if (sandbox_->take_menu_request()) {
            if (event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                pending_action_=Quit;
            else pending_action_=OpenMenu;
        }
        return;
    }
    if (event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
        pending_action_=Quit; return;
    }
    if (event.type==SDL_EVENT_KEY_DOWN && !event.key.repeat) {
        if (event.key.key==SDLK_ESCAPE) {
            if (state_==State::ConfirmLeave) activate_button(ConfirmCancel);
            else if (state_==State::ConfirmUpgrade) activate_button(CancelUpgrade);
            else if (state_==State::ConfirmDeleteRecovery) activate_button(CancelDeleteRecovery);
            else if (state_==State::StarterUnavailable) activate_button(StarterChooseMap);
            else if (state_==State::NewSandbox || state_==State::LoadSandbox) activate_button(Back);
            else if (state_==State::MainMenu && advanced_modes_open_) activate_button(AdvancedModes);
            else if (state_!=State::Loading) activate_button(Quit);
        } else if (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER) {
            if (state_==State::MainMenu && sandbox_) activate_button(Resume);
            else if (state_==State::NewSandbox) activate_button(Start);
            else if (state_==State::LoadSandbox) activate_button(OpenSave);
            else if (state_==State::ConfirmUpgrade) activate_button(ConfirmUpgradeCopy);
            else if (state_==State::ConfirmDeleteRecovery) activate_button(ConfirmDeleteRecovery);
        } else if (event.key.key==SDLK_H && state_==State::MainMenu) {
            activate_button(AuthoredLandTradeNewGame);
        } else if (event.key.key==SDLK_N && state_==State::MainMenu) {
            activate_button(NewGame);
        } else if (const auto* choice=state_==State::MainMenu ? original_key_choice(event.key.key,advanced_modes_open_):nullptr) {
            activate_button(choice->action);
        } else if (event.key.key==SDLK_D && state_==State::NewSandbox && (original_setup() || authored_land_trade_new_game_)) {
            activate_button(OriginalDifficulty);
        } else if (event.key.key==SDLK_P && state_==State::StarterUnavailable) {
            activate_button(StarterEmptyCity);
        } else if (event.key.key==SDLK_P && state_==State::NewSandbox && original_setup()) {
            activate_button(OriginalStarter);
        } else if (event.key.key==SDLK_L && state_==State::MainMenu) {
            activate_button(LoadGame);
        } else if (event.key.key==SDLK_G &&
                   (state_==State::NewSandbox || state_==State::LoadSandbox)) {
            activate_button(GreatWallChoice);
        } else if (event.key.key==SDLK_UP) {
            if (state_==State::NewSandbox) activate_button(MapPrev);
            else if (state_==State::LoadSandbox) activate_button(SavePrev);
        } else if (event.key.key==SDLK_DOWN) {
            if (state_==State::NewSandbox) activate_button(MapNext);
            else if (state_==State::LoadSandbox) activate_button(SaveNext);
        }
    }
    if (event.type==SDL_EVENT_MOUSE_WHEEL) {
        if (!std::isfinite(event.wheel.y) || event.wheel.y==0 ||
            !point(event.wheel.mouse_x,event.wheel.mouse_y)) return;
        if (state_==State::NewSandbox) activate_button(event.wheel.y>0?MapPrev:MapNext);
        else if (state_==State::LoadSandbox) activate_button(event.wheel.y>0?SavePrev:SaveNext);
    }
    if (event.type==SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button==SDL_BUTTON_LEFT) {
        pressed_action_=-1;
        if (const auto p=point(event.button.x,event.button.y))
            for (const auto& b:buttons_) if (b.enabled && SDL_PointInRectFloat(&*p,&b.rect)) {
                pressed_action_=b.action; break;
            }
    }
    if (event.type==SDL_EVENT_MOUSE_BUTTON_UP && event.button.button==SDL_BUTTON_LEFT) {
        const int pressed=pressed_action_; pressed_action_=-1;
        if (pressed<0) return;
        if (const auto p=point(event.button.x,event.button.y))
            for (const auto& b:buttons_) if (b.enabled && b.action==pressed &&
                SDL_PointInRectFloat(&*p,&b.rect)) { activate_button(pressed); break; }
    }
}
void MenuSession::advance() {
    if (!inbox_) return;
    std::deque<std::pair<std::uint64_t,DialogResult>> results;
    { std::lock_guard lock(inbox_->mutex); results.swap(inbox_->results); }
    for (auto& [id,result]:results) {
        if (id!=dialog_generation_ || dialog_kind_==DialogKind::None) continue;
        const auto kind=dialog_kind_; dialog_kind_=DialogKind::None;
        if (result.kind==DialogResult::Kind::Cancelled) { message_="Selection cancelled"; continue; }
        if (result.kind==DialogResult::Kind::Error) { message_="File chooser failed: "+result.path; continue; }
        try {
            if (kind==DialogKind::Folder) accept_data(result.path);
            else if (kind==DialogKind::VisualsFile || kind==DialogKind::BuildingVisualsFile ||
                     kind==DialogKind::RoadVisualsFile) {
                if (fs::path(result.path).extension()!=".json")
                    throw std::runtime_error("visual profile must be a .json file");
                if (kind==DialogKind::VisualsFile) visual_profile_path_=result.path;
                else if (kind==DialogKind::BuildingVisualsFile) building_profile_path_=result.path;
                else road_profile_path_=result.path;
                message_=kind==DialogKind::VisualsFile ?
                    "Walker profile selected for this session":
                    kind==DialogKind::BuildingVisualsFile ?
                    "Building profile selected for this session":"Road profile selected for this session";
                rebuild_buttons();
            } else start_load(result.path);
        } catch (const std::exception& e) {
            message_=kind==DialogKind::Folder ? data_error(e) :
                "Selected file could not be used: "+std::string(e.what());
        }
    }
    if (pending_action_) { const auto action=*pending_action_; pending_action_.reset(); perform(action); }
    if (map_preflight_.poll() && state_==State::NewSandbox) {
        // A layout/status boundary must not complete a press begun before it.
        pressed_action_=-1; rebuild_buttons();
    }
    if (sandbox_ && sandbox_->save_generation()!=seen_save_generation_) record_save();
    if (sandbox_ && sandbox_->load_generation()!=seen_load_generation_) record_load();
    finish_loading();
}
void MenuSession::update(double seconds) {
    if (state_==State::Playing && sandbox_) {
        sandbox_->update(seconds);
        if (autosave_ && autosave_->due(sandbox_->world().ticks()) && sandbox_->recovery_safe_point()) {
            if (sandbox_->world().original_production_enabled()) {
                try {
                    report_autosave(autosave_->poll(sandbox_->capture_save_document(),sandbox_->buildable_mask(),true));
                } catch (const std::exception& error) {
                    report_autosave(autosave_->capture_failed(sandbox_->world().ticks(),error.what()));
                }
            } else report_autosave(autosave_->poll(sandbox_->capture_save_document(),
                                            sandbox_->buildable_mask(),true));
        }
    }
}
void MenuSession::rebuild_buttons() {
    buttons_.clear();
    auto add=[&](int action,std::string label,int x,int y,int w=180,int h=32) {
        buttons_.push_back({SDL_FRect{static_cast<float>(x),static_cast<float>(y),
            static_cast<float>(w),static_cast<float>(h)},std::move(label),action});
    };
    if (state_==State::DataSetup) {
        add(ChooseFolder,"Choose Game Data Folder",40,135,230);
        if (settings_reset_required_) add(ResetSettings,"Reset preferences",40,185,210);
        add(Quit,"Quit",40,235);
        if (!catalog_.entries.empty()) add(Back,"Back",230,235);
    } else if (state_==State::MainMenu) {
        if (!advanced_modes_open_) {
            // Retained-city Continue adds a row. Keep all explicit modes and
            // explanatory text inside the existing minimum 600x400 aperture.
            // Float SDL intersections include touching edges. Keep a real gap
            // between the retained Continue row and every following control.
            const int step=22,offset=sandbox_ ? step:0,h=20;
            const auto y=[&](int row){return 100+offset+row*step;};
            if (sandbox_) add(Resume,"Enter Continue",40,100,520,h);
            add(RecommendedOriginalNewGame,"Play Original economy",40,y(0),250,h);
            add(IrrigationProductivityNewGame,"X Irrigation yields (33)",300,y(0),260,h);
            add(LoadGame,"L Load Save",40,y(1),130,h);
            add(AdvancedModes,"Advanced / Legacy",180,y(1),185,h);
            add(AdvancedFoodLogisticsNewGame,"7 Food logistics (41)",375,y(1),185,h);
            add(DataFolder,"Original Data Folder",40,y(2),230,h);
            add(AgricultureReconfigurationNewGame,"R Reconfigure (36)",280,y(2),156,h);
            add(Quit,"Quit",440,y(2),120,h);
            add(ToggleAutosave,settings_.autosave_enabled?"Autosave: ON":"Autosave: OFF",40,y(3),230,h);
            add(FoodProcessingNewGame,"Q Food processing (34)",280,y(3),280,h);
            if (settings_reset_required_) add(ResetSettings,"Reset preferences",300,36,260,28);
            add(OriginalIrrigationNewGame,"G Agriculture Irrigation (rule 26)",40,y(4),280,h);
            add(FoodWarehousesNewGame,"V Food warehouses (35)",330,y(4),230,h);
            add(PlayableAgricultureNewGame,"P Playable Agriculture (rule 27)",40,y(5),280,h);
            add(PhysicalFoodGrowersNewGame,"E Physical Growers (31)",330,y(5),230,h);
            add(PlayableFishingNewGame,"F Playable Fishing (rule 28)",40,y(6),250,h);
            add(SeasonalAgricultureNewGame,"Z Seasons (32)",300,y(6),260,h);
            add(PlayableHuntingNewGame,"Y Playable Hunting (rule 29)",40,y(7),250,h);
            add(MultiFieldAgricultureNewGame,"C Multi-field Agriculture (30)",300,y(7),260,h);
            add(IrrigatedHarvestNewGame,"J Irrigated harvest (37)",40,y(8),250,h);
            add(QualityAwareFoodDispatchNewGame,"8 Quality-aware Food (38)",300,y(8),260,h);
            add(CompleteAgricultureReconfigurationNewGame,"9 Reconfigure owners (39)",40,y(9),250,h);
            add(SaltSpicesMealsNewGame,"0 Salt & Spices (40)",300,y(9),260,h);
            add(HempReconfigurationNewGame,"6 Hemp reconfiguration (42)",40,y(10),520,h);
            return;
        }
        add(AdvancedModes,"Back to main menu",280,40,280);
        int left_y=88;
        if (sandbox_) { add(Resume,"Enter Continue",40,left_y,210);left_y+=34; }
        add(NewGame,"N New Sandbox",40,left_y,210);left_y+=34;
        add(LoadGame,"L Load Save",40,left_y,210);left_y+=34;
        add(DataFolder,"Data folder",40,left_y,210);left_y+=34;
        buttons_.back().label="Original Data Folder";
        add(Quit,"Quit",40,left_y,210);left_y+=34;
        for (const auto& choice:original_choices) {
            if (choice.action==HempReconfigurationNewGame || choice.action==AdvancedFoodLogisticsNewGame || choice.action==SaltSpicesMealsNewGame || choice.action==CompleteAgricultureReconfigurationNewGame || choice.action==QualityAwareFoodDispatchNewGame || choice.action==IrrigatedHarvestNewGame || choice.action==AgricultureReconfigurationNewGame || choice.action==FoodWarehousesNewGame || choice.action==FoodProcessingNewGame || choice.action==IrrigationProductivityNewGame || choice.action==SeasonalAgricultureNewGame || choice.action==PhysicalFoodGrowersNewGame || choice.action==MultiFieldAgricultureNewGame || choice.action==OriginalIrrigationNewGame || choice.action==PlayableAgricultureNewGame || choice.action==PlayableFishingNewGame || choice.action==PlayableHuntingNewGame) continue; // Also available directly from the regular main menu.
            if (choice.action==OriginalAgricultureNewGame) {
                add(choice.action,choice.label,40,40,230,28);
                continue;
            }
            if (choice.action==OriginalVenueHouseServiceNewGame) {
                add(choice.action,choice.label,40,4,230,28);
                continue;
            }
            if (choice.action==OriginalMusicVenuesNewGame) {
                add(choice.action,choice.label,280,4,280,28);
                continue;
            }
            const bool coordination=choice.action==OriginalInspectorCoordinationNewGame;
            const bool food=choice.action==OriginalDeadlineFoodDispatchNewGame;
            const bool demolition=choice.action==OriginalSafeDemolitionNewGame;
            const int y=coordination ? left_y:demolition ? left_y+34:food ? 326:
                choice.action==OriginalDeadlineFireDispatchNewGame ? 88:
                choice.action==OriginalDeadlineServiceDispatchNewGame ? 326:
                122+34*static_cast<int>(choice.rule-simulation::kOriginalProductionRuleVersion);
            const bool left=coordination || food || demolition;
            add(choice.action,choice.label,left ? 40:280,y,left ? 230:280);
        }
        add(AuthoredLandTradeNewGame,"H Land trade (rule 21)",40,292,230);
        if (sandbox_) {
            // Nine retained-city actions share the bounded left column.
            // Fresh-menu positions and every action/shortcut remain unchanged.
            constexpr std::array order{Resume,NewGame,LoadGame,DataFolder,Quit,
                OriginalInspectorCoordinationNewGame,OriginalSafeDemolitionNewGame,
                AuthoredLandTradeNewGame,OriginalDeadlineFoodDispatchNewGame};
            for (std::size_t i=0;i<order.size();++i) {
                const auto button=std::find_if(buttons_.begin(),buttons_.end(),[&](const auto& value){return value.action==order[i];});
                if (button!=buttons_.end()) {button->rect.y=88.F+30.F*static_cast<float>(i);button->rect.h=28.F;}
            }
        }
        add(ToggleAutosave,settings_.autosave_enabled?"Autosave: ON":"Autosave: OFF",
            280,292,settings_reset_required_?124:280);
        if (settings_reset_required_) add(ResetSettings,"Reset preferences",412,292,148);
    } else if (state_==State::StarterUnavailable) {
        add(StarterEmptyCity,"P Use Empty city",40,246,360);
        add(StarterChooseMap,"Choose another map",40,288,360);
    } else if (state_==State::NewSandbox) {
        if (authored_land_trade_new_game_) {
            add(MapPrev,"Previous map",40,110);add(MapNext,"Next map",230,110);
            add(OriginalDifficulty,std::string("D Model difficulty: ")+
                difficulty_names[static_cast<std::size_t>(original_difficulty_)],40,220,400);
            add(Start,"Start sandbox",40,310);add(Back,"Back",230,310);
            buttons_[buttons_.size()-2].enabled=map_rules_can_start();
            add(RecheckMap,"Check again",430,310,130);
            return;
        }
        if (original_setup()) {
            add(MapPrev,"Previous map",40,110);add(MapNext,"Next map",230,110);
            add(OriginalDifficulty,std::string("D Difficulty: ")+
                difficulty_names[static_cast<std::size_t>(original_difficulty_)],40,204,370);
            add(OriginalStarter,original_paid_starter_ ?
                "P Paid four-house starter":"P Empty city",40,244,500);
            add(Start,"Start sandbox",40,310);add(Back,"Back",230,310);
            buttons_[buttons_.size()-2].enabled=map_rules_can_start();
            add(RecheckMap,"Check again",430,310,130);
            return;
        }
        add(MapPrev,"Previous map",40,120); add(MapNext,"Next map",230,120);
        add(ProfilePrev,"Previous rules",40,205); add(ProfileNext,"Next rules",230,205);
        add(Demo,demo_?"Prepared starter settlement":"Empty city",40,270,260);
        if(settings_.profile==simulation::RulesProfile::CityV16) {
            add(SourceCellRampsChoice,source_cell_ramps_new_game_?"Source-cell ramps ON (rule 20)":"Source-cell ramps (rule 20)",430,285,280,26);
            add(RampsChoice,ramps_new_game_?"Ramps + Bridges ON (rule 6)":"Enable Ramps + Bridges (rule 6)",430,250,280);
            add(BridgesChoice,bridges_new_game_?"Bridges V1 ON (rule 5)":"Enable Bridges V1 (rule 5)",430,205,280);
        }
        add(Start,"Start sandbox",40,315); add(Back,"Back",230,315);
        buttons_[buttons_.size()-2].enabled=map_rules_can_start();
        add(RecheckMap,"Check again",430,315,280);
        add(GreatWallChoice,std::string("G Great Wall: ")+maps::great_wall_presentation_mode_name(great_wall_mode_),40,360,370);
        add(AdvancedVisuals,advanced_visuals_open_?"Hide advanced visuals":"Advanced...",430,360,210);
        if (advanced_visuals_open_) {
            add(VisualsFile,"Choose walker JSON...",40,400); add(VisualsClear,selection_label("Walker",visual_profile_path_),230,400);
            add(BuildingVisualsFile,"Building JSON...",40,440);
            add(BuildingVisualsClear,selection_label("Buildings",building_profile_path_),230,440);
            add(RoadVisualsFile,"Road JSON...",40,480);
            add(RoadVisualsClear,selection_label("Roads",road_profile_path_),230,480);
        }
        const auto begin=map_index_>1?map_index_-1:0;
        map_scroll_=begin;
        for (std::size_t i=begin;i<catalog_.entries.size() && i<begin+3;++i) {
            const auto& entry=catalog_.entries[i];
            std::string name=entry.relative_path.generic_string();
            if (name.size()>32) name=name.substr(0,29)+"...";
            buttons_.push_back({SDL_FRect{430.0f,95.0f+22.0f*static_cast<float>(i-begin),
                280.0f,20.0f},(i==map_index_?"> ":"? ")+name,
                MapSelectBase+static_cast<int>(i-begin),
                true});
        }
    } else if (state_==State::LoadSandbox) {
        const auto count=recovery_view_?recovery_entries_.size():saves_.entries.size();
        add(ToggleSaveView,recovery_view_?"Show manual saves":"Show recovery history",40,95,210);
        add(SavePrev,"Previous",40,135); add(SaveNext,"Next",230,135);
        add(OpenSave,"Open selected",40,270); add(ExternalSave,"Open save file...",230,270);
        add(Back,"Back",40,315);
        if (recovery_view_ && !recovery_entries_.empty())
            add(DeleteRecovery,"Delete history...",230,315,210);
        if (!recovery_view_ && !saves_.entries.empty()) {
            const auto& selected=saves_.entries.at(save_index_);
            if (selected.error.empty() && selected.profile==simulation::city_v11_profile_name &&
                (selected.rule_version==2 || selected.rule_version==3))
                add(UpgradeCopy,selected.rule_version==3 ? "Enable demolition in a copy":
                    "Enable operation controls in a copy",230,315,300);
        }
        add(GreatWallChoice,std::string("G Great Wall: ")+maps::great_wall_presentation_mode_name(great_wall_mode_),40,360,370);
        add(AdvancedVisuals,advanced_visuals_open_?"Hide advanced visuals":"Advanced...",430,360,210);
        if (advanced_visuals_open_) {
            add(VisualsFile,"Choose walker JSON...",40,400); add(VisualsClear,selection_label("Walker",visual_profile_path_),230,400);
            add(BuildingVisualsFile,"Building JSON...",40,440);
            add(BuildingVisualsClear,selection_label("Buildings",building_profile_path_),230,440);
            add(RoadVisualsFile,"Road JSON...",40,480);
            add(RoadVisualsClear,selection_label("Roads",road_profile_path_),230,480);
        }
        const auto begin=save_index_>4?save_index_-4:0;
        save_scroll_=begin;
        for (std::size_t i=begin;i<count && i<begin+11;++i) {
            std::string name=recovery_view_ ?
                recovery_entries_[i].history_id.substr(recovery_entries_[i].history_id.size()>8 ?
                    recovery_entries_[i].history_id.size()-8:0)+" / "+recovery_entries_[i].filename:
                saves_.entries[i].name;
            if (name.size()>32) name=name.substr(0,29)+"...";
            buttons_.push_back({SDL_FRect{430.0f,95.0f+22.0f*static_cast<float>(i-begin),
                280.0f,20.0f},(i==save_index_?"> ":"  ")+name,
                (recovery_view_?RecoverySelectBase:SaveSelectBase)+static_cast<int>(i-begin)});
        }
    } else if (state_==State::ConfirmLeave) {
        const bool quitting=after_confirm_==AfterConfirm::Quit;
        add(ConfirmSave,quitting?"Save and Quit":"Save and Continue",40,160,210);
        add(ConfirmDiscard,quitting?"Quit Without Saving":"Discard Changes",40,205,210);
        add(ConfirmCancel,"Cancel",40,250,210);
    } else if (state_==State::ConfirmUpgrade) {
        add(ConfirmUpgradeCopy,upgrade_target_version_==4 ? "Create v4 copy":"Create v3 copy",40,160,210);
        add(CancelUpgrade,"Cancel",40,205,210);
    } else if (state_==State::ConfirmDeleteRecovery) {
        add(ConfirmDeleteRecovery,"Delete recovery history",40,160,240);
        add(CancelDeleteRecovery,"Cancel",40,205,210);
    }
}
bool MenuSession::render() {
    if (state_==State::Playing && sandbox_) return sandbox_->render();
    int out_w=0,out_h=0;
    if (!SDL_GetCurrentRenderOutputSize(renderer_,&out_w,&out_h)) return false;
    const auto scale=menu_scale();
    const int width=static_cast<int>(static_cast<float>(out_w)/scale);
    const int height=static_cast<int>(static_cast<float>(out_h)/scale);
    if (!SDL_SetRenderDrawColor(renderer_,18,27,40,255) || !SDL_RenderClear(renderer_) ||
        !SDL_SetRenderScale(renderer_,scale,scale)) return false;
    auto label=[&](int x,int y,const std::string& s)->bool {
        return SDL_SetRenderDrawColor(renderer_,230,237,244,255) &&
            SDL_RenderDebugText(renderer_,static_cast<float>(x),static_cast<float>(y),s.c_str());
    };
    const auto heading=state_==State::DataSetup?"OpenEmperor":
        state_==State::MainMenu?(advanced_modes_open_?"Advanced / Legacy":"OpenEmperor"):state_==State::NewSandbox?
            (authored_land_trade_new_game_ ? "New authored land trade":hemp_reconfiguration_setup() ? "New Hemp reconfiguration":advanced_food_logistics_setup() ? "New Advanced Food logistics":salt_spices_meals_setup() ? "New Salt, Spices and grade5":complete_agriculture_reconfiguration_setup() ? "New Complete reconfiguration":quality_aware_food_dispatch_setup() ? "New Quality-aware Food":irrigated_harvest_setup() ? "New Irrigated harvest":agriculture_reconfiguration_setup() ? "New Agriculture reconfiguration":food_warehouses_setup() ? "New Food warehouses":food_processing_setup() ? "New Food processing":irrigation_productivity_setup() ? "New Irrigation Productivity":seasonal_agriculture_setup() ? "New Seasonal Agriculture":physical_food_growers_setup() ? "New Physical Food Growers":multi_field_agriculture_setup() ? "New Multi-field Agriculture":playable_hunting_setup() ? "New Playable Hunting":playable_fishing_setup() ? "New Playable Fishing":playable_agriculture_setup() ? "New Playable Agriculture":original_setup() ? "New Original economy":"New sandbox"):
        state_==State::LoadSandbox?"Load sandbox":state_==State::Loading?"Loading...":
        state_==State::StarterUnavailable?"Paid starter unavailable":
        state_==State::ConfirmUpgrade?(upgrade_target_version_==4 ? "Enable demolition in a copy":"Enable operation controls in a copy"):
        state_==State::ConfirmDeleteRecovery?"Delete recovery history":"Unsaved progress";
    if (!label(40,40,heading)) return false;
    if (((state_==State::NewSandbox && !original_setup() && !authored_land_trade_new_game_) || state_==State::LoadSandbox) &&
        !label(40,70,"Great Wall choice applies on load; preview is not original restore.")) return false;
    if (state_==State::DataSetup) {
        if (!label(40,56,std::string(version::display)+" | Clean-room reimplementation")) return false;
        if (!label(40,72,"Original game data setup")) return false;
        if (!label(40,88,"OpenEmperor requires files from a legally obtained Emperor installation.")) return false;
        if (!label(40,103,"Do not select the GOG installer file itself.")) return false;
    } else if (state_==State::MainMenu) {
        if (!label(40,56,std::string(version::display))) return false;
        if (!label(40,70,advanced_modes_open_ ? "Historical opt-ins":
                "Experimental sandbox using your own Emperor game data")) return false;
        if (advanced_modes_open_ && !label(280,79,"Original data: Ready")) return false;
        if (!advanced_modes_open_ &&
            (!label(40,376,"Recommended, experimental | new paid city or empty start") ||
             !label(40,386,"Original campaigns and Emperor saves unsupported."))) return false;
        if (sandbox_ && !label(40,advanced_modes_open_ ? 79:88,"Retained tick "+std::to_string(sandbox_->world().ticks())+
            (sandbox_->dirty()?" (unsaved)":" (saved)"))) return false;
    } else if (state_==State::NewSandbox && authored_land_trade_new_game_ && map_index_<catalog_.entries.size()) {
        const auto& e=catalog_.entries[map_index_];
        const auto columns=static_cast<std::size_t>(std::max(16,(width-80)/8));
        const auto bounded=[&](std::string text){return text.size()>columns ? text.substr(0,columns-3)+"...":text;};
        if (!label(40,62,"Rule21 / policy3 / save37 | Authored finite Pottery trade") ||
            !label(40,82,bounded("Map: "+e.relative_path.generic_string())) ||
            !label(40,154,map_rules_can_start() ? "Map rules checked; source boundary checked on Start.":
                bounded(map_preflight_.result().reason.empty()?"Checking selected map...":map_preflight_.result().reason)) ||
            !label(40,174,"Empty classic city; buy two Warehouses and connect roads.") ||
            !label(40,192,"G bind city to boundary Warehouse; I import / E export.") ||
            !label(40,258,"Pottery: 4/order; import $24; export $12; finite offers.") ||
            !label(40,280,"License $40; actual caravan arrival; no original trade parity.") ||
            !label(40,350,"Experimental; no automatic migration. Starts paused.")) return false;
    } else if (state_==State::NewSandbox && original_setup() && map_index_<catalog_.entries.size()) {
        const auto& e=catalog_.entries[map_index_];
        const auto columns=static_cast<std::size_t>(std::max(16,(width-80)/8));
        auto map_name="Map "+std::to_string(map_index_+1)+" / "+std::to_string(catalog_.entries.size())+
            ": "+e.relative_path.generic_string();
        if (map_name.size()>columns) map_name=map_name.substr(0,columns-3)+"...";
        auto root_name="Data: "+settings_.data_root.string();
        if (root_name.size()>columns) root_name="Data: ..."+root_name.substr(root_name.size()-(columns-9));
        const auto summary=start_summary_lines();
        if (!summary.empty()) {
            for (std::size_t row=0;row<summary.size();++row) {
                auto text=summary[row];
                if (text.size()>columns) text=text.substr(0,columns-3)+"...";
                if (!label(40,55+17*static_cast<int>(row),text)) return false;
            }
        } else if (!label(40,55,std::string(original_detail(*original_rule_version_))+
                " (rule "+std::to_string(*original_rule_version_)+")") ||
            !label(40,72,map_name) || !label(40,88,root_name)) return false;
        const auto& check=map_preflight_.result();
        const char* status=check.status==maps::MapRulesStatus::Checking ? "Checking selected map...":
            check.status==maps::MapRulesStatus::MapRulesChecked ? "Original map rules checked (policy3).":
            check.status==maps::MapRulesStatus::UnsupportedForRules ? "Map unsupported with Original economy.":
            check.status==maps::MapRulesStatus::InputError ? "Map check failed. Check files and retry.":
            "Select a map to check its rules.";
        if (!label(40,151,status)) return false;
        std::string detail=check.status==maps::MapRulesStatus::MapRulesChecked ?
            "Start checks model, graphics and paid placement. Starts paused; no free goods or residents.":
            check.reason+(check.detail.empty()?"":" Details: "+check.detail);
        for (int y=167;!detail.empty() && y<=183;y+=16) {
            auto length=std::min(columns,detail.size());
            if (length<detail.size()) {
                const auto space=detail.rfind(' ',length);
                if (space!=std::string::npos && space>columns/2) length=space;
            }
            auto line=detail.substr(0,length);detail.erase(0,length);
            while (!detail.empty() && detail.front()==' ') detail.erase(0,1);
            if (!detail.empty() && y==183 && line.size()>3) line=line.substr(0,line.size()-3)+"...";
            if (!label(40,y,line)) return false;
        }
        if (!label(40,286,original_save_status(settings_.autosave_enabled)) ||
            !label(40,350,"Experimental: original campaigns and Emperor saves unsupported.")) return false;
    } else if (state_==State::NewSandbox && map_index_<catalog_.entries.size()) {
        const auto& e=catalog_.entries[map_index_];
        if (!label(40,85,"Map "+std::to_string(map_index_+1)+" / "+std::to_string(catalog_.entries.size())+
            ": "+e.relative_path.generic_string())) return false;
        if (!label(430,40,std::string("Format: ")+(e.map_profile?"readable":"unreadable")) ||
            !label(430,56,"Size: "+(e.declared_size?std::to_string(*e.declared_size):"unknown")) ||
            !label(430,80,"?: rules unchecked")) return false;
        if (!label(40,245,description(settings_.profile))) return false;
        if (!label(40,258,std::string("Technical: ")+simulation::rules_profile_name(settings_.profile)+
            " | rule "+std::to_string(selected_map_request()->rule_version))) return false;
        if (!label(310,278,demo_ ?
            "Connected starter; normal budget, no goods or ticks":"No buildings are placed")) return false;
        if (!label(40,345,compatibility_.compatible() ?
            "Visuals: Compatible preview detected":"Visuals: Diagnostic fallback")) return false;
        if (advanced_visuals_open_ && !label(40,385,"Advanced visual previews (developer overrides)")) return false;
        const auto& check=map_preflight_.result();
        std::string status;
        switch (check.status) {
        case maps::MapRulesStatus::Unchecked: status="Map rules not checked."; break;
        case maps::MapRulesStatus::Checking: status="Checking map rules..."; break;
        case maps::MapRulesStatus::MapRulesChecked:
            status=settings_.profile==simulation::RulesProfile::CityV16 ?
                "Map rules checked for City v16 v"+std::to_string(check.request.rule_version)+".":
                "Map rules checked for selected rules.";
            break;
        case maps::MapRulesStatus::UnsupportedForRules: status="Not yet supported with these rules."; break;
        case maps::MapRulesStatus::InputError: status="Map check failed. Check files and retry."; break;
        }
        if (!label(40,102,status)) return false;
        std::string detail=check.status==maps::MapRulesStatus::MapRulesChecked ?
            "Original map rules checked. Graphics, building permissions, starter and session still checked on Start.":
            check.reason+(check.detail.empty()?"":" Details: "+check.detail);
        // Draw only bounded stored strings; render never starts parser or file work.
        const auto columns=static_cast<std::size_t>(std::max(16,(width-64)/8));
        int line_y=165;
        while (!detail.empty() && line_y<=197) {
            auto length=std::min(columns,detail.size());
            if (length<detail.size()) {
                const auto space=detail.rfind(' ',length);
                if (space!=std::string::npos && space>columns/2) length=space;
            }
            std::string line=detail.substr(0,length);
            detail.erase(0,length);
            while (!detail.empty() && detail.front()==' ') detail.erase(0,1);
            if (!detail.empty() && line_y==197) line+="...";
            if (!label(40,line_y,line)) return false;
            line_y+=16;
        }
    } else if (state_==State::LoadSandbox) {
        if (recovery_view_) {
            if (!label(280,105,"Recovery history: "+std::to_string(recovery_entries_.size())+
                (recoveries_.truncated?" (list limited)":""))) return false;
            if (!recovery_entries_.empty()) {
                const auto& e=recovery_entries_[save_index_];
                const auto kind=e.start_point?"Start point":"Autosave";
                if (!label(40,175,e.error.empty()?e.map:e.error)) return false;
                if (e.error.empty() && !label(40,159,"History "+e.history_id+
                    (e.parent?" | branched from "+e.parent->history_id:""))) return false;
                if (e.error.empty() && !label(40,195,e.profile+" rule "+std::to_string(e.rule_version)+
                    " | tick "+std::to_string(e.tick)+" ("+std::to_string(e.tick/20)+"s) | schema "+
                    std::to_string(e.schema))) return false;
                if (e.error.empty() && !label(40,211,std::string(kind)+" | population "+
                    std::to_string(e.population)+" | funds "+std::to_string(e.treasury)+
                    " | "+e.created_local)) return false;
            }
        } else if (!label(280,105,"Manual saves: "+std::to_string(saves_.entries.size())+
            (saves_.truncated?" (list limited)":""))) return false;
        if (!recovery_view_ && !saves_.entries.empty()) {
            const auto& e=saves_.entries[save_index_];
            if (!label(40,165,e.name+" | "+(e.error.empty()?e.map:e.error))) return false;
            if (e.error.empty() && !label(40,185,e.profile+" | tick "+std::to_string(e.tick)+
                " | schema "+std::to_string(e.schema)+" rule "+std::to_string(e.rule_version))) return false;
            if (e.error.empty() && simulation::original_production_enabled(
                    simulation::RulesProfile::CityV16,e.rule_version) &&
                e.schema==(e.rule_version==simulation::kHempReconfigurationRuleVersion ? 58U:e.rule_version==simulation::kAdvancedFoodLogisticsRuleVersion ? 57U:e.rule_version==simulation::kSaltSpicesMealsRuleVersion ? 56U:e.rule_version==simulation::kCompleteAgricultureReconfigurationRuleVersion ? 55U:e.rule_version==simulation::kQualityAwareFoodDispatchRuleVersion ? 54U:e.rule_version==simulation::kIrrigatedHarvestRuleVersion ? 53U:e.rule_version==simulation::kAgricultureReconfigurationRuleVersion ? 52U:e.rule_version==simulation::kFoodWarehousesRuleVersion ? 51U:e.rule_version==simulation::kFoodProcessingRuleVersion ? 50U:e.rule_version==simulation::kIrrigationProductivityRuleVersion ? 49U:e.rule_version==simulation::kSeasonalAgricultureRuleVersion ? 48U:e.rule_version==simulation::kPhysicalFoodGrowersRuleVersion ? 47U:e.rule_version==simulation::kMultiFieldAgricultureRuleVersion ? 46U:e.rule_version==simulation::kPlayableHuntingRuleVersion ? 45U:e.rule_version==simulation::kPlayableFishingRuleVersion ? 44U:
                    e.rule_version==simulation::kPlayableAgricultureRuleVersion ? 43U:
                    e.rule_version==simulation::kOriginalIrrigationRuleVersion ? 42U:
                    e.rule_version==simulation::kOriginalPlantationsRuleVersion ? 41U:
                    e.rule_version==simulation::kOriginalAgricultureRuleVersion ? 40U:
                    e.rule_version==simulation::kOriginalVenueHouseServiceRuleVersion ? 39U:
                    e.rule_version==simulation::kOriginalMusicVenuesRuleVersion ? 38U:
                    e.rule_version==simulation::kOriginalSafeDemolitionRuleVersion ? 35U:
                    e.rule_version==simulation::kOriginalDeadlineFoodDispatchRuleVersion ? 34U:
                           e.rule_version==simulation::kOriginalDeadlineServiceDispatchRuleVersion ? 33U:
                    e.rule_version==simulation::kOriginalDeadlineFireDispatchRuleVersion ? 32U:
                    e.rule_version==simulation::kOriginalInspectorCoordinationRuleVersion ? 31U:
                    e.rule_version==simulation::kOriginalCardinalWaterRuleVersion ? 30U:
                    e.rule_version==simulation::kOriginalMarketLogisticsRuleVersion ? 29U:
                    e.rule_version==simulation::kOriginalSustainableRuleVersion ? 28U:
                    e.rule_version==simulation::kOriginalFireProtectionRuleVersion ? 27U:26U) &&
                (!label(40,211,"Original economy: saved difficulty is kept") ||
                 !label(40,227,"F5/F9 saves; optional recovery"))) return false;
        }
        if (!label(40,345,compatibility_.compatible() ?
            "Visuals: Compatible preview detected":"Visuals: Diagnostic fallback")) return false;
        if (advanced_visuals_open_ && !label(40,385,"Advanced visual previews (developer overrides)")) return false;
    } else if (state_==State::StarterUnavailable) {
        const auto columns=static_cast<std::size_t>(std::max(16,(width-80)/8));
        auto map_name="Map: "+catalog_.entries.at(map_index_).relative_path.generic_string();
        if (map_name.size()>columns) map_name=map_name.substr(0,columns-3)+"...";
        if (!label(40,80,map_name)) return false;
        std::string detail="Map rules passed. This paid starter needs a separate legal empty 24x13 level area. "
            "There is no such area on this map.";
        int y=112;
        while (!detail.empty()) {
            auto length=std::min(columns,detail.size());
            if (length<detail.size()) {
                const auto space=detail.rfind(' ',length);
                if (space!=std::string::npos && space>0) length=space;
            }
            if (!label(40,y,detail.substr(0,length))) return false;
            detail.erase(0,length);
            while (!detail.empty() && detail.front()==' ') detail.erase(0,1);
            y+=16;
        }
        if (!label(40,192,"Use Empty city on this map, or choose another map.") ||
            !label(40,212,"Empty city still requires a successful map rules check.") ||
            !label(40,340,"No city was replaced. No construction was charged.")) return false;
    } else if (state_==State::Loading) {
        const auto item=pending_save_path_.empty() && map_index_<catalog_.entries.size()
            ? catalog_.entries[map_index_].relative_path.filename().string()
            : pending_save_path_.filename().string();
        if (!label(40,72,"Loading "+(item.empty()?std::string("sandbox"):item)+"...")) return false;
        if (!label(40,88,"Reading map and original graphics. This may take a moment.")) return false;
    } else if (state_==State::ConfirmLeave) {
        if (!label(40,80,"This sandbox has unsaved changes.")) return false;
        if (!label(40,96,"Choose whether to save before leaving the current session.")) return false;
    } else if (state_==State::ConfirmUpgrade) {
        if (!label(40,80,"A new save copy will use City-v11 rule version "+std::to_string(upgrade_target_version_)+".")) return false;
        if (!label(40,96,"Tick, population, goods, routes and treasury are preserved.")) return false;
        if (!label(40,112,upgrade_target_version_==4 ? "Operations and priorities are preserved; the original stays unchanged.":
                   "All operations start Running at Normal priority; the original stays unchanged."))
            return false;
    } else if (state_==State::ConfirmDeleteRecovery) {
        if (!label(40,80,"This removes only the selected managed recovery history.")) return false;
        if (!label(40,96,"Manual saves and other histories are kept.")) return false;
    }
    for (const auto& b:buttons_) {
        if (!SDL_SetRenderDrawColor(renderer_,b.enabled?45:42,b.enabled?84:45,b.enabled?104:50,255) ||
            !SDL_RenderFillRect(renderer_,&b.rect) ||
            !label(static_cast<int>(b.rect.x)+8,static_cast<int>(b.rect.y)+11,b.label)) return false;
    }
    if (state_!=State::StarterUnavailable && !message_.empty() &&
        !label(40,std::max(25,height-34),message_.substr(0,static_cast<std::size_t>(std::max(0,width/8-12))))) return false;
    const std::string footer="OpenEmperor "+std::string(version::display)+" | "+std::string(version::target)+
        " | Clean-room reimplementation | rev "+std::string(version::revision)+
        (version::dirty?" dirty":"")+" | "+std::string(version::build_type);
    if (!label(40,std::max(12,height-18),footer.substr(0,static_cast<std::size_t>(std::max(0,width/8-12))))) return false;
    if (!SDL_SetRenderScale(renderer_,1,1)) return false;
    const bool okay=SDL_GetRenderTarget(renderer_) || SDL_RenderPresent(renderer_);
    if (okay && state_==State::Loading) loading_drawn_=true;
    return okay;
}
}
