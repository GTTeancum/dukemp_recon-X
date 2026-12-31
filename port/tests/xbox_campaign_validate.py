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
PHASES = {"new_game", "entered", "playable", "objective", "exit", "arrival", "credits", "menu", "save", "resume"}


def req(ok, msg):
    if not ok:
        raise ValueError(msg)


def exactint(x):
    return type(x) is int


def digest(s):
    return isinstance(s, str) and re.fullmatch(r"[0-9a-f]{64}", s) is not None


def valid_save_path(path):
    # Bounded ordinary slot name; internal ASCII spaces are valid.
    return isinstance(path, str) and re.fullmatch(
        r"save/[A-Za-z0-9_-](?:[A-Za-z0-9_ -]{0,46}[A-Za-z0-9_-])?\.sav", path) is not None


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
    storage_inputs, quit_ids, resume_periods = set(), set(), set()
    passed = last_input = last_used = last_exit_input = resumes = resume_control = 0
    last_time = -1
    blocked = closed = current_hdd = current_attachment = next_entry = None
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

    def linked_json(ref, fields):
        artifact(root, ref)
        data = json.loads((root / ref['path']).read_text(encoding='utf-8'))
        req(isinstance(data, dict) and all(type(data.get(k)) is type(v) and data[k] == v
            for k, v in fields.items()), 'storage receipt binding')
        return data

    def visible_playable(o):
        req(o.get('frame') is not None and all(o['source'].get(k) is True for k in
            ('player_alive', 'hud_visible', 'controls_ready')), 'missing visible playable state')
        n = o['native']
        req(n.get('pool_valid') is True and exactint(n.get('available_pages'))
            and n['available_pages'] > 0 and exactint(n.get('frame_count'))
            and n['frame_count'] > 0, 'missing playable pool/frame receipt')

    def state_snapshot(o):
        visible_playable(o)
        s = o['source'].get('storage_state')
        req(o['source'].get('storage_state_complete') is True and isinstance(s, dict)
            and set(s) == {'checkpoint', 'health', 'ammo', 'objectives'}, 'incomplete storage state')
        req(isinstance(s['checkpoint'], str) and s['checkpoint'].strip()
            and exactint(s['health']) and s['health'] > 0, 'unobserved checkpoint/health')
        for k in ('ammo', 'objectives'):
            req(isinstance(s[k], dict) and all(isinstance(a, str) and a.strip()
                and exactint(b) and b >= 0 for a, b in s[k].items()), 'invalid observed ' + k)
        req(bool(s['ammo']), 'ammo counters not observed')
        artifact(root, o.get('state_receipt'))
        return o['map'], o['ordinal'], s

    def save_file(r, file_key, meta_key):
        path, size, a = r.get('save_path'), r.get('save_size'), r.get(file_key)
        req(valid_save_path(path)
            and exactint(size) and size > 0, 'exact named nonempty test save required')
        sha = artifact(root, a)
        req((root / a['path']).stat().st_size == size, 'actual save artifact size')
        m = linked_json(r.get(meta_key), {'kind': 'save-file', 'run_id': run,
            'hdd_id': current_hdd, 'save_path': path, 'size': size, 'sha256': sha, 'stable': True})
        req(isinstance(m.get('last_write'), str) and m['last_write'].strip(), 'save write metadata absent')
        return path, size, sha, r[meta_key]['path']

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
            hdd, att = r.get('hdd_id'), r.get('hdd_attachment_receipt')
            if hdd is not None or att is not None:
                req(isinstance(hdd, str) and hdd.strip(), 'test HDD identity missing')
                linked_json(att, {'kind': 'hdd-attachment', 'run_id': rid, 'hdd_id': hdd})
            if run is None:
                req(r.get("start") == "new_game" and r.get("storage") == "fresh_test", "must start original New Game")
                build, difficulty, first_run = b, r["difficulty"], rid
            else:
                req(passed < 80 and pending is None and b == build and r['difficulty'] == difficulty, 'same campaign build/difficulty')
                sid, cold = r.get('previous_save_id'), r.get('cold_start')
                req(r.get('start') == 'load_from_previous' and r.get('storage') == 'verified_save'
                    and sid in saves and closed is not None and closed['save_id'] == sid, 'missing linked clean quit/save')
                sv = saves[sid]
                req(sv['run'] == run and sv['ordinal'] == passed + 1 and hdd == current_hdd == sv['hdd_id']
                    and att['path'] != current_attachment, 'wrong resume route/HDD attachment')
                req(isinstance(cold, dict) and cold.get('prior_quit_id') == closed['id']
                    and cold.get('fresh_lifecycle') is True and cold.get('original_entry') is True
                    and cold.get('hdd_sha256') == closed['hdd_sha256'], 'cold original restart not proven')
                linked_json(cold.get('lifecycle_receipt'), {'kind':'cold-entry','run_id':rid,'hdd_id':hdd,'prior_quit_id':closed['id'],'fresh_lifecycle':True,'original_entry':True})
                req(cold['lifecycle_receipt']['path'] != closed['lifecycle_path'], 'reused prior quit receipt')
                linked_json(cold.get('disk_receipt'), {'kind': 'hdd-prelaunch',
                    'run_id': rid, 'hdd_id': hdd, 'sha256': closed['hdd_sha256'], 'quiescent': True})
                req(cold['disk_receipt']['path'] != closed['disk_path'], 'reused HDD receipt')
                pending = sid
                closed = None
            current_hdd, current_attachment = hdd, None if att is None else att['path']
            run = rid
            runs.add(rid)
            last_time = -1
            continue
        req(run is not None and r.get("run_id") == run, "record outside current run")
        req(closed is None, 'record after clean quit without cold restart')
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
            req(ordinal == passed + 1, 'observation not current route')
            if phase == "arrival":
                req(ordinal < len(rows) and r.get("map") == rows[ordinal - 1]["next_map"], "arrival destination mismatch")
            else:
                req(r.get("map") == rows[ordinal - 1]["map"] or (phase in {"new_game", "menu"} and r.get("map") in {None, "menu"}), "observed map mismatch")
            req(isinstance(r.get("source"), dict) and isinstance(r.get("native"), dict), "actual state fields")
            artifact(root, r.get("source_receipt"))
            if r.get("frame") is not None:
                artifact(root, r["frame"])
            req(exactint(r.get("input_seq_end")) and 0 <= r["input_seq_end"] <= last_input, "observation input reference")
            observations[oid] = r
            obs_order[oid] = record_index
        elif typ == 'save':
            sid, ordinal, seq = r.get('id'), r.get('ordinal'), r.get('input_seq')
            req(pending is None and isinstance(sid, str) and sid and sid not in saves
                and exactint(ordinal) and ordinal == passed + 1 and 2 <= ordinal <= 80
                and isinstance(current_hdd, str) and current_attachment is not None, 'save requires active playable route and attached test HDD')
            o0 = obs(r.get('state_before'), ordinal, 'playable')
            o = obs(r.get('observation'), ordinal, 'save')
            req(o0['run_id'] == o['run_id'] == run and before(o0, o)
                and observed_input(seq) and inputs[seq]['run_id'] == run
                and max(last_used, o0['input_seq_end']) < seq <= o['input_seq_end']
                and seq not in storage_inputs and o['source'].get('save_ok') is True, 'genuine save action evidence')
            state = state_snapshot(o)
            prior = state_snapshot(o0)
            req(prior[:2] == state[:2] and all(prior[2][k] == state[2][k] for k in ('health', 'ammo', 'objectives'))
                and o0['state_receipt']['path'] != o['state_receipt']['path'],
                'save pre/post state mismatch or stale receipt')
            if prior[2]['checkpoint'] != state[2]['checkpoint']:
                # Original quicksave may create a new checkpoint in the screenshot callback.
                # Only a separately captured and bound source transition permits that one change.
                ref = r.get('checkpoint_transition_receipt')
                linked_json(ref, {'kind': 'source-checkpoint-transition', 'run_id': run,
                    'hdd_id': current_hdd, 'save_id': sid, 'ordinal': ordinal, 'map': o['map'],
                    'input_seq': seq, 'before_observation': o0['id'], 'after_observation': o['id'],
                    'before_checkpoint': prior[2]['checkpoint'], 'after_checkpoint': state[2]['checkpoint'],
                    'before_state_sha256': o0['state_receipt']['sha256'], 'after_state_sha256': o['state_receipt']['sha256'],
                    'before_source_sha256': o0['source_receipt']['sha256'], 'after_source_sha256': o['source_receipt']['sha256'],
                    'source_checkpoint_created': True})
                req(o0['state_receipt']['sha256'] != o['state_receipt']['sha256']
                    and ref['path'] not in {o0['state_receipt']['path'], o['state_receipt']['path'],
                        o0['source_receipt']['path'], o['source_receipt']['path']},
                    'checkpoint transition requires independent actual receipt/state')
            else:
                req('checkpoint_transition_receipt' not in r, 'unexpected checkpoint identity change receipt')
            path, size, sha, meta = save_file(r, 'save_artifact', 'save_metadata_receipt')
            saves[sid] = {'ordinal': ordinal, 'map': o['map'], 'sha': sha, 'run': run,
                'hdd_id': current_hdd, 'path': path, 'size': size, 'meta': meta,
                'artifact_path': r['save_artifact']['path'], 'state': state, 'state_path': o['state_receipt']['path'], 'input_seq': seq, 'end_input': o['input_seq_end']}
            storage_inputs.add(seq)
        elif typ == 'clean_quit':
            sid, qid, seq = r.get('save_id'), r.get('id'), r.get('input_seq')
            req(pending is None and isinstance(qid, str) and qid and qid not in quit_ids
                and sid in saves and saves[sid]['run'] == run
                and saves[sid]['ordinal'] == passed + 1 and saves[sid]['hdd_id'] == current_hdd,
                'quit not linked to active saved route/HDD')
            req(observed_input(seq) and inputs[seq]['run_id'] == run
                and seq > saves[sid]['end_input'] and seq == last_input and seq not in storage_inputs
                and r.get('original_quit') is True and r.get('clean_stop') is True,
                'actual original clean quit not proven')
            artifact(root, r.get('source_receipt'))
            linked_json(r.get('lifecycle_receipt'), {'kind':'clean-quit','run_id':run,'hdd_id':current_hdd,'quit_id':qid,'clean_stop':True})
            req(r['source_receipt']['path'] != r['lifecycle_receipt']['path'], 'source quit and lifecycle proof must be separate')
            hsha = r.get('hdd_sha256')
            req(digest(hsha), 'quiescent HDD digest missing')
            linked_json(r.get('disk_receipt'), {'kind': 'hdd-quiescent', 'run_id': run,
                'hdd_id': current_hdd, 'sha256': hsha, 'quiescent': True})
            closed = {'id': qid, 'save_id': sid, 'hdd_sha256': hsha,
                'lifecycle_path': r['lifecycle_receipt']['path'], 'disk_path': r['disk_receipt']['path']}
            quit_ids.add(qid)
            storage_inputs.add(seq)
        elif typ == 'load':
            sid, seq, cseq = r.get('save_id'), r.get('input_seq'), r.get('control_input_seq')
            req(pending is not None and sid == pending, 'load not linked to preceding cold segment')
            sv = saves[sid]
            o = obs(r.get('observation'), sv['ordinal'], 'resume')
            c = obs(r.get('control_observation'), sv['ordinal'], 'playable')
            req(o['run_id'] == c['run_id'] == run and o['map'] == sv['map']
                and o['source'].get('load_ok') is True and r.get('save_sha256') == sv['sha']
                and observed_input(seq) and inputs[seq]['run_id'] == run
                and last_used < seq <= o['input_seq_end'] and seq not in storage_inputs,
                'genuine linked original load input missing')
            path, size, sha, meta = save_file(r, 'loaded_save_artifact', 'load_metadata_receipt')
            req((path, size, sha) == (sv['path'], sv['size'], sv['sha'])
                and meta != sv['meta'] and r['loaded_save_artifact']['path'] != sv['artifact_path'],
                'independent same named file readback not proven')
            req(state_snapshot(o) == sv['state'] and o['state_receipt']['path'] != sv['state_path'], 'cold restored state mismatch or stale receipt')
            req(before(o, c) and observed_input(cseq) and inputs[cseq]['run_id'] == run
                and o['input_seq_end'] < cseq <= c['input_seq_end'] and cseq not in storage_inputs
                and c['source'].get('control_response') is True, 'actual post-load control response not proven')
            visible_playable(c)
            req(c['frame']['sha256'] != o['frame']['sha256'], 'resumed control reused same frame')
            storage_inputs.update((seq, cseq))
            resume_control = cseq
            pending = None
            resumes += 1
            resume_periods.add('e08' if sv['map'].startswith('e08') else 'before-e08')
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
            if ordinal == 1:
                entered = obs(r.get("entered_observation"), ordinal, "entered")
            else:
                req(r.get("entered_observation") == next_entry, "entry not linked to preceding actual arrival")
                entered = obs(next_entry, ordinal - 1, "arrival")
                req(entered["map"] == row["map"], "preceding arrival map mismatch")
            req(entered["source"].get("loaded") is True, "source world/route entry not observed")
            kind = row["exit_kind"]
            e = obs(r.get("exit_observation"), ordinal, "credits" if kind == "credits" else "exit")
            req(before(entered, e) and e["run_id"] == run and e["source"].get("transition_kind") == kind
                and e["source"].get("next_map") == row["next_map"] and r.get("observed_next_map") == row["next_map"], "actual transition not proven")
            if kind != "intro":
                p = obs(r.get("playable_observation"), ordinal, "playable")
                req(p["run_id"] == run and before(entered, p) and before(p, e) and all(p["source"].get(k) is True for k in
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
            arrival = None
            if kind != "credits":
                arrival = obs(r.get("arrival_observation"), ordinal, "arrival")
                s = arrival["source"]
                req(before(e, arrival) and arrival["run_id"] == run
                    and arrival["map"] == row["next_map"]
                    and s.get("loaded") is True and s.get("connected") is True,
                    "actual connected destination arrival not proven")
                visible_playable(arrival)
                if kind == "change":
                    name = s.get("arrival_checkpoint_name")
                    req(s.get("arrival_checkpoint_confirmed") is True
                        and s.get("arrival_checkpoint_map") == row["next_map"]
                        and isinstance(name, str) and "\x00" not in name and len(name.encode("utf-8")) <= 63,
                        "actual destination checkpoint not proven")
                if kind != "intro":
                    req(arrival["native"]["frame_count"] > p["native"]["frame_count"]
                        and arrival["frame"]["sha256"] != p["frame"]["sha256"],
                        "destination arrival reused earlier playable frame")
            else:
                req("arrival_observation" not in r, "final credits cannot have a next-map arrival")
                m = obs(r.get("menu_observation"), ordinal, "menu")
                req(e["source"].get("credits_finished") is True and e.get("frame") is not None, "final credits not observed")
                req(before(e, m) and m["run_id"] == run and m["source"].get("mode") == 6
                    and m["source"].get("visible") is True and m.get("frame") is not None, "no genuine return to main menu")
            rr = r.get("input_seq_range")
            req(isinstance(rr, list) and len(rr) == 2 and all(exactint(x) for x in rr), "control range shape")
            a, b = rr
            req(max(last_used, last_exit_input, resume_control) < a <= b <= last_input, "reused/unobserved control range")
            req(any(i not in storage_inputs and observed_input(i) and inputs[i]["run_id"] == run for i in range(a, b + 1)), "no guest-observed non-storage control in range")
            req(b <= e["input_seq_end"], "control after observed exit")
            if ordinal == 1:
                req(a <= n["input_seq_end"] <= entered["input_seq_end"], "New Game control not observed before world entry")
            last_used = b
            last_exit_input = (arrival or e)["input_seq_end"]
            next_entry = None if arrival is None else arrival["id"]
            passed += 1
            blocked = None
        else:
            raise ValueError("unknown record type: " + str(typ))
    complete = passed == 80 and pending is None and closed is None and resumes >= 2 and resume_periods == {"before-e08","e08"} and not failed and blocked is None
    return {"schema": "dukemp-xbox-campaign-validation-v1", "fixture": fixture,
            "accepted": complete and not fixture, "complete_shape": complete,
            "passed": passed, "required": 80, "runs": len(runs), "verified_resumes": resumes,
            "blocker": blocked, "failed": failed, "verified_resume_periods": sorted(resume_periods),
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
