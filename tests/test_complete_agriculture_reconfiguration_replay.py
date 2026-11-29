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


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", required=True, type=Path)
    parser.add_argument("--data", required=True, type=Path)
    args = parser.parse_args()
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
