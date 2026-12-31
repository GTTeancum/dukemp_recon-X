#!/usr/bin/env python3
"""Current exact mixer, existing detached app CPU/device fixtures only."""
import hashlib,pathlib,sys
SOURCE="8395953da16b8c43dddfd5412b66ee157b08619db4afd78bdf74cc3bbaf4faad"
CPU="9b13fbfe52697f4dcf5e46a13827f5024587a26a879648c5d23e71bd2ca6f09b"
DEVICE="a132c3feaffe9bf4ab76d9d3975fe80b0446fd0b757d26c8153294a22a2c4814"
def exact(path,sha):
    data=pathlib.Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest()!=sha:raise SystemExit("unexpected exact approved fixture/source")
    return data
def once(data,old,new):
    if data.count(old)!=1:raise SystemExit("unexpected exact app fixture anchor")
    return data.replace(old,new,1)
if len(sys.argv)!=5 or sys.argv[3] not in ("cpu","device"):
    raise SystemExit("usage: prepare_xbox_audio_s16_app_fixture.py PACKED_128_CPP APPROVED_INC cpu|device NEW_CPP")
mode=sys.argv[3]
src=exact(sys.argv[1],SOURCE)
f=exact(sys.argv[2],CPU if mode=="cpu" else DEVICE)
if mode=="cpu":
    f=once(f,b"r.min_sample>=r.lower+128*1024u",b"r.min_sample>=r.lower+64*1024u")
    f=once(f,b"test(0,0,0,&request,&device,256u<<10)",b"test(0,0,0,&request,&device,128u<<10)")
    f=once(f,b"cycle(r.row[0],512u<<10)",b"cycle(r.row[0],256u<<10)")
    f=once(f,b"cycle(r.row[1],256u<<10)",b"cycle(r.row[1],128u<<10)")
    f=once(f,b"    // Keep failed or timed-out worker-owned state intact for diagnosis.\n",
        b"""    if(ok) {
        const auto &a=r.row[0],&b=r.row[1];
        ok=a.before>=a.owned&&b.before>=b.owned&&a.before-a.owned==64u&&
           b.before-b.owned==32u&&a.after==a.before&&b.after==b.before;
        if(ok)++r.checks;else r.hold=6;
    }
    // Keep failed or timed-out worker-owned state intact for diagnosis.
""")
else:
    f=once(f,b"selector changed to 256 KiB",b"selector changed to 128 KiB")
    f=once(f,b"r.upper-r.lower==256u*1024u&&\n           r.stack_size==256u*1024u&&r.margin>=128u*1024u",
        b"r.upper-r.lower==128u*1024u&&\n           r.stack_size==128u*1024u&&r.margin>=64u*1024u")
guard=b"""
#if !defined(DUKEMP_XBOX_AUDIO_PACKED_S16) || (DUKEMP_XBOX_AUDIO_PACKED_S16 != 0 && DUKEMP_XBOX_AUDIO_PACKED_S16 != 1)
#error "explicit packed S16 fixture arm 0 or 1 required"
#endif
"""
with pathlib.Path(sys.argv[4]).open("xb") as o:o.write(src+guard+f)
print("exact isolated packed app fixture",hashlib.sha256(src+guard+f).hexdigest())
