#!/usr/bin/env python3
"""Two source-bound owner lifecycles, independently audited canonical saves."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import re
import subprocess
import uuid

from test_food_processing_replay import check, read, source, totals


OWNERS = {"food-farm193", "tea-shed237", "lacquer-refinery238", "silkworm-shed239",
          "fishing-quay31", "hunters-tent33", "mill53", "food-shop66", "food-warehouse"}


def audit_recovery(directory, owner, row):
    proof = row["recovery"]
    check(proof["contract"] == "qa-event-checkpoint-recovery-v1" and
          proof["history_count"] == 1 and proof["checkpoint_limit"] == 32 and
          len(proof["verified_events"]) == 4, "exact ordinary Recovery proof bounds")
    root = directory / owner / "checkpoint-recovery/recovery"
    histories = list(root.iterdir())
    check(len(histories) == 1 and histories[0].is_dir() and not histories[0].is_symlink(),
          "one actual owned Recovery history required")
    history = histories[0]
    metadata = read(history / "history.json")
    check(metadata["version"] == 1 and metadata["history_id"] == history.name and
          metadata["next_sequence"] == 5 and metadata["parent"] is None and
          len(metadata["checkpoints"]) == 5, "actual Recovery metadata identity/order/bounds")
    entries = {value["sequence"]: value for value in metadata["checkpoints"]}
    check(set(entries) == set(range(5)), "Recovery metadata reused or skipped a sequence")
    actual_names = {"history.json", "start.json"}
    normalized = []
    for sequence, event in enumerate(proof["verified_events"], 1):
        check(set(event) == {"label", "tick", "schema", "sequence", "filename",
                             "canonical_payload_exact", "fresh_restore_exact"} and
              event["sequence"] == sequence and event["schema"] == 55 and
              event["canonical_payload_exact"] and event["fresh_restore_exact"],
              "Recovery event changed identity/epoch/schema/proof tier")
        filename = event["filename"]
        check(re.fullmatch(r"checkpoint-" + str(sequence) + r"-[0-9]+\.json", filename) is not None,
              "Recovery filename lost its actual monotone sequence")
        manual_path = directory / owner / (event["label"] + ".save.json")
        manual = read(manual_path)
        payload = history / filename
        check(payload.is_file() and not payload.is_symlink() and
              payload.read_bytes() == manual_path.read_bytes(), "actual Recovery payload differs from canonical manual save")
        entry = entries[sequence]
        check(entry["filename"] == filename and entry["kind"] == "autosave" and
              entry["sequence"] == sequence and entry["schema"] == 55 and entry["rule_version"] == 39 and
              entry["tick"] == event["tick"] == manual["world"]["ticks"] and
              entry["map"] == manual["map"]["relative_path"] and
              entry["profile"] == manual["rules"]["id"] and
              entry["treasury"] == manual["world"]["treasury"] and entry["population"] == 0 and
              re.fullmatch(r"[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}", entry["created_local"]) is not None,
              "Actual Recovery metadata is not bound to the reported canonical event")
        if sequence == 1:
            check(entries[0]["filename"] == "start.json" and entries[0]["kind"] == "start" and
                  entries[0]["tick"] == event["tick"] and entries[0]["schema"] == 55 and
                  entries[0]["rule_version"] == 39 and
                  (history / "start.json").read_bytes() == manual_path.read_bytes(),
                  "Actual Recovery start differs from its first paid owner state")
        actual_names.add(filename)
        # Only the ordinary random filename nonce is non-deterministic. Bind its
        # real metadata/path/payload above, then retain exact event sequence,
        # label, tick, schema and the entire canonical payload digest below.
        normalized.append({**event, "filename": "checkpoint-" + str(sequence) + "-{nonce}.json",
                           "canonical_payload_sha256": hashlib.sha256(payload.read_bytes()).hexdigest(),
                           "canonical_payload_bytes": payload.stat().st_size})
    check({path.name for path in history.iterdir()} == actual_names,
          "Actual Recovery history contains missing or unreported payloads")
    return {**proof, "verified_events": normalized}


def audit(directory, replay):
    report = read(directory / "report.json")
    check(report["status"] == "PASS" and report["rule"] == 39 and report["policy"] == 3 and
          report["schema"] == 55 and report["contract"] == "authored-complete-agriculture-reconfiguration-v1" and
          report["contract_revision"] == 1, "exact Rule39 report contract")
    check(report["native_metal"] == report["human_acceptance"] == "NOT_RUN",
          "source-bound World test claimed native/human acceptance")
    rows = {row["owner"]: row for row in report["owners"]}
    check(set(rows) == OWNERS and len(report["owners"]) == 9, "all nine owner contexts required")
    checkpoints = {}
    for checkpoint in report["checkpoints"]:
        check(checkpoint["canonical_roundtrip_exact"] and checkpoint["recovery_exact"] and
              checkpoint["separate_process_exact"] is replay, "checkpoint proof tiers")
        path = directory / checkpoint["file"]
        document = read(path)
        check(document["schema_version"] == 55 and document["rules"]["version"] == 39 and
              document["rules"]["complete_agriculture_reconfiguration"] ==
              "authored-complete-agriculture-reconfiguration-v1" and
              document["rules"]["complete_agriculture_reconfiguration_revision"] == 1,
              "exact schema55 marker and revision")
        check(path.read_bytes() == path.with_name(path.name.replace(".save.json", ".roundtrip.json")).read_bytes(),
              "canonical roundtrip differs independently")
        world = document["world"]
        check(len(world["buildings"]) <= 82 and len(world["agriculture_reconfiguration"]["entries"]) <= 8,
              "retained lifetime bounds")
        totals(world)
        checkpoints[checkpoint["scenario"], checkpoint["label"]] = world
    check(len(checkpoints) == 36, "four actual canonical checkpoints for every owner required")
    for name, row in rows.items():
        check(row["old_id"] < row["new_id"] and row["source_model_price"] > 0 and
              row["empty_settled_removal"] and row["no_refund"] and
              row["closed_history_and_channels_retained"] and row["complete_claims_released"] and
              row["same_footprint_paid_rebuild"] and row["restored_continuation_ticks"] == 64,
              "paid old/new owner lifecycle proof")
        initial, closed, rebuilt, continued = [checkpoints[name, label] for label in
                                             ("empty-settled", "closed", "rebuilt", "continued")]
        before = {body["id"]: body for body in initial["buildings"]}
        after = {body["id"]: body for body in closed["buildings"]}
        new = {body["id"]: body for body in rebuilt["buildings"]}
        check(before[row["old_id"]]["placed"] and not after[row["old_id"]]["placed"] and
              not new[row["old_id"]]["placed"] and new[row["new_id"]]["placed"] and
              before[row["old_id"]]["cell"] == new[row["new_id"]]["cell"],
              "same-place rebuild erased or reassigned historical owner")
        check(initial["ticks"] == closed["ticks"] == rebuilt["ticks"] == 0 and continued["ticks"] == 64,
              "ready removal invented extra work")
        check(initial["treasury"] == closed["treasury"] and
              rebuilt["treasury"] == closed["treasury"] - row["source_model_price"],
              "no-refund/full-source-price accounting")
        check(len(initial["couriers"]) == len(closed["couriers"]) and
              {c["id"] for c in initial["couriers"]}.issubset({c["id"] for c in rebuilt["couriers"]}),
              "retirement or rebuild freed/reused a lifetime movement identity")
        journal = closed["agriculture_reconfiguration"]["entries"]
        check(len(journal) == 1 and journal[0]["building_id"] == row["old_id"] and
              journal[0]["removed_tick"] == 0 and journal[0]["initial_work"] is None,
              "closed owner lost exact journal provenance")
        check(len(row["recovery"]["verified_events"]) == 4, "four actual Recovery publications required")
    audited = copy.deepcopy(report)
    for row in audited["owners"]:
        row["recovery"] = audit_recovery(directory, row["owner"], row)
    return audited


LATEST_CITIES = ("food-wheat", "food-millet", "food-rice", "food-cabbage", "food-soy",
                 "material-tea", "material-lacquer", "material-mulberry", "pump-fire",
                 "quay-loaded", "tent-loaded", "mill-shop-loaded", "warehouse-loaded")


def latest_live_recovery(directory, city, worlds):
    ledger = read(directory / "checkpoint-recovery/publication-ledger.json")
    publications = ledger["publications"]
    expected_metadata = publications[-1]["history_metadata"]
    recovery_root = directory / "checkpoint-recovery/recovery"
    histories = list(recovery_root.iterdir())
    check(len(histories) == 1 and histories[0].is_dir() and not histories[0].is_symlink() and
          histories[0].name == expected_metadata["history_id"], "Final ordinary Recovery history must actually exist")
    history = histories[0]
    metadata = read(history / "history.json")
    check(metadata == expected_metadata and metadata["next_sequence"] == len(publications) + 1 and
          metadata["parent"] is None, "Live final Recovery metadata must equal the actual final publication")
    entries = metadata["checkpoints"]
    retained = [0, *range(max(1, len(publications) - 4), len(publications) + 1)]
    check([r["sequence"] for r in entries] == retained, "Unchanged ordinary start plus last-five Recovery rotation")
    expected_names = {"history.json"}
    for entry in entries:
        sequence = entry["sequence"]
        cp = city["checkpoints"][max(0, sequence - 1)]
        filename = entry["filename"]
        check(filename == "start.json" if sequence == 0 else
              re.fullmatch(r"checkpoint-" + str(sequence) + r"-[0-9]+\.json", filename) is not None,
              "Actual retained Recovery filename/sequence must remain bound")
        path, manual = history / filename, directory / (cp["label"] + ".save.json")
        check(path.is_file() and not path.is_symlink() and path.read_bytes() == manual.read_bytes() and
              hashlib.sha256(path.read_bytes()).hexdigest() == cp["sha256"] and
              entry["schema"] == 58 and entry["rule_version"] == 42 and entry["tick"] == worlds[cp["label"]]["ticks"] and
              entry["treasury"] == worlds[cp["label"]]["treasury"] and
              entry["kind"] == ("start" if sequence == 0 else "autosave"),
              "Live retained Recovery payload and metadata must literally equal their canonical58 publication")
        expected_names.add(filename)
    check({p.name for p in history.iterdir()} == expected_names, "No missing, corrupt or unreported retained Recovery files")


def latest_audit(root, replay, inputs):
    from test_hemp_reconfiguration_paid_replay import audit_epochs
    from test_fire_bootstrap_paid_replay import audit_recovery
    report = read(root / "report.json")
    check(report["format"] == "openemperor-latest42-lifecycle-proof-v1" and report["status"] == "PASS" and
          (report["rule"], report["policy"], report["schema"]) == (42, 3, 58) and
          report["contract"] == "authored-hemp-reconfiguration-v1" and report["contract_revision"] == 1 and
          report["separate_process_exact"] is replay and report["source_bytes_mode_mtime_unchanged"] and
          not report["snapshot_stock_funds_population_or_timer_injection"] and
          report["native_metal"] == report["human_acceptance"] == "NOT_RUN" and
          report["economic_stability"] == "NOT_ESTABLISHED", "Exact opt-in latest42 lifecycle contract and evidence tier")
    check([c["city"] for c in report["cities"]] == list(LATEST_CITIES), "All thirteen predeclared fresh cities are required")
    criteria = read(root / "criteria-before-cities.json")
    check(criteria["cities"] == list(LATEST_CITIES) and criteria["maximum_ticks_per_city"] == 40000 and
          (criteria["journal_limit_per_city"], criteria["retained_body_limit"], criteria["retained_channel_limit"]) == (8, 82, 58) and
          not criteria["injection"], "Fixed city inventory and unrecycled lifetime bounds")
    comparable, count = [], 0
    for city in report["cities"]:
        name, worlds = city["city"], {}
        directory = root / name
        check(read(directory / "criteria-before-ticks.json")["maximum_tick"] == 40000 and
              read(directory / "commands.json") == city["commands"] and
              read(directory / "city-progress.json")["status"] == "COMPLETE" and
              0 < city["final_tick"] <= 40000 and city["journal_entries"] <= 8 and
              city["retained_bodies"] <= 82 and city["retained_channels"] <= 58, "Actual complete bounded city and command inventory")
        for cp in city["checkpoints"]:
            relative = Path(cp["file"])
            check(relative.parent == Path(name) and relative.name == cp["label"] + ".save.json", "Owned canonical checkpoint filename")
            path = root / relative
            data, document = path.read_bytes(), read(path)
            check(data == path.with_name(path.name.replace(".save.json", ".roundtrip.json")).read_bytes() and
                  hashlib.sha256(data).hexdigest() == cp["sha256"] and cp["canonical_roundtrip_exact"] and cp["recovery_exact"] and
                  cp["separate_process_exact"] is replay, "Whole canonical58 bytes, roundtrip and real proof tiers")
            check(document["schema_version"] == 58 and document["rules"]["version"] == 42 and
                  document["rules"]["hemp_reconfiguration"] == report["contract"] and document["rules"]["hemp_reconfiguration_revision"] == 1 and
                  document["map"]["sha256"] == report["map_sha256"] == inputs["map"] and
                  document["world"]["original_economy"]["model_source"]["sha256"] == report["model_sha256"] == inputs["model"],
                  "Every checkpoint binds exact42/58 lineage and actual supplied model/map")
            world = document["world"]
            check(world["ticks"] == cp["tick"] and world["command_sequence"] == cp["sequence"] and cp["label"] not in worlds,
                  "Real unique saved tick/sequence checkpoint")
            audit_epochs(world)
            worlds[cp["label"]] = world
            count += 1
        check(city["checkpoints"][0]["label"] == "paid-zero" and city["checkpoints"][-1]["label"] == "continued-64" and
              worlds["paid-zero"]["ticks"] == 0 and
              all(r["house"]["occupants"] == 0 for r in worlds["paid-zero"]["original_economy"]["houses"]), "Every city genuinely starts with paid empty World0")
        final = worlds["continued-64"]
        bodies = {r["id"]: r for r in final["buildings"]}
        for lifecycle in city["lifecycles"]:
            old, new = lifecycle["old_id"], lifecycle["new_id"]
            check(old < new and not bodies[old]["placed"] and bodies[new]["placed"] and
                  bodies[old]["cell"] == bodies[new]["cell"] and lifecycle["cost"] > 0 and
                  lifecycle["no_refund"] and lifecycle["full_price_new_id"], "Actual same-footprint full-price old/new lifetime separation")
        for refusal in city["refusals"]:
            check(refusal["snapshot_unchanged"] and refusal["reason"], "Atomic actual unsupported/active-state refusal")
        expected = 2 if name.startswith(("food-", "material-")) or name == "mill-shop-loaded" else 1
        check(len(city["lifecycles"]) == expected, "Every declared supported type must really retire and rebuild")
        audit_recovery(directory, city, worlds)
        latest_live_recovery(directory, city, worlds)
        if name.startswith("food-"):
            cp = next(r for r in city["checkpoints"] if r["label"] == "loaded-grower")
            f = cp["facts"]
            actual = next(r for r in worlds["loaded-grower"]["physical_food_growers"]["farms"] if r["farm_id"] == f["farm"])
            check(f["cargo"] > 0 and f["edge_progress"] > 0 and actual["latest_trip"]["field_id"] == f["field"] and
                  actual["latest_trip"]["crop"] == LATEST_CITIES.index(name) and
                  actual["latest_trip"]["harvested_tick"] is not None and actual["latest_trip"]["returned_tick"] is None,
                  "Actual paid crop work must be picked and physically returning, not merely ready")
            check(any(r["source"] == f["farm"] and sum(r["loaded"]) > sum(r["delivered"]) + sum(r["returned"])
                      for r in worlds["loaded-Food-evacuation"]["processed_food"]["trips"]), "Actual loaded Food evacuation, separate from Grower crop cargo")
        elif name.startswith("material-"):
            cp = next(r for r in city["checkpoints"] if r["label"] == "loaded-material-grower")
            check(cp["facts"]["cargo"] == 1 and cp["facts"]["edge_progress"] > 0, "Real one-unit material pickup/physical return")
            source_id = cp["facts"]["source"]
            actual = next(r for r in worlds["loaded-material-grower"]["plantations"]["sources"] if r["building_id"] == source_id)
            check(actual["latest_trip"]["plant_id"] == cp["facts"]["plant"] and actual["latest_trip"]["picked_tick"] is not None and
                  actual["latest_trip"]["returned_tick"] is None, "Actual typed material pickup remains unreturned")
            evacuation = worlds["loaded-Goods-evacuation"]
            check(any(r["source"] == source_id and r["loaded"] > r["delivered"] + r["returned"]
                      for r in [*evacuation["original_goods"]["reservations"], *evacuation["original_production"]["industry"]["aux_trips"]]),
                  "Real loaded Goods/Aux evacuation must be distinct from plant-worker cargo")
        elif name == "pump-fire":
            facts = {r["label"]: r["facts"] for r in city["checkpoints"]}
            pre, fire = facts["wet-before-natural-fire-1999"], facts["actual-Pump-fire-dry-2000"]
            check(worlds["wet-before-natural-fire-1999"]["ticks"] == 1999 and worlds["actual-Pump-fire-dry-2000"]["ticks"] == 2000 and
                  pre["pump"] == fire["pump"] and pre["wet_ditches"] >= 21 and pre["staffed"] and pre["assigned_workers"] > 0 and
                  pre["water_available"] and not pre["burning"] and fire["burning"] and fire["fire_remaining"] == 600 and
                  fire["wet_ditches"] == 0 and not fire["water_available"], "Actual same Pump natural-fire wet1999 to dry2000 boundary")
            pump = next(b for b in worlds["actual-Pump-fire-dry-2000"]["buildings"] if b["id"] == fire["pump"])
            check(pump["fire_until_tick"] == 2600 and pump["placed_tick"] == 0 and
                  worlds["natural-expiry-before-refill"]["ticks"] == 2600 and not facts["natural-expiry-before-refill"]["burning"] and
                  facts["natural-expiry-before-refill"]["wet_ditches"] == 0 and facts["postfire-real-refill"]["wet_ditches"] >= 21,
                  "Real natural fire expiry and later actual phase27 refill, without timers or passive-water grant")
        elif name in ("quay-loaded", "tent-loaded"):
            label = "loaded-boat" if name == "quay-loaded" else "loaded-hunter"
            cp = next(r for r in city["checkpoints"] if r["label"] == label)
            check(cp["facts"]["cargo"] > 0 and cp["facts"]["actor_id"] > 0, "Actual caught/hunted loaded actor before Drain")
        elif name == "mill-shop-loaded":
            check({"committed-recipe", "loaded-mill-food", "loaded-shop-food", "mill-closed", "shop-closed"}.issubset(worlds),
                  "Genuine committed work and both physical meal carriers are required")
        else:
            check({"loaded-warehouse-input", "nonempty-drain", "loaded-warehouse-output", "warehouse-closed"}.issubset(worlds),
                  "Warehouse needs physical incoming, retained stock, real evacuation and settlement")
        # Recovery opaque names are individually audited against their real
        # publication ledger above; compare deterministic gameplay facts only.
        comparable.append({k: v for k, v in city.items() if k != "recovery"})
    return report, comparable, count


def latest_main(args):
    from test_fire_bootstrap_paid_replay import tree
    files = {"model": args.data / "Model/EmperorBuildingModels.txt", "map": args.data / "Cities/Chengdu.map"}
    if not all(p.is_file() for p in files.values()):
        print("SKIP: supplied Original model/map unavailable")
        return 77
    repo = Path(__file__).resolve().parents[1]
    root = repo / ".local/agri-mac15" / ("ctest-latest42-lifecycles-" + uuid.uuid4().hex)
    executable = args.executable.resolve(strict=True)
    before_source, before_executable = tree(args.data), source(executable)
    creator, replay = root / "creator", root / "replay"
    creator_guard = None
    for output, extra in ((creator, []), (replay, ["--replay", str(creator)])):
        try:
            result = subprocess.run([str(executable), "--data", str(args.data.resolve()), "--output", str(output),
                                     "--latest42", "1", *extra], cwd=repo, capture_output=True, text=True, timeout=1800)
        finally:
            check(tree(args.data) == before_source and source(executable) == before_executable, "Original/executable bytes, mode or mtime changed")
            if creator_guard is not None:
                check(tree(creator) == creator_guard, "Creator evidence changed during independent Replay")
        root.mkdir(parents=True, exist_ok=True)
        (root / (output.name + ".stdout.log")).write_text(result.stdout)
        (root / (output.name + ".stderr.log")).write_text(result.stderr)
        check(result.returncode == 0, result.stdout + result.stderr)
        if output == creator:
            creator_guard = tree(creator)
    inputs = {k: source(p)[0] for k, p in files.items()}
    first, a, count = latest_audit(creator, False, inputs)
    second, b, replay_count = latest_audit(replay, True, inputs)
    # The replay-proof flag honestly differs; full payloads and all measured
    # paid commands/ticks/Funds/sequences must otherwise be identical.
    for rows in (a, b):
        for city in rows:
            for cp in city["checkpoints"]:
                cp.pop("separate_process_exact")
    check(a == b and count == replay_count, "Independent actual lifecycle commands, paid IDs, facts or canonical hashes differ")
    for city in first["cities"]:
        for cp in city["checkpoints"]:
            check((creator / cp["file"]).read_bytes() == (replay / cp["file"]).read_bytes(), "Fresh process whole canonical58 bytes differ")
        check((creator / city["city"] / "criteria-before-ticks.json").read_bytes() ==
              (replay / city["city"] / "criteria-before-ticks.json").read_bytes(), "Fresh process predeclared city criteria/initial plan differ")
    check((creator / "criteria-before-cities.json").read_bytes() == (replay / "criteria-before-cities.json").read_bytes(),
          "Fresh process global predeclared lifecycle criteria differ")
    check(creator_guard == tree(creator), "Creator evidence changed during audit")
    (root / "result.json").write_text(json.dumps({"status": "PASS", "rule": 42, "schema": 58,
        "cities": list(LATEST_CITIES), "canonical_checkpoints_per_process": count, "independent_process_exact": True,
        "source_unchanged": True, "native_metal": "NOT_RUN", "human_acceptance": "NOT_RUN",
        "Hemp": "Separate unchanged registered hemp-reconfiguration-paid-city-real proof required",
        "Supplements": "Separate latest mixed42 loaded Salt/Spices persistence proof required"}, indent=2) + "\n")
    print("PASS: thirteen actual-source paid42 lifecycle cities, natural Pump fire and independent canonical/Recovery replay", root)
    return 0


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", required=True, type=Path)
    parser.add_argument("--data", required=True, type=Path)
    parser.add_argument("--latest42", action="store_true")
    args = parser.parse_args()
    if args.latest42:
        return latest_main(args)
    files = [args.data / "Model/EmperorBuildingModels.txt", args.data / "Cities/Chengdu.map"]
    if not all(path.is_file() for path in files):
        print("SKIP: supplied Original model/map unavailable")
        return 77
    repo = Path(__file__).resolve().parents[1]
    root = repo / ".local/agri-mac15" / ("ctest-owners-" + uuid.uuid4().hex)
    guards = {path: source(path) for path in files}
    executable = args.executable.resolve(strict=True)
    before_executable = source(executable)
    creator, replay = root / "creator", root / "replay"
    for destination, extra in ((creator, []), (replay, ["--replay", str(creator)])):
        result = subprocess.run([str(executable), "--data", str(args.data.resolve()),
                                 "--output", str(destination), *extra], cwd=repo, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=600)
        check(result.returncode == 0, result.stdout)
    first, second = audit(creator, False), audit(replay, True)
    check(first["owners"] == second["owners"], "independent owner command/identity/Recovery replay differs")
    for checkpoint in first["checkpoints"]:
        relative = checkpoint["file"]
        check((creator / relative).read_bytes() == (replay / relative).read_bytes(),
              "independent process canonical checkpoint differs")
    check(guards == {path: source(path) for path in files} and source(executable) == before_executable,
          "source/executable bytes, mode or mtime changed")
    (root / "result.json").write_text(json.dumps({"status": "PASS", "rule": 39, "schema": 55,
        "owners": 9, "canonical_checkpoints_per_process": 36, "actual_recovery_publications_per_process": 36,
        "independent_process_exact": True, "source_unchanged": True,
        "claim_scope": "Source-bound empty/settled paid owner closure; no active-cargo/native/human claim"}, indent=2) + "\n")
    print("PASS: nine actual-model owner removals/rebuilds, 36 exact checkpoints and Recovery, two processes", root)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
