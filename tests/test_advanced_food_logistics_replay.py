#!/usr/bin/env python3
"""Independent paid Rule41 chains, inventory equations and two-process replay."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import uuid

from test_food_processing_replay import check, read, source
from test_salt_spices_meals_replay import audit_world as audit_inherited_world


def accounts(world):
    return {row["building_id"]: row for row in world["processed_food"]["stocks"]}


def house_ids(world):
    return {row["building_id"] for row in world["original_economy"]["houses"]}


def house_consumed(world, kind):
    houses = house_ids(world)
    return sum(row["consumed"][kind] for row in world["processed_food"]["stocks"] if row["building_id"] in houses)


def actual_trip(world, owner):
    rows = [row for row in world["processed_food"]["trips"] if row["source"] == owner]
    check(len(rows) == 1, "one actual latest transfer per existing counted Food channel")
    return rows[0]


def remaining(trip):
    return sum(a - b - c for a, b, c in zip(trip["loaded"], trip["delivered"], trip["returned"]))


def audit_world(world):
    audit_inherited_world(world)
    state = world["advanced_food_logistics"]
    check(state["revision"] == 1, "exact authored logistics revision")
    stocks = accounts(world)
    warehouses = {row["warehouse_id"]: row for row in state["warehouses"]}
    shops = {row["shop_id"]: row for row in state["shops"]}
    markets = {row["market_id"]: row for row in state["markets"]}
    check(len(warehouses) == len(state["warehouses"]) <= 2 and
          len(shops) == len(state["shops"]) <= 2 and len(markets) == len(state["markets"]) <= 4,
          "canonical unique bounded paid route owners")
    for owner, row in warehouses.items():
        check(row["route"] in range(4) and 0 <= row["configured_tick"] <= world["ticks"] and
              0 <= row["command_sequence"] <= world["command_sequence"], "actual bounded Warehouse route witness")
        target = row["relay_target"]
        check((row["route"] == 3 and target in warehouses and target != owner) or
              (row["route"] != 3 and target == 0), "one explicit legal directed Warehouse relay")
        seen = set()
        while owner in warehouses and warehouses[owner]["route"] == 3:
            check(owner not in seen, "Warehouse route policy must not create automatic ping-pong")
            seen.add(owner)
            owner = warehouses[owner]["relay_target"]
    for row in shops.values():
        check(row["route"] in (0, 1) and 0 <= row["configured_tick"] <= world["ticks"] and
              0 <= row["command_sequence"] <= world["command_sequence"], "actual bounded Shop future-trip policy")
    trips = {row["transfer"]["courier_id"]: row for row in world["processed_food"]["trips"]}
    couriers = {row["id"]: row for row in world["couriers"]}
    buildings = {row["id"]: row for row in world["buildings"]}
    keys = set()
    check(len(state["dispatches"]) <= 4, "existing two-Warehouse/two-Shop channels bound dispatch witnesses")
    for row in state["dispatches"]:
        key = row["transfer"]["courier_id"], row["transfer"]["sequence"]
        check(key not in keys and key[0] in trips and row["transfer"] == trips[key[0]]["transfer"],
              "exact one counted-channel physical dispatch witness")
        keys.add(key)
        trip = trips[key[0]]
        actor = couriers[key[0]]
        check(row["source"] == trip["source"] == actor["owner"] and row["target"] == trip["target"] and
              row["configured_tick"] <= row["dispatch_tick"] <= world["ticks"] and
              row["dispatch_tick"] > buildings[row["source"]]["placed_tick"] and
              row["dispatch_tick"] >= buildings[row["target"]]["placed_tick"] and
              row["command_sequence"] <= world["command_sequence"], "loaded old trip retains its own historical policy witness")
        accepted, returned = row["accepted_tick"], row["returned_tick"]
        check(0 <= accepted <= world["ticks"] and 0 <= returned <= world["ticks"] and
              bool(accepted) == bool(sum(trip["delivered"])) and
              (not accepted or row["dispatch_tick"] < accepted) and
              (not returned or row["dispatch_tick"] <= returned) and
              (not accepted or not returned or accepted < returned), "actual accepted arrival and later physical source-return epochs")
        # Accepted cargo remains Completed while its now-empty actor returns.
        # returned_tick records that physical source arrival; trip.returned[]
        # counts rejected cargo only, so an accepted return keeps it zero.
        if accepted:
            check(trip["phase"] == 3 and not any(trip["returned"]) and
                  sum(trip["delivered"]) == sum(trip["loaded"]), "accepted Food credits the whole real loaded cargo exactly once")
        elif returned:
            check(trip["phase"] == 5 and not any(trip["delivered"]) and
                  trip["returned"] == trip["loaded"], "rejected cargo credits only its actual source return")
        else:
            check(trip["phase"] in (1, 2) and not any(trip["delivered"]) and not any(trip["returned"]),
                  "unsettled physical cargo has no accepted or returned credit")
        if returned:
            check(actor["phase"] == 0 and not actor["path"] and not actor["cargo"] and not actor["reserved"],
                  "settled Food channel is physically idle at its source")
        else:
            check(actor["phase"] == (2 if accepted or trip["phase"] == 2 else 1) and actor["path"] and
                  0 <= actor["path_vertex"] < len(actor["path"]) and 0 <= actor["edge_progress"] < 5 and
                  (not actor["edge_progress"] or actor["path_vertex"] + 1 < len(actor["path"])),
                  "unsettled Food channel retains its actual current/begun outward or return movement")
    for owner, history in markets.items():
        check(len(history["first_meals"]) == 5, "Market has five typed first-meal witnesses, no duplicate stock")
        for grade, first in enumerate(history["first_meals"]):
            check(bool(stocks[owner]["received"][7 + grade]) == bool(first), "Market meal received counter requires real first arrival")
            if first:
                source_shop = next((row for row in world["food_processing"]["shops"] if row["shop_id"] == first["source"]), None)
                check(first["source"] in shops and source_shop is not None and source_shop["market_id"] == owner,
                      "Market meals require their actual permanently bound parent Shop path; no Mill/Warehouse shortcut")
                check(0 < first["tick"] <= world["ticks"] and 1 <= first["amount"] <= 4,
                      "Market meal keeps actual bounded grade and arrival epoch")
    houses = house_ids(world)
    for row in world["processed_food"]["stocks"]:
        if row["building_id"] not in houses:
            check(not any(row["consumed"][7:]), "only the sole House event consumes Dinners")
        if row["building_id"] in warehouses or row["building_id"] in markets or row["building_id"] in shops:
            check(not any(row["consumed"]), "logistics stock owner cannot consume or convert Food")
    return stocks


def checkpoint_world(directory, checkpoint, replay):
    path = directory / checkpoint["file"]
    check(path.read_bytes() == path.with_name(path.name.replace(".save.json", ".roundtrip.json")).read_bytes(),
          "whole canonical57 roundtrip bytes")
    doc = read(path)
    check(doc["schema_version"] == 57 and doc["rules"]["version"] == 41 and
          doc["rules"]["advanced_food_logistics"] == "authored-advanced-food-logistics-v1" and
          doc["rules"]["advanced_food_logistics_revision"] == 1 and
          doc["rules"]["salt_spices_meals"] == "authored-salt-spices-grade5-v1" and
          checkpoint["tick"] == doc["world"]["ticks"] and checkpoint["canonical_roundtrip_exact"] and
          checkpoint["recovery_exact"] and checkpoint["separate_process_exact"] is replay,
          "exact41/57 lineage, World clock and evidence tiers")
    audit_world(doc["world"])
    return doc["world"]


def audit(directory, replay):
    report, plan = read(directory / "report.json"), read(directory / "plan.json")
    check(report["status"] == "PASS" and report["rule"] == 41 and report["policy"] == 3 and report["schema"] == 57 and
          report["contract"] == "authored-advanced-food-logistics-v1" and report["contract_revision"] == 1,
          "exact explicit successor identity")
    check(all(report[key] for key in ("A_warehouse_relay", "B_warehouse_house", "C_shop_market_house",
                                      "D_grade5_market_house", "E_direct_shop_house")) and
          report["continuation_ticks"] == 20400 and report["source_bytes_mode_mtime_unchanged"] and
          not report["snapshot_stock_funds_or_population_injection"] and
          report["native_metal"] == report["human_acceptance"] == "NOT_RUN", "actual paid A–E and bounded acceptance scope")
    check(report["requested_plant_kind_count"] == 11 and report["supported_plant_kind_count"] == 9 and
          report["production_origin_count_including_fishing_hunting"] == 11 and report["all_supported_nine_plant_origins"],
          "nine actual plants plus fishing/hunting, never two invented plant kinds")
    worlds = {row["label"]: checkpoint_world(directory, row, replay) for row in report["checkpoints"]}
    required = {"paid-empty", "warehouse1-input", "loaded-warehouse-relay", "relay-arrival", "relay-market-house-consumed",
                "loaded-warehouse-house", "direct-warehouse-arrival", "direct-warehouse-consumed", "loaded-shop-market",
                "market-grade1-consumed", "market-grade2-consumed", "market-grade3-consumed", "market-grade4-consumed",
                "prepaid-spices", "loaded-spices-caravan", "active-grade5", "loaded-grade5-market-house", "grade5-market-consumed",
                "loaded-direct-shop-house", "direct-shop-arrival", "direct-shop-consumed", "mixed-maturity", "continued-20400"}
    check(set(worlds) == required, "complete physical transfer, processing, consumption and continuation checkpoint inventory")
    w1, w2, market, shop = plan["warehouse1"], plan["gateway"], plan["market"], plan["shop"]
    initial = worlds["paid-empty"]
    check(initial["ticks"] == 0 and all(row["population"] == 0 for row in initial["buildings"]), "no paid city work or residents injected")
    relay = actual_trip(worlds["loaded-warehouse-relay"], w1)
    check(relay["target"] == w2 and remaining(relay) > 0, "A real Warehouse1→Warehouse2 loaded actor")
    h = next(row for row in worlds["relay-arrival"]["food_warehouses"]["warehouses"] if row["warehouse_id"] == w2)
    check(h["first_received"][0]["source"] == w1 and house_consumed(worlds["relay-market-house-consumed"], 0) > 0,
          "A physical relay input and actual raw House consumption")
    direct = actual_trip(worlds["direct-warehouse-arrival"], w1)
    target = direct["target"]
    check(target in house_ids(worlds["direct-warehouse-arrival"]) and sum(direct["delivered"][:7]) > 0,
          "B physical Warehouse→occupied House accepted arrival")
    end = accounts(worlds["direct-warehouse-consumed"])[target]
    check(any(n > 0 and end["consumed"][g] > end["received"][g] - n for g, n in enumerate(direct["delivered"][:7])),
          "B actual use exceeds every other received raw portion of that kind")
    for grade in range(1, 6):
        world = worlds[f"market-grade{grade}-consumed"] if grade < 5 else worlds["grade5-market-consumed"]
        history = next(row for row in world["advanced_food_logistics"]["markets"] if row["market_id"] == market)
        check(history["first_meals"][grade - 1]["source"] == shop and house_consumed(world, 6 + grade) > 0,
              f"C/D grade{grade} actual Shop→Market→House consumption")
    fifth = worlds["grade5-market-consumed"]
    check(fifth["food_processing"]["mills"][0]["grade5"]["first_completions"][1] and
          sum(row["recipe_consumed"][0] for row in fifth["salt_spices_meals"]["stocks"]) > 0,
          "D salted alternative consumed actual Salt and Spices")
    direct_shop = actual_trip(worlds["direct-shop-arrival"], shop)
    target = direct_shop["target"]
    check(target in house_ids(worlds["direct-shop-arrival"]) and direct_shop["delivered"][11] > 0,
          "E retained real Shop→House grade5 arrival")
    end = accounts(worlds["direct-shop-consumed"])[target]
    check(end["consumed"][11] > end["received"][11] - direct_shop["delivered"][11],
          "E actual grade5 use cannot all belong to other arrivals")
    mature, final = worlds["mixed-maturity"], worlds["continued-20400"]
    check(final["ticks"] - mature["ticks"] == 20400 == report["continuation_ticks"], "same paid city full post-maturity duration")
    for world in (mature, final):
        fields = {row["field_id"]: row["crop"] for row in world["processed_food"]["fields"]}
        earned = {fields[row["field_id"]] for row in world["physical_food_growers"]["fields"] if row["returned"] > 0}
        check(earned == set(range(5)), "all five actual plant Food kinds physically returned")
        hemp = [row for row in world["seasonal_agriculture"]["hemp_farms"] if row["farm_id"] == plan["hemp"]]
        check(len(hemp) == 1 and hemp[0]["last_receipt"] is not None, "actual physical Hemp source return")
        plants = {row["plant_id"]: row for row in world["plantations"]["plants"]}
        check(len(plan["material_plants"]) == 3 and all(plants[key]["returned"] > 0 for key in plan["material_plants"]),
              "Tea, Lacquer and Mulberry each earned an actual physical source return")
        check(any(row["unloaded"] > 0 for row in world["fishing"]["quays"]) and
              any(row["unloaded"] > 0 for row in world["hunting"]["tents"]), "actual Fish and Meat work/cargo/unload origins")
    a, b = accounts(mature), accounts(final)
    check(all(house_consumed(final, kind) > 0 for kind in range(12)),
          "all seven actual raw Foods and all five Dinners grades reached the sole House consumption event")
    funds, workforce, shortage = report["funds"], report["workforce"], report["shortage_recovery"]
    check(funds["final"] == final["treasury"] and funds["minimum"] <= funds["minimum_after_maturity"] <=
          min(mature["treasury"], final["treasury"]) and
          funds["minimum"] <= min(world["treasury"] for world in worlds.values()),
          "actual observed whole-run/post-maturity Funds minima and final canonical Funds")
    population = sum(row["house"]["occupants"] for row in final["original_economy"]["houses"])
    check(workforce["final_supply"] == population and
          0 <= workforce["final_used"] <= min(workforce["final_supply"], workforce["final_active_required"]) and
          0 <= workforce["final_active_required"] <= workforce["final_required"] and
          workforce["final_used"] <= workforce["maximum_used"] <= workforce["maximum_supply"] and
          workforce["final_supply"] <= workforce["maximum_supply"], "actual final World workforce, requirements and observed maxima")
    check(shortage["observed"] and shortage["house"] in house_ids(final) and shortage["population_at_shortage"] > 0 and
          shortage["missed_after"] == shortage["missed_before"] + 1 and
          shortage["shortage_tick"] < shortage["arrival_tick"] <= shortage["recovery_tick"] <= final["ticks"] and
          shortage["received_after"] > shortage["received_before"] and shortage["consumed_after"] > shortage["consumed_before"],
          "same actual occupied House missed one real demand before later physical Food arrival and actual consumption")
    recovery_tick = shortage["recovery_tick"]
    check((recovery_tick >= 40 and (recovery_tick - 40) % 816 == 0) or
          (recovery_tick >= 397 and (recovery_tick - 397) % 816 == 0), "recovery is a real inherited sole House Food event")
    home = shortage["house"]
    before_sample = max((world for world in worlds.values() if world["ticks"] <= shortage["shortage_tick"]), key=lambda w: w["ticks"])
    after_sample = min((world for world in worlds.values() if world["ticks"] >= recovery_tick), key=lambda w: w["ticks"])
    old, recovered = accounts(before_sample)[home], accounts(after_sample)[home]
    check(old["missed_demands"] <= shortage["missed_before"] and
          recovered["missed_demands"] >= shortage["missed_after"] and
          sum(old["received"]) <= shortage["received_before"] < shortage["received_after"] <= sum(recovered["received"]) and
          sum(old["consumed"]) <= shortage["consumed_before"] < shortage["consumed_after"] <= sum(recovered["consumed"]),
          "reported shortage/recovery counter epochs are bracketed by actual whole canonical checkpoints")
    actor = next(row for row in final["couriers"] if row["id"] == shortage["arrival_transfer"]["courier_id"])
    check(actor["owner"] == shortage["arrival_source"] and shortage["arrival_transfer"]["sequence"] > 0,
          "recovered Food arrived through an actual retained paid-source courier identity")
    for row in report["house_continuation"]:
        home = row["house"]
        check(row["consumed_delta"] == sum(b[home]["consumed"]) - sum(a[home]["consumed"]) > 0 and
              row["received_delta"] == sum(b[home]["received"]) - sum(a[home]["received"]) > 0,
              "bounded occupied-House fairness uses actual positive arrivals and consumption")
    check(len(report["house_continuation"]) == len(plan["homes"]), "every paid House covered by continuation assessment")
    ledger = read(directory / "checkpoint-recovery/publication-ledger.json")
    check(ledger["contract"] == "qa-event-recovery-publication-ledger-v1" and
          len(ledger["publications"]) == len(worlds), "every actual Recovery publication independently retained")
    for row in ledger["publications"]:
        event = row["event"]
        payload = (directory / (event["label"] + ".save.json")).read_bytes()
        check(row["canonical_payload_sha256"] == hashlib.sha256(payload).hexdigest(), "full Recovery canonical payload hash")
        entries = [entry for entry in row["history_metadata"]["checkpoints"] if entry["sequence"] == event["sequence"]]
        check(len(entries) == 1 and entries[0]["filename"] == event["filename"] and
              entries[0]["schema"] == 57 and entries[0]["rule_version"] == 41 and entries[0]["tick"] == event["tick"],
              "actual published Recovery metadata and complete payload identity")
    return report


def audit_shore(directory, replay):
    report, plan = read(directory / "report.json"), read(directory / "shore-plan.json")
    check(report["format"] == "openemperor-paid-shore-proof-v1" and report["status"] == "PASS" and
          (report["rule"], report["policy"], report["schema"]) == (41, 3, 57) and
          report["source_bytes_mode_mtime_unchanged"] and not report["snapshot_stock_or_population_injection"] and
          report["native_metal"] == report["human_acceptance"] == "NOT_RUN", "exact actual shore identity/scope")
    check(plan["format"] == "openemperor-paid-shore-plan-v1" and 21 <= len(plan["network"]) <= 256,
          "real bounded paid ditch network")
    inventory = read(directory / "orientation-inventory.json")
    check(inventory == report["orientation_inventory"] and len(inventory) == 8 and
          {(r["type"], r["orientation"]) for r in inventory} == {(k, n) for k in ("Pump", "Quay") for n in range(4)},
          "all four actual source orientations are inventoried independently for both tools")
    for row in inventory:
        check(row["tested"] == 228 * 228 and 0 <= row["accepted"] <= row["tested"] and
              bool(row["accepted"]) == (row["first_accepted"] is not None) and row["first_refused"],
              "readonly orientation inventory preserves legal counts and genuine refusals")
    worlds = {r["label"]: checkpoint_world(directory, r, replay) for r in report["checkpoints"]}
    check(len(worlds) == len(report["checkpoints"]), "shore checkpoint labels are unique")
    required = {"paid-empty", "supplied-network", "actual-wet-crop-work", "network-cut-dry", "repaired-before-phase",
                "refilled-network", "pump-paused-dry", "restarted-before-phase", "restarted-wet", "boat-outward",
                "boat-working", "loaded-boat-return", "loaded-dock", "quay-unloaded", "loaded-fish-courier",
                "fish-market-arrival", "fish-house-arrival", "fish-house-consumed", "shore-complete"}
    check(set(worlds) == required, "complete paid water/work/boat/courier/consumption checkpoint inventory")
    initial, final = worlds["paid-empty"], worlds["shore-complete"]
    check(initial["ticks"] == 0 and not any(h["house"]["occupants"] for h in initial["original_economy"]["houses"]) and
          len(initial["irrigation"]["ditches"]) >= 21 and not initial["fishing"]["boats"], "paid seed granted no people/boat/time")
    check(report["model_sha256"] == initial["original_economy"]["model_source"]["sha256"], "exact supplied model identity")
    initial_document = read(directory / "paid-empty.save.json")
    check(initial_document["map"]["relative_path"] == report["map"] and
          initial_document["map"]["sha256"] == report["map_sha256"], "canonical shore source map identity")
    field, pump, quay = plan["field"], plan["pump"], plan["quay"]
    bodies = {r["id"]: r for r in initial["buildings"]}
    check(len({field, pump, quay}) == 3 and all(i in bodies for i in (field, pump, quay)), "distinct actual paid shore identities")
    work = lambda w: next(r for r in w["irrigation_productivity"]["work"] if r["building_id"] == field)
    growing = work(worlds["actual-wet-crop-work"])
    check(growing["wet_work_ticks"] >= 4 and growing["bonus_work"] > 0 and
          work(worlds["pump-paused-dry"])["wet_work_ticks"] == work(worlds["restarted-before-phase"])["wet_work_ticks"],
          "actual wet quarter work and no supply grant during genuine pause")
    check(next(r for r in final["physical_food_growers"]["fields"] if r["field_id"] == field)["returned"] > 0,
          "irrigated crop work earned a real physical source receipt")
    events = {r["event"]: r for r in report["events"]}
    for label in ("supplied-network", "refilled-network", "restarted-wet"):
        check(events[label]["wet_ditches"] >= 21, "actual phase supplied at least21 paid ditches")
    for label in ("network-cut-dry", "pump-paused-dry", "restarted-before-phase"):
        check(events[label]["wet_ditches"] == 0, "cut/pause/restart preserved actual dry boundary")
    check(worlds["refilled-network"]["ticks"] > worlds["repaired-before-phase"]["ticks"] and
          worlds["restarted-wet"]["ticks"] > worlds["restarted-before-phase"]["ticks"], "no repair/restart instant refill")
    boat_id = report["selected_boat"]
    for label, phase in (("boat-outward", 0), ("boat-working", 1), ("loaded-boat-return", 2), ("loaded-dock", 3)):
        boat = next(r for r in worlds[label]["fishing"]["boats"] if r["id"] == boat_id)
        check(boat["quay_id"] == quay and boat["phase"] == phase and (phase < 2 or boat["cargo"] > 0),
              "same actual Boat identity passed physical outward/work/loaded return/dock phases")
    check(next(r for r in worlds["quay-unloaded"]["fishing"]["quays"] if r["quay_id"] == quay)["unloaded"] == report["boat_unloaded"] > 0,
          "first actual dock unload credited exactly the earned Boat cargo")
    market, house = plan["market"], report["house"]
    check(accounts(worlds["fish-market-arrival"])[market]["received"][5] > 0 and house in house_ids(final), "actual Fish reached Market and occupied House")
    arrival = actual_trip(worlds["fish-house-arrival"], market)
    end = accounts(worlds["fish-house-consumed"])[house]
    check(arrival["target"] == house and arrival["delivered"][5] > 0 and
          end["consumed"][5] > end["received"][5] - arrival["delivered"][5], "selected real Fish arrival reached same-House consumption")
    ledger = read(directory / "checkpoint-recovery/publication-ledger.json")
    recovery = report["recovery"]
    check(ledger["contract"] == "qa-event-recovery-publication-ledger-v1" and
          recovery["contract"] == "qa-event-checkpoint-recovery-v1" and recovery["history_count"] == 1 and
          len(ledger["publications"]) == len(worlds) <= recovery["checkpoint_limit"] == 32 and
          [r["event"] for r in ledger["publications"]] == recovery["verified_events"] and
          {r["event"]["label"] for r in ledger["publications"]} == set(worlds),
          "every actual shore Recovery publication retained with its exact event identity")
    history_id = None
    for sequence, row in enumerate(ledger["publications"], 1):
        event, metadata = row["event"], row["history_metadata"]
        label = event["label"]
        check(row["canonical_payload_sha256"] == hashlib.sha256((directory / (label + ".save.json")).read_bytes()).hexdigest(),
              "independent full shore Recovery payload digest")
        if history_id is None:
            history_id = metadata["history_id"]
        entries = [r for r in metadata["checkpoints"] if r["sequence"] == event["sequence"]]
        check(metadata["history_id"] == history_id and metadata["next_sequence"] == event["sequence"] + 1 and
              event["sequence"] == sequence and event["schema"] == 57 and event["tick"] == worlds[label]["ticks"] and
              event["canonical_payload_exact"] and event["fresh_restore_exact"] and len(entries) == 1 and
              entries[0]["filename"] == event["filename"] and entries[0]["schema"] == 57 and
              entries[0]["rule_version"] == 41 and entries[0]["tick"] == event["tick"],
              "actual shore Recovery filename/history/sequence/schema/tick binds the complete published payload")
    check(report["final_tick"] == final["ticks"], "actual bounded shore endpoint")
    return report


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--shore-proof", action="store_true")
    args = parser.parse_args()
    files = [args.data / "Model/EmperorBuildingModels.txt", args.data / "Cities/Chengdu.map"]
    if not all(path.is_file() for path in files):
        print("SKIP: supplied Original model/map unavailable")
        return 77
    repo = Path(__file__).resolve().parents[1]
    root = repo / ".local/agri-mac17" / (("ctest-shore-" if args.shore_proof else "ctest-paid-city-") + uuid.uuid4().hex)
    executable = args.executable.resolve(strict=True)
    guarded = [*files, executable]
    before = {path: source(path) for path in guarded}
    creator, replay = root / "creator", root / "replay"
    creator_guard = None
    for output, extra in ((creator, []), (replay, ["--replay", str(creator)])):
        try:
            result = subprocess.run([str(executable), "--data", str(args.data.resolve()), "--output", str(output),
                                     *( ["--shore-proof"] if args.shore_proof else []), *extra],
                                    cwd=repo, capture_output=True, text=True, timeout=600 if args.shore_proof else 840)
        finally:
            check(before == {path: source(path) for path in guarded}, "Original/source/executable bytes/mode/mtime changed")
            if creator_guard is not None:
                check(creator_guard == {p: source(p) for p in creator.rglob("*") if p.is_file()} and
                      not any(p.is_symlink() for p in creator.rglob("*")), "Creator shore evidence changed during Replay")
        check(result.returncode == 0, result.stdout + result.stderr)
        if args.shore_proof and output == creator:
            check(not any(p.is_symlink() for p in creator.rglob("*")), "Creator shore evidence contains a symlink")
            creator_guard = {p: source(p) for p in creator.rglob("*") if p.is_file()}
    if args.shore_proof:
        first, second = audit_shore(creator, False), audit_shore(replay, True)
        check(first["map_sha256"] == before[files[1]][0] and first["model_sha256"] == before[files[0]][0],
              "shore proof identifies the independently guarded actual Original source bytes")
        for name in ("shore-plan.json", "orientation-inventory.json", "commands.json", *(r["file"] for r in first["checkpoints"])):
            check((creator / name).read_bytes() == (replay / name).read_bytes(), "independent shore process bytes differ: " + name)
        check(all(first[k] == second[k] for k in ("orientation_inventory", "events", "pump", "quay", "field", "selected_boat",
                  "boat_unloaded", "house", "final_tick", "map_sha256", "model_sha256")) and
              before == {path: source(path) for path in guarded}, "actual shore observations/source replay differ")
        (root / "result.json").write_text(json.dumps({"status": "PASS", "format": "openemperor-paid-shore-proof-v1",
            "creator": str(creator), "replay": str(replay), "checkpoints_per_process": len(first["checkpoints"]),
            "separate_process_exact": True, "source_unchanged": True, "native_metal": "NOT_RUN", "human_acceptance": "NOT_RUN"}, indent=2) + "\n")
        print("PASS: actual paid41 shore chain and independent canonical/Recovery replay", root)
        return 0
    first, second = audit(creator, False), audit(replay, True)
    for name in ("plan.json", "commands.json", *(row["file"] for row in first["checkpoints"])):
        check((creator / name).read_bytes() == (replay / name).read_bytes(), "independent whole-document replay differs: " + name)
    check(first["final_tick"] == second["final_tick"] and
          all(first[key] == second[key] for key in ("funds", "workforce", "shortage_recovery", "house_continuation")) and
          before == {path: source(path) for path in guarded}, "final actual replay, pure observed counters and source guard")
    (root / "result.json").write_text(json.dumps({"status": "PASS", "rule": 41, "schema": 57, "A_to_E": True,
        "supported_plant_kinds": 9, "origins_including_fishing_hunting": 11, "continuation_ticks": 20400,
        "all_twelve_food_kinds_actually_house_consumed": True, "actual_shortage_and_recovery": True,
        "funds": first["funds"], "economic_stability": "NOT_ESTABLISHED",
        "canonical_checkpoints_per_process": len(first["checkpoints"]), "separate_process_exact": True,
        "source_unchanged": True, "native_metal": "NOT_RUN", "human_acceptance": "NOT_RUN"}, indent=2) + "\n")
    print("PASS: actual paid Rule41 A–E chains,23 canonical/Recovery checkpoints and two exact20400-tick continuations", root)
    print("Observed signed Funds:", first["funds"], "; economic stability NOT_ESTABLISHED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
