#!/usr/bin/env python3
"""Validate ordered actual campaign evidence; never drives or modifies game state."""
import argparse
import hashlib
import json
import math
import re
from collections import Counter
from pathlib import Path

PLAN_SHA = "fa34598216c71e6513c9703789bad3f3f30bdcc1400682ee83ca2b26a130e316"
MODES = {"xemu_usb_hid", "xemu_xid", "native_hid", "native_xid"}
PHASES = {"new_game", "entered", "playable", "objective", "exit", "credits", "menu", "save", "resume"}


def req(ok, msg):
    if not ok:
        raise ValueError(msg)


def exactint(x):
    return type(x) is int


def digest(s):
    return isinstance(s, str) and re.fullmatch(r"[0-9a-f]{64}", s) is not None


def artifact(root, a):
    req(isinstance(a, dict) and isinstance(a.get("path"), str) and digest(a.get("sha256")), "artifact fields")
    rel = Path(a["path"])
    req(not rel.is_absolute() and ".." not in rel.parts, "artifact path")
    p = (root / rel).resolve(strict=True)
    req(p.is_file() and p.is_relative_to(root), "artifact outside evidence root")
    h = hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda: f.read(1024 * 1024), b""):
            h.update(b)
    req(h.hexdigest() == a["sha256"], "artifact digest mismatch: " + str(rel))
    return a["sha256"]


def validate(plan_bytes, records, evidence_root, *, fixture=False):
    req(hashlib.sha256(plan_bytes).hexdigest() == PLAN_SHA, "wrong canonical route plan")
    plan = json.loads(plan_bytes)
    rows = plan["checkpoints"]
    req(len(rows) == 80 and len({r["map"] for r in rows}) == 72, "route extent")
    root = Path(evidence_root).resolve(strict=True)
    runs = set()
    run = first_run = build = difficulty = pending = None
    observations, obs_order, inputs, saves = {}, {}, {}, {}
    storage_inputs = set()
    passed = last_input = last_used = last_exit_input = resumes = 0
    last_time = -1
    blocked = None
    failed = False

    def obs(ref, ordinal, phase=None):
        req(isinstance(ref, str) and ref in observations, "missing observation: " + str(ref))
        o = observations[ref]
        req(o["ordinal"] == ordinal and (phase is None or o["phase"] == phase), "observation scope/phase")
        return o

    def before(a, b):
        return obs_order[a["id"]] < obs_order[b["id"]] and a["input_seq_end"] <= b["input_seq_end"]

    def observed_input(seq):
        return (exactint(seq) and seq in inputs and inputs[seq].get("transport_ack") is True
                and inputs[seq].get("guest_observed") is True)

    for record_index, r in enumerate(records):
        req(isinstance(r, dict), "record must be object")
        typ = r.get("type")
        if typ == "run":
            req(r.get("schema") == "dukemp-xbox-campaign-run-v1" and r.get("plan_sha256") == PLAN_SHA, "run schema/plan")
            req(r.get("fixture", False) is fixture, "fixture and real evidence are separate")
            rid = r.get("run_id")
            req(isinstance(rid, str) and rid and rid not in runs, "run identity")
            b = r.get("build")
            req(isinstance(b, dict) and b.get("mode") == "normal_campaign" and b.get("launch_args") == [], "diagnostic build not accepted")
            req(isinstance(b.get("commit"), str) and re.fullmatch(r"[0-9a-f]{40,64}", b["commit"]) is not None
                and digest(b.get("xbe_sha256")) and digest(b.get("iso_sha256")), "build identity")
            req(r.get("transport") in MODES and exactint(r.get("difficulty")) and 0 <= r["difficulty"] <= 2, "input transport/difficulty")
            if run is None:
                req(r.get("start") == "new_game" and r.get("storage") == "fresh_test", "must start original New Game")
                build, difficulty, first_run = b, r["difficulty"], rid
            else:
                req(passed < 80 and pending is None and b == build and r["difficulty"] == difficulty, "same campaign build/difficulty")
                sid = r.get("previous_save_id")
                req(r.get("start") == "load_from_previous" and r.get("storage") == "verified_save" and sid in saves, "missing genuine previous save")
                req(saves[sid]["run"] == run and saves[sid]["ordinal"] in {passed, passed + 1}, "save not at current route")
                pending = sid
            run = rid
            runs.add(rid)
            last_time = -1
            continue
        req(run is not None and r.get("run_id") == run, "record outside current run")
        if typ == "input":
            seq, tm = r.get("seq"), r.get("monotonic_ms")
            req(exactint(seq) and seq == last_input + 1 and exactint(tm) and tm >= 0 and tm >= last_time, "input order/time")
            ctl, act, code = r.get("control"), r.get("action"), r.get("code")
            req(ctl in {"key", "pad_button", "pad_axis"} and exactint(code) and 0 <= code <= 255, "only native control events")
            req((ctl == "pad_axis" and act == "axis") or (ctl != "pad_axis" and act in {"down", "up"}), "control action")
            if ctl == "pad_axis":
                req(isinstance(r.get("value"), (int, float)) and not isinstance(r["value"], bool)
                    and math.isfinite(r["value"]) and -1 <= r["value"] <= 1, "normalized axis")
            req(type(r.get("transport_ack")) is bool and (r.get("guest_observed") is None or type(r["guest_observed"]) is bool), "input receipt flags")
            if r.get("guest_observed") is True:
                req(r["transport_ack"] is True, "guest input without transport receipt")
                artifact(root, r.get("input_receipt"))
            inputs[seq] = r
            last_input, last_time = seq, tm
        elif typ == "observation":
            oid, ordinal, phase = r.get("id"), r.get("ordinal"), r.get("phase")
            req(isinstance(oid, str) and oid and oid not in observations and exactint(ordinal) and 1 <= ordinal <= 80 and phase in PHASES, "observation identity")
            if phase in {"save", "resume"}:
                req(ordinal in {passed, passed + 1}, "storage observation not current route")
            else:
                req(ordinal == passed + 1, "observation not current route")
            req(r.get("map") == rows[ordinal - 1]["map"] or (phase in {"new_game", "menu"} and r.get("map") in {None, "menu"}), "observed map mismatch")
            req(isinstance(r.get("source"), dict) and isinstance(r.get("native"), dict), "actual state fields")
            artifact(root, r.get("source_receipt"))
            if r.get("frame") is not None:
                artifact(root, r["frame"])
            req(exactint(r.get("input_seq_end")) and 0 <= r["input_seq_end"] <= last_input, "observation input reference")
            observations[oid] = r
            obs_order[oid] = record_index
        elif typ == "save":
            sid, ordinal, seq = r.get("id"), r.get("ordinal"), r.get("input_seq")
            req(pending is None and isinstance(sid, str) and sid and sid not in saves and exactint(ordinal)
                and ordinal in {passed, passed + 1} and 1 <= ordinal <= 80, "save position")
            o = obs(r.get("observation"), ordinal, "save")
            req(o["run_id"] == run and observed_input(seq) and inputs[seq]["run_id"] == run
                and last_used < seq <= o["input_seq_end"] and seq not in storage_inputs and o["source"].get("save_ok") is True, "genuine save action evidence")
            saves[sid] = {"ordinal": ordinal, "map": o["map"], "sha": artifact(root, r.get("save_artifact")), "run": run}
            storage_inputs.add(seq)
        elif typ == "load":
            sid, seq = r.get("save_id"), r.get("input_seq")
            req(pending is not None and sid == pending, "load not linked to preceding segment")
            save = saves[sid]
            o = obs(r.get("observation"), save["ordinal"], "resume")
            req(o["run_id"] == run and o["map"] == save["map"] and o["source"].get("load_ok") is True
                and r.get("save_sha256") == save["sha"] and observed_input(seq) and inputs[seq]["run_id"] == run
                and last_used < seq <= o["input_seq_end"] and seq not in storage_inputs, "genuine linked resume evidence")
            storage_inputs.add(seq)
            pending = None
            resumes += 1
        elif typ == "checkpoint":
            req(pending is None and passed < 80, "checkpoint while resume unverified or after route end")
            ordinal, row = r.get("ordinal"), rows[passed]
            req(exactint(ordinal) and ordinal == passed + 1 and r.get("map") == row["map"], "checkpoint order/map")
            status = r.get("status")
            req(status in {"pass", "held", "fail"}, "checkpoint status")
            if status != "pass":
                reason = r.get("blocker")
                req(isinstance(reason, str) and reason.strip(), "missing blocker")
                blocked = {"ordinal": ordinal, "map": row["map"], "status": status, "reason": reason}
                if status == "fail":
                    failed = True
                continue
            entered = obs(r.get("entered_observation"), ordinal, "entered")
            req(entered["source"].get("loaded") is True, "source world/route entry not observed")
            kind = row["exit_kind"]
            e = obs(r.get("exit_observation"), ordinal, "credits" if kind == "credits" else "exit")
            req(before(entered, e) and e["run_id"] == run and e["source"].get("transition_kind") == kind
                and e["source"].get("next_map") == row["next_map"] and r.get("observed_next_map") == row["next_map"], "actual transition not proven")
            if kind != "intro":
                p = obs(r.get("playable_observation"), ordinal, "playable")
                req(before(entered, p) and before(p, e) and all(p["source"].get(k) is True for k in
                    ("player_alive", "hud_visible", "controls_ready")), "no actual playable state")
                req(p.get("frame") is not None and p["native"].get("pool_valid") is True, "missing frame/pool proof")
                req(exactint(p["native"].get("available_pages")) and p["native"]["available_pages"] > 0
                    and exactint(p["native"].get("frame_count")) and p["native"]["frame_count"] > 0, "missing real memory/frame count")
            if ordinal == 1:
                n = obs(r.get("new_game_observation"), ordinal, "new_game")
                req(n["run_id"] == first_run and before(n, entered) and n["source"].get("action") == "new_game"
                    and n["source"].get("difficulty") == difficulty and n.get("frame") is not None, "normal New Game not observed")
            refs = r.get("objective_observations")
            req(isinstance(refs, list) and all(isinstance(x, str) for x in refs) and len(set(refs)) == len(refs), "objective references")
            counts = Counter()
            for ref in refs:
                o = obs(ref, ordinal, "objective")
                s = o["source"]
                k, c = s.get("objective_kind"), s.get("objective_count", 1)
                req(before(entered, o) and before(o, e) and k in row["objective_type_counts"]
                    and s.get("objective_result") == "completed" and exactint(c) and c > 0, "unrecognized/incomplete objective")
                counts[k] += c
            req(all(counts[k] >= c for k, c in row["objective_type_counts"].items()), "missing required actual objective")
            if kind == "credits":
                m = obs(r.get("menu_observation"), ordinal, "menu")
                req(e["source"].get("credits_finished") is True and e.get("frame") is not None, "final credits not observed")
                req(before(e, m) and m["run_id"] == run and m["source"].get("mode") == 6
                    and m["source"].get("visible") is True and m.get("frame") is not None, "no genuine return to main menu")
            rr = r.get("input_seq_range")
            req(isinstance(rr, list) and len(rr) == 2 and all(exactint(x) for x in rr), "control range shape")
            a, b = rr
            req(max(last_used, last_exit_input) < a <= b <= last_input, "reused/unobserved control range")
            req(any(i not in storage_inputs and observed_input(i) for i in range(a, b + 1)), "no guest-observed non-storage control in range")
            req(b <= e["input_seq_end"], "control after observed exit")
            if ordinal == 1:
                req(a <= n["input_seq_end"] <= entered["input_seq_end"], "New Game control not observed before world entry")
            last_used = b
            last_exit_input = e["input_seq_end"]
            passed += 1
            blocked = None
        else:
            raise ValueError("unknown record type: " + str(typ))
    complete = passed == 80 and pending is None and resumes >= 1 and not failed and blocked is None
    return {"schema": "dukemp-xbox-campaign-validation-v1", "fixture": fixture,
            "accepted": complete and not fixture, "complete_shape": complete,
            "passed": passed, "required": 80, "runs": len(runs), "verified_resumes": resumes,
            "blocker": blocked, "failed": failed,
            "scope": "structural route and evidence integrity; authenticity depends on the actual collector"}


def main():
    ap = argparse.ArgumentParser(description="Check actual ordered Duke Xbox campaign evidence")
    ap.add_argument("--plan", required=True, type=Path)
    ap.add_argument("--events", required=True, type=Path)
    ap.add_argument("--evidence-root", required=True, type=Path)
    a = ap.parse_args()
    try:
        with a.events.open(encoding="utf-8") as f:
            records = [json.loads(line) for line in f if line.strip()]
        result = validate(a.plan.read_bytes(), records, a.evidence_root)
    except (OSError, ValueError, TypeError, KeyError) as e:
        result = {"schema": "dukemp-xbox-campaign-validation-v1", "accepted": False, "error": str(e)}
    print(json.dumps(result, sort_keys=True))
    return 0 if result["accepted"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
