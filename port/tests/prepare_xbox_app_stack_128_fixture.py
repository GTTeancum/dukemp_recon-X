#!/usr/bin/env python3
"""Create isolated 128 KiB app playback stack qualification source.
Exact approved app mixer and detached synthetic tests only; no decoder or
primary stack change, no actual game/audio content, no SDK device changes.
"""
import hashlib,pathlib,sys
SRC="1e828628a375d0c7724d1ccae7d40daeda6477b088d2e6a6b3891962d201d82a"
CPU="9b13fbfe52697f4dcf5e46a13827f5024587a26a879648c5d23e71bd2ca6f09b"
DEVICE="a132c3feaffe9bf4ab76d9d3975fe80b0446fd0b757d26c8153294a22a2c4814"
def exact(p,sha):
    b=pathlib.Path(p).read_bytes()
    if hashlib.sha256(b).hexdigest()!=sha:raise ValueError("unexpected exact app qualification source")
    return b
def once(b,a,c):
    if b.count(a)!=1:raise ValueError("ambiguous stack qualification anchor")
    return b.replace(a,c,1)
def generate(src,fixture,mode):
    if hashlib.sha256(src).hexdigest()!=SRC:raise ValueError("unexpected exact approved source")
    # Private candidate selector only; existing callback identity and all
    # negotiated format/stream/capture/default-stack guards are unchanged.
    src=once(src,b"// The actual app-owned playback callback has been independently qualified on\n// real 256 KiB SDL worker stacks. All other SDK callback/stream owners keep\n// the pinned library's original stack sizing policy.\n",
        b"// Detached candidate ONLY: test 128 KiB app playback callback stack.\n// All other SDK callback/stream owners keep their original sizing policy.\n")
    src=once(src,b"    return 256u<<10;\n}\n#else",b"    return 128u<<10;\n}\n#else")
    if mode=="cpu":
        if hashlib.sha256(fixture).hexdigest()!=CPU:raise ValueError("unexpected CPU fixture")
        fixture=once(fixture,b"r.min_sample>=r.lower+128*1024u",b"r.min_sample>=r.lower+64*1024u")
        fixture=once(fixture,b"test(0,0,0,&request,&device,256u<<10)",b"test(0,0,0,&request,&device,128u<<10)")
        fixture=once(fixture,b"cycle(r.row[0],512u<<10)",b"cycle(r.row[0],256u<<10)")
        fixture=once(fixture,b"cycle(r.row[1],256u<<10)",b"cycle(r.row[1],128u<<10)")
        fixture=once(fixture,b"    // Keep failed or timed-out worker-owned state intact for diagnosis.\n",
          b"""    if(ok) {
        const auto &a=r.row[0],&b=r.row[1];
        ok=a.before>=a.owned&&b.before>=b.owned&&a.before-a.owned==64u&&
           b.before-b.owned==32u&&a.after==a.before&&b.after==b.before;
        if(ok)++r.checks;else r.hold=6;
    }
    // Keep failed or timed-out worker-owned state intact for diagnosis.
""")
    elif mode=="device":
        if hashlib.sha256(fixture).hexdigest()!=DEVICE:raise ValueError("unexpected sustained fixture")
        fixture=once(fixture,b"selector changed to 256 KiB",b"selector changed to 128 KiB")
        fixture=once(fixture,b"r.upper-r.lower==256u*1024u&&\n           r.stack_size==256u*1024u&&r.margin>=128u*1024u",b"r.upper-r.lower==128u*1024u&&\n           r.stack_size==128u*1024u&&r.margin>=64u*1024u")
    else:raise ValueError("unknown mode")
    return src+fixture
if __name__=="__main__":
    if len(sys.argv)!=5:raise SystemExit("usage: prepare_xbox_app_stack_128_fixture.py APPROVED_MIX_CPP APPROVED_INC cpu|device NEW_CPP_OR_DASH")
    out=generate(exact(sys.argv[1],SRC),exact(sys.argv[2],CPU if sys.argv[3]=="cpu" else DEVICE),sys.argv[3])
    if sys.argv[4]=="-":sys.stdout.buffer.write(out)
    else:
        with pathlib.Path(sys.argv[4]).open("xb") as f:f.write(out)
