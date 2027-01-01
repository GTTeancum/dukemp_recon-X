"""Offline inclusive QPC attribution from an existing sparse frame-phase receipt.

Explicit returned-frame endpoints are required. This is neither an FPS test
nor exclusive CPU time, and never attributes timing to physical hardware.
"""
import json
from pathlib import Path

MAGIC = (0x454B5544, 0x53414850, 0x314C4758, 0x54504352, 1, 568)
NAMES = ("setup", "input/begin handler", "spawn handler", "server handler",
         "game handler", "UI handler", "end/present handler", "system handler",
         "other handler", "input/begin system", "spawn system", "server system",
         "game system", "UI system", "end/present system", "system system",
         "other system", "hw_frame", "event/cursor tail")


def u64(v, i):
    return v[i] | (v[i + 1] << 32)


def valid(v):
    if (not isinstance(v, list) or len(v) != 142 or
            any(type(x) is not int or not 0 <= x <= 0xffffffff for x in v) or
            tuple(v[:6]) != MAGIC or not v[6] or v[6] & 1 or v[7] != 1 or
            v[8] or not v[9] or v[10:12] != [16, 64] or v[17] != 19 or
            not u64(v, 18) or v[12] != v[13] + v[14] or
            v[15] != v[16] or v[16] != (1 + (v[12] - 1) // 16 if v[12] else 0)):
        return False
    total = u64(v, 24)
    if u64(v, 26) > u64(v, 22):
        return False
    for i in range(19):
        b = 28 + 6*i
        if (v[b+1] > v[b] or u64(v, b+4) > u64(v, b+2) or
                u64(v, b+4) > u64(v, 22)):
            return False
        if i in (0, 17, 18) and (v[b] != v[12] or v[b+1] != v[16]):
            return False
        total += u64(v, b+2)
    return total == u64(v, 20)


def summarize(rows, first, last):
    def hold(reason):
        return {"status": "HOLD", "reason": reason}
    if type(first) is not int or type(last) is not int or first >= last:
        return hold("invalid endpoint scope")
    # Preserve exact snapshots; a scope is not silently rounded.
    points = [(i, r.get("v")) for i, r in enumerate(rows) if isinstance(r, dict)]
    a = [i for i,v in points if isinstance(v,list) and len(v)==142 and v[12]==first]
    b = [i for i,v in points if isinstance(v,list) and len(v)==142 and v[12]==last]
    if len(a)!=1 or len(b)!=1 or a[0]>=b[0]:
        return hold("missing or ambiguous exact endpoints")
    q = [r.get("v") if isinstance(r,dict) else None for r in rows[a[0]:b[0]+1]]
    if not all(valid(v) for v in q):
        return hold("invalid snapshot in scope")
    # Forbid mixing lifecycle, owner thread, frequency, or quit.
    cumulative32 = [6,12,13,14,15,16] + [28+6*i+j for i in range(19) for j in (0,1)]
    cumulative64 = [20,22,24,26] + [28+6*i+j for i in range(19) for j in (2,4)]
    x, y = q[0], q[-1]
    for c, d in zip(q,q[1:]):
        if (c[9:12]!=d[9:12] or c[18:20]!=d[18:20] or c[14]!=d[14] or
            d[6]<=c[6] or d[12]<=c[12] or
            any(d[i]<c[i] for i in cumulative32) or
            any(u64(d,i)<u64(c,i) for i in cumulative64)):
            return hold("regressed, reset, quit, or mixed receipt")
    n = y[16]-x[16]
    ticks = u64(y,20)-u64(x,20)
    freq = u64(y,18)
    if n < 4 or ticks <= 0:
        return hold("fewer than four timed frames or empty elapsed interval")
    def entry(name, elapsed, count):
        return {"phase":name,"sampled_calls":count,
                "mean_ms_per_sampled_frame":elapsed/freq/n*1000,
                "inclusive_share_percent":elapsed/ticks*100}
    phases=[]
    for i,name in enumerate(NAMES):
        z=28+6*i
        phases.append(entry(name,u64(y,z+2)-u64(x,z+2),y[z+1]-x[z+1]))
    phases.append(entry("residual",u64(y,24)-u64(x,24),n))
    return {"status":"TIMED_SCOPE", "first_returned_frame":first,
            "last_returned_frame":last,"elapsed_sampled_frames":n,
            "mean_inclusive_ms_per_sampled_frame":ticks/freq/n*1000,
            "phases":sorted(phases,key=lambda r:r["inclusive_share_percent"],reverse=True)}


def make(count, sequence, freq=1000):
    n=1+(count-1)//16
    v=list(MAGIC)+[sequence,1,0,28,16,64,count,count,0,n,n,19,freq,0,n*10,0,10,0,n*2,0,2,0]+[0]*114
    for phase,t in ((0,1),(5,4),(17,2),(18,1)):
        z=28+6*phase
        v[z:z+6]=[count,n,n*t,0,t,0]
    return {"v":v}


def test():
    rows=[make(1,2),make(64,4),make(128,6)]
    r=summarize(rows,1,128);assert r["status"]=="TIMED_SCOPE" and r["elapsed_sampled_frames"]==7
    assert r["mean_inclusive_ms_per_sampled_frame"]==10 and abs(sum(v["inclusive_share_percent"] for v in r["phases"])-100)<1e-9
    assert r["phases"][0]["phase"]=="UI handler"
    cases=[(rows,2,128),(rows,1,64),(rows+[make(128,8)],1,128),([rows[0],{},rows[2]],1,128),([rows[0],make(64,4,2000),rows[2]],1,128)]
    for index,value in ((8,1),(6,3),(13,63),(24,0),(29,99),(9,3)):
        bad=[dict(v=x["v"][:]) for x in rows];bad[1]["v"][index]=value;cases.append((bad,1,128))
    for a,b,c in cases:assert summarize(a,b,c)["status"]=="HOLD", (a,b,c)
    print("PASS 14 offline phase attribution and refusal checks")


if __name__=="__main__":
    import sys
    if len(sys.argv)==1:test()
    elif len(sys.argv)==4:
        rows=[json.loads(s) for s in Path(sys.argv[1]).read_text().splitlines() if s.strip()]
        print(json.dumps(summarize(rows,int(sys.argv[2]),int(sys.argv[3])),indent=2))
    else:raise SystemExit("usage: phase_summary.py [frame_phase.jsonl first_returned_frame last_returned_frame]")
