#!/usr/bin/env python3
"""Private host evidence capture/reducer; never launches a guest or issues input."""
import argparse, hashlib, json, re, struct, time
from pathlib import Path
from xbox_campaign_validate import PLAN_SHA, artifact, req, exactint, validate

LOG=(0x454b5544,0x474f4c58,0x314d434c,0x54504352,1,4136)
KEY=(0x454b5544,0x44524f4b,0x31444948,0x54504352,1,80)
DIS=(0x454b5544,0x50534944,0x314c4758,0x54504352,1,120)
POOL=(0x454b5544,0x4c4f4f50,0x31504352,0x54504352,1,72)
# Existing supported source PC set-1 codes; no guest input is emitted here.
PC={'ret':0x1c,'up':0xc8,'down':0xd0,'left':0xcb,'right':0xcd,'tab':0x0f,'esc':0x01,'spc':0x39}
PC.update(dict(zip('abcdefghijklmnopqrstuvwxyz',(0x1e,0x30,0x2e,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,0x31,0x18,0x19,0x10,0x13,0x1f,0x14,0x16,0x2f,0x11,0x2d,0x15,0x2c))))
# Original USB HID translator's set-1 modifiers and function keys.
# QMP spellings, not the game's trigger aliases; each is a single key.
PC.update({'ctrl':0x1d,'alt':0x38,'ctrl_r':0x9d,'f1':0x3b,
           'f5':0x3f,'f9':0x43,'f10':0x44,'backspace':0x0e,
           'kp_1':0x4f,'kp_0':0x52})
KINDS={'source_log','keyboard','display','pool','qmp_key','frame','reset','stop','audio','entry','source_startup'}

class CaptureLog:
    """Optional host monitor writer: one new private directory per real segment."""
    def __init__(self,root,run):
        self.root=Path(root).resolve(strict=True)
        self.raw=self.root/'capture-raw';self.raw.mkdir(exist_ok=False)
        self.log=(self.root/'capture.jsonl').open('x',encoding='utf-8')
        self.t0=time.monotonic_ns();self.serial=0
        self._line({'kind':'run','serial':0,'ms':0,'run':run})
    def _line(self,r):
        self.log.write(json.dumps(r,sort_keys=True,separators=(',',':'))+'\n');self.log.flush()
    def _file(self,name,data):
        p=self.raw/name
        with p.open('xb') as f:f.write(data)
        return {'path':str(p.relative_to(self.root)),'sha256':hashlib.sha256(data).hexdigest()}
    def record(self,kind,payload):
        req(kind in KINDS,'capture kind')
        self.serial+=1
        ref=self._file(f'{self.serial:08d}-{kind}.json',(json.dumps(payload,sort_keys=True,separators=(',',':'))+'\n').encode())
        self._line({'kind':kind,'serial':self.serial,'ms':(time.monotonic_ns()-self.t0)//1000000,'artifact':ref})
        return ref
    def frame(self,path,before,after):
        p=Path(path).resolve(strict=True);req(p.is_relative_to(self.root) and p.is_file(),'frame outside private run')
        data=p.read_bytes();req(data.startswith(b'\x89PNG\r\n\x1a\n'),'actual PNG frame required')
        f=self._file(f'{self.serial+1:08d}-frame.png',data)
        return self.record('frame',{'frame':f,'before':before,'after':after})
    def close(self):self.log.close()


def words(x,n):
    req(isinstance(x,list) and len(x)==n and all(exactint(v) and 0<=v<=0xffffffff for v in x),'native receipt words')
    return x


def pair(p,n,magic):
    req(isinstance(p,dict),'native pair')
    a=words(p.get('before'),n);b=words(p.get('after'),n)
    req(a==b and tuple(a[:6])==magic and a[6]%2==0,'unstable/bad native receipt')
    return a


def source_log(p):
    """Decode only the port's existing standard formatted-message ring."""
    req(isinstance(p,dict),'source log capture')
    h=words(p.get('before'),10);w=words(p.get('words'),1034);after=words(p.get('after'),10)
    req(h==after==w[:10] and tuple(h[:6])==LOG and h[6]%2==0,'source log unstable/bad')
    total=h[7]
    req(total<=0x7fffffff and h[6]==2*total and h[9]==16 and (total==0 or h[8]==(total-1)%16),'source log geometry')
    raw=struct.pack('<1034I',*w);lines={}
    for slot in range(16):
        off=40+256*slot;s,n,tr=struct.unpack_from('<III',raw,off)
        if not s:continue
        req(n<=243 and tr in (0,1) and slot==(s-1)%16 and s not in lines,'source log slot')
        field=raw[off+12:off+256]
        req(not any(field[n:]),'source log termination')
        lines[s]={'raw':field[:n],'truncated':bool(tr)}
    req(sorted(lines)==list(range(max(1,total-15),total+1)),'source log ring serial')
    return total,lines


def read_art(root,ref):
    artifact(root,ref)
    return (root/ref['path']).read_bytes()


def good_keyboard(w):
    return w[6]>0 and w[7]==2 and w[8]>0 and w[11]==1 and w[15]==0 and w[16]==0 and w[19]==0


def good_display(w):
    return w[6]>0 and w[7]==3 and w[8]>0 and w[9]>0 and w[12]>0 and w[13]>0 and w[14]>=4*w[12] and w[18]>0


def good_pool(w):
    return w[6]>0 and w[8]==1 and w[15]==1 and w[9]>0 and w[10]+w[11]+w[13]==w[9] and w[12]<=w[11]


TIME=re.compile(r'^\d{2}:\d{2}:\d{2} : ')
LOAD=re.compile(r"^<game_base_proc> server_load\('([a-z0-9_]+)', 0x0\) : loaded\. \[n: '([a-z0-9_]+)' w: '([a-z0-9_]+)'\]$")
ALLOC=re.compile(r"^<game_base_proc> world_alloc\('([a-z0-9_]+)'\) : allocated\. \[n:'([a-z0-9_]+)' w:'([a-z0-9_]+)'\]$")


def collect(plan_bytes, records, evidence_root, *, fixture=False):
    req(hashlib.sha256(plan_bytes).hexdigest()==PLAN_SHA,'wrong canonical plan')
    root=Path(evidence_root).resolve(strict=True);row=json.loads(plan_bytes)['checkpoints'][0]
    req(isinstance(records,list) and records,'missing capture')
    h=records[0];req(isinstance(h,dict) and h.get('kind')=='run' and h.get('serial')==0 and h.get('ms')==0,'capture root record')
    run=h.get('run');req(isinstance(run,dict) and run.get('type')=='run' and run.get('fixture',False) is fixture,'actual run record')
    req(run.get('start')=='new_game' and run.get('storage')=='fresh_test' and run.get('transport')=='xemu_usb_hid','collector supports a fresh real USB-keyboard normal segment only')
    req(isinstance(run.get('build'),dict) and run['build'].get('mode')=='normal_campaign' and run['build'].get('launch_args')==[],'diagnostic not accepted')
    validate(plan_bytes,[run],root,fixture=fixture)
    rid=run['run_id'];out=[run];last_ms=0;input_seq=0;pending=None
    prior={};last_kb=None;last_kref=None;last_log=0;seen={};gaps=0;reset=None
    issues=[];loaded=None;entered=None;last_input=None;menu_script=None;hud_script=None;avatar_log=None
    native={};last_frame=None

    def lifecycle(kind,w):
        nonlocal reset
        old=prior.get(kind)
        if old is not None and w[6]<old[6]:
            reset=f'{kind} native receipt sequence reset {old[6]} -> {w[6]}'
        prior[kind]=w

    for serial,rec in enumerate(records[1:],1):
        req(isinstance(rec,dict) and rec.get('serial')==serial and exactint(rec.get('ms')) and rec['ms']>=last_ms,'capture serial/time')
        last_ms=rec['ms'];k=rec.get('kind');req(k in KINDS,'unknown capture kind')
        ref=rec.get('artifact');p=json.loads(read_art(root,ref))
        if reset is not None:
            if k=='frame' and isinstance(p,dict):read_art(root,p.get('frame'))
            continue
        if k=='reset':
            req(isinstance(p,dict) and isinstance(p.get('reason'),str) and p['reason'],'reset observation')
            reset=p['reason'];continue
        if k=='keyboard':
            w=pair(p,20,KEY);lifecycle(k,w)
            if reset is not None:continue
            if last_kb is not None and w[8]==last_kb[8] and any(w[i]<last_kb[i] for i in (12,13,14,15,16)):
                reset='keyboard counters reset in same native receipt lifecycle';continue
            if pending is not None:
                base=pending['base'];code=pending['code']
                d,u=w[13]-base[13],w[14]-base[14]
                if not good_keyboard(w) or w[8:12]!=base[8:12]:
                    issues.append('keyboard ownership changed during outstanding tap');pending=None
                elif (d,u)==(0,0):pass
                elif (d,u)==(1,0) and w[17]==code and w[18]==0:
                    pending['down_ref']=ref
                elif (d,u)==(1,1) and w[17]==code and w[18]==1 and w[12]-base[12]>=2:
                    # The last UP is actually present; never invent a DOWN timestamp.
                    input_seq+=1
                    r={'type':'input','run_id':rid,'seq':input_seq,'monotonic_ms':last_ms,
                       'control':'key','action':'up','code':code,'transport_ack':True,'guest_observed':True,
                       'input_receipt':ref,'qmp_receipt':pending['qmp'],'before_keyboard_receipt':pending['before_ref'],'actual_counter_delta':[d,u]}
                    if pending.get('down_ref') is not None:r['intermediate_down_receipt']=pending['down_ref']
                    out.append(r);last_input=r;pending=None
                else:
                    issues.append('unmatched/ambiguous source keyboard tap');pending=None
            last_kb=w;last_kref=ref
        elif k=='qmp_key':
            req(isinstance(p,dict) and p.get('qcode') in PC and exactint(p.get('hold_time')) and 0<p['hold_time']<=5000,'unsupported key capture')
            response=p.get('response');req(isinstance(response,dict),'QMP response')
            if pending is not None:issues.append('overlapping tap; previous tap not independently confirmed');pending=None
            if 'return' not in response or 'error' in response:issues.append('QMP transport did not acknowledge tap');continue
            if last_kb is None or not good_keyboard(last_kb):issues.append('no stable live guest keyboard before tap');continue
            pending={'base':last_kb,'code':PC[p['qcode']],'qmp':ref,'before_ref':last_kref}
        elif k=='display':
            w=pair(p,30,DIS);lifecycle(k,w)
            if reset is None and good_display(w):
                native['prior_display_snapshot']={'capture_ms':last_ms,'presents':w[18],'available_pages':w[28],'receipt':ref}
        elif k=='pool':
            w=pair(p,18,POOL);lifecycle(k,w)
            if reset is None and good_pool(w):
                native['prior_pool_snapshot']={'capture_ms':last_ms,'cap':w[9],'used':w[10],'free':w[11],'largest':w[12],'available_pages':w[14],'receipt':ref}
        elif k=='frame':
            req(isinstance(p,dict),'frame capture');im=read_art(root,p.get('frame'))
            req(im.startswith(b'\x89PNG\r\n\x1a\n'),'frame artifact not PNG')
            a=words(p.get('before'),30);b=words(p.get('after'),30)
            if a==b and tuple(a[:6])==DIS and a[6]%2==0 and good_display(a):
                last_frame={'frame':p['frame'],'display_receipt':ref,'capture_ms':last_ms,'presents':a[18]}
        elif k=='source_log':
            total,lines=source_log(p)
            if total<last_log:
                reset=f'standard source log serial reset {last_log} -> {total}';continue
            earliest=min(lines,default=total+1)
            if earliest>last_log+1:gaps+=earliest-last_log-1
            for s,x in sorted(lines.items()):
                if s in seen:req(seen[s]==x,'changed already captured source log serial')
                else:seen[s]=x
                if s<=last_log or x['truncated']:continue
                try:body=TIME.sub('',x['raw'].decode('ascii'),count=1)
                except UnicodeDecodeError:continue
                if body=='script ui/scripts/scr_mmenu.sc read OK':menu_script={'serial':s,'receipt':ref}
                if body=='script ui/scripts/scr_hud.sc read OK':hud_script={'serial':s,'receipt':ref}
                if body=='<game_base_proc> avatar spawned. spawning camera and attaching client view...':avatar_log={'serial':s,'receipt':ref}
                m=LOAD.fullmatch(body)
                if m and tuple(m.groups())==(row['map'],)*3:loaded={'serial':s,'receipt':ref}
                m=ALLOC.fullmatch(body)
                if m and tuple(m.groups())==(row['map'],)*3 and loaded is not None and loaded['serial']<s and entered is None:
                    entered={'type':'observation','run_id':rid,'id':f'actual-world-{s}','ordinal':1,'map':row['map'],'phase':'entered',
                             'source':{'loaded':True,'world_allocated':True,'load_log_serial':loaded['serial'],'alloc_log_serial':s,
                                       'load_receipt':loaded['receipt'],'new_game_origin_unproven':True},
                             'native':dict(native),'source_receipt':ref,'input_seq_end':input_seq}
                    out.append(entered)
            last_log=total
        elif k in {'stop','audio','entry','source_startup'}:
            # Raw receipt preserved, not interpreted as gameplay success.
            pass
    if pending is not None:issues.append('last tap lacks independent guest release evidence')
    if reset is not None:reason='native lifecycle reset/hold: '+reset
    elif entered is not None:reason='actual first world loaded; New Game origin/difficulty, full source entry, playable/control/transition proof still missing'
    else:reason='no exact successful first world load and allocation proven by current source-log capture'
    out.append({'type':'checkpoint','run_id':rid,'ordinal':1,'map':row['map'],'status':'held','blocker':reason,
                'raw_facts':{'source_log_serial':last_log,'source_log_gaps':gaps,'guest_confirmed_key_releases':input_seq,
                             'menu_script_read':menu_script,'hud_script_read':hud_script,'avatar_spawn_log':avatar_log,
                             'latest_source_world_observation':entered['id'] if entered else None,
                             'last_guest_key':last_input['seq'] if last_input else None,'last_stable_submitted_frame':last_frame,
                             'prior_native_snapshots':native,'input_issues':issues}})
    result=validate(plan_bytes,out,root,fixture=fixture)
    req(not result['accepted'] and result['passed']==0,'collector must not grant unproved campaign acceptance')
    return out


def main():
    ap=argparse.ArgumentParser(description='Collect conservative actual source-log/input evidence')
    ap.add_argument('--plan',required=True,type=Path);ap.add_argument('--capture',required=True,type=Path);ap.add_argument('--evidence-root',required=True,type=Path)
    a=ap.parse_args()
    with a.capture.open(encoding='utf-8') as f: records=[json.loads(line) for line in f if line.strip()]
    for r in collect(a.plan.read_bytes(),records,a.evidence_root):print(json.dumps(r,sort_keys=True))
    return 0 # collection succeeded; independent validator reports held/not accepted (exit 2)

if __name__=='__main__':raise SystemExit(main())
