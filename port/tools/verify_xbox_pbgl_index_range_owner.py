#!/usr/bin/env python3
"""Verify all original owner functions/imports plus the single checked range export."""
import pathlib,subprocess,sys
if len(sys.argv)!=5:raise SystemExit("usage: VERIFY LLVM_NM ORIGINAL COFF MAP")
nm,base,new,mapfile=sys.argv[1:]
def defs(p):
    return {r[2]:r[1] for l in subprocess.check_output([nm,"-g","--defined-only",p],text=True).splitlines() if len(r:=l.split())==3 and r[1] in ("T","B","D")}
def und(p):
    return {r[1] for l in subprocess.check_output([nm,"-u",p],text=True).splitlines() if len(r:=l.split())==2 and r[0]=="U"}
expected=defs(base);assert len(expected)==10
expected["_duke_pbgl_draw_elements16_range"]="T"
assert defs(new)==expected and und(base)==und(new)
owner=pathlib.Path(new).name
rows=[r.split() for r in pathlib.Path(mapfile).read_text().splitlines()]
for name in expected:
    assert [r[-1] for r in rows if len(r)>=4 and r[1]==name]==[owner],name
print("PASS all 10 original array symbols plus one checked range export, exact imports and one linked owner")
