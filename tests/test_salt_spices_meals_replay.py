#!/usr/bin/env python3
"""Independent paid Salt/Spices/Grade5 accounting and two-process replay."""
import argparse
import json
from pathlib import Path
import subprocess
import uuid

from test_food_processing_replay import check, read, source


def recipe(batch, completed):
    check(set(batch) == {"sequence", "started_tick", "grade", "ingredients", "work", "supplements"},
          "exact Rule40 atomic recipe fields")
    grade, inputs, supplements = batch["grade"], batch["ingredients"], batch["supplements"]
    check(1 <= grade <= 5 and batch["sequence"] > 0 and len(inputs) == 7 and
          all(n in (0, 1) for n in inputs) and len(supplements) == 2 and
          all(n in (0, 1) for n in supplements), "bounded distinct raw/supplement inputs")
    if grade == 5:
        check((sum(inputs), supplements) in ((4, [0, 1]), (3, [1, 1])),
              "only four-base+Spices or three-base+Salt+Spices Grade5")
    else:
        check(sum(inputs) == grade and supplements == [0, 0], "historical grades1–4 recipe unchanged")
    check(batch["work"] == 20 * grade if completed else 1 <= batch["work"] < 20 * grade,
          "actual staffed recipe work horizon")


def audit_world(world):
    check(len(world["buildings"]) <= 82 and len(world["agriculture_reconfiguration"]["entries"]) <= 8,
          "unchanged body and retirement journal limits")
    channels = (len(world["couriers"]) + len(world["fishing"]["quays"]) +
                len(world["hunting"]["tents"]) + 3 * len(world["hunting"]["habitats"]))
    check(channels <= 58, "unchanged movement channel limit")
    food, supplements = world["processed_food"], world["salt_spices_meals"]
    origins, held, cargo, used, departed, received, returned = ([0] * 12 for _ in range(7))
    fields = {row["field_id"]: row for row in food["fields"]}
    for row in world["physical_food_growers"]["fields"]:
        origins[fields[row["field_id"]]["crop"]] += row["returned"]
    origins[5] = sum(row["unloaded"] for row in world["fishing"]["quays"])
    origins[6] = sum(row["unloaded"] for row in world["hunting"]["tents"])
    accounts = {row["building_id"]: row for row in food["stocks"]}
    for mill in world["food_processing"]["mills"]:
        grades, fifth, active = mill["completed_by_grade"], mill["grade5"], mill["active"]
        check(len(grades) == 4 and len(fifth["ingredients_consumed"]) == 7 and
              len(fifth["first_completions"]) == 2 and
              sum(grades) + fifth["completed"] == mill["completed"] and
              mill["started"] == mill["completed"] + bool(active), "one bounded actual batch/output history")
        check(mill["productive_ticks"] == sum(20 * (g + 1) * n for g, n in enumerate(grades)) +
              100 * fifth["completed"] + (active["work"] if active else 0), "exact staffed processing work equation")
        for g, n in enumerate(grades):
            origins[7 + g] += (g + 1) * n
        origins[11] += 5 * fifth["completed"]
        if active:
            recipe(active, False)
        for index, receipt in enumerate(fifth["first_completions"]):
            if receipt:
                recipe(receipt["batch"], True)
                check(receipt["batch"]["supplements"] == ([0, 1] if index == 0 else [1, 1]) and
                      receipt["batch"]["started_tick"] + 99 <= receipt["completed_tick"] <= world["ticks"],
                      "first alternative completion lost its real inputs/work/epoch")
        for g in range(7):
            check(accounts[mill["mill_id"]]["consumed"][g] ==
                  sum(row[g] for row in mill["ingredients_consumed"]) + fifth["ingredients_consumed"][g],
                  "sole raw input debit equals all committed recipe histories")
    for row in food["stocks"]:
        for key, target in (("amounts", held), ("consumed", used), ("departed", departed),
                            ("received", received), ("returned", returned)):
            check(len(row[key]) == 12 and all(n >= 0 for n in row[key]), "sole twelve-column Food ledger")
            for g, n in enumerate(row[key]):
                target[g] += n
    for row in food["trips"]:
        for g in range(12):
            n = row["loaded"][g] - row["delivered"][g] - row["returned"][g]
            check(0 <= n <= 4, "real bounded Food cargo")
            cargo[g] += n
    for g in range(12):
        check(origins[g] == held[g] + cargo[g] + used[g], f"earned Food conservation column{g}")
        check(departed[g] == received[g] + returned[g] + cargo[g], f"physical Food arrival equation column{g}")
    order_ids = [row["id"] for row in supplements["orders"]]
    caravans = [row["caravan_id"] for row in supplements["orders"]]
    check(order_ids == list(range(1, len(order_ids) + 1)) and caravans == order_ids and
          supplements["next_order_id"] == supplements["next_caravan_id"] == len(order_ids) + 1 and
          len(order_ids) <= 8, "finite paid orders and distinct monotone Caravan identities")
    supp_origin = [sum(row["productive_ticks"] // 80 for row in supplements["mines"]),
                   2 * sum(row["boundary_tick"] is not None for row in supplements["orders"])]
    check(all(row["productive_ticks"] <= 16 * 80 for row in supplements["mines"]), "finite Salt lifetime deposit")
    mines = {row["mine_id"]: row for row in supplements["mines"]}
    for mine in mines.values():
        epochs = mine["extracted_ticks"]
        check(len(epochs) == mine["productive_ticks"] // 80 <= 16 and
              (epochs[0] if epochs else None) == mine["first_extracted_tick"] and
              all(0 < tick <= world["ticks"] and (index == 0 or tick - epochs[index - 1] >= 80)
                  for index, tick in enumerate(epochs)) and
              (not epochs or mine["productive_ticks"] % 80 <= world["ticks"] - epochs[-1]),
              "exact finite Salt source-work epochs and retained partial-work suffix")
    supp_held, supp_used, supp_cargo = ([0, 0] for _ in range(3))
    for row in supplements["stocks"]:
        for k in range(2):
            check(row["amounts"][k] >= 0, "nonnegative sole supplement stock")
            supp_held[k] += row["amounts"][k]
            supp_used[k] += row["recipe_consumed"][k]
    for row in supplements["trips"]:
        n = row["loaded"] - row["delivered"] - row["returned"]
        check(0 <= n <= 2, "bounded physical Salt courier cargo")
        supp_cargo[row["resource"]] += n
        earned = sum(tick <= row["dispatched_tick"] for tick in mines[row["source"]]["extracted_ticks"])
        earlier = [trip for trip in supplements["trips"] if trip["source"] == row["source"] and
                   trip["transfer"]["sequence"] < row["transfer"]["sequence"]]
        available = (earned + sum(trip["returned"] for trip in earlier if trip["settled_tick"] is not None and
                                  trip["settled_tick"] <= row["dispatched_tick"]) -
                     sum(trip["loaded"] for trip in earlier))
        check(row["loaded"] <= available, "Salt dispatch cannot borrow future extraction or return cargo")
    for row in supplements["orders"]:
        check(row["ordered_tick"] <= world["ticks"] and
              (row["boundary_tick"] is None or row["ordered_tick"] < row["boundary_tick"] <= world["ticks"]) and
              (row["completed_tick"] is None or row["boundary_tick"] < row["completed_tick"] <= world["ticks"]),
              "actual ordered/outbound/load/return chronology")
        if row["boundary_tick"] is not None and row["completed_tick"] is None:
            supp_cargo[1] += 2
    check(supp_origin == [a + b + c for a, b, c in zip(supp_held, supp_used, supp_cargo)],
          "independent supplement origin=held+physicalcargo+atomicrecipeuse")
    commits = supplements["recipe_commits"]
    check(len(commits) <= 16, "bounded actual Grade5 debit witnesses")
    committed = {}
    mill_histories = {row["mill_id"]: row for row in world["food_processing"]["mills"]}
    commit_keys = set()
    for row in commits:
        check(row["amounts"] in ([0, 1], [1, 1]) and row["sequence"] > 0 and 0 < row["tick"] <= world["ticks"],
              "exact actual Grade5 supplement commitment")
        mill_id = row["mill_id"]
        key = mill_id, row["sequence"]
        check(key not in commit_keys, "one physical Grade5 debit per actual Mill recipe identity")
        commit_keys.add(key)
        active = mill_histories[mill_id]["active"]
        if row["completed_tick"] is None:
            check(active and active["grade"] == 5 and active["sequence"] == row["sequence"] and
                  active["started_tick"] == row["tick"], "uncompleted Grade5 debit requires the actual active recipe")
        else:
            check(row["tick"] + 99 <= row["completed_tick"] <= world["ticks"],
                  "finite Grade5 completion requires100 real staffed work opportunities")
        used_before = committed.setdefault(mill_id, [0, 0])
        actual_received = [sum(trip["delivered"] for trip in supplements["trips"] if trip["target"] == mill_id and
                               trip["arrived_tick"] is not None and trip["arrived_tick"] < row["tick"]),
                           2 * sum(order["mill_id"] == mill_id and order["completed_tick"] is not None and
                                   order["completed_tick"] < row["tick"] for order in supplements["orders"])]
        for k in range(2):
            check(used_before[k] + row["amounts"][k] <= actual_received[k],
                  "atomic Grade5 debit cannot borrow a future physical supplement receipt")
            used_before[k] += row["amounts"][k]
    for row in supplements["stocks"]:
        check(row["recipe_consumed"] == committed.get(row["building_id"], [0, 0]),
              "sole actual recipe debits equal finite immutable commitment history")
    for mill in mill_histories.values():
        check(sum(row["mill_id"] == mill["mill_id"] and row["completed_tick"] is not None for row in commits) ==
              mill["grade5"]["completed"], "each actual completed Grade5 batch retains its finite completion epoch")
    check(world["treasury"] == 12000 + world["taxes_collected_total"] - world["construction_spent_total"] -
          world["maintenance_spent_total"] - 12 * len(order_ids), "actual paid construction/upkeep/import funds equation")
    return origins, used


def audit(directory, replay):
    report = read(directory / "report.json")
    check(report["status"] == "PASS" and report["rule"] == 40 and report["policy"] == 3 and
          report["schema"] == 56 and report["contract"] == "authored-salt-spices-grade5-v1" and
          report["contract_revision"] == 1, "exact40/56 report identity")
    check(report["both_grade5_alternatives"] and report["actual_grade5_house_consumption"] > 0 and
          report["four_base_meal_consumed_before_first_salted_completion"] and
          report["salted_meal_consumed_beyond_all_four_base_output"] and
          report["continuation_ticks"] == 12000 and report["source_bytes_mode_mtime_unchanged"] and
          not report["snapshot_stock_funds_or_population_injection"] and
          report["native_metal"] == report["human_acceptance"] == "NOT_RUN", "bounded actual evidence tier")
    checkpoints = {}
    for checkpoint in report["checkpoints"]:
        path = directory / checkpoint["file"]
        check(path.read_bytes() == path.with_name(path.name.replace(".save.json", ".roundtrip.json")).read_bytes(),
              "independent canonical checkpoint roundtrip")
        document = read(path)
        check(document["schema_version"] == 56 and document["rules"]["version"] == 40 and
              document["rules"]["salt_spices_meals"] == "authored-salt-spices-grade5-v1" and
              document["rules"]["salt_spices_meals_revision"] == 1 and
              "complete_agriculture_reconfiguration" in document["rules"] and
              checkpoint["canonical_roundtrip_exact"] and checkpoint["recovery_exact"] and
              checkpoint["separate_process_exact"] is replay, "exact marker/inherited contract/proof tiers")
        audit_world(document["world"])
        checkpoints[checkpoint["label"]] = document["world"]
    required = {"paid-empty", "prepaid-outbound", "loaded-caravan", "active-grade5", "four-bases-Spices",
                "three-bases-Salt-Spices", "loaded-mill-shop", "loaded-shop-house", "actual-consumption",
                "both-recipes-consumed", "continued-12000"}
    check(set(checkpoints) == required, "every physical/recipe/consumption/continuation checkpoint required")
    initial, final = checkpoints["paid-empty"], checkpoints["continued-12000"]
    check(initial["ticks"] == 0 and all(row["population"] == 0 for row in initial["buildings"]),
          "no initial people/work injection")
    check(final["ticks"] - checkpoints["both-recipes-consumed"]["ticks"] == 12000, "12k same earned city continuation")
    final_mill = final["food_processing"]["mills"][0]
    check(all(final_mill["grade5"]["first_completions"]) and audit_world(final)[1][11] > 0,
          "both actual alternatives and House consumption retained")
    a_use = checkpoints["actual-consumption"]
    check(a_use["food_processing"]["mills"][0]["grade5"]["first_completions"][1] is None,
          "A meal must reach actual consumption before first B completion")
    accepted = checkpoints["both-recipes-consumed"]
    accepted_mill = accepted["food_processing"]["mills"][0]
    accepted_supplements = next(row for row in accepted["salt_spices_meals"]["stocks"]
                                if row["building_id"] == accepted_mill["mill_id"])
    active = accepted_mill["active"]
    active_b = bool(active and active["grade"] == 5 and active["supplements"][0])
    completed_b = accepted_supplements["recipe_consumed"][0] - active_b
    completed_a = accepted_mill["grade5"]["completed"] - completed_b
    check(audit_world(accepted)[1][11] > 5 * completed_a,
          "actual House consumption must exceed all A output to prove a B portion was consumed")
    proof = report["recovery"]
    check(proof["contract"] == "qa-event-checkpoint-recovery-v1" and len(proof["verified_events"]) == len(required),
          "one actual Recovery publication per event")
    histories = list((directory / "checkpoint-recovery/recovery").iterdir())
    check(len(histories) == 1, "one bounded Recovery history")
    metadata = read(histories[0] / "history.json")
    by_sequence = {row["sequence"]: row for row in metadata["checkpoints"]}
    for event in proof["verified_events"]:
        check(event["canonical_payload_exact"] and event["fresh_restore_exact"] and event["schema"] == 56,
              "actual Recovery event proof")
        if event["sequence"] in by_sequence:
            payload = histories[0] / by_sequence[event["sequence"]]["filename"]
            check(payload.read_bytes() == (directory / (event["label"] + ".save.json")).read_bytes(),
                  "retained actual Recovery payload matches canonical manual event")
    return report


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
    root = repo / ".local/agri-mac16" / ("ctest-paid-city-" + uuid.uuid4().hex)
    executable = args.executable.resolve(strict=True)
    guards = {path: source(path) for path in [*files, executable]}
    creator, replay = root / "creator", root / "replay"
    for destination, extra in ((creator, []), (replay, ["--replay", str(creator)])):
        try:
            result = subprocess.run([str(executable), "--data", str(args.data.resolve()), "--output", str(destination), *extra],
                                    cwd=repo, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=840)
        finally:
            check(guards == {path: source(path) for path in [*files, executable]},
                  "source/executable bytes/mode/mtime changed during actual-source process")
        check(result.returncode == 0, result.stdout)
    first, second = audit(creator, False), audit(replay, True)
    check((creator / "plan.json").read_bytes() == (replay / "plan.json").read_bytes() and
          (creator / "commands.json").read_bytes() == (replay / "commands.json").read_bytes(),
          "independent paid setup/control/order commands differ")
    for checkpoint in first["checkpoints"]:
        check((creator / checkpoint["file"]).read_bytes() == (replay / checkpoint["file"]).read_bytes(),
              "independent process entire canonical checkpoint differs")
    check(guards == {path: source(path) for path in [*files, executable]}, "source/executable bytes/mode/mtime changed")
    (root / "result.json").write_text(json.dumps({"status": "PASS", "rule": 40, "schema": 56,
        "both_grade5_alternatives": True, "actual_house_consumption": True, "continuation_ticks": 12000,
        "canonical_checkpoints_per_process": len(first["checkpoints"]), "separate_process_exact": True,
        "source_unchanged": True, "native_metal": "NOT_RUN", "human_acceptance": "NOT_RUN"}, indent=2) + "\n")
    print("PASS: paid actual-source Salt/Spices city, both Grade5 alternatives, 11 checkpoints, Recovery and two exact12k processes", root)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
