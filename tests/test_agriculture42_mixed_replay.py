#!/usr/bin/env python3
"""Guarded supplied-source Rule42 mixed city and independent full canonical replay.

Two new children retain their predeclared1800s budgets. Debt and shortages are
observations; this finite witness does not establish economic sustainability.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import time
import uuid

from test_food_processing_replay import check, read, source
from test_hemp_reconfiguration_paid_replay import audit_epochs
from test_fire_bootstrap_paid_replay import audit_recovery, tree
from test_complete_agriculture_reconfiguration_replay import latest_live_recovery
from test_paid_complete_city import actual_returns


ROOT = Path(__file__).resolve().parents[1]
MAP_SHA = "cd80cd69f881fbc87782d121f9d79f926d6c42b8df56d2419364165448aa965e"
MODEL_SHA = "7e51df8cd49ab39fea7397b7c1a9e7edefdc98a8f09b5e2139987346b4b972e6"
MANDATORY_CP = {"paid-zero", "loaded-salt-courier", "loaded-spices-caravan", "mixed-maturity", "continued-20400"}
DETERMINISTIC = ("plan.json", "criteria-before-ticks.json", "core-before-ticks.json",
                 "commands.json", "samples.json", "events.json")


def keyed(rows, key):
    check(type(rows) is list and len(rows) <= 8192, "Bounded actual rows: " + key)
    result = {r[key]: r for r in rows}
    check(len(result) == len(rows), "Unique actual identities: " + key)
    return result


def accounts(world):
    return keyed(world["processed_food"]["stocks"], "building_id")


def homes(world):
    return keyed(world["original_economy"]["houses"], "building_id")


def goods_consumption(world):
    return keyed(world["original_production"]["house_consumption"], "building_id")


def u64(value):
    return type(value) is int and 0 <= value < 2 ** 64


def proof_tree(root):
    result = tree(root)
    files = [p for p in root.rglob("*") if p.is_file()]
    check(len(files) <= 512 and all(p.stat().st_size <= 64 * 1024 * 1024 for p in files) and
          sum(p.stat().st_size for p in files) <= 512 * 1024 * 1024,
          "Full Creator/Replay evidence must retain its predeclared512-file/512MiB bounds")
    return result


def generation(document, report):
    check(document["format"] == "openemperor-sandbox-save" and document["schema_version"] == 58 and
          document["rules"]["id"] == "sandbox-city-v16" and document["rules"]["version"] == 42 and
          document["rules"]["hemp_reconfiguration"] == "authored-hemp-reconfiguration-v1" and
          document["rules"]["hemp_reconfiguration_revision"] == 1 and
          document["rules"]["advanced_food_logistics"] == "authored-advanced-food-logistics-v1" and
          document["rules"]["salt_spices_meals"] == "authored-salt-spices-grade5-v1" and
          document["profiles"]["map_permissions"]["version"] == 3 and
          document["map"]["relative_path"] == report["map"] == "Cities/Chengdu.map" and
          document["map"]["sha256"] == report["map_sha256"] == MAP_SHA and
          document["world"]["original_economy"]["model_source"]["sha256"] == report["model_sha256"] == MODEL_SHA and
          document["world"]["original_economy"]["model_source"]["difficulty"] == 2,
          "Every full checkpoint requires exact Normal source-bound42/policy3/schema58 lineage")
    audit_epochs(document["world"])


def receipt_trace(rows, slots, report, maturity, meal=False):
    check(type(rows) is list and len(rows) == len(slots) and {r["slot"] for r in rows} == set(slots),
          "Every declared raw/meal kind needs its own actual receipt and later consumption")
    stock, bodies = accounts(maturity), keyed(maturity["buildings"], "id")
    couriers = keyed(maturity["couriers"], "id")
    trips = keyed(maturity["processed_food"]["trips"], "source")
    meal_histories = keyed(maturity["food_processing"]["houses"], "house_id")
    for row in rows:
        slot, house = row["slot"], row["house"]
        check(all(u64(row[k]) for k in ("arrival_tick", "consumption_tick", "received_before", "received_after",
                                        "consumed_before", "consumed_after", "sequence")) and
              row["sequence"] > 0 and 0 < row["arrival_tick"] <= row["consumption_tick"] <= report["maturity_tick"] and
              row["arrival_population"] > 0 and row["consumption_population"] > 0 and
              row["received_after"] > row["received_before"] and row["consumed_after"] > row["consumed_before"] and
              row["received_after"] <= stock[house]["received"][slot] and row["consumed_after"] <= stock[house]["consumed"][slot] and
              house in homes(maturity) and row["courier"] in couriers and row["source"] in bodies and
              couriers[row["courier"]]["owner"] == row["source"],
              "Actual selected-House arrival/consumption trace must bind monotone canonical counters and physical supplier")
        latest = trips.get(row["source"])
        check(latest is not None and latest["transfer"]["courier_id"] == row["courier"] and
              latest["transfer"]["sequence"] >= row["sequence"], "Trace cannot invent a future or unrelated Food channel lifetime")
        if latest["transfer"]["sequence"] == row["sequence"]:
            check(latest["target"] == house and latest["delivered"][slot] > 0, "Retained same transfer must confirm actual accepted arrival")
        if meal:
            grade = row["grade"]
            check(1 <= grade <= 5 and slot == 6 + grade and house in meal_histories, "Actual typed Dinners grade/recipient history")
            history = meal_histories[house]
            first = history["first_grade5"] if grade == 5 else history["first_by_grade"][grade - 1]
            check(first is not None and first["tick"] <= row["arrival_tick"] and first["amount"] > 0,
                  "A positive grade trace needs the immutable actual same-House grade receipt")
            if first["tick"] == row["arrival_tick"]:
                check(first["source"] == row["source"] and first["transfer"] == {"courier_id": row["courier"], "sequence": row["sequence"]},
                      "Exact first grade arrival cannot change supplier or transfer identity")
        else:
            check(house == report["raw_house"] == 1 and slot < 7, "All seven raw Foods must reach and be consumed by the same selected House1")


def luxuries(report, events, maturity):
    witnesses = report["luxury_witnesses"]
    check(type(witnesses) is list and len(witnesses) == 3 and {r["good"] for r in witnesses} == {2, 3, 5},
          "Actual Tea/Silk/Lacquerware House consumption must all be present")
    consumption = goods_consumption(maturity)
    housing = keyed(maturity["original_production"]["housing"]["houses"], "building_id")
    bodies = keyed(maturity["buildings"], "id")
    for witness in witnesses:
        good, house = witness["good"], witness["house"]
        expected_type = {2: 10, 3: 14, 5: 15}[good]
        check(witness["type"] == expected_type and house == (report["tea_house"] if good == 2 else report["elite_house"]) and
              (good != 2 or (house == 3 and bodies[house]["cell"] == [119, 136])) and
              0 < witness["arrival_tick"] <= witness["consumption_tick"] <= report["maturity_tick"] and
              witness["amount"] > 0 and witness["house_cumulative"] >= witness["amount"] and
              consumption[house]["consumed"][good] >= witness["house_cumulative"] and
              housing[house]["consumption_rows"][expected_type - 3]["consumed"][good] > 0 and
              housing[house]["first_transitions"][expected_type - 3] is not None,
              "Luxury requires the concrete naturally reached consuming House row, separate from stock/global totals")
        used = [r for r in events["luxury_consumption"] if r["good"] == good and r["house"] == house and
                r["tick"] == witness["consumption_tick"] and r["type"] == expected_type and
                r["amount"] == witness["amount"] and r["house_cumulative"] == witness["house_cumulative"]]
        check(len(used) == 1, "Concrete luxury witness must bind one actual per-tick House debit")
        event = used[0]
        arrived_same_tick = sum(r["arrived_units"] for r in events["luxury_deliveries"] if r["good"] == good and
                                r["target"] == house and r["tick"] == event["tick"])
        field = {2: "tea", 3: "silk", 5: "lacquerware"}[good]
        check(event["before_tick"]["occupants"] > 0 and event["before_tick"][field] + arrived_same_tick -
              event["after_tick"][field] == event["amount"], "Actual House stock plus same-tick arrivals must equal its exact luxury debit")
        arrivals = [r for r in events["luxury_deliveries"] if r["good"] == good and r["target"] == house and
                    r["tick"] == witness["arrival_tick"] and r["arrived_units"] > 0 and bodies[r["source"]]["kind"] == 9]
        check(arrivals, "Selected luxury must physically arrive from a real paid Market")
        producer = {2: 33, 3: 32, 5: 30}[good]
        chain = False
        for home in arrivals:
            for market in events["luxury_deliveries"]:
                if market["good"] != good or market["target"] != home["source"] or market["tick"] >= home["tick"]:
                    continue
                if bodies[market["source"]]["kind"] != 3 or market["arrived_units"] <= 0:
                    continue
                chain |= any(r["good"] == good and r["target"] == market["source"] and r["tick"] < market["tick"] and
                             r["arrived_units"] > 0 and bodies[r["source"]]["kind"] == producer for r in events["luxury_deliveries"])
        check(chain, "Actual producer to Warehouse to Market to same-House arrival chain required")
    industry = keyed(maturity["original_production"]["industry"]["sources"], "building_id")
    for kind, ingredients in ((32, (2,)), (30, (0, 3))):
        check(any(bodies[r["building_id"]]["kind"] == kind and r["completed"] > 0 and
                  all(r["aux_inputs_used"][n] > 0 for n in ingredients) for r in industry.values()),
              "Silk/Lacquerware needs actual processor completion and all real typed input debits")


def samples_audit(samples, report, worlds):
    check(type(samples) is list and 3 <= len(samples) <= 100 and samples[0]["tick"] == 0 and
          samples[-1]["tick"] == report["final_tick"] and any(r["tick"] == report["maturity_tick"] for r in samples),
          "Observation needs paid-zero, declared maturity, periodic samples and exact final horizon")
    ticks = [r["tick"] for r in samples]
    check(ticks == sorted(set(ticks)) and max(b - a for a, b in zip(ticks, ticks[1:])) <= 816,
          "No missing full816-tick observation window")
    core = {r["id"] for r in report["core_before_ticks"]}
    house_ids = set(homes(worlds["paid-zero"]))
    for sample in samples:
        check(type(sample["funds"]) is int and all(u64(sample[k]) for k in ("tick", "taxes", "upkeep", "construction")) and
              0 <= sample["used"] <= sample["supply"] and 0 <= sample["active_required"] <= sample["required"] == 288 and
              {r["id"] for r in sample["core"]} == core and {r["house"] for r in sample["houses"]} == house_ids,
              "Samples must preserve actual signed finance, workforce, declared core and every paid House")
        for home in sample["houses"]:
            check(all(type(home[k]) is list and len(home[k]) == 12 and all(u64(n) for n in home[k])
                      for k in ("amounts", "received", "consumed")) and
                  len(home["goods_consumed"]) == 6 and all(u64(n) for n in home["goods_consumed"]) and
                  u64(home["missed_demands"]) and type(home["burning"]) is bool and home["population"] >= 0,
                  "Each House must expose all actual held/received/consumed columns, misses, population, goods and fire")
        for row in sample["core"]:
            check(all(type(row[k]) is bool for k in ("operating", "staffed", "burning")), "Sampled core facts must be actual typed booleans")
    for label in ("paid-zero", "mixed-maturity", "continued-20400"):
        world = worlds[label]
        sample = next(r for r in samples if r["tick"] == world["ticks"])
        check(sample["funds"] == world["treasury"] and sample["taxes"] == world["taxes_collected_total"] and
              sample["upkeep"] == world["maintenance_spent_total"] and sample["construction"] == world["construction_spent_total"],
              "Endpoint financial samples must literally match complete canonical World authority")
        stock, economy, used = accounts(world), homes(world), goods_consumption(world)
        for row in sample["houses"]:
            h = row["house"]
            check(row["type"] == economy[h]["house"]["type"] and row["population"] == economy[h]["house"]["occupants"] and
                  all(row[k] == stock[h][k] for k in ("amounts", "received", "consumed", "missed_demands")) and
                  row["goods_consumed"] == used[h]["consumed"], "Every endpoint House sample must bind the actual saved House and sole ledgers")
    check(report["minimum_funds"] <= min(r["funds"] for r in samples), "Per-tick minimum cannot hide sampled debt")


def routing_controls(report, worlds):
    controls = report["route_controls"]
    check(set(controls) == {"full_receiver", "future_policy", "road_cut", "loaded_return"} and
          all(type(v) is dict and v for v in controls.values()), "Every actual route/capacity control needs concrete facts")
    required = {"full-warehouse-receiver", "loaded-source-return", "source-return-settled", "blocked-relay-cargo",
                "relay-market-house-consumed", "direct-warehouse-arrival", "direct-warehouse-consumed",
                "direct-shop-arrival", "direct-shop-consumed"}
    check(required.issubset(worlds), "Every committed route/capacity/path control needs complete canonical checkpoints")
    full = controls["full_receiver"]
    world = worlds["full-warehouse-receiver"]
    receiver = full["receiver"]
    check(full["tick"] == world["ticks"] and full["slot"] == 0 and full["held"] == full["limit"] == 4 and
          full["received"] >= 4 and accounts(world)[receiver]["amounts"][0] == 4 and
          keyed(world["buildings"], "id")[receiver]["kind"] == 3, "Actual Warehouse per-kind4 receiver is physically full")
    future = controls["future_policy"]
    world = worlds["loaded-source-return"]
    actor = keyed(world["couriers"], "id")[future["courier"]]
    trip = keyed(world["processed_food"]["trips"], "source")[future["owner"]]
    check(future["unchanged_trip_path_edge"] and future["tick"] == world["ticks"] and
          trip["transfer"] == {"courier_id": future["courier"], "sequence": future["sequence"]} and
          trip["target"] == future["committed_target"] and trip["loaded"] == future["loaded"] and sum(trip["loaded"]) > 0 and
          actor["owner"] == future["owner"] and actor["target"] == trip["target"] and actor["phase"] == 2 and trip["phase"] == 2 and
          not keyed(world["buildings"], "id")[future["owner"]]["operating_enabled"],
          "Future route change must retain its actual original committed load/target while the paused source physically returns")
    returned = controls["loaded_return"]
    world = worlds["source-return-settled"]
    trip = keyed(world["processed_food"]["trips"], "source")[returned["owner"]]
    check(returned["tick"] == world["ticks"] and returned["loaded"] == returned["returned"] and sum(returned["loaded"]) > 0 and
          returned["delivered"] == [0] * 12 and trip["loaded"] == trip["returned"] == returned["loaded"] and
          trip["delivered"] == [0] * 12 and trip["phase"] == 5 and
          trip["transfer"] == {"courier_id": returned["courier"], "sequence": returned["sequence"]} and
          keyed(world["couriers"], "id")[returned["courier"]]["phase"] == 0,
          "Original real loaded source return must settle the exact cargo once without a fake target arrival")
    cut = controls["road_cut"]
    world = worlds["blocked-relay-cargo"]
    actor = keyed(world["couriers"], "id")[cut["courier"]]
    trip = next(r for r in world["processed_food"]["trips"] if r["transfer"]["courier_id"] == cut["courier"])
    check(cut["tick"] == world["ticks"] and cut["tick"] >= cut["cut_tick"] + 70 and cut["route_pending"] and actor["route_pending"] and
          cut["cargo"] > 0 and cut["cargo"] == sum(trip["loaded"]) - sum(trip["delivered"]) - sum(trip["returned"]) and
          cut["delivered"] == trip["delivered"] and trip["transfer"]["sequence"] == cut["sequence"] and
          len(cut["cell"]) == 2 and 0 <= cut["cell"][0] < world["width"] and 0 <= cut["cell"][1] < world["height"],
          "Actual disconnected future Road must preserve the same loaded physical transfer for70 ordinary ticks")


def continuation(report, events, maturity, final):
    rows = report["house_continuation"]
    houses = keyed(rows["houses"], "house")
    begin_homes, end_homes = homes(maturity), homes(final)
    begin_food, end_food = accounts(maturity), accounts(final)
    begin_goods, end_goods = goods_consumption(maturity), goods_consumption(final)
    check(set(houses) == set(begin_homes) == set(end_homes), "Every actual paid House needs the full post-maturity observation")
    for house, row in houses.items():
        check(row["ticks"] == 20400 and row["initial_type"] == begin_homes[house]["house"]["type"] and
              row["final_type"] == end_homes[house]["house"]["type"] and len(row["type_ticks_2_to_17"]) == 16 and
              all(u64(n) for n in row["type_ticks_2_to_17"]) and sum(row["type_ticks_2_to_17"]) == 20400 and
              0 <= row["minimum_population"] <= min(begin_homes[house]["house"]["occupants"], end_homes[house]["house"]["occupants"]) and
              0 <= row["burning_ticks"] <= 20400 and 0 <= row["current_unmet_evaluations"] <= row["evaluations"] <= 401 and
              0 <= row["next_unmet_evaluations"] <= row["evaluations"],
              "Actual finite House occupancy/type/fire/needs observations cannot be replaced by an end balance")
        check(row["received_delta"] == [b - a for a, b in zip(begin_food[house]["received"], end_food[house]["received"])] and
              row["consumed_delta"] == [b - a for a, b in zip(begin_food[house]["consumed"], end_food[house]["consumed"])] and
              row["goods_consumed_delta"] == [b - a for a, b in zip(begin_goods[house]["consumed"], end_goods[house]["consumed"])] and
              row["missed_demands_delta"] == end_food[house]["missed_demands"] - begin_food[house]["missed_demands"],
              "Per-House post-maturity receipt/use/miss deltas must literally match both full canonical endpoints")
        devolutions = sum(r["house"] == house and report["maturity_tick"] < r["tick"] <= report["final_tick"] and r["to"] < r["from"]
                          for r in events["transitions"])
        check(row["devolutions"] == devolutions, "Every actual post-maturity devolution must remain visible")
    core = keyed(rows["core"], "id")
    check(set(core) == {r["id"] for r in report["core_before_ticks"]} and
          all(all(u64(row[k]) and row[k] <= 20400 for k in ("paused_ticks", "understaffed_ticks", "burning_ticks")) for row in core.values()),
          "Every declared core source needs bounded actual pause/staff/fire observation for the entire horizon")


def audit(directory, replay):
    report, plan = read(directory / "report.json"), read(directory / "plan.json")
    criteria, events = read(directory / "criteria-before-ticks.json"), read(directory / "events.json")
    check(report["format"] == "openemperor-agriculture42-mixed-proof-v1" and report["status"] == "PASS" and
          (report["rule"], report["policy"], report["schema"]) == (42, 3, 58) and report["separate_process_exact"] is replay and
          report["source_bytes_mode_mtime_unchanged"] and not report["snapshot_stock_funds_population_or_timer_injection"] and
          report["native_metal"] == report["human_acceptance"] == "NOT_RUN" and report["economic_stability"] == "NOT_ESTABLISHED",
          "Exact latest mixed proof and honest bounded technical evidence tier")
    check(report["criteria"] == criteria and criteria["format"] == "openemperor-agriculture42-mixed-criteria-v1" and
          (criteria["rule"], criteria["policy"], criteria["schema"]) == (42, 3, 58) and criteria["difficulty"] == "Normal" and
          (criteria["raw7_house"], criteria["maturity_ceiling"], criteria["continuation_ticks"], criteria["maximum_tick"]) == (1, 50000, 20400, 70400) and
          (criteria["body_hypothesis"], criteria["channel_limit"], criteria["installed_jobs_hypothesis"]) == (60, 58, 288),
          "Unchanged predeclared finite maturity, post-maturity and lifetime budgets")
    check(plan["format"] == "openemperor-agriculture42-mixed-plan-v1" and
          (report["retained_bodies"], report["retained_channels"], report["jobs"]) == (60, 58, 288) and
          report["core_before_ticks"] == read(directory / "core-before-ticks.json") and
          {r["id"] for r in report["core_before_ticks"]} == set(plan["core"]), "Actual upfront paid plan and predeclared core")
    check(0 < report["maturity_tick"] <= 50000 and report["continuation_ticks"] == 20400 and
          report["final_tick"] == report["maturity_tick"] + 20400 <= 70400, "Exactly20400 ordinary ticks after genuine declared joint maturity")
    worlds = {}
    check(5 <= len(report["checkpoints"]) <= 32, "Unchanged bounded Recovery event inventory")
    for cp in report["checkpoints"]:
        relative = Path(cp["file"])
        check(relative.parent == Path(".") and relative.name == cp["label"] + ".save.json" and cp["label"] not in worlds,
              "Unique checkpoint names stay inside this fresh proof")
        path = directory / relative
        data, document = path.read_bytes(), read(path)
        check(hashlib.sha256(data).hexdigest() == cp["sha256"] and cp["canonical_roundtrip_exact"] and cp["recovery_exact"] and
              data == path.with_name(path.name.replace(".save.json", ".roundtrip.json")).read_bytes(), "Literal full canonical58 bytes and roundtrip")
        generation(document, report)
        world = document["world"]
        check(world["ticks"] == cp["tick"] and world["command_sequence"] == cp["sequence"], "Actual complete checkpoint clock and command sequence")
        worlds[cp["label"]] = world
    check(MANDATORY_CP.issubset(worlds), "Mandatory loaded Salt/Spices, zero, maturity and final full checkpoints")
    zero, maturity, final = (worlds[k] for k in ("paid-zero", "mixed-maturity", "continued-20400"))
    check(zero["ticks"] == 0 and maturity["ticks"] == report["maturity_tick"] and final["ticks"] == report["final_tick"] and
          all(r["house"]["occupants"] == 0 for r in zero["original_economy"]["houses"]) and len(zero["buildings"]) == 60 and
          len(zero["processed_food"]["farms"]) == 2 and len(zero["processed_food"]["fields"]) == 5,
          "Fresh source-bound city buys actual60 bodies/two Farms/five Fields without time or people")
    check(len(read(directory / "commands.json")) >= report["upfront_paid_commands"] > 0 and
          {r["id"] for r in report["core_at_maturity"]} == set(plan["core"]) and
          all(r["operating"] and r["staffed"] and not r["burning"] and r["assigned"] == r["required"] for r in report["core_at_maturity"]),
          "Joint maturity requires every predeclared actual core source operating, staffed and unburning")
    check(report["all_origins"], "All physically earned crop/material/Fish/Meat origins required")
    origins = actual_returns(maturity)
    check(set(origins) == {"wheat", "millet", "rice", "cabbage", "soy", "hemp", "tea", "lacquer", "mulberry"} and
          all(r["returned"] > 0 for r in origins.values()), "All nine independent physical source returns must be positive in canonical maturity")
    check(any(r["unloaded"] > 0 for r in maturity["fishing"]["quays"]) and any(r["unloaded"] > 0 for r in maturity["hunting"]["tents"]),
          "Actual Boat and Hunter unloads remain distinct Food origins")
    check(events["raw_receipts"] == report["raw_receipts"] and events["meal_witnesses"] == report["meal_witnesses"] and
          events["luxury_witnesses"] == report["luxury_witnesses"] and events["route_controls"] == report["route_controls"], "Actual per-tick events bind report witnesses")
    raw = accounts(maturity)[report["raw_house"]]
    check(raw["received"][:7] == report["raw_received"] and raw["consumed"][:7] == report["raw_consumed"] and
          all(n > 0 for n in report["raw_received"]) and all(n > 0 for n in report["raw_consumed"]), "Selected sameHouse1 actually received and consumed every raw kind")
    receipt_trace(report["raw_receipts"], range(7), report, maturity)
    receipt_trace(report["meal_witnesses"], range(7, 12), report, maturity, True)
    luxuries(report, events, maturity)
    supplements = maturity["salt_spices_meals"]
    check(0 < len(supplements["orders"]) <= 8 and all(0 <= r["productive_ticks"] <= 16 * 80 for r in supplements["mines"]) and
          any(r["completed_tick"] is not None and r["amounts"] == [1, 1] for r in supplements["recipe_commits"]) and
          all(sum(r["recipe_consumed"][k] for r in supplements["stocks"]) > 0 for k in (0, 1)) and
          all(any(r["first_received"][k] is not None for r in supplements["stocks"]) for k in (0, 1)),
          "Finite real prepaid Spices and bounded Salt work must support actual Grade5 recipe debits")
    check(any(r["loaded"] > r["delivered"] + r["returned"] for r in worlds["loaded-salt-courier"]["salt_spices_meals"]["trips"]) and
          any(r["boundary_tick"] is not None and r["completed_tick"] is None for r in worlds["loaded-spices-caravan"]["salt_spices_meals"]["orders"]),
          "Loaded Salt and actual boundary-loaded unreturned Spices require complete58 persistence")
    routing_controls(report, worlds)
    samples_audit(read(directory / "samples.json"), report, worlds)
    continuation(report, events, maturity, final)
    finance = report["finance"]
    imports = 12 * len(final["salt_spices_meals"]["orders"])
    check(finance["original_capital"] == 12000 and finance["initial"] == zero["treasury"] and finance["final"] == final["treasury"] and
          finance["taxes"] == final["taxes_collected_total"] and finance["upkeep"] == final["maintenance_spent_total"] and
          finance["construction"] == final["construction_spent_total"] and finance["imports"] == imports and
          final["treasury"] == 12000 + finance["taxes"] - finance["upkeep"] - finance["construction"] - imports,
          "Signed observed finance must reconcile actual capital, taxes, installed upkeep, paid construction and finite imports")
    audit_recovery(directory, report, worlds)
    latest_live_recovery(directory, report, worlds)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--data", type=Path, required=True)
    args = parser.parse_args()
    files = [args.data / "Model/EmperorBuildingModels.txt", args.data / "Cities/Chengdu.map"]
    if not all(p.is_file() for p in files):
        print("SKIP: supplied Original model/map unavailable")
        return 77
    check(source(files[0])[0] == MODEL_SHA and source(files[1])[0] == MAP_SHA, "Unchanged supplied Normal Chengdu model/map required")
    check(not any(p.is_symlink() for p in (args.executable, *args.executable.parents)), "Executable ancestry must remain ordinary and explicit")
    executable = args.executable.resolve(strict=True)
    data = args.data.resolve(strict=True)
    check(data != executable and data not in executable.parents, "Executable must remain outside read-only Original data")
    protected_source, protected_executable = tree(args.data), source(executable)
    root = ROOT / ".local/agri-mac17" / ("ctest-mixed42-" + uuid.uuid4().hex)
    check(root != data and data not in root.parents and root not in data.parents, "Fresh owned outputs must remain disjoint from Original data")
    root.mkdir(parents=True, exist_ok=False)
    creator, replay = root / "creator", root / "replay"
    protected_creator = None
    for output, extra in ((creator, []), (replay, ["--replay", str(creator)])):
        command = [str(executable), "--data", str(args.data.resolve()), "--output", str(output), "--mixed42-proof", *extra]
        (root / (output.name + ".command.json")).write_text(json.dumps(command, indent=2) + "\n")
        started = time.monotonic()
        try:
            result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=1800)
        except subprocess.TimeoutExpired as error:
            for suffix, value in (("stdout", error.stdout), ("stderr", error.stderr)):
                if isinstance(value, bytes):
                    value = value.decode(errors="replace")
                (root / (output.name + "." + suffix + ".log")).write_text(value or "")
            (root / (output.name + ".process.json")).write_text(json.dumps({"timed_out": True, "timeout_seconds": 1800,
                "duration_seconds": time.monotonic() - started}, indent=2) + "\n")
            raise
        finally:
            check(tree(args.data) == protected_source and source(executable) == protected_executable, "Original/executable bytes, mode or mtime changed")
            if protected_creator is not None:
                check(proof_tree(creator) == protected_creator, "Full Creator tree changed during independent Replay")
        (root / (output.name + ".stdout.log")).write_text(result.stdout)
        (root / (output.name + ".stderr.log")).write_text(result.stderr)
        (root / (output.name + ".process.json")).write_text(json.dumps({"timed_out": False, "timeout_seconds": 1800,
            "exit_code": result.returncode, "duration_seconds": time.monotonic() - started}, indent=2) + "\n")
        check(result.returncode == 0, result.stdout + result.stderr)
        if output == creator:
            protected_creator = proof_tree(creator)
    proof_tree(replay)
    first, second = audit(creator, False), audit(replay, True)
    check({r["label"] for r in first["checkpoints"]} == {r["label"] for r in second["checkpoints"]}, "Exact fresh-process checkpoint inventory")
    for filename in (*DETERMINISTIC, *(r["file"] for r in first["checkpoints"])):
        check((creator / filename).read_bytes() == (replay / filename).read_bytes(), "Independent literal gameplay/canonical replay differs: " + filename)
    a = {k: v for k, v in first.items() if k not in ("recovery", "separate_process_exact")}
    b = {k: v for k, v in second.items() if k not in ("recovery", "separate_process_exact")}
    check(a == b and protected_creator == proof_tree(creator), "Independent full deterministic report or Creator immutability differs")
    (root / "result.json").write_text(json.dumps({"status": "PASS", "rule": 42, "schema": 58,
        "checkpoints_per_process": len(first["checkpoints"]), "maturity_tick": first["maturity_tick"],
        "continuation_ticks": 20400, "final_tick": first["final_tick"], "separate_process_exact": True,
        "native_metal": "NOT_RUN", "human_acceptance": "NOT_RUN", "economic_stability": "NOT_ESTABLISHED"}, indent=2) + "\n")
    print("PASS: actual paid42 mixed Raw7/Meal5/luxury city and20400 ordinary post-maturity ticks, independent canonical/Recovery replay", root)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
