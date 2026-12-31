#!/usr/bin/env python3
"""Verify one actual pinned texture API owner plus approved numeric queries."""
import pathlib,subprocess,sys
if len(sys.argv) not in (5,6,7,8) or any(x not in ("--slab","--shared-stage","--dxt") for x in sys.argv[5:]):raise SystemExit("usage: verify_xbox_pbgl_cache_owner.py LLVM_NM BASE CANDIDATE MAP [--slab] [--shared-stage] [--dxt]")
nm,base,new,mapfile=sys.argv[1:5];slab="--slab" in sys.argv[5:];shared_stage="--shared-stage" in sys.argv[5:]
if shared_stage and not slab:raise SystemExit("shared stage requires slab")
dxt="--dxt" in sys.argv[5:]
if dxt and not shared_stage:raise SystemExit("DXT requires exact staged owner")
def symbols(path):
    return {v[2]:v[1] for line in subprocess.check_output([nm,"-g","--defined-only",path],text=True).splitlines()
            if len(v:=line.split())==3 and v[1] in ("T","D","B")}
expected=symbols(base)
if len(expected)!=23:raise SystemExit("unexpected baseline texture API")
expected.update({"_duke_pbgl_owner_physical":"T","_duke_pbgl_owner_absent":"T","_duke_xbox_texture_census":"D"})
if slab:expected.update({"_duke_pbgl_owner_storage":"T","_duke_pbgl_small_request":"T"})
if shared_stage:expected.update({"_duke_pbgl_stage_borrow":"T","_duke_pbgl_stage_borrow_info":"T","_duke_pbgl_stage_borrow_release":"T"})
if dxt:expected.update({"_duke_pbgl_dxt_begin":"T","_duke_pbgl_dxt_info":"T","_duke_pbgl_dxt_update":"T","_duke_pbgl_dxt_upload":"T"})
if symbols(new)!=expected:raise SystemExit("unexpected texture cache API")
owner=pathlib.Path(new).name
rows=[x.split() for x in pathlib.Path(mapfile).read_text().splitlines()]
for symbol in expected:
    hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
    if hits!=[owner]:raise SystemExit(f"wrong texture owner {symbol}: {hits}")
print(f"PASS exact original 23 texture symbols, {len(expected)-23} added cache and census definitions; one owner")
