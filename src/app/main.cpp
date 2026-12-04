#include "app/Application.h"
#include "maps/MapRulesCheck.h"
#include "app/AssetBrowser.h"
#include "app/SceneView.h"
#include "app/MapDebugView.h"
#include "app/MapBrowser.h"
#include "app/MapRenderCheck.h"
#include "app/SandboxView.h"
#include "app/MenuSession.h"
#include "app/MenuCheck.h"
#include "app/SandboxCheck.h"
#include "app/ResourceLocator.h"
#include "app/VisualSelection.h"
#include "assets/AssetCatalog.h"
#include "assets/RgbaPngReader.h"
#include "assets/Sg3ImageLoader.h"
#include "scene/Scene.h"
#include "maps/EmperorContainer.h"
#include "maps/EmperorMap.h"
#include "maps/TerrainBindings.h"
#include "maps/StoredGraphicsPlan.h"
#include "maps/MapCatalog.h"
#include "maps/StoredMapSession.h"
#include "maps/LandscapeProvenance.h"
#include "maps/RegeneratedMapRenderPlan.h"
#include "maps/GreatWallMapPresentation.h"
#include "maps/OrdinaryTowerMapPresentation.h"
#include "persistence/SandboxSave.h"
#include "core/Version.h"
#include "core/PerformanceDiagnostics.h"

#include <nlohmann/json.hpp>

#include <SDL3/SDL_main.h>

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace {

void print_usage(const char* executable) {
    std::cerr << "Great Wall presentation (session only): --great-wall-presentation "
                 "auto|historical|preview-ruined|preview-earthen|preview-stone\n";
    std::cerr << "Usage: " << executable << " [--performance-diagnostics] [--data <directory>] [--app-root <test-directory>] [--preview <exported.png>]\n"
              << "       " << executable << " [--data <directory>] --sg3 <file.sg3> --image <index> [--ignore-alpha]\n"
              << "       " << executable << " --sg3 <file.sg3> --image <index>"
              << " --alpha-addressing spec|contiguous|legacy (diagnostic)\n"
              << "       " << executable << " --data <directory> --browse-assets"
              << " [--kind plain|sprite|isometric] [--ignore-alpha]\n"
              << "       " << executable << " --data <directory> --road-atlas <relative.sg3>"
              << " --start <record> --count <1..512>\n"
              << "       " << executable << " --data <directory> --scene <scene.json>\n"
              << "       " << executable << " --data <directory> --map-debug <relative.map>"
              << " [--part <index>] [--layer terrain_raw|objects_raw]"
              << " [--view storage|semantic|projected|textured|stored-graphics]"
              << " [--terrain-bindings <preview.json>]"
              << " [--graphics-profile exe-6373328b-v213-runtime-table|exe-6373328b-v213-slot8-runtime-table]"
              << " [--multi-tile-preview [--footprint-policy isolated|edge-byte|edge-byte-4x4]]\n";
    std::cerr << "       " << executable << " --data <directory> --browse-maps --view stored-graphics"
              << " --graphics-profile <base-or-slot8-runtime-table>"
              << " [--multi-tile-preview [--footprint-policy isolated|edge-byte|edge-byte-4x4]]\n"
              << "       " << executable << " --data <directory> --list-maps --report-json\n"
              << "       " << executable << " --data <directory> --map-debug <relative.map>"
              << " --view stored-graphics --graphics-profile <base-or-slot8-runtime-table>"
              << " [--multi-tile-preview [--footprint-policy isolated|edge-byte|edge-byte-4x4]]"
              << " --render-check --report-json\n";
    std::cerr << "       " << executable << " --data <directory> --sandbox <relative.map>"
              << " [--sandbox-rules sandbox-logistics-v1|sandbox-production-v2|sandbox-household-v3|sandbox-settlement-v4|sandbox-industry-v5|sandbox-city-v6|sandbox-city-v7|sandbox-city-v8|sandbox-city-v9|sandbox-city-v10|sandbox-city-v11|sandbox-city-v12|sandbox-city-v13|sandbox-city-v14|sandbox-city-v15|sandbox-city-v16] [--sandbox-bridges|--sandbox-ramps|--authored-source-cell-ramps|--authored-land-trade|--original-fire-protection|--original-sustainable-economy|--original-market-logistics|--original-cardinal-water|--original-inspector-coordination|--original-deadline-fire-dispatch|--original-deadline-service-dispatch|--original-deadline-food-dispatch|--original-safe-demolition|--original-music-venues|--original-venue-house-service|--original-agriculture|--original-irrigation|--playable-agriculture|--playable-fishing|--playable-hunting|--multi-field-agriculture|--physical-food-growers|--seasonal-agriculture|--irrigation-productivity|--food-processing|--food-warehouses|--agriculture-reconfiguration|--irrigated-harvest|--quality-aware-food-dispatch|--complete-agriculture-reconfiguration|--salt-spices-grade5|--advanced-food-logistics|--hemp-reconfiguration] [--authored-terrain-sides]"
              << " [--sandbox-demo] [--sandbox-visuals <walker-profile.json>]"
              << " [--building-visuals <building-profile.json>]"
              << " [--road-visuals <road-profile.json>]"
              << " [--sandbox-check [--sandbox-resume-check] --report-json]\n";
    std::cerr << "       " << executable << " --data <directory> --sandbox <relative.map>"
              << " [--sandbox-rules sandbox-logistics-v1|sandbox-production-v2|sandbox-household-v3|sandbox-settlement-v4|sandbox-industry-v5|sandbox-city-v6|sandbox-city-v7|sandbox-city-v8|sandbox-city-v9|sandbox-city-v10|sandbox-city-v11|sandbox-city-v12|sandbox-city-v13|sandbox-city-v14|sandbox-city-v15|sandbox-city-v16]"
              << " [--sandbox-demo] [--sandbox-save <save.json>]\n"
              << "       " << executable << " --data <directory> --load-sandbox <save.json>\n";
    std::cerr << "       " << executable << " --data <directory> --sandbox <relative.map>"
              << " --sandbox-rules sandbox-production-v2 --sandbox-routing-check --report-json\n";
    std::cerr << "       " << executable << " --data <directory> --sandbox <relative.map>"
              << " --sandbox-rules sandbox-city-v16 --sandbox-original-economy-check --report-json"
              << " (developer preflight only; Rule 7 cannot start yet)\n";
}

const char* map_rules_status_name(openemperor::maps::MapRulesStatus status) {
    using Status=openemperor::maps::MapRulesStatus;
    switch (status) {
    case Status::Unchecked: return "unchecked";
    case Status::Checking: return "checking";
    case Status::MapRulesChecked: return "map_rules_checked";
    case Status::UnsupportedForRules: return "unsupported_for_rules";
    case Status::InputError: return "input_error";
    }
    return "input_error";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "OpenEmperor " << openemperor::version::display << "\n"
                  << "project " << openemperor::version::project << "\n"
                  << "revision " << openemperor::version::revision
                  << (openemperor::version::dirty ? " dirty\n" : " clean\n")
                  << "build " << openemperor::version::build_type << " "
                  << openemperor::version::target << '\n';
        return 0;
    }
    if (argc>1 && std::string_view(argv[1])=="--menu-check") return run_menu_check(argc,argv);
    namespace fs = std::filesystem;
    bool data_supplied = false;
    bool app_root_supplied = false;
    bool preview_supplied = false;
    bool sg3_supplied = false;
    bool image_supplied = false;
    bool browse_assets = false;
    bool road_atlas_supplied = false;
    bool atlas_start_supplied = false;
    bool atlas_count_supplied = false;
    bool browse_maps = false;
    bool list_maps = false;
    bool render_check = false;
    bool sandbox_supplied = false;
    bool sandbox_visuals_supplied = false;
    bool building_visuals_supplied = false;
    bool road_visuals_supplied = false;
    bool great_wall_supplied = false;
    auto great_wall_mode = openemperor::maps::GreatWallPresentationMode::Automatic;
    bool sandbox_demo = false;
    bool sandbox_check = false;
    bool sandbox_resume_check = false;
    bool sandbox_routing_check = false;
    bool sandbox_original_economy_check = false;
    bool sandbox_rules_supplied = false;
    bool sandbox_bridges = false;
    bool sandbox_ramps = false;
    bool source_cell_ramps = false;
    bool authored_land_trade = false;
    bool original_fire_protection = false;
    bool original_sustainable_economy = false;
    bool original_market_logistics = false;
    bool original_cardinal_water = false;
    bool original_inspector_coordination = false;
    bool original_deadline_fire_dispatch = false;
    bool original_deadline_service_dispatch = false;
    bool original_deadline_food_dispatch = false;
    bool original_safe_demolition = false;
    bool original_music_venues = false;
    bool original_venue_house_service = false;
    bool original_agriculture = false;
    bool original_irrigation = false;
    bool playable_agriculture = false;
    bool playable_fishing = false;
    bool playable_hunting = false;
    bool multi_field_agriculture = false;
    bool physical_food_growers = false;
    bool seasonal_agriculture = false;
    bool irrigation_productivity = false;
    bool food_processing = false;
    bool food_warehouses = false;
    bool agriculture_reconfiguration = false;
    bool irrigated_harvest = false;
    bool quality_aware_food_dispatch = false;
    bool complete_agriculture_reconfiguration = false;
    bool salt_spices_meals = false;
    bool advanced_food_logistics = false;
    bool hemp_reconfiguration = false;
    bool authored_terrain_sides=false;
    bool sandbox_save_supplied = false;
    bool load_sandbox_supplied = false;
    bool performance_diagnostics = false;
    auto sandbox_rules = openemperor::simulation::RulesProfile::LogisticsV1;
    bool report_json = false;
    bool ignore_alpha = false;
    bool scene_supplied = false;
    bool map_debug_supplied = false;
    bool part_supplied = false;
    bool layer_supplied = false;
    bool view_supplied = false;
    bool terrain_bindings_supplied = false;
    bool graphics_profile_supplied = false;
    auto graphics_profile = openemperor::maps::StoredGraphicsProfile::Base;
    bool multi_tile_preview = false;
    bool footprint_policy_supplied = false;
    auto footprint_policy = openemperor::maps::FootprintPolicy::IsolatedPreview;
    std::optional<openemperor::assets::AlphaAddressing> diagnostic_alpha_addressing;
    std::optional<openemperor::assets::Sg3ImageKind> browser_kind;
    fs::path data_directory;
    fs::path road_atlas_path;
    fs::path app_root_path;
    fs::path preview_path;
    fs::path sg3_path;
    fs::path scene_path;
    fs::path map_debug_path;
    fs::path sandbox_path;
    fs::path sandbox_visuals_path;
    fs::path building_visuals_path;
    fs::path road_visuals_path;
    fs::path sandbox_save_path;
    fs::path load_sandbox_path;
    fs::path terrain_bindings_path;
    std::uint32_t image_index = 0;
    std::uint32_t atlas_start = 0;
    std::uint32_t atlas_count = 0;
    std::uint32_t map_part = 0;
    openemperor::maps::RawLayer map_layer = openemperor::maps::RawLayer::Terrain;
    openemperor::maps::MapViewMode map_view_mode = openemperor::maps::MapViewMode::Storage;

    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--browse-assets" && !browse_assets) {
            browse_assets = true;
        } else if (argument == "--performance-diagnostics" && !performance_diagnostics) {
            performance_diagnostics=true;
        } else if (argument == "--browse-maps" && !browse_maps) {
            browse_maps = true;
        } else if (argument == "--list-maps" && !list_maps) {
            list_maps = true;
        } else if (argument == "--render-check" && !render_check) {
            render_check = true;
        } else if (argument == "--authored-land-trade" && !authored_land_trade) {
            authored_land_trade=true;
        } else if (argument == "--authored-source-cell-ramps" && !source_cell_ramps) {
            source_cell_ramps=true;
        } else if (argument == "--sandbox-demo" && !sandbox_demo) {
            sandbox_demo = true;
        } else if (argument == "--sandbox-check" && !sandbox_check) {
            sandbox_check = true;
        } else if (argument == "--sandbox-resume-check" && !sandbox_resume_check) {
            sandbox_resume_check=true;
        } else if (argument == "--sandbox-routing-check" && !sandbox_routing_check) {
            sandbox_routing_check=true;
        } else if (argument == "--sandbox-original-economy-check" && !sandbox_original_economy_check) {
            sandbox_original_economy_check=true;
        } else if (argument == "--original-fire-protection" && !original_fire_protection) {
            original_fire_protection=true;
        } else if (argument == "--original-sustainable-economy" && !original_sustainable_economy) {
            original_sustainable_economy=true;
        } else if (argument == "--original-market-logistics" && !original_market_logistics) {
            original_market_logistics=true;
        } else if (argument == "--original-cardinal-water" && !original_cardinal_water) {
            original_cardinal_water=true;
        } else if (argument == "--original-music-venues" && !original_music_venues) {
            original_music_venues=true;
        } else if (argument == "--agriculture-reconfiguration" && !agriculture_reconfiguration) {
            agriculture_reconfiguration=true;
        } else if (argument == "--irrigated-harvest" && !irrigated_harvest) {
            irrigated_harvest=true;
        } else if (argument == "--hemp-reconfiguration" && !hemp_reconfiguration) {
            hemp_reconfiguration=true;
        } else if (argument == "--advanced-food-logistics" && !advanced_food_logistics) {
            advanced_food_logistics=true;
        } else if (argument == "--salt-spices-grade5" && !salt_spices_meals) {
            salt_spices_meals=true;
        } else if (argument == "--complete-agriculture-reconfiguration" && !complete_agriculture_reconfiguration) {
            complete_agriculture_reconfiguration=true;
        } else if (argument == "--quality-aware-food-dispatch" && !quality_aware_food_dispatch) {
            quality_aware_food_dispatch=true;
        } else if (argument == "--food-warehouses" && !food_warehouses) {
            food_warehouses=true;
        } else if (argument == "--food-processing" && !food_processing) {
            food_processing=true;
        } else if (argument == "--irrigation-productivity" && !irrigation_productivity) {
            irrigation_productivity=true;
        } else if (argument == "--seasonal-agriculture" && !seasonal_agriculture) {
            seasonal_agriculture=true;
        } else if (argument == "--physical-food-growers" && !physical_food_growers) {
            physical_food_growers=true;
        } else if (argument == "--multi-field-agriculture" && !multi_field_agriculture) {
            multi_field_agriculture=true;
        } else if (argument == "--playable-hunting" && !playable_hunting) {
            playable_hunting=true;
        } else if (argument == "--playable-fishing" && !playable_fishing) {
            playable_fishing=true;
        } else if (argument == "--playable-agriculture" && !playable_agriculture) {
            playable_agriculture=true;
        } else if (argument == "--original-irrigation" && !original_irrigation) {
            original_irrigation=true;
        } else if (argument == "--original-agriculture" && !original_agriculture) {
            original_agriculture=true;
        } else if (argument == "--original-venue-house-service" && !original_venue_house_service) {
            original_venue_house_service=true;
        } else if (argument == "--original-safe-demolition" && !original_safe_demolition) {
            original_safe_demolition=true;
        } else if (argument == "--original-deadline-food-dispatch" && !original_deadline_food_dispatch) {
            original_deadline_food_dispatch=true;
        } else if (argument == "--original-deadline-service-dispatch" && !original_deadline_service_dispatch) {
            original_deadline_service_dispatch=true;
        } else if (argument == "--original-deadline-fire-dispatch" && !original_deadline_fire_dispatch) {
            original_deadline_fire_dispatch=true;
        } else if (argument == "--original-inspector-coordination" && !original_inspector_coordination) {
            original_inspector_coordination=true;
        } else if (argument == "--authored-terrain-sides" && !authored_terrain_sides) {
            authored_terrain_sides=true;
        } else if (argument == "--report-json" && !report_json) {
            report_json = true;
        } else if (argument == "--multi-tile-preview" && !multi_tile_preview) {
            multi_tile_preview = true;
        } else if (argument == "--footprint-policy" && !footprint_policy_supplied && index + 1 < argc) {
            const std::string_view value{argv[++index]};
            if (value == "isolated") footprint_policy = openemperor::maps::FootprintPolicy::IsolatedPreview;
            else if (value == "edge-byte") footprint_policy = openemperor::maps::FootprintPolicy::EdgeBytePreview;
            else if (value == "edge-byte-4x4") footprint_policy = openemperor::maps::FootprintPolicy::EdgeByte4x4Preview;
            else { print_usage(argv[0]); return 2; }
            footprint_policy_supplied = true;
        } else if (argument == "--ignore-alpha" && !ignore_alpha) {
            ignore_alpha = true;
        } else if (argument == "--alpha-addressing" && !diagnostic_alpha_addressing && index + 1 < argc) {
            const std::string_view value{argv[++index]};
            if (value == "spec") diagnostic_alpha_addressing = openemperor::assets::AlphaAddressing::Spec;
            else if (value == "contiguous") diagnostic_alpha_addressing = openemperor::assets::AlphaAddressing::Contiguous;
            else if (value == "legacy") diagnostic_alpha_addressing = openemperor::assets::AlphaAddressing::Legacy;
            else { print_usage(argv[0]); return 2; }
        } else if (index + 1 >= argc) {
            print_usage(argv[0]);
            return 2;
        } else if (argument == "--data" && !data_supplied) {
            data_directory = argv[++index];
            data_supplied = true;
        } else if (argument == "--app-root" && !app_root_supplied) {
            app_root_path = argv[++index];
            app_root_supplied = true;
        } else if (argument == "--preview" && !preview_supplied) {
            preview_path = argv[++index];
            preview_supplied = true;
        } else if (argument == "--sg3" && !sg3_supplied) {
            sg3_path = argv[++index];
            sg3_supplied = true;
        } else if (argument == "--scene" && !scene_supplied) {
            scene_path = argv[++index];
            scene_supplied = true;
        } else if (argument == "--map-debug" && !map_debug_supplied) {
            map_debug_path = argv[++index];
            map_debug_supplied = true;
        } else if (argument == "--sandbox" && !sandbox_supplied) {
            sandbox_path = argv[++index];
            sandbox_supplied = true;
        } else if (argument == "--sandbox-visuals" && !sandbox_visuals_supplied) {
            sandbox_visuals_path=argv[++index]; sandbox_visuals_supplied=true;
        } else if (argument == "--building-visuals" && !building_visuals_supplied) {
            building_visuals_path=argv[++index]; building_visuals_supplied=true;
        } else if (argument == "--road-visuals" && !road_visuals_supplied) {
            road_visuals_path=argv[++index]; road_visuals_supplied=true;
        } else if (argument == "--great-wall-presentation" && !great_wall_supplied && index+1<argc) {
            const auto mode=openemperor::maps::parse_great_wall_presentation_mode(argv[++index]);
            if (!mode) { print_usage(argv[0]); return 2; }
            great_wall_mode=*mode; great_wall_supplied=true;
        } else if (argument == "--road-atlas" && !road_atlas_supplied) {
            road_atlas_path=argv[++index]; road_atlas_supplied=true;
        } else if (argument == "--sandbox-save" && !sandbox_save_supplied) {
            sandbox_save_path=argv[++index]; sandbox_save_supplied=true;
        } else if (argument == "--load-sandbox" && !load_sandbox_supplied) {
            load_sandbox_path=argv[++index]; load_sandbox_supplied=true;
        } else if (argument == "--sandbox-ramps" && !sandbox_ramps) {
            sandbox_ramps=true;
        } else if (argument == "--sandbox-bridges" && !sandbox_bridges) {
            sandbox_bridges=true;
        } else if (argument == "--sandbox-rules" && !sandbox_rules_supplied) {
            const std::string_view value{argv[++index]};
            if (value==openemperor::simulation::production_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::ProductionV2;
            else if (value==openemperor::simulation::household_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::HouseholdV3;
            else if (value==openemperor::simulation::settlement_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::SettlementV4;
            else if (value==openemperor::simulation::industry_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::IndustryV5;
            else if (value==openemperor::simulation::city_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV6;
            else if (value==openemperor::simulation::city_v7_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV7;
            else if (value==openemperor::simulation::city_v8_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV8;
            else if (value==openemperor::simulation::city_v9_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV9;
            else if (value==openemperor::simulation::city_v10_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV10;
            else if (value==openemperor::simulation::city_v11_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV11;
            else if (value==openemperor::simulation::city_v12_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV12;
            else if (value==openemperor::simulation::city_v15_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV15;
            else if (value==openemperor::simulation::city_v16_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV16;
            else if (value==openemperor::simulation::city_v14_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV14;
            else if (value==openemperor::simulation::city_v13_profile_name)
                sandbox_rules=openemperor::simulation::RulesProfile::CityV13;
            else if (value!=openemperor::simulation::profile_name) {
                std::cerr << "Unknown sandbox rules profile: " << value << '\n'; return 2;
            }
            sandbox_rules_supplied=true;
        } else if (argument == "--terrain-bindings" && !terrain_bindings_supplied) {
            terrain_bindings_path = argv[++index];
            terrain_bindings_supplied = true;
        } else if (argument == "--graphics-profile" && !graphics_profile_supplied) {
            const std::string_view selected{argv[++index]};
            if (selected==openemperor::maps::stored_graphics_slot8_profile)
                graphics_profile=openemperor::maps::StoredGraphicsProfile::Slot8;
            else if (selected!=openemperor::maps::stored_graphics_profile) {
                std::cerr << "Unsupported stored graphics profile\n";
                return 2;
            }
            graphics_profile_supplied = true;
        } else if (argument == "--part" && !part_supplied) {
            const std::string_view value{argv[++index]};
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), map_part);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) {
                std::cerr << "Map part must be a nonnegative integer\n";
                return 2;
            }
            part_supplied = true;
        } else if (argument == "--layer" && !layer_supplied) {
            const std::string_view value{argv[++index]};
            if (value == "terrain_raw") map_layer = openemperor::maps::RawLayer::Terrain;
            else if (value == "objects_raw") map_layer = openemperor::maps::RawLayer::Objects;
            else { print_usage(argv[0]); return 2; }
            layer_supplied = true;
        } else if (argument == "--view" && !view_supplied) {
            const std::string_view value{argv[++index]};
            if (value == "storage") map_view_mode = openemperor::maps::MapViewMode::Storage;
            else if (value == "semantic") map_view_mode = openemperor::maps::MapViewMode::Semantic;
            else if (value == "projected") map_view_mode = openemperor::maps::MapViewMode::Projected;
            else if (value == "textured") map_view_mode = openemperor::maps::MapViewMode::Textured;
            else if (value == "stored-graphics") map_view_mode = openemperor::maps::MapViewMode::StoredGraphics;
            else { print_usage(argv[0]); return 2; }
            view_supplied = true;
        } else if (argument == "--image" && !image_supplied) {
            const std::string_view text{argv[++index]};
            const auto parsed = std::from_chars(text.data(), text.data() + text.size(), image_index);
            if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) {
                std::cerr << "Image index must be a nonnegative integer\n";
                return 2;
            }
            image_supplied = true;
        } else if ((argument == "--start" && !atlas_start_supplied) ||
                   (argument == "--count" && !atlas_count_supplied)) {
            const bool is_start=argument=="--start";
            const std::string_view text{argv[++index]};
            std::uint32_t parsed_value=0;
            const auto parsed=std::from_chars(text.data(),text.data()+text.size(),parsed_value);
            if (parsed.ec!=std::errc{} || parsed.ptr!=text.data()+text.size()) {
                std::cerr << (is_start ? "Atlas start":"Atlas count")
                          << " must be a nonnegative integer\n";
                return 2;
            }
            if (is_start) { atlas_start=parsed_value;atlas_start_supplied=true; }
            else { atlas_count=parsed_value;atlas_count_supplied=true; }
        } else if (argument == "--kind" && !browser_kind) {
            const std::string_view kind{argv[++index]};
            if (kind == "plain") browser_kind = openemperor::assets::Sg3ImageKind::Plain;
            else if (kind == "sprite") browser_kind = openemperor::assets::Sg3ImageKind::Sprite;
            else if (kind == "isometric") browser_kind = openemperor::assets::Sg3ImageKind::Isometric;
            else { print_usage(argv[0]); return 2; }
        } else {
            print_usage(argv[0]);
            return 2;
        }
    }
    if (performance_diagnostics) openemperor::performance::set_enabled(true);
    if ((sg3_supplied != image_supplied) || (preview_supplied && sg3_supplied) ||
        ((atlas_start_supplied || atlas_count_supplied) && !road_atlas_supplied) ||
        (road_atlas_supplied && (!data_supplied || !atlas_start_supplied || !atlas_count_supplied ||
            atlas_count==0 || atlas_count>512 || road_atlas_path.empty() ||
            browse_assets || preview_supplied || sg3_supplied || scene_supplied || map_debug_supplied ||
            browse_maps || list_maps || render_check || sandbox_supplied || load_sandbox_supplied ||
            report_json || ignore_alpha || diagnostic_alpha_addressing || browser_kind)) ||
        (browse_assets && (!data_supplied || preview_supplied || sg3_supplied)) ||
        (browser_kind && !browse_assets) || (ignore_alpha && !browse_assets && !sg3_supplied) ||
        (diagnostic_alpha_addressing && (!sg3_supplied || ignore_alpha || browse_assets)) ||
        (scene_supplied && (!data_supplied || preview_supplied || sg3_supplied || browse_assets ||
                            ignore_alpha || diagnostic_alpha_addressing || browser_kind || map_debug_supplied)) ||
        (map_debug_supplied && (!data_supplied || preview_supplied || sg3_supplied || browse_assets ||
                                scene_supplied || ignore_alpha || diagnostic_alpha_addressing || browser_kind)) ||
        ((part_supplied || layer_supplied || terrain_bindings_supplied) && !map_debug_supplied) ||
        ((view_supplied || graphics_profile_supplied) && !map_debug_supplied && !browse_maps) ||
        (map_view_mode == openemperor::maps::MapViewMode::Textured && !terrain_bindings_supplied) ||
        (terrain_bindings_supplied && map_view_mode != openemperor::maps::MapViewMode::Textured) ||
        (map_view_mode == openemperor::maps::MapViewMode::StoredGraphics && !graphics_profile_supplied) ||
        (graphics_profile_supplied && map_view_mode != openemperor::maps::MapViewMode::StoredGraphics) ||
        (footprint_policy_supplied && !multi_tile_preview) ||
        (multi_tile_preview && (!graphics_profile_supplied ||
            map_view_mode != openemperor::maps::MapViewMode::StoredGraphics)) ||
        (browse_maps && (!data_supplied || map_debug_supplied || browse_assets || scene_supplied ||
            preview_supplied || sg3_supplied || map_view_mode!=openemperor::maps::MapViewMode::StoredGraphics ||
            !graphics_profile_supplied)) ||
        (list_maps && (!data_supplied || browse_maps || map_debug_supplied || browse_assets ||
            scene_supplied || preview_supplied || sg3_supplied || view_supplied || graphics_profile_supplied)) ||
        (render_check && (!map_debug_supplied || !data_supplied || part_supplied ||
            map_view_mode!=openemperor::maps::MapViewMode::StoredGraphics || !report_json)) ||
        (report_json && !render_check && !list_maps && !sandbox_check && !sandbox_routing_check &&
            !sandbox_original_economy_check) ||
        (sandbox_demo && !sandbox_supplied) || (sandbox_check && (!sandbox_supplied || !report_json)) ||
        (sandbox_visuals_supplied && (!sandbox_supplied || sandbox_routing_check)) ||
        (building_visuals_supplied && ((!sandbox_supplied && !load_sandbox_supplied) ||
                                       sandbox_routing_check)) ||
        (road_visuals_supplied && ((!sandbox_supplied && !load_sandbox_supplied) ||
                                   sandbox_routing_check)) ||
        (sandbox_resume_check && !sandbox_check) ||
        (sandbox_routing_check && (!sandbox_supplied || !report_json || !sandbox_rules_supplied ||
            sandbox_rules!=openemperor::simulation::RulesProfile::ProductionV2 ||
            sandbox_check || sandbox_resume_check || sandbox_demo || sandbox_save_supplied)) ||
        (sandbox_original_economy_check && (!data_supplied || !sandbox_supplied ||
            !sandbox_rules_supplied || !report_json ||
            sandbox_rules!=openemperor::simulation::RulesProfile::CityV16 ||
            sandbox_demo || sandbox_check || sandbox_resume_check || sandbox_routing_check ||
            sandbox_save_supplied || load_sandbox_supplied || sandbox_bridges || sandbox_ramps || source_cell_ramps ||
            sandbox_visuals_supplied || building_visuals_supplied || road_visuals_supplied ||
            great_wall_supplied || authored_terrain_sides || app_root_supplied)) ||
        ((original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration || irrigated_harvest || quality_aware_food_dispatch || complete_agriculture_reconfiguration || salt_spices_meals || advanced_food_logistics || hemp_reconfiguration) &&
            (!data_supplied || !sandbox_supplied || !sandbox_rules_supplied ||
            sandbox_rules!=openemperor::simulation::RulesProfile::CityV16 || sandbox_demo ||
            sandbox_check || sandbox_resume_check || sandbox_routing_check || sandbox_original_economy_check ||
            load_sandbox_supplied || sandbox_bridges || sandbox_ramps || source_cell_ramps || authored_terrain_sides)) ||
        (original_fire_protection && original_sustainable_economy) ||
        (original_market_logistics && (original_fire_protection || original_sustainable_economy)) ||
        (original_cardinal_water && (original_fire_protection || original_sustainable_economy || original_market_logistics)) ||
        (original_inspector_coordination && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water)) ||
        (original_deadline_fire_dispatch && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination)) ||
        (original_deadline_service_dispatch && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch)) ||
        (original_deadline_food_dispatch && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch)) ||
        (original_music_venues && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition)) ||
        (original_venue_house_service && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues)) ||
        (original_agriculture && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service)) ||
        (original_irrigation && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture)) ||
        (hemp_reconfiguration && (advanced_food_logistics || original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration || irrigated_harvest || quality_aware_food_dispatch || complete_agriculture_reconfiguration || salt_spices_meals)) ||
        (advanced_food_logistics && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration || irrigated_harvest || quality_aware_food_dispatch || complete_agriculture_reconfiguration || salt_spices_meals)) ||
        (salt_spices_meals && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration || irrigated_harvest || quality_aware_food_dispatch || complete_agriculture_reconfiguration)) ||
        (complete_agriculture_reconfiguration && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration || irrigated_harvest || quality_aware_food_dispatch)) ||
        (quality_aware_food_dispatch && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration || irrigated_harvest)) ||
        (irrigated_harvest && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration)) ||
        (agriculture_reconfiguration && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses)) ||
        (food_warehouses && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing)) ||
        (food_processing && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity)) ||
        (irrigation_productivity && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture)) ||
        (seasonal_agriculture && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers)) ||
        (physical_food_growers && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture)) ||
        (multi_field_agriculture && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting)) ||
        (playable_hunting && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing)) ||
        (playable_fishing && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture)) ||
        (playable_agriculture && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation)) ||
        (original_safe_demolition && (original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water || original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch || original_deadline_food_dispatch)) ||
        (authored_land_trade && (!data_supplied || !sandbox_supplied || !sandbox_rules_supplied ||
            sandbox_rules!=openemperor::simulation::RulesProfile::CityV16 || sandbox_bridges || sandbox_ramps || source_cell_ramps ||
            original_fire_protection || original_sustainable_economy || original_market_logistics || original_cardinal_water ||
            original_inspector_coordination || original_deadline_fire_dispatch || original_deadline_service_dispatch ||
            original_deadline_food_dispatch || original_safe_demolition || original_music_venues || original_venue_house_service || original_agriculture || original_irrigation || playable_agriculture || playable_fishing || playable_hunting || multi_field_agriculture || physical_food_growers || seasonal_agriculture || irrigation_productivity || food_processing || food_warehouses || agriculture_reconfiguration || irrigated_harvest || quality_aware_food_dispatch || complete_agriculture_reconfiguration || salt_spices_meals || advanced_food_logistics || hemp_reconfiguration || authored_terrain_sides || sandbox_demo ||
            sandbox_check || sandbox_resume_check || sandbox_routing_check || sandbox_original_economy_check || load_sandbox_supplied)) ||
        (source_cell_ramps && (!data_supplied || !sandbox_supplied || !sandbox_rules_supplied ||
            sandbox_rules!=openemperor::simulation::RulesProfile::CityV16 || sandbox_bridges || sandbox_ramps ||
            sandbox_check || sandbox_resume_check || sandbox_routing_check || load_sandbox_supplied)) ||
        (sandbox_rules_supplied && !sandbox_supplied) ||
        ((sandbox_bridges || sandbox_ramps) && (!sandbox_supplied || !sandbox_rules_supplied || sandbox_check ||
            sandbox_routing_check || sandbox_rules!=openemperor::simulation::RulesProfile::CityV16)) ||
        (sandbox_save_supplied && (!sandbox_supplied || sandbox_check)) ||
        (load_sandbox_supplied && (sandbox_supplied || sandbox_demo || sandbox_rules_supplied ||
            sandbox_routing_check ||
            sandbox_check || sandbox_save_supplied || !data_supplied || preview_supplied || sg3_supplied ||
            browse_assets || browse_maps || list_maps || scene_supplied || map_debug_supplied ||
            render_check || part_supplied || layer_supplied || view_supplied ||
            graphics_profile_supplied || multi_tile_preview || footprint_policy_supplied)) ||
        (sandbox_supplied && (!data_supplied || preview_supplied || sg3_supplied || browse_assets ||
            browse_maps || list_maps || scene_supplied || map_debug_supplied || render_check ||
            part_supplied || layer_supplied || view_supplied || terrain_bindings_supplied ||
            graphics_profile_supplied || multi_tile_preview || footprint_policy_supplied ||
            ignore_alpha || diagnostic_alpha_addressing || browser_kind))) {
        print_usage(argv[0]);
        return 2;
    }

    if (sandbox_original_economy_check) {
        // Map prerequisites are independent of model/runtime readiness. This
        // diagnostic exits before resources, SDL, a World or a save are created.
        std::error_code error;
        auto root=fs::canonical(data_directory,error);
        if (error) root=data_directory;
        constexpr auto rule_version=openemperor::simulation::kOriginalEconomyRuleVersion;
        const auto policy_version=openemperor::maps::map_rules_policy_version(
            openemperor::simulation::RulesProfile::CityV16,rule_version);
        const auto result=openemperor::maps::check_map_rules({root,sandbox_path,
            openemperor::simulation::RulesProfile::CityV16,rule_version,policy_version});
        std::cout<<nlohmann::json{{"schema","openemperor-original-economy-gate-v1"},
            {"profile",openemperor::simulation::city_v16_profile_name},
            {"rule_version",rule_version},{"policy_version",policy_version},
            {"map_rules_status",map_rules_status_name(result.status)},
            {"map_reason",result.reason.substr(0,2048)},
            {"map_detail",result.detail.substr(0,2048)},
            {"map_sha256",result.input_sha256},
            {"runtime_ready",false},
            {"reason","Rule 7 original economy runtime is not available yet; session start is refused."}}
            .dump()<<'\n';
        return 1;
    }

    if(authored_terrain_sides&&((!sandbox_supplied&&!load_sandbox_supplied)||sandbox_check||sandbox_routing_check)) {
        print_usage(argv[0]);return 2;
    }
    const bool menu_start=!sandbox_supplied && !load_sandbox_supplied && !preview_supplied &&
        !sg3_supplied && !browse_assets && !road_atlas_supplied && !scene_supplied &&
        !browse_maps && !map_debug_supplied &&
        !list_maps && !render_check;
    if (great_wall_supplied && (sandbox_check || sandbox_routing_check ||
        (!menu_start && !sandbox_supplied && !load_sandbox_supplied &&
        !(map_debug_supplied && map_view_mode==openemperor::maps::MapViewMode::StoredGraphics) &&
        !browse_maps))) {
        print_usage(argv[0]); return 2;
    }
    std::error_code executable_error;
    const auto executable=fs::canonical(argv[0],executable_error);
    const auto resource_root=openemperor::locate_resource_root(
        executable_error ? fs::path{} : executable.parent_path());
    if (app_root_supplied && (!menu_start || app_root_path.empty())) {
        print_usage(argv[0]);
        return 2;
    }
    if (data_supplied) {
        std::error_code error;
        const fs::path absolute_path = fs::absolute(data_directory, error);
        if (error || !fs::is_directory(absolute_path, error) || error) {
            if (menu_start) {
                std::cerr << "Data directory invalid; showing setup: " << data_directory.string() << '\n';
            } else {
            if (render_check)
                return openemperor::run_map_render_check(data_directory,map_debug_path,
                    multi_tile_preview ? footprint_policy : openemperor::maps::FootprintPolicy::Disabled,
                    graphics_profile,great_wall_mode);
            std::cerr << "Data directory does not exist or cannot be accessed: " << data_directory.string() << '\n';
            return 2;
            }
        }
        if (!report_json && !error && fs::is_directory(absolute_path))
            std::cout << "Data directory: " << absolute_path.lexically_normal().string() << '\n';
    }

    if (list_maps) {
        try {
            const auto catalog=openemperor::maps::discover_standalone_maps(data_directory);
            nlohmann::json entries=nlohmann::json::array();
            for (const auto& entry:catalog.entries)
                entries.push_back({{"relative_path",entry.relative_path.generic_string()},
                    {"file_bytes",entry.file_bytes},{"container_valid",entry.container_valid},
                    {"map_profile",entry.map_profile},{"declared_map_size",entry.declared_size},
                    {"error",entry.error},{"render_status","not_checked"}});
            std::cout<<nlohmann::json{{"schema","openemperor-map-catalog-v1"},
                {"entries",entries},{"scan_errors",catalog.scan_errors}}.dump()<<'\n';
            return catalog.scan_errors.empty() ? 0 : 1;
        } catch (const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
    }
    if (render_check)
        return openemperor::run_map_render_check(data_directory,map_debug_path,
            multi_tile_preview ? footprint_policy : openemperor::maps::FootprintPolicy::Disabled,
            graphics_profile,great_wall_mode);
    std::optional<openemperor::VisualSelection> sandbox_visual_selection;
    if (sandbox_supplied || load_sandbox_supplied)
        sandbox_visual_selection=openemperor::detect_and_select_visual_profiles(
            data_directory,resource_root,sandbox_visuals_path,building_visuals_path,
            road_visuals_path);
    if (sandbox_check) return openemperor::run_sandbox_check(data_directory,sandbox_path,
        sandbox_rules,sandbox_resume_check,*sandbox_visual_selection);
    if (sandbox_routing_check)
        return openemperor::run_sandbox_routing_check(data_directory,sandbox_path);

    std::optional<openemperor::assets::RgbaImage> preview;
    std::unique_ptr<openemperor::AssetBrowser> browser;
    std::unique_ptr<openemperor::SceneView> scene_view;
    std::unique_ptr<openemperor::MapDebugView> map_view;
    std::unique_ptr<openemperor::MapBrowser> map_browser;
    std::unique_ptr<openemperor::SandboxView> sandbox_view;
    std::unique_ptr<openemperor::menu::MenuSession> menu_session;
    if (!sandbox_supplied && !load_sandbox_supplied && !preview_supplied && !sg3_supplied &&
        !browse_assets && !road_atlas_supplied && !scene_supplied && !browse_maps && !map_debug_supplied)
        menu_session=std::make_unique<openemperor::menu::MenuSession>(
            data_supplied ? data_directory : fs::path{}, app_root_path,
            std::make_unique<openemperor::menu::NativeDialog>(),resource_root,great_wall_mode);
    if (sandbox_supplied || load_sandbox_supplied) {
        try {
            std::optional<openemperor::persistence::SaveDocument> initial;
            if (load_sandbox_supplied) {
                openemperor::persistence::validate_save_target(load_sandbox_path,data_directory);
                initial=openemperor::persistence::read_save(load_sandbox_path);
                sandbox_path=initial->map_relative;
                sandbox_rules=initial->world.profile;
                sandbox_save_path=load_sandbox_path;
            }
            if (sandbox_save_supplied || load_sandbox_supplied)
                openemperor::persistence::validate_save_target(sandbox_save_path,data_directory);
            const auto active_rule_version=initial ? initial->world.rule_version:
                authored_land_trade ? openemperor::simulation::kAuthoredLandTradeRuleVersion:
                source_cell_ramps ? openemperor::simulation::kAuthoredSourceCellRampRuleVersion:
                hemp_reconfiguration ? openemperor::simulation::kHempReconfigurationRuleVersion:
                advanced_food_logistics ? openemperor::simulation::kAdvancedFoodLogisticsRuleVersion:
                salt_spices_meals ? openemperor::simulation::kSaltSpicesMealsRuleVersion:
                complete_agriculture_reconfiguration ? openemperor::simulation::kCompleteAgricultureReconfigurationRuleVersion:
                quality_aware_food_dispatch ? openemperor::simulation::kQualityAwareFoodDispatchRuleVersion:
                irrigated_harvest ? openemperor::simulation::kIrrigatedHarvestRuleVersion:
                agriculture_reconfiguration ? openemperor::simulation::kAgricultureReconfigurationRuleVersion:
                food_warehouses ? openemperor::simulation::kFoodWarehousesRuleVersion:
                food_processing ? openemperor::simulation::kFoodProcessingRuleVersion:
                irrigation_productivity ? openemperor::simulation::kIrrigationProductivityRuleVersion:
                seasonal_agriculture ? openemperor::simulation::kSeasonalAgricultureRuleVersion:
                physical_food_growers ? openemperor::simulation::kPhysicalFoodGrowersRuleVersion:
                multi_field_agriculture ? openemperor::simulation::kMultiFieldAgricultureRuleVersion:
                playable_hunting ? openemperor::simulation::kPlayableHuntingRuleVersion:
                playable_fishing ? openemperor::simulation::kPlayableFishingRuleVersion:
                playable_agriculture ? openemperor::simulation::kPlayableAgricultureRuleVersion:
                original_irrigation ? openemperor::simulation::kOriginalIrrigationRuleVersion:
                original_agriculture ? openemperor::simulation::kOriginalPlantationsRuleVersion:
                original_venue_house_service ? openemperor::simulation::kOriginalVenueHouseServiceRuleVersion:
                original_music_venues ? openemperor::simulation::kOriginalMusicVenuesRuleVersion:
                original_safe_demolition ? openemperor::simulation::kOriginalSafeDemolitionRuleVersion:
                original_deadline_food_dispatch ? openemperor::simulation::kOriginalDeadlineFoodDispatchRuleVersion:
                original_deadline_service_dispatch ? openemperor::simulation::kOriginalDeadlineServiceDispatchRuleVersion:
                original_deadline_fire_dispatch ? openemperor::simulation::kOriginalDeadlineFireDispatchRuleVersion:
                original_inspector_coordination ? openemperor::simulation::kOriginalInspectorCoordinationRuleVersion:
                original_cardinal_water ? openemperor::simulation::kOriginalCardinalWaterRuleVersion:
                original_market_logistics ? openemperor::simulation::kOriginalMarketLogisticsRuleVersion:
                original_sustainable_economy ? openemperor::simulation::kOriginalSustainableRuleVersion:
                original_fire_protection ? openemperor::simulation::kOriginalFireProtectionRuleVersion:
                sandbox_ramps ? 6U:sandbox_bridges ? 5U:openemperor::simulation::current_rule_version(sandbox_rules);
            auto session=openemperor::maps::load_stored_map_session(data_directory,sandbox_path,
                openemperor::maps::FootprintPolicy::EdgeByte4x4Preview,
                openemperor::maps::StoredGraphicsProfile::Slot8,great_wall_mode,{},
                active_rule_version==openemperor::simulation::kAuthoredLandTradeRuleVersion ||
                    openemperor::simulation::original_cardinal_terrain_enabled(sandbox_rules,active_rule_version));
            if (active_rule_version==openemperor::simulation::kAuthoredLandTradeRuleVersion)
                sandbox_view=openemperor::SandboxView::create_authored_land_trade(std::move(session));
            else if (openemperor::simulation::hemp_reconfiguration_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_hemp_reconfiguration(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::advanced_food_logistics_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_advanced_food_logistics(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::salt_spices_meals_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_salt_spices_meals(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::complete_agriculture_reconfiguration_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_complete_agriculture_reconfiguration(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::quality_aware_food_dispatch_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_quality_aware_food_dispatch(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::irrigated_harvest_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_irrigated_harvest(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::agriculture_reconfiguration_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_agriculture_reconfiguration(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::food_warehouses_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_food_warehouses(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::food_processing_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_food_processing(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::irrigation_productivity_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_irrigation_productivity(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::seasonal_agriculture_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_seasonal_agriculture(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::physical_food_growers_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_physical_food_growers(std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::multi_field_agriculture_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_multi_field_agriculture(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::playable_hunting_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_playable_hunting(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::playable_fishing_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_playable_fishing(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::playable_agriculture_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_playable_agriculture(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_irrigation_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_irrigation(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_plantations_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_plantations(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_agriculture_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_agriculture(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_venue_house_service_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_venue_house_service(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_music_venues_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_music_venues(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_safe_demolition_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_safe_demolition(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_deadline_food_dispatch_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_deadline_food_dispatch(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_deadline_service_dispatch_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_deadline_service_dispatch(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_deadline_fire_dispatch_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_deadline_fire_dispatch(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_inspector_coordination_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_inspector_coordination(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_cardinal_water_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_cardinal_water(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_market_logistics_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_market_logistics(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_sustainable_economy_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_sustainable_economy(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_fire_protection_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_fire_protection(
                    std::move(session),std::nullopt,!initial);
            else if (openemperor::simulation::original_production_enabled(sandbox_rules,active_rule_version))
                sandbox_view=openemperor::SandboxView::create_original_production(std::move(session));
            else sandbox_view=std::make_unique<openemperor::SandboxView>(std::move(session),sandbox_demo,
                sandbox_rules,active_rule_version);
            sandbox_view->set_authored_terrain_sides(authored_terrain_sides);
            sandbox_view->configure_save(data_directory,sandbox_path,sandbox_save_path,std::move(initial));
            const auto& visuals=*sandbox_visual_selection;
            sandbox_view->set_compatibility(visuals.compatibility.compatible() ?
                visuals.compatibility.profile->id:"unknown");
            if (!visuals.walker.empty())
                sandbox_view->set_walker_visuals(visuals.walker,visuals.walker_source);
            if (!visuals.building.empty())
                sandbox_view->set_building_visuals(visuals.building,visuals.building_source);
            if (!visuals.road.empty())
                sandbox_view->set_road_visuals(visuals.road,visuals.road_source);
            sandbox_view->set_fire_visuals(visuals.fire,visuals.fire_source,visuals.fire_fallback_reason);
            sandbox_view->set_fire_inspector_visuals(visuals.fire_inspector,visuals.fire_inspector_source,
                visuals.fire_inspector_fallback_reason);
            sandbox_view->set_market_walker_visuals(visuals.market_walker,visuals.market_walker_source,
                visuals.market_walker_fallback_reason);
            sandbox_view->set_service_walker_visuals(visuals.service_walker,visuals.service_walker_source,
                visuals.service_walker_fallback_reason);
            sandbox_view->set_health_walker_visuals(visuals.health_walker,visuals.health_walker_source,
                visuals.health_walker_fallback_reason);
            sandbox_view->set_walker_animation_visuals(visuals.walker_animation,visuals.walker_animation_source,
                visuals.walker_animation_fallback_reason);
            sandbox_view->set_original_house_visuals(visuals.original_house,visuals.original_house_source,
                visuals.original_house_fallback_reason);
            sandbox_view->set_original_building_visuals(visuals.original_building,visuals.original_building_source,
                visuals.original_building_fallback_reason);
            std::cout << "Sandbox: " << sandbox_path.generic_string()
                      << " | graphics=" << openemperor::maps::stored_graphics_slot8_profile
                      << " | footprint=edge-byte-4x4 | buildable=sandbox_buildable_v1"
                      << " | rules=" << openemperor::simulation::rules_profile_name(sandbox_rules)
                      << " | rule=" << active_rule_version;
            if (const auto policy=openemperor::maps::map_rules_policy_version(sandbox_rules,active_rule_version))
                std::cout << " | map-policy=" << policy;
            std::cout << '\n';
        } catch (const std::exception& error) {
            std::cerr << "Sandbox load failed: " << error.what() << '\n'; return 1;
        }
    } else if (preview_supplied) {
        try {
            preview = openemperor::assets::read_exported_png(preview_path);
        } catch (const std::exception& error_message) {
            std::cerr << "PNG preview failed: " << error_message.what() << '\n';
            return 1;
        }
        std::cout << "Preview image: " << fs::absolute(preview_path).lexically_normal().string()
                  << " (" << preview->width << 'x' << preview->height << ")\n";
    } else if (sg3_supplied) {
        try {
            preview = openemperor::assets::load_sg3_image(
                {sg3_path, image_index, ignore_alpha, diagnostic_alpha_addressing});
        } catch (const std::exception& error_message) {
            std::cerr << "SG3 image load failed: " << error_message.what() << '\n';
            return 1;
        }
        std::error_code error;
        const fs::path absolute_path = fs::absolute(sg3_path, error);
        std::cout << "SG3 image: " << (error ? sg3_path : absolute_path).lexically_normal().string()
                  << " index " << image_index << " (" << preview->width << 'x' << preview->height << ")\n";
    } else if (browse_assets || road_atlas_supplied) {
        try {
            auto catalog = road_atlas_supplied ?
                openemperor::assets::scan_asset_archive(data_directory,road_atlas_path):
                openemperor::assets::scan_asset_catalog(data_directory);
            std::cout << "Asset catalog: " << catalog.archive_count << " SG3 archives, "
                      << catalog.records.size() << " image records, "
                      << catalog.archive_errors.size() << " archive errors\n";
            browser = std::make_unique<openemperor::AssetBrowser>(
                std::move(catalog), ignore_alpha,
                road_atlas_supplied ? std::optional{openemperor::assets::Sg3ImageKind::Isometric}:
                                      browser_kind,
                road_atlas_supplied ? std::optional{openemperor::RoadAtlasRange{
                    road_atlas_path,atlas_start,atlas_count}}:std::nullopt);
        } catch (const std::exception& error_message) {
            std::cerr << "Asset browser scan failed: " << error_message.what() << '\n';
            return 1;
        }
    } else if (scene_supplied) {
        try {
            scene_view = std::make_unique<openemperor::SceneView>(
                openemperor::scene::load_scene(data_directory, scene_path));
        } catch (const std::exception& error_message) {
            std::cerr << "Scene load failed: " << error_message.what() << '\n';
            return 1;
        }
    } else if (browse_maps) {
        try {
            map_browser=std::make_unique<openemperor::MapBrowser>(
                openemperor::maps::discover_standalone_maps(data_directory),
                multi_tile_preview ? footprint_policy : openemperor::maps::FootprintPolicy::Disabled,
                graphics_profile,great_wall_mode);
        } catch (const std::exception& error) {
            std::cerr<<"Map browser scan failed: "<<error.what()<<'\n'; return 1;
        }
    } else if (map_debug_supplied) {
        try {
            if (graphics_profile_supplied && !part_supplied) {
                auto session=openemperor::maps::load_stored_map_session(data_directory,map_debug_path,
                    multi_tile_preview ? footprint_policy : openemperor::maps::FootprintPolicy::Disabled,
                    graphics_profile,great_wall_mode);
                std::cout << "Original map: " << map_debug_path << " part 0 storage "
                          << session.map.stored_width << 'x' << session.map.stored_height
                          << " declared size " << session.map.declared_map_size
                          << " active extent unknown\n";
                map_view=std::make_unique<openemperor::MapDebugView>(std::move(session.map),
                    map_layer,map_view_mode,std::nullopt,std::move(session.plan));
            } else {
            const fs::path map_path = openemperor::maps::resolve_map_path(data_directory, map_debug_path);
            auto container = openemperor::maps::EmperorContainer::open(map_path);
            if (container.multipart() && !part_supplied)
                throw std::runtime_error("multipart container requires --part <index>");
            auto map = openemperor::maps::read_emperor_map(container, map_part);
            std::cout << "Original map: " << map_path << " part " << map_part << " storage "
                      << map.stored_width << 'x' << map.stored_height << " declared size "
                      << map.declared_map_size << " active extent unknown\n";
            std::optional<openemperor::maps::TerrainBindings> bindings;
            if (terrain_bindings_supplied)
                bindings = openemperor::maps::load_terrain_bindings(data_directory, terrain_bindings_path);
            std::optional<openemperor::maps::StoredGraphicsPlan> stored_plan;
            if (graphics_profile_supplied) {
                namespace maps = openemperor::maps;
                namespace assets = openemperor::assets;
                const auto candidates = maps::read_map_graphic_candidates(container,map_part);
                const maps::MapGeometry geometry{map.declared_map_size};
                auto registrations=maps::load_stored_archive_registrations(
                    data_directory,candidates,geometry,graphics_profile);
                stored_plan = maps::make_stored_graphics_plan(map,candidates,geometry,registrations,
                    multi_tile_preview ? footprint_policy : openemperor::maps::FootprintPolicy::Disabled,
                    graphics_profile);
                maps::read_landscape_layers(*stored_plan,container,map_part);
                const auto context=maps::great_wall_context_from_mode(great_wall_mode);
                maps::read_great_wall_presentation(*stored_plan,container,map_part,context);
                if (context.source==maps::GreatWallContextSource::ExplicitPreview &&
                    (!stored_plan->original_great_wall || !stored_plan->original_great_wall->error.empty()))
                    throw std::runtime_error("Great Wall preview preparation failed: "+
                        (stored_plan->original_great_wall ? stored_plan->original_great_wall->error:
                         "standalone landscape/entity input unavailable"));
                maps::read_ordinary_tower_presentation(*stored_plan,container,map_part);
                maps::add_regenerated_wall_registration(*stored_plan,registrations);
                maps::build_regenerated_map_render_plan(*stored_plan,registrations);
                stored_plan->map_relative=map_debug_path;
            }
            map_view = std::make_unique<openemperor::MapDebugView>(
                std::move(map), map_layer, map_view_mode, std::move(bindings),std::move(stored_plan));
            }
        } catch (const std::exception& error_message) {
            std::cerr << "Map debug load failed: " << error_message.what() << '\n';
            return 1;
        }
    }

    openemperor::Application application{std::move(preview), std::move(browser),
                                       std::move(scene_view), std::move(map_view),std::move(map_browser),
                                       std::move(sandbox_view),std::move(menu_session)};
    if (!application.initialize()) {
        return 1;
    }
    const int result = application.run();
    application.shutdown();
    return result;
}
