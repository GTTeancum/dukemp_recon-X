#!/usr/bin/env python3
"""Generated pinned Xbox USB copies: keep read cadence independent of endpoint descriptor."""
import hashlib
import pathlib
import subprocess
import sys

SDK="112f0f4a52076a6db1f8f67c6ca7b118cc9341e9"
HID="ef0d3672c68e2246b1c043b3f42845b39bb1970d6c8fee71013721e67b11ac05"
OHCI="bc44f7722ab77c3fdaac858d98f772c80e20288df1da530ae66826f3264fcfb0"
HEADER="b1c429dc1c519659dee41d472cda3007ee1a2f9c8f8bfcc640510930fa2832b0"

def check(data,expected,name):
    if hashlib.sha256(data).hexdigest()!=expected:
        raise SystemExit("unexpected "+name)

def once(data,old,new):
    if data.count(old)!=1:
        raise SystemExit("unexpected pinned source anchor")
    return data.replace(old,new,1)

def generate(sdk,header):
    if subprocess.check_output(["git","-C",str(sdk),"rev-parse","HEAD"],text=True).strip()!=SDK:
        raise SystemExit("unexpected SDK revision")
    usb=sdk/"lib/usb/libusbohci"
    h=(usb/"src_hid/hid_core.c").read_bytes()
    o=(usb/"src_core/ohci.c").read_bytes()
    check(h,HID,"HID source");check(o,OHCI,"OHCI source");check(header,HEADER,"shared interval policy")
    h=once(h,b'#include "usbh_hid.h"\n',b'#include "usbh_hid.h"\n\n'
           b'/* DukeMP generated Xbox scheduling alteration; original license above. */\n'+header)
    h=once(h,b'    //No need to saturate endpoint with requests. Keep time for outgoing writes too\n    ep->bInterval *= 2;\n',
           b'    /* Keep time for outgoing writes without modifying the descriptor. */\n'
           b'    utr->interval = duke_xbox_hid_read_interval(ep->bInterval);\n')
    o=once(o,b'#include "ohci.h"\n',b'#include "ohci.h"\n\n'
           b'/* DukeMP generated Xbox scheduling alteration; original license above. */\n'+header)
    first=o.index(b"static int ohci_int_xfer(UTR_T *utr)\n{")
    last=o.index(b"static int ohci_iso_xfer(UTR_T *utr)\n{",first)
    body=o[first:last]
    body=once(body,b"    ied = get_int_tree_head_node(ep->bInterval);",
              b"    const uint8_t interval = duke_xbox_ohci_interrupt_interval(ep->bInterval, utr->interval);\n"
              b"    ied = get_int_tree_head_node(interval);")
    body=once(body,b"ed->bInterval = ep->bInterval;",
              b"ed->bInterval = interval;")
    return h,o[:first]+body+o[last:]

if len(sys.argv)!=4:
    raise SystemExit("usage: prepare_xbox_usb_interval.py NXDK POLICY_HEADER NEW_OUT_DIR")
sdk=pathlib.Path(sys.argv[1]).resolve()
header=sys.stdin.buffer.read() if sys.argv[2]=="-" else pathlib.Path(sys.argv[2]).read_bytes()
hid,ohci=generate(sdk,header)
# stdout-only mode permits source/target compile checks in read-only workspaces.
if sys.argv[3] in ("--hid","--ohci"):
    sys.stdout.buffer.write(hid if sys.argv[3]=="--hid" else ohci)
else:
    out=pathlib.Path(sys.argv[3])
    out.mkdir(parents=True,exist_ok=False)
    for name,data in (("hid_core.c",hid),("ohci.c",ohci)):
        (out/name).write_bytes(data)
        print(hashlib.sha256(data).hexdigest(),name)
