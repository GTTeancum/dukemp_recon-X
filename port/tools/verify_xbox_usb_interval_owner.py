#!/usr/bin/env python3
"""Verify exact pinned Xbox USB scheduling object owners, not device behavior."""
import pathlib
import subprocess
import sys

if len(sys.argv)!=4:
    raise SystemExit("usage: verify_xbox_usb_interval_owner.py LLVM_NM NXDK BUILD_OUT")
nm,sdk,out=sys.argv[1:];sdk=pathlib.Path(sdk).resolve();out=pathlib.Path(out).resolve()
if subprocess.check_output(["git","-C",str(sdk),"rev-parse","HEAD"],text=True).strip()!="112f0f4a52076a6db1f8f67c6ca7b118cc9341e9":
    raise SystemExit("unexpected SDK revision")
usb=sdk/"lib/usb/libusbohci"
rows=[line.split() for line in (out/"main.map").read_text().splitlines()]
def sets(p):
    defs=set();undef=set();constants=set()
    for line in subprocess.check_output([nm,"-g",str(p)],text=True).splitlines():
        v=line.split()
        if len(v)==3 and v[1] in ("T","B","D"):defs.add((v[1],v[2]))
        if len(v)==2 and v[0]=="U":undef.add(v[1])
        if len(v)==3 and v[1]=="R":constants.add(v[2])
    return defs,undef,constants
for rel,candidate,counts in (("src_hid/hid_core.obj","xbox_hid_interval.obj",(12,11,11)),
                             ("src_core/ohci.obj","xbox_ohci_interval.obj",(6,18,3))):
    baseline=sets(usb/rel);new=sets(out/"src"/candidate)
    if baseline!=new or tuple(map(len,new))!=counts:
        raise SystemExit("USB symbol contract changed")
    for kind,symbol in new[0]:
        hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
        if hits!=[candidate]:
            raise SystemExit(f"wrong USB owner {symbol}: {hits}")
    leaf=pathlib.Path(rel).name
    if any(v and v[-1].split(":")[-1]==leaf for v in rows):
        raise SystemExit("old SDK owner linked")
print("PASS 18 exact public HID/OHCI exports and all imports/constant symbols unchanged")
