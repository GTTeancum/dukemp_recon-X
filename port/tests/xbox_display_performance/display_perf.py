import json, math
from pathlib import Path

MAGIC=(0x454b5544,0x50534944,0x314c4758,0x54504352,1,120)
def assess(rows, start, stop, width, height, max_gap=3.5):
    """Read-only host sample evidence; explicit settled real-control window.
    Never extrapolate to physical Xbox, every-frame FPS, or campaign coverage."""
    def hold(reason, **fields):
        return dict(status="HOLD", reason=reason, **fields)
    if (not math.isfinite(start) or not math.isfinite(stop) or stop-start<60 or
        width not in (640,1280) or height!=(480 if width==640 else 720) or
        not 0<max_gap<=5):
        return hold("invalid scope or too short")
    if any(not isinstance(row,dict) or "t" not in row or "v" not in row
           or not isinstance(row["t"],(int,float)) or not math.isfinite(row["t"])
           for row in rows):
        return hold("invalid timestamp")
    if any(rows[i]["t"]<=rows[i-1]["t"] for i in range(1,len(rows))):
        return hold("nonincreasing host time")
    z=[r for r in rows if start<=r["t"]<=stop]
    if not z:return hold("no in-window receipts")
    for r in z:
        v=r["v"]
        if (not isinstance(v,list) or len(v)!=30 or any(type(x)!=int or not 0<=x<=0xffffffff for x in v) or
            tuple(v[:6])!=MAGIC or not v[6] or v[6]&1 or v[7] not in (3,6) or
            not v[9] or v[10] or v[11] or v[12:15]!=[width,height,width*4] or
            v[28]>16384):
            return hold("invalid receipt, mode/epoch transition or returned GL error", at=r["t"])
        if v[7]==3 and (v[17]!=v[18] or not v[18] or not v[15] or not v[16] or v[15]==v[16]):
            return hold("not actual completed submission",at=r["t"])
        if v[7]==6 and (v[17]!=v[18]+1 or v[15] or not v[16]):
            return hold("invalid in-flight submission",at=r["t"])
    if any(a["v"][8:10]!=b["v"][8:10] or any(b["v"][i]<a["v"][i] for i in (6,17,18,19,20,21,22,23))
           for a,b in zip(z,z[1:])):
        return hold("reset, mode change or counter regression")
    # Start/end only genuinely completed submissions. Retain all in-flight
    # snapshots between the endpoints as zero-new-frame evidence, not frames.
    lo=next((i for i,r in enumerate(z) if r["v"][7]==3),None)
    hi=next((i for i in reversed(range(len(z))) if z[i]["v"][7]==3),None)
    if lo is None or hi is None or lo>=hi:return hold("no two completed endpoints")
    q=z[lo:hi+1]
    if q[0]["t"]-start>max_gap or stop-q[-1]["t"]>max_gap:
        return hold("scope lacks completed endpoint coverage")
    dt=q[-1]["t"]-q[0]["t"];dn=q[-1]["v"][18]-q[0]["v"][18]
    if dt<60:return hold("observed completed span <60s", seconds=dt,frames=dn)
    gaps=[b["t"]-a["t"] for a,b in zip(q,q[1:])]
    if max(gaps)>max_gap:
        return hold("changed-receipt sample coverage gap", seconds=dt,frames=dn,largest_gap=max(gaps))
    rates=[];j=0
    for i,a in enumerate(q):
        if q[-1]["t"]-a["t"]<10:break
        j=max(j,i+1)
        while q[j]["t"]-a["t"]<10:j+=1
        b=q[j]
        rates.append((b["v"][18]-a["v"][18])/(b["t"]-a["t"]))
    if not rates:return hold("insufficient sampled 10s windows")
    mean=dn/dt;lofps=min(rates)
    return dict(status=("MEETS_SAMPLED_30" if mean>=30 and lofps>=30 else "BELOW_SAMPLED_30"),
                seconds=dt,frames=dn,mean_completed_per_host_sec=mean,
                min_sampled_10s_rate=lofps,windows=len(rates),largest_gap=max(gaps),
                first_completed=q[0]["v"][18],last_completed=q[-1]["v"][18],
                min_completed_sample_free_pages=min(x["v"][28] for x in q if x["v"][7]==3),
                draws=q[-1]["v"][19]-q[0]["v"][19],uploads=q[-1]["v"][22]-q[0]["v"][22])

def synthetic(rate=30, gap=1, count=61):
    out=[]
    for i in range(count):
        t=i*gap;n=100+int(t*rate)
        v=list(MAGIC)+[2*(i+1),3,1,1,0,0,1280,720,5120,4096,8192,n,n,n*4,0,n*3,n//10,0,0,0,9000,5000,300,0]
        assert len(v)==30
        out.append(dict(t=t,v=v))
    return out

def check_oracle():
    def c(rows,status,start=0,stop=60):
        r=assess(rows,start,stop,1280,720)
        assert r["status"]==status,r
    c(synthetic(),"MEETS_SAMPLED_30")
    c(synthetic(29),"BELOW_SAMPLED_30")
    c(synthetic(30,count=60),"HOLD")
    c(synthetic(30,gap=5,count=13),"HOLD")
    x=synthetic();x[30]["v"][6]=1;c(x,"HOLD")
    x=synthetic();x[30]["v"][18]-=32;c(x,"HOLD")
    x=synthetic();x[30]["v"][12:15]=[640,480,2560];c(x,"HOLD")
    x=synthetic();x[30]["v"][7]=4;c(x,"HOLD")
    x=synthetic();x[30]["v"][7]=6;x[30]["v"][17]+=1;x[30]["v"][15]=0;c(x,"MEETS_SAMPLED_30")
    x=synthetic();x[10]["v"][9]=2;c(x,"HOLD")
    x=synthetic();x[30]["v"][28]=0;ret=assess(x,0,60,1280,720);assert ret["min_completed_sample_free_pages"]==0
    # Constant count through a synthetic in-flight wait produces a failing
    # sampled span, even though subsequent catchup can make global mean 30.
    x=synthetic()
    for i in range(20,26):
        x[i]["v"][7]=6;x[i]["v"][15]=0;x[i]["v"][18]=x[19]["v"][18];x[i]["v"][17]=x[19]["v"][18]+1
        for k in (19,21,22):x[i]["v"][k]=x[19]["v"][k]
    c(x,"BELOW_SAMPLED_30")
    print("PASS 12 offline completed-submission scope checks")

if __name__=='__main__':
    import sys
    if len(sys.argv)==1:check_oracle()
    elif len(sys.argv)==6:
        path,start,stop,w,h=sys.argv[1:]
        rows=[json.loads(line) for line in Path(path).read_text().splitlines() if line.strip()]
        print(json.dumps(assess(rows,float(start),float(stop),int(w),int(h)),indent=2))
    else:raise SystemExit('usage: display_perf.py [display.jsonl start stop width height]')
