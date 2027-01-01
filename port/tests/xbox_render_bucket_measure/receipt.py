# Offline named render-bucket receipt observer; no guest/source changes.
import math

M = (0x454b5544,0x544b4252,0x314c4758,0x54504352,1,280)
U32 = (1<<32)-1
U64 = (1<<64)-1
PHASES = ('transform','shader_pin','decode','update_recache_v','recache_i',
          'pass_context_state','hw_flush','wireframe')
def require(ok, msg):
    if not ok:
        raise ValueError(msg)
def u64(v,i):
    return v[i]+(v[i+1]<<32)
def trip(v,i):
    return (v[i],u64(v,i+1),u64(v,i+3))
def bounds(n,t,m):
    return 0<=m<=t<=U64 and t<=n*m
def snapshot(v):
    require(isinstance(v,list) and len(v)==70 and
            all(type(x)==int and 0<=x<=U32 for x in v),'word/extent')
    require(tuple(v[:6])==M and v[6]>0 and not v[6]&1 and
            v[7:9]==[1,0] and v[9]>0 and v[10:12]==[64,256] and v[19]==8,
            'header/status')
    n=v[13]; s=v[15]; nested=v[16]
    require(n>0 and n==v[12] and (n==1 or n%256==0) and
            v[6]==2*(1+n//256),'completion/publication')
    require(s==v[14]==1+(n-1)//64 and nested==v[17] and v[18]<=nested,
            'sample/nested conservation')
    f,t,m,r,rm=(u64(v,i) for i in (20,22,24,26,28))
    bins=[trip(v,30+5*k) for k in range(8)]
    require(f>0 and bounds(s,t,m) and bounds(s,r,rm) and rm<=m,
            'clock/aggregate bounds')
    require(all(bounds(c,bt,bm) and bm<=m for c,bt,bm in bins),
            'phase bounds')
    require(r+sum(bt for _,bt,_ in bins)==t,'tick conservation/overflow')
    # Exact existing r_device.cpp hooks, not generic phase assumptions:
    require(bins[0][0]==bins[1][0]==s and bins[5][0]==bins[6][0],
            'source phase pair conservation')
    return dict(seq=v[6],thread=v[9],frequency=f,completed=n,samples=s,
                nested=nested,nested_sampled=v[18],total=t,maximum=m,
                residual=r,residual_max=rm,bins=bins)
def group_delta(old,new):
    c,t,m=old; C,T,Mx=new
    dc,dt=C-c,T-t
    require(dc>=0 and dt>=0 and Mx>=m and dt<=dc*Mx and
            (Mx==m or dt>=Mx),'counter/tick/max regression or invalid growth')
    return dc,dt
def delta(a,b):
    require(b['seq']>a['seq'] and a['thread']==b['thread'] and
            a['frequency']==b['frequency'],'owner/epoch/sequence')
    ds,dt=group_delta((a['samples'],a['total'],a['maximum']),
                      (b['samples'],b['total'],b['maximum']))
    _,dr=group_delta((a['samples'],a['residual'],a['residual_max']),
                     (b['samples'],b['residual'],b['residual_max']))
    dn=b['completed']-a['completed']; nn=b['nested']-a['nested']
    ns=b['nested_sampled']-a['nested_sampled']
    require(dn>0 and ds>0 and 0<=ns<=nn,'completed/nested delta')
    bins=[group_delta(x,y) for x,y in zip(a['bins'],b['bins'])]
    require(sum(t for _,t in bins)+dr==dt and bins[0][0]==bins[1][0]==ds and
            bins[5][0]==bins[6][0],'delta conservation')
    return dict(completed=dn,samples=ds,nested=nn,nested_sampled=ns,ticks=dt,
                residual_ticks=dr,bins=bins)
def assess(rows,start,stop,same_epoch):
    """Rows must be from a separately verified single observed entry epoch.
    Times are first host observations, not exact times of publication.
    Stable raw duplicate read is independently enforced by the runner."""
    try:
        require(same_epoch is True,'unverified entry epoch')
        require(type(start) in (int,float) and type(stop) in (int,float) and
                math.isfinite(start) and math.isfinite(stop) and 0<=start<stop,
                'scope')
        previous=None; unique=[]
        for row in rows:
            require(isinstance(row,dict) and 't' in row and 'v' in row and
                    type(row['t']) in (int,float) and math.isfinite(row['t']) and
                    row['t']>=0 and (previous is None or row['t']>previous),
                    'host timestamps')
            previous=row['t']
            # Identical repeated observations are not new publications.
            if unique and row['v']==unique[-1]['v']: continue
            unique.append(row)
        q=[r for r in unique if start<=r['t']<=stop]
        require(len(q)>=3,'need three distinct in-window publications')
        z=[snapshot(row['v']) for row in q]
        for a,b in zip(z,z[1:]): delta(a,b)
        d=delta(z[0],z[-1]); f=z[0]['frequency']; t=d['ticks']
        require(t>0,'no positive sampled timing')
        def metric(name,c,ticks):
            return dict(name=name,calls=c,ticks=ticks,
                        mean_us=(1e6*ticks/(f*c) if c else None),
                        share=ticks/t)
        return dict(status='VALID',first_observed=q[0]['t'],last_observed=q[-1]['t'],
                    first_seq=z[0]['seq'],last_seq=z[-1]['seq'],publications=len(q),
                    frequency=f,completed=d['completed'],sampled=d['samples'],
                    nested=d['nested'],nested_sampled=d['nested_sampled'],
                    ticks=t,total_ms=1e3*t/f,mean_bucket_us=1e6*t/(f*d['samples']),
                    bins=[metric(n,c,bt) for n,(c,bt) in zip(PHASES,d['bins'])]+
                         [metric('residual',d['samples'],d['residual_ticks'])])
    except (ValueError,TypeError,OverflowError) as e:
        return dict(status='HOLD',reason=str(e))
