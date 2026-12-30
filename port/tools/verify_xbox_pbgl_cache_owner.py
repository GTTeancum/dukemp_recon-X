#!/usr/bin/env python3
"""Verify one actual pinned texture API owner plus approved numeric queries."""
import pathlib,subprocess,sys
if len(sys.argv)!=5:raise SystemExit("usage: verify_xbox_pbgl_cache_owner.py LLVM_NM BASE CANDIDATE MAP")
nm,base,new,mapfile=sys.argv[1:]
def symbols(path):
    return {v[2]:v[1] for line in subprocess.check_output([nm,"-g","--defined-only",path],text=True).splitlines()
            if len(v:=line.split())==3 and v[1] in ("T","D","B")}
expected=symbols(base)
if len(expected)!=23:raise SystemExit("unexpected baseline texture API")
expected.update({"_duke_pbgl_owner_physical":"T","_duke_pbgl_owner_absent":"T","_duke_xbox_texture_census":"D"})
if symbols(new)!=expected:raise SystemExit("unexpected texture cache API")
owner=pathlib.Path(new).name
rows=[x.split() for x in pathlib.Path(mapfile).read_text().splitlines()]
for symbol in expected:
    hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
    if hits!=[owner]:raise SystemExit(f"wrong texture owner {symbol}: {hits}")
print("PASS exact original 23 texture symbols, cache queries and numeric census owner")
