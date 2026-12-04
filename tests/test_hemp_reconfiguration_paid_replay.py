#!/usr/bin/env python3
"""Actual supplied-source paid Rule42 epochs and independent canonical replay."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import uuid

from test_food_processing_replay import check, read, source
from test_advanced_food_logistics_replay import audit_world as inherited_world


COUNTERS = ("productive_ticks", "wasted_work", "grown", "picked", "expired_ready", "spawned", "retired", "returned")
LABELS = ("paid-empty", "hemp-partial", "hemp-draining-partial", "hemp-draining-loaded-return",
          "hemp-drained-settled", "hemp-rebuilt-empty", "hemp-rebuilt-partial-old-receipt",
          "hemp-replacement-loaded-return-old-receipt", "hemp-replacement-source-return",
          "hemp-farm-drained-settled", "hemp-farm-closed", "hemp-new-farm-empty",
          "hemp-two-farms-closed", "hemp-continued-256")


def tree(directory):
    paths = sorted(directory.rglob("*"))
    check(not any(p.is_symlink() for p in paths), "Creator evidence must not traverse symlinks")
    files = [p for p in paths if p.is_file()]
    check(len(files) <= 128 and sum(p.stat().st_size for p in files) <= 128 * 1024 * 1024,
          "Creator evidence must remain bounded")
    return {p: source(p) for p in files}


def keyed(world, section, key):
    return {row[key]: row for row in world[section]["hemp_farms"]}


def audit_epochs(world):
    inherited_world(world)
    state = world["hemp_reconfiguration"]
    check(set(state) == {"revision", "epochs"} and state["revision"] == 1 and len(state["epochs"]) <= 2,
          "exact bounded successor epoch authority")
    bodies = {r["id"]: r for r in world["buildings"]}
    farms = keyed(world, "seasonal_agriculture", "farm_id")
    bases = keyed(world, "original_production", "farm_id")
    journal = {r["building_id"]: r for r in world["agriculture_reconfiguration"]["entries"]}
    previous_field = 0
    per_farm = {}
    for row in state["epochs"]:
        check(set(row) == {"field_id", "farm_id", "binding_sequence", "start", "end"}, "exact epoch row keys")
        field, farm = row["field_id"], row["farm_id"]
        check(previous_field < field and farm in farms and field in bodies and farm in bodies and
              0 < row["binding_sequence"] <= world["command_sequence"], "ordered paid field/source/binding identity")
        previous_field = field
        total = {k: (bases[farm]["harvested"] if k == "returned" else farms[farm][k]) for k in COUNTERS}
        start, end = row["start"], row["end"]
        check(set(start) == set(COUNTERS) and (end is None or set(end) == set(COUNTERS)), "named eight-counter boundary")
        check(all(type(n) is int and 0 <= n < 2 ** 64 for values in (start, total, *([end] if end else []))
                  for n in values.values()), "unsigned exact epoch counters")
        terminal = end or total
        check(all(start[k] <= terminal[k] <= total[k] for k in COUNTERS), "monotone exact binding observations")
        prior = per_farm.get(farm)
        check(start == (prior["end"] if prior else dict.fromkeys(COUNTERS, 0)), "replacement begins at exact closed predecessor end")
        if end:
            closed = journal.get(field)
            check(closed and closed["removed_tick"] is not None and closed["removed_sequence"] is not None and
                  closed["removed_tick"] <= world["ticks"] and closed["removed_sequence"] <= world["command_sequence"] and
                  not bodies[field]["placed"], "closed epoch binds real removal horizon")
        else:
            check(bodies[field]["placed"], "open epoch retains its actual paid field")
        local = {k: terminal[k] - start[k] for k in COUNTERS}
        check(local["grown"] >= local["picked"] + local["expired_ready"] and
              local["picked"] >= local["returned"] and local["spawned"] >= local["retired"],
              "local readiness, physical return and actor lifetime counters")
        work = next(r for r in world["irrigation_productivity"]["work"] if r["building_id"] == field)
        progress = local["productive_ticks"] + work["bonus_work"] - local["wasted_work"] - 80 * local["picked"]
        check(0 <= progress <= 80 and local["grown"] - local["picked"] - local["expired_ready"] == (progress == 80),
              "earned local base+bonus-work minus retained loss matches exact picked cycles")
        if end:
            check(progress == 0 and local["picked"] == local["returned"] and local["spawned"] == local["retired"],
                  "closed field retains no unfinished work or actor/cargo")
        per_farm[farm] = row


def audit(directory, replay):
    report, plan = read(directory / "report.json"), read(directory / "hemp-plan.json")
    check(report["format"] == "openemperor-paid-hemp-proof-v1" and report["status"] == "PASS" and
          (report["rule"], report["policy"], report["schema"]) == (42, 3, 58) and
          report["contract"] == "authored-hemp-reconfiguration-v1" and report["contract_revision"] == 1 and
          report["source_bytes_mode_mtime_unchanged"] and not report["snapshot_stock_funds_or_population_injection"] and
          report["native_metal"] == report["human_acceptance"] == "NOT_RUN" and report["separate_process_exact"] is replay,
          "exact Source-bound42/58 identity and honest acceptance scope")
    check(plan["format"] == "openemperor-paid-hemp-plan-v1" and len(plan["initial_commands"]) <= 512 and
          read(directory / "commands.json") == plan["commands"] and plan["checkpoints"] == report["checkpoints"] and
          [r["label"] for r in report["checkpoints"]] == list(LABELS), "complete ordered paid proof inventory")
    worlds = {}
    for row in report["checkpoints"]:
        path = directory / row["file"]
        payload = path.read_bytes()
        check(payload == path.with_name(path.name.replace(".save.json", ".roundtrip.json")).read_bytes() and
              hashlib.sha256(payload).hexdigest() == row["sha256"] and row["canonical_roundtrip_exact"] and row["recovery_exact"],
              "whole canonical58 payload and roundtrip identity")
        document = read(path)
        check(document["schema_version"] == 58 and document["rules"]["version"] == 42 and
              document["rules"]["hemp_reconfiguration"] == report["contract"] and
              document["rules"]["hemp_reconfiguration_revision"] == 1 and
              document["rules"]["advanced_food_logistics"] == "authored-advanced-food-logistics-v1" and
              document["rules"]["salt_spices_meals"] == "authored-salt-spices-grade5-v1" and
              document["map"]["relative_path"] == report["map"] and document["map"]["sha256"] == report["map_sha256"] and
              document["world"]["original_economy"]["model_source"]["sha256"] == report["model_sha256"], "complete lineage and licensed input binding")
        world = document["world"]
        check(world["ticks"] == row["tick"] and world["command_sequence"] == row["sequence"], "actual saved clock and paid sequence")
        audit_epochs(world)
        worlds[row["label"]] = world
    farm, field1, field2, farm2 = (plan[k] for k in ("farm", "field1", "field2", "farm2"))
    empty = worlds["paid-empty"]
    check(empty["ticks"] == 0 and all(r["house"]["occupants"] == 0 for r in empty["original_economy"]["houses"]) and
          farm < field1 < field2 < farm2, "fresh paid plan grants no people/work and never reuses IDs")
    first = worlds["hemp-draining-loaded-return"]
    check(report["checkpoints"][3]["cargo"] == 1 and report["checkpoints"][3]["edge_progress"] > 0 and
          keyed(first, "seasonal_agriculture", "farm_id")[farm]["latest_trip"]["field_id"] == field1,
          "first Drain checkpoint holds actual one-portion begun loaded return")
    partial = keyed(worlds["hemp-rebuilt-partial-old-receipt"], "seasonal_agriculture", "farm_id")[farm]
    loaded = keyed(worlds["hemp-replacement-loaded-return-old-receipt"], "seasonal_agriculture", "farm_id")[farm]
    check(partial["latest_trip"]["field_id"] == partial["last_receipt"]["field_id"] == field1 and
          loaded["last_receipt"]["field_id"] == field1 and loaded["latest_trip"]["field_id"] == field2 and
          loaded["latest_trip"]["picked_tick"] is not None and loaded["latest_trip"]["returned_tick"] is None,
          "new actual field/trip retains old immutable receipt until its own physical return")
    arrived = keyed(worlds["hemp-replacement-source-return"], "seasonal_agriculture", "farm_id")[farm]
    check(arrived["last_receipt"]["field_id"] == field2 and arrived["latest_trip"]["returned_tick"] is not None,
          "only actual new source arrival credits the replacement receipt")
    final = worlds["hemp-continued-256"]
    bodies = {r["id"]: r for r in final["buildings"]}
    check(all(not bodies[i]["placed"] for i in (farm, field1, field2, farm2)) and
          len(final["agriculture_reconfiguration"]["entries"]) == report["journal_entries"] == 4 and
          final["ticks"] - worlds["hemp-two-farms-closed"]["ticks"] == report["continuation_ticks"] == 256 and
          final["hemp_reconfiguration"] == worlds["hemp-two-farms-closed"]["hemp_reconfiguration"], "four real closures and immutable closed continuation")
    check(len(plan["refusals"]) == 1 and plan["refusals"][0]["snapshot_unchanged"] and
          "Two lifetime Hemp Field purchases" in plan["refusals"][0]["reason"], "explicit atomic third-lifetime purchase refusal")
    ledger = read(directory / "checkpoint-recovery/publication-ledger.json")
    check(ledger["contract"] == "qa-event-recovery-publication-ledger-v1" and report["recovery"]["history_count"] == 1 and
          [r["event"] for r in ledger["publications"]] == report["recovery"]["verified_events"] and
          [r["event"]["label"] for r in ledger["publications"]] == list(LABELS), "every actual Recovery publication is retained")
    history_id = None
    for sequence, row in enumerate(ledger["publications"], 1):
        event, metadata = row["event"], row["history_metadata"]
        if history_id is None:
            history_id = metadata["history_id"]
        entries = [r for r in metadata["checkpoints"] if r["sequence"] == sequence]
        check(metadata["history_id"] == history_id and metadata["next_sequence"] == sequence + 1 and
              event["sequence"] == sequence and event["schema"] == 58 and event["tick"] == worlds[event["label"]]["ticks"] and
              event["canonical_payload_exact"] and event["fresh_restore_exact"] and len(entries) == 1 and
              entries[0]["filename"] == event["filename"] and entries[0]["schema"] == 58 and entries[0]["rule_version"] == 42 and
              entries[0]["tick"] == event["tick"] and row["canonical_payload_sha256"] ==
              hashlib.sha256((directory / (event["label"] + ".save.json")).read_bytes()).hexdigest(),
              "actual opaque Recovery filename/metadata binds its whole canonical58 publication")
    return report


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--data", type=Path, required=True)
    args = parser.parse_args()
    files = [args.data / "Model/EmperorBuildingModels.txt", args.data / "Cities/Chengdu.map"]
    if not all(path.is_file() for path in files):
        print("SKIP: supplied Original model/map unavailable")
        return 77
    repo = Path(__file__).resolve().parents[1]
    root = repo / ".local/agri-mac17" / ("ctest-hemp-" + uuid.uuid4().hex)
    executable = args.executable.resolve(strict=True)
    guarded = [*files, executable]
    check(not any(p.is_symlink() for path in guarded for p in (path, *path.parents)), "Input ancestry must not traverse symlinks")
    before = {path: source(path) for path in guarded}
    creator, replay = root / "creator", root / "replay"
    creator_guard = None
    for output, extra in ((creator, []), (replay, ["--replay", str(creator)])):
        try:
            result = subprocess.run([str(executable), "--data", str(args.data.resolve()), "--output", str(output),
                                     "--hemp-proof", *extra], cwd=repo, capture_output=True, text=True, timeout=600)
        finally:
            check(before == {path: source(path) for path in guarded}, "Original/executable bytes/mode/mtime changed")
            if creator_guard is not None:
                check(creator_guard == tree(creator), "Creator evidence changed during Replay")
        root.mkdir(parents=True, exist_ok=True)
        (root / (output.name + ".stdout.log")).write_text(result.stdout)
        (root / (output.name + ".stderr.log")).write_text(result.stderr)
        check(result.returncode == 0, result.stdout + result.stderr)
        if output == creator:
            creator_guard = tree(creator)
    first, second = audit(creator, False), audit(replay, True)
    for name in ("hemp-plan.json", "commands.json", *(r["file"] for r in first["checkpoints"])):
        check((creator / name).read_bytes() == (replay / name).read_bytes(), "independent full canonical replay differs: " + name)
    check(first["map_sha256"] == before[files[1]][0] and first["model_sha256"] == before[files[0]][0] and
          first["final_tick"] == second["final_tick"] and creator_guard == tree(creator), "exact licensed source and independent endpoint")
    (root / "result.json").write_text(json.dumps({"status": "PASS", "rule": 42, "schema": 58,
        "checkpoints_per_process": len(LABELS), "separate_process_exact": True, "source_unchanged": True,
        "native_metal": "NOT_RUN", "human_acceptance": "NOT_RUN", "economic_stability": "NOT_ESTABLISHED"}, indent=2) + "\n")
    print("PASS: actual paid Hemp42/58 partial/loaded Drain, replacement epochs, four closures and independent canonical/Recovery replay", root)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
