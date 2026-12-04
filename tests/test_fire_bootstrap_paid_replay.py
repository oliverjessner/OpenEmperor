#!/usr/bin/env python3
"""Actual Normal Chengdu paid/empty bootstrap, guarded independent replay."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import uuid

from test_food_processing_replay import check, read, source
from test_hemp_reconfiguration_paid_replay import audit_epochs


MAP_SHA = "cd80cd69f881fbc87782d121f9d79f926d6c42b8df56d2419364165448aa965e"
VARIANTS = ("paid", "empty", "no-watch")


def fire_arrivals(world):
    # Exact current schema58 inherits the compact schema27 journal arrays.
    # This normalizes only that representation for the assertions below.
    rows = world["original_production"]["fire_protection"]["arrivals"]
    check(type(rows) is list and len(rows) <= 8192, "Bounded canonical Inspector arrival array")
    result = []
    cells = 0
    for row in rows:
        check(type(row) is list and len(row) == 3 and type(row[0]) is int and
              0 <= row[0] <= 2 ** 64 - 2 and type(row[1]) is bool,
              "Inspector arrival is exactly [tick, extinguished, trip]")
        trip = row[2]
        check(type(trip) is list and len(trip) == 9 and
              all(type(trip[i]) is int for i in range(7)) and type(trip[7]) is bool and type(trip[8]) is list,
              "Inspector trip requires exactly nine canonically typed provenance fields")
        check(all(0 <= trip[i] < 2 ** 32 for i in range(3)) and 0 <= trip[3] <= 2 ** 64 - 2 and
              0 <= trip[4] < 2 ** 64 and 0 <= trip[5] <= 2 and 0 <= trip[6] <= 32767 * 20 and
              all(type(cell) is int and 0 <= cell < world["width"] * world["height"] for cell in trip[8]),
              "Canonical Inspector identifiers, dispatch, staffing and travelled cells remain bounded")
        cells += len(trip[8])
        check(cells <= 65536, "Canonical Inspector arrival paths exceed the unchanged journal cell bound")
        result.append({"tick": row[0], "extinguished": row[1], "trip": {
            "courier_id": trip[0], "owner": trip[1], "target": trip[2], "dispatched_tick": trip[3],
            "road_revision": trip[4], "assigned_workers": trip[5], "population": trip[6],
            "operating": trip[7], "travelled": trip[8]}})
    return result


def tree(root, bounded=False):
    paths = sorted(root.rglob("*"))
    check(not any(p.is_symlink() for p in (root, *root.parents, *paths)), "Protected tree must not traverse symlinks")
    files = [p for p in paths if p.is_file()]
    check(all(p.is_file() or p.is_dir() for p in paths), "Protected tree contains a special file")
    if bounded:
        check(len(files) <= 256 and sum(p.stat().st_size for p in files) <= 256 * 1024 * 1024,
              "Bootstrap Creator evidence exceeds its finite allowance")
    return {str(p.relative_to(root)): source(p) for p in files}


def audit_recovery(directory, variant, worlds):
    ledger = read(directory / "checkpoint-recovery/publication-ledger.json")
    report = variant["recovery"]
    check(ledger["contract"] == "qa-event-recovery-publication-ledger-v1" and report["history_count"] == 1 and
          [r["event"] for r in ledger["publications"]] == report["verified_events"] and
          [r["event"]["label"] for r in ledger["publications"]] == [r["label"] for r in variant["checkpoints"]],
          "Every Bootstrap checkpoint must retain its actual Recovery publication")
    history_id = None
    for sequence, row in enumerate(ledger["publications"], 1):
        event, metadata = row["event"], row["history_metadata"]
        if history_id is None:
            history_id = metadata["history_id"]
        entries = [r for r in metadata["checkpoints"] if r["sequence"] == sequence]
        check(metadata["history_id"] == history_id and metadata["next_sequence"] == sequence + 1 and
              event["sequence"] == sequence and event["schema"] == 58 and
              event["tick"] == worlds[event["label"]]["ticks"] and event["canonical_payload_exact"] and
              event["fresh_restore_exact"] and len(entries) == 1 and entries[0]["filename"] == event["filename"] and
              entries[0]["schema"] == 58 and entries[0]["rule_version"] == 42 and entries[0]["tick"] == event["tick"] and
              row["canonical_payload_sha256"] == hashlib.sha256((directory / (event["label"] + ".save.json")).read_bytes()).hexdigest(),
              "Opaque Recovery metadata must bind the full real canonical58 publication")


def audit(root, replay, model_sha):
    report = read(root / "report.json")
    check(report["format"] == "openemperor-paid-fire-bootstrap-proof-v1" and report["status"] == "PASS" and
          (report["rule"], report["policy"], report["schema"]) == (42, 3, 58) and
          report["map"] == "Cities/Chengdu.map" and report["map_sha256"] == MAP_SHA and report["model_sha256"] == model_sha and
          report["source_bytes_mode_mtime_unchanged"] and report["separate_process_exact"] is replay and
          report["native_metal"] == report["human_acceptance"] == "NOT_RUN" and
          report["economic_stability"] == "NOT_ESTABLISHED", "Exact Source identity and bounded honest Bootstrap scope")
    criteria = report["criteria"]
    check(criteria["format"] == "openemperor-fire-bootstrap-criteria-v1" and criteria["maximum_ticks"] == 12000 and
          criteria["minimum_observation_after_first_deadlines"] == 600 and criteria["minimum_funds"] == 0 and
          criteria["no_watch_must_warn_before_and_ignite_at"] == 2000 and criteria["difficulty"] == "Normal" and
          not criteria["injection"], "Criteria must be fixed before any measured tick")
    check([r["variant"] for r in report["variants"]] == list(VARIANTS), "Both actual startup variants and the genuine no-Watch control are required")
    for variant in report["variants"]:
        name = variant["variant"]
        directory = root / name
        check(variant["status"] == "PASS" and variant["acceptance"] ==
              ("EXPECTED_UNPROTECTED_FIRE_CONTROL" if name == "no-watch" else "PROTECTED_CORE_BOOTSTRAP") and variant["criteria"] == criteria and
              read(directory / "criteria-before-ticks.json") == criteria and
              read(directory / "core-before-ticks.json") == variant["core_before_ticks"] and
              read(directory / "commands.json") == variant["commands"] and
              not variant["snapshot_stock_funds_population_or_timer_injection"] and variant["separate_process_exact"] is replay,
              "Actual finite plan/core/criteria and command inventory must be immutable and explicit")
        check(variant["minimum_funds"] >= 0 and variant["required_minimum_horizon"] >= 2600 and
              variant["required_minimum_horizon"] <= variant["final_tick"] <= 12000,
              "Bootstrap cannot hide debt or shorten its first fire/return/food horizon")
        worlds = {}
        for cp in variant["checkpoints"]:
            relative = Path(cp["file"])
            check(relative.parent == Path(name) and relative.name.endswith(".save.json") and ".." not in relative.parts,
                  "Checkpoint filename must remain inside its declared variant")
            path = root / relative
            payload = path.read_bytes()
            check(hashlib.sha256(payload).hexdigest() == cp["sha256"] and cp["canonical_roundtrip_exact"] and cp["recovery_exact"] and
                  payload == path.with_name(path.name.replace(".save.json", ".roundtrip.json")).read_bytes(), "Literal full canonical58 checkpoint/roundtrip bytes")
            document = read(path)
            check(document["schema_version"] == 58 and document["rules"]["version"] == 42 and
                  document["rules"]["hemp_reconfiguration"] == "authored-hemp-reconfiguration-v1" and
                  document["map"]["sha256"] == MAP_SHA and document["map"]["relative_path"] == report["map"] and
                  document["world"]["original_economy"]["model_source"]["sha256"] == model_sha,
                  "Checkpoint must restore the exact original-input-bound42/58 generation")
            world = document["world"]
            check(world["ticks"] == cp["tick"] and world["command_sequence"] == cp["sequence"] and
                  world["treasury"] == cp["facts"]["funds"], "Checkpoint facts must be actual saved clock/sequence/funds")
            audit_epochs(world)
            check(cp["label"] not in worlds, "Checkpoint labels must be unique")
            worlds[cp["label"]] = world
        check(variant["checkpoints"][0]["label"] == "paid-zero" and variant["checkpoints"][-1]["label"] == "final-horizon" and
              worlds["paid-zero"]["ticks"] == 0 and
              all(r["house"]["occupants"] == 0 for r in worlds["paid-zero"]["original_economy"]["houses"]),
              "Actual startup buys cannot invent time or inhabitants")
        initial, final = worlds["paid-zero"], worlds["final-horizon"]
        core = {r["id"]: r for r in variant["core_before_ticks"]}
        bodies = {r["id"]: r for r in initial["buildings"]}
        check(len(core) == (8 if name == "no-watch" else 10) and all(i in bodies for i in core) and
              all(r["first_deadline"] == bodies[i]["placed_tick"] + 2000 == 2000 and r["placed_tick"] == 0 for i, r in core.items()),
              "Every declared actual core owner must keep its unchanged placement-relative first deadline")
        capital = {"paid": 1577, "empty": 778, "no-watch": 618}[name]
        check(initial["construction_spent_total"] == capital and initial["treasury"] == 12000 - capital,
              "Regular startup prices and original capital must reconcile without free money")
        samples = read(directory / "samples.json")
        check(samples[0]["tick"] == 0 and all(r["funds"] >= variant["minimum_funds"] >= 0 for r in samples) and
              all(r["workers_installed"] == (99 if name == "paid" else 34 if name == "no-watch" else 38) for r in samples),
              "Installed optional salaries remain recorded despite production pause")
        audit_recovery(directory, variant, worlds)
        if name == "paid":
            starter = variant["starter"]
            check(starter["function"] == "simulation::place_original_economy_starter" and starter["origin"] == [98, 92] and
                  starter["commands_executed"] == 87 and starter["construction_spent"] == 1404 and starter["funds_after"] == 10596,
                  "Paid variant must invoke the same existing starter as the application")
        else:
            check(variant["starter"]["empty"] and variant["starter"]["initial_bodies"] == 0 and
                  variant["starter"]["initial_population"] == 0, "Empty variant must genuinely begin with zero paid bodies")
        if name == "no-watch":
            check(variant["no_watch_warning_before_fire"] and variant["actual_no_watch_ignition"] and
                  worlds["warning-before-fire"]["ticks"] == 1900 and worlds["active-natural-fire"]["ticks"] == 2000 and
                  not final["original_production"]["fire_protection"]["arrivals"] and not variant["first_core_visits"],
                  "No-Watch control must preserve actual risk, active fire and complete absence of real protection visits")
            burning = {r["id"]: r for r in worlds["active-natural-fire"]["buildings"]}
            check(all(burning[i]["fire_until_tick"] == 2600 for i in core), "Every unvisited core owner must really ignite at2000")
            continue
        check(variant["first_core_visits_timely"] and variant["all_first_core_visits_returned"] and
              not variant["core_fire_through_first_deadlines"] and 0 < variant["full_active_staffing_tick"] <= variant["final_tick"] and
              {r["id"] for r in variant["first_core_visits"]} == set(core), "The complete fixed core must earn timely visits and full active staffing")
        arrivals = fire_arrivals(final)
        for visit in variant["first_core_visits"]:
            check(0 < visit["dispatch_tick"] < visit["arrival_tick"] <= core[visit["id"]]["first_deadline"] and
                  visit["arrival_tick"] < visit["return_tick"] <= variant["final_tick"] and
                  any(a["tick"] == visit["arrival_tick"] and a["trip"]["target"] == visit["id"] and
                      a["trip"]["owner"] == visit["owner"] and a["trip"]["courier_id"] == visit["courier"] and
                      a["trip"]["dispatched_tick"] == visit["dispatch_tick"] for a in arrivals),
                  "Each first visit must be its actual accepted Inspector arrival followed by a real completed return")
        check(not any(r["core"] and r["tick"] <= 2000 for r in variant["fires"]), "Core fire before its first deadline cannot be hidden among optional body fires")
        food = variant["food"]
        check(0 < food["source_return_tick"] < food["market_arrival_tick"] < food["house_arrival_tick"] <= food["same_house_consumption_tick"] <= variant["final_tick"],
              "Wheat must earn source return, real Market arrival and actual same-House consumption in causal order")
        stocks = {r["building_id"]: r for r in final["processed_food"]["stocks"]}
        houses = {r["building_id"]: r for r in final["original_economy"]["houses"]}
        field = next(r for r in final["physical_food_growers"]["fields"] if r["field_id"] == food["field"])
        check(field["returned"] > 0 and stocks[food["market"]]["received"][0] > 0 and
              stocks[food["house"]]["received"][0] > 0 and stocks[food["house"]]["consumed"][0] > 0 and
              houses[food["house"]]["house"]["occupants"] > 0, "The sole saved raw-Food ledger must substantiate the actual same-House sink")
        inflight = worlds["inspector-inflight"]
        check(any(c["role"] == 10 and c["phase"] == 1 and c["edge_progress"] > 0 for c in inflight["couriers"]),
              "Inspector checkpoint must contain a real begun outward service visit")
    return report


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--data", type=Path, required=True)
    args = parser.parse_args()
    data = args.data.resolve(strict=True)
    model, game_map = data / "Model/EmperorBuildingModels.txt", data / "Cities/Chengdu.map"
    if not model.is_file() or not game_map.is_file():
        print("SKIP: supplied Original model/map unavailable")
        return 77
    check(source(game_map)[0] == MAP_SHA, "Use the exact predeclared normal Chengdu input")
    executable = args.executable.resolve(strict=True)
    check(not any(p.is_symlink() for p in (executable, *executable.parents)), "Executable ancestry must remain ordinary")
    original, binary = tree(data), source(executable)
    repo = Path(__file__).resolve().parents[1]
    root = repo / ".local/agri-mac17" / ("ctest-fire-bootstrap-" + uuid.uuid4().hex)
    root.mkdir(parents=True)
    creator, replay = root / "creator", root / "replay"
    guard = None
    for output, extra in ((creator, []), (replay, ["--replay", str(creator)])):
        try:
            result = subprocess.run([str(executable), "--data", str(data), "--output", str(output), "--bootstrap-proof", *extra],
                                    cwd=repo, capture_output=True, text=True, timeout=600)
        finally:
            check(original == tree(data) and binary == source(executable), "Original source/executable bytes, mode or mtime changed")
            if guard is not None:
                check(guard == tree(creator, True), "Creator evidence changed during independent Replay")
        (root / (output.name + ".stdout.log")).write_text(result.stdout)
        (root / (output.name + ".stderr.log")).write_text(result.stderr)
        check(result.returncode == 0, result.stdout + result.stderr)
        if output == creator:
            guard = tree(creator, True)
    first, second = audit(creator, False, source(model)[0]), audit(replay, True, source(model)[0])
    for variant in first["variants"]:
        name = variant["variant"]
        files = [Path(name) / f for f in ("criteria-before-ticks.json", "core-before-ticks.json", "commands.json", "samples.json")]
        files.extend(Path(cp["file"]) for cp in variant["checkpoints"])
        for relative in files:
            check((creator / relative).read_bytes() == (replay / relative).read_bytes(), "Separate process complete artifact differs: " + str(relative))
    check(guard == tree(creator, True) and [r["final_tick"] for r in first["variants"]] == [r["final_tick"] for r in second["variants"]],
          "Independent final clocks and Creator preservation must remain exact")
    (root / "result.json").write_text(json.dumps({"status": "PASS", "rule": 42, "schema": 58,
        "variants": list(VARIANTS), "separate_process_exact": True, "source_unchanged": True,
        "native_metal": "NOT_RUN", "human_acceptance": "NOT_RUN", "economic_stability": "NOT_ESTABLISHED"}, indent=2) + "\n")
    print("PASS: actual paid/empty fire bootstrap, no-Watch ignition, canonical58/Recovery and independent replay", root)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
