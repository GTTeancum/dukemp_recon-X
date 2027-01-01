"""Read-only consistency check for exact numeric source loader requests."""
import json
from pathlib import Path
MAGIC=(0x454b5544,0x444c504d,0x314c4758,0x54504352,1,380)
LABELS=('mesh','parent_lightmap','visibility','box')

def assess(v):
    if len(v)!=95 or tuple(v[:6])!=MAGIC or any(type(x)!=int or not 0<=x<=0xffffffff for x in v):
        return {'status':'HOLD','reason':'layout'}
    if not v[6] and v[7]==0 and not v[8]:return {'status':'UNOBSERVED'}
    if v[7]!=1 or v[8] or not v[9] or v[6]!=2*v[10] or v[11]>=4 or not 1<=v[12]<=3:
        return {'status':'HOLD','reason':'invalid or incomplete observation','invalid':v[8]}
    def join(a,b):return a+(b<<32)
    rows=[]
    for i,label in enumerate(LABELS):
        c=v[19+i*19:38+i*19];add,output,release=join(*c[13:15]),join(*c[15:17]),join(*c[17:19])
        if (c[0]-c[2]!=c[4] or c[5]>c[4] or c[3]>c[2] or c[1]!=c[2]-c[3]+c[5] or add-release!=c[6] or c[4]>c[7] or c[6]>c[8]):
            return {'status':'HOLD','reason':'cohort conservation','cohort':label}
        rows.append(dict(cohort=label,begins=c[0],final_requests=c[1],scratch_releases=c[2],released_without_final=c[3],active_inputs=c[4],active_final_requests=c[5],active_scratch_requested=c[6],peak_inputs=c[7],peak_scratch_requested=c[8],max_input_request=c[9],max_output_request=c[10],max_pair_requested=c[11],max_active_scratch_plus_current_output_requested=c[12],cumulative_input_requested=add,cumulative_output_requested=output,cumulative_scratch_released=release))
    if (sum(c['active_inputs'] for c in rows)!=v[13] or sum(c['active_scratch_requested'] for c in rows)!=v[14] or sum(c['begins']+c['final_requests']+c['scratch_releases'] for c in rows)!=v[10] or v[13]>v[15] or v[14]>v[16]):
        return {'status':'HOLD','reason':'global conservation'}
    return dict(status='VALID_REQUEST_SCOPE',events=v[10],thread=v[9],active_inputs=v[13],active_scratch_requested=v[14],peak_active_inputs=v[15],peak_active_scratch_requested=v[16],max_pair_requested=v[17],max_active_scratch_plus_current_output_requested=v[18],cohorts=rows)

if __name__=='__main__':
    import sys
    v=json.loads(Path(sys.argv[1]).read_text())
    print(json.dumps(assess(v),indent=2))
