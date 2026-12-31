from pathlib import Path
import subprocess,sys
P=Path(sys.argv[1]);nm=sys.argv[2];wrap="--wrap" in sys.argv[3:];maps=[Path(x) for x in sys.argv[3:] if x!="--wrap"]
def defs(n):return {r[2]:r[1] for l in subprocess.check_output([nm,'-g','--defined-only',str(P/n)],text=True).splitlines() if len(r:=l.split())==3 and r[1] in ('T','B','D')}
def und(n):return {r[1] for l in subprocess.check_output([nm,'-u',str(P/n)],text=True).splitlines() if len(r:=l.split())==2 and r[0]=='U'}
expected_pbkit=dict.fromkeys(('checked_kill','color_allocation_bytes','color_count','color_request','depth_allocation_bytes','dual_active','dual_can_close','dual_finish_wait','dual_idle','dual_reset_checked','dual_state','dual_wait_vbl','push_allocation_bytes'),'T');expected_pbkit['push_highwater']='D';expected_pbkit={'_duke_pbkit_'+k:v for k,v in expected_pbkit.items()}
if wrap:expected_pbkit.update({'_duke_pbkit_wrap_note':'D','_duke_pbkit_wrap_snapshot':'T'})
expected_pbgl=dict.fromkeys(('_duke_pbgl_context_retained','_duke_pbgl_shutdown_checked','_duke_pbgl_swap_buffers_checked'),'T')
for base,new,extras,new_imports in [('pbkit_baseline.obj','xbox_pbkit_color_owner.obj',expected_pbkit,{'__imp__MmQueryAllocationSize@4'}|({'_abort'} if wrap else set())),('pbgl_base.obj','xbox_pbgl_color_owner.obj',expected_pbgl,{'_duke_pbkit_'+k for k in ('checked_kill','dual_active','dual_can_close','dual_finish_wait','dual_idle','dual_reset_checked','dual_wait_vbl')})]:
 exp=defs(base);exp.update(extras);assert defs(new)==exp and und(new)==und(base)|new_imports,(base,defs(new),und(new));
 for p in maps:
  rows=[l.split() for l in p.read_text().splitlines()];
  for sym in exp:
   hits=[r[-1] for r in rows if len(r)>=4 and r[1]==sym];assert hits==[new],(p,sym,hits)
 print('PASS',new,len(exp),'exact defined owners and',len(und(new)),'imports',len(maps),'maps')
