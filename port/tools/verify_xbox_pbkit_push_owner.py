#!/usr/bin/env python3
"""Verify exact public PBKit owner symbols and unchanged imports."""
import pathlib
import subprocess
import sys

def verify(nm, base, new, mapfile, fixture=False):
    def symbols(path):
        return {v[2]:v[1] for line in subprocess.check_output([nm,"-g","--defined-only",str(path)],text=True).splitlines()
                if len(v:=line.split())==3 and v[1] in ("T","D","B")}
    def undefined(path):
        return {v[1] for line in subprocess.check_output([nm,"-u",str(path)],text=True).splitlines()
                if len(v:=line.split())==2 and v[0]=="U"}
    expected=symbols(base)
    imports=undefined(base)
    if len(expected)!=32 or len(imports)!=36:
        raise SystemExit("unexpected original PBKit API")
    expected.update({"_duke_pbkit_push_highwater":"D"})
    if fixture:
        expected["_duke_pbkit_push_allocation_bytes"]="T"
        imports.add("__imp__MmQueryAllocationSize@4")
    if symbols(new)!=expected or undefined(new)!=imports:
        raise SystemExit("unexpected candidate PBKit owner API/imports")
    rows=[line.split() for line in pathlib.Path(mapfile).read_text().splitlines()]
    name=pathlib.Path(new).name
    for symbol in expected:
        hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
        if hits!=[name]:raise SystemExit(f"wrong PBKit owner {symbol}: {hits}")
    print("PASS exact PBKit owner",len(expected),"symbols;",len(imports),"imports")

if __name__=="__main__":
    if len(sys.argv) not in (5,6) or (len(sys.argv)==6 and sys.argv[5]!="--allocation-fixture"):
        raise SystemExit("usage: verify_xbox_pbkit_push_owner.py NM BASE NEW MAP [--allocation-fixture]")
    verify(*sys.argv[1:5],len(sys.argv)==6)
