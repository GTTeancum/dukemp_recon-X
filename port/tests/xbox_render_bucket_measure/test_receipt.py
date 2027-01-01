"""Synthetic offline observer receipt tests; no game evidence is generated."""
from receipt import M, U32, assess, snapshot
import copy
def fixture(n,tm):
    s=1+(n-1)//64
    v=list(M)+[2*(1+n//256),1,0,28,64,256,n,n,s,s,n//2,n//2,s//2,8]
    def w(x): return [x & U32, x>>32]
    v += w(1000000)+w(tm*s)+w(tm)+w(2*s)+w(2)
    # 20 ticks total per sample: 1+2+3+0+0+4+8+0+2 residual.
    for c,t,m in [(s,s,1),(s,2*s,2),(s,3*s,3),(0,0,0),(0,0,0),
                  (2*s,4*s,2),(2*s,(tm-12)*s,(tm-12+1)//2),(0,0,0)]:
        v += [c]+w(t)+w(m)
    assert len(v)==70
    return v
def rows():
    return [{'t':float(t),'v':fixture(n,20)} for t,n in ((10,256),(20,512),(30,768))]
def check():
    r=rows(); out=assess(r,10,30,True)
    assert out['status']=='VALID' and out['completed']==512 and out['sampled']==8
    assert out['nested']==256 and out['nested_sampled']==4 and out['ticks']==160
    assert out['mean_bucket_us']==20 and out['bins'][6]['calls']==16
    assert abs(sum(x['share'] for x in out['bins'])-1)<1e-12
    # Dupes do not add samples or broaden first-observed endpoints.
    d=copy.deepcopy(r);d.insert(1,{'t':15.,'v':copy.deepcopy(d[0]['v'])})
    assert assess(d,10,30,True)==out
    d=copy.deepcopy(r);d.insert(0,{'t':5.,'v':copy.deepcopy(d[0]['v'])})
    assert assess(d,10,30,True)['status']=='HOLD'
    errors=0
    def bad(f,epoch=True,lo=10,hi=30):
        nonlocal errors
        a=rows();f(a);o=assess(a,lo,hi,epoch)
        assert o['status']=='HOLD',o
        errors+=1
    def setv(w,x,value):
        return lambda a: a[w]['v'].__setitem__(x,value)
    bad(lambda a:None,False)
    bad(lambda a:None,lo=20)
    bad(lambda a:a[1].__setitem__('t',10.))
    bad(lambda a:a[1].__setitem__('t',float('nan')))
    bad(lambda a:a[1].__setitem__('t',True))
    bad(lambda a:a[1]['v'].pop())
    bad(setv(1,0,0)); bad(setv(1,5,279)); bad(setv(1,6,3))
    bad(setv(1,7,2)); bad(setv(1,8,4));bad(setv(1,9,0))
    bad(setv(1,9,29));bad(setv(1,10,32));bad(setv(1,19,7))
    bad(setv(1,12,513));bad(setv(1,14,9));bad(setv(1,17,255))
    bad(setv(1,18,257));bad(setv(1,20,0))
    bad(setv(1,20,1000001))
    bad(setv(1,22,159));bad(setv(1,24,19));bad(setv(1,26,15))
    bad(setv(1,28,3));bad(setv(1,30,7));bad(setv(1,31,9))
    bad(setv(1,32,1<<32));bad(setv(1,33,2))
    # Same seq with changed payload, even if individual row is valid.
    bad(lambda a:a.insert(2,{'t':25.,'v':fixture(512,22)}))
    bad(lambda a:a.insert(2,{'t':25.,'v':fixture(256,20)}))
    # Same epoch nested_sampled grows faster than newly nested even though each
    # snapshot individually satisfies nested_sampled<=nested.
    def nested(a):
        a[0]['v'][16:19]=[100,100,0]
        a[1]['v'][16:19]=[101,101,3]
        for q in a: snapshot(q['v'])
    bad(nested)
    # Individually valid, conserved snapshots with decreasing cumulative max.
    def maxima(a):
        a[0]['v'][24]=21
        for q in a: snapshot(q['v'])
    bad(maxima)
    # Bin tick total may not grow if its actual call delta is zero.
    def stale(a):
        for q in a:
            v=q['v'];v[45]=1;v[46]=1;v[48]=1
            v[22]+=1
        a[1]['v'][46]=2;a[1]['v'][48]=2;a[1]['v'][22]+=1
        for q in a:
            q['v'][24]=21
            snapshot(q['v'])
    bad(stale)
    def overflow(a):
        v=a[1]['v'];v[22:25]=[U32,U32,U32];v[25]=U32
        v[31:35]=[U32,U32,U32,U32]
    bad(overflow)
    def zero(a):
        for row in a:
            v=row['v']
            v[22:30]=[0]*8
            for k in range(8):v[31+5*k:35+5*k]=[0]*4
            snapshot(v)
    bad(zero)
    print('PASS positive + duplicate +',errors,'counterexamples')
    # Exact first publication and skipped intermediate publication observations.
    a=[{'t':float(t),'v':fixture(n,20)} for t,n in ((10,1),(20,256),(30,768))]
    r=assess(a,10,30,True)
    assert r['status']=='VALID' and r['sampled']==11 and r['completed']==767 and r['ticks']==220
    # Actual u64 high-word arithmetic, no accidental 32-bit truncation.
    tm=(1<<34)+20
    a=[{'t':float(t),'v':fixture(n,tm)} for t,n in ((10,256),(20,512),(30,768))]
    r=assess(a,10,30,True)
    assert r['status']=='VALID' and r['ticks']==8*tm and r['mean_bucket_us']==tm
    print('PASS first publication/sparse jump + u64 high-word positives')
if __name__=='__main__':
    check()
