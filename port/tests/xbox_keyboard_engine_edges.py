#!/usr/bin/env python3
"""Exact original keyboard/engine edge semantics; synthetic valid HID only."""
import pathlib,hashlib,subprocess,json,sys
if not __debug__: raise SystemExit("HOLD: source fixture requires assertions")
r=pathlib.Path(__file__).resolve().parents[2]
if len(sys.argv)!=2: raise SystemExit("usage: xbox_keyboard_engine_edges.py LLVM_BIN")
def read(p): return (r/p).read_text()
def frag(s,a,b):
 assert s.count(a)==1,(a,s.count(a))
 i=s.index(a); return s[i:s.index(b,i)]
keysrc=read('port/platform/xbox_keyboard.cpp'); win=read('port/engine/window.cpp'); engine=read('src/prism3d/input.cpp'); inp=read('src/include/prism3d/inp.h'); cmd=read('src/include/prism3d/cmd.h'); impulse=read('src/prism3d/impulse.cpp'); ph=read('port/platform/port.h'); ctr=read('port/engine/controls.cpp')
old='if (!t->bind || (!inp_game_keys && !t->bind->always)) {'
new='if (!t->bind || (!inp_game_keys && !t->bind->always) || port_key_tells(t)) {'
assert engine.count(old)==2
assert sum(e==['src/prism3d/input.cpp',old,new,2] for c in json.loads(read('port/overlay.json'))['changes'] for e in c.get('edits',[]))==1
parts=[
r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <assert.h>
#define _stricmp strcasecmp
#define V_MIN(a,b) ((float)(a)<(float)(b)?(float)(a):(float)(b))
''',
frag(inp,'struct bind_t;','extern bool inp_game_keys'),
frag(cmd,'struct bind_t {','struct impulse_t;'),
frag(ph,'enum port_event_type_t','enum { PORT_FINGERS'),
frag(impulse,'impulse_t::impulse_t()','impulse_t impulses[IMPULSES];'),
frag(keysrc,'struct boot_report {','struct keyboard_receipt'),
r'''
static boot_report last;
static bool caps,num;
static port_event_t pending[24];
static unsigned pos,pending_count;
static bool inp_active=true,inp_game_keys=true,inp_translate=true;
static const int MAX_EVENTS=256,MAX_DELAYED=16;
static trigger_t triggers[TRIGGERS];
static int frame=0,page=0,queue_count=0,num_delayed[2]={0};
static unsigned message_count;
static inp_event_t delayed_events[2][MAX_DELAYED],event_list[MAX_EVENTS];
static inp_message_t message_list[MAX_EVENTS];
static void inp_event(inp_event_t *e){assert(queue_count<MAX_EVENTS);event_list[queue_count++]=*e;}
static void bind_execute(bind_t *){}
''',
frag(keysrc,'unsigned pc(uint8_t u)','void flush_reports()'),
frag(win,'static void key(const port_event_t &p)','static void pointer'),
frag(ctr,'static bool is_skip(const trigger_t *t)','static void take_impulse'),
frag(ctr,'bool port_key_tells(const trigger_t *t)','// ---'),
frag(engine,'inline void delay_event','// A key that was pressed'),
r'''
static void process_events(inp_event_t *events,int count,inp_event_t *later,int *num_later) {
  trigger_t *t; inp_message_t *m;
  for(int i=0;i<count;i++,events++) switch(events->type) {
''',
frag(engine,'\t\tcase IE_KEY_DOWN:','\t\tcase IE_WHEEL_UP:').replace(old,new),
r'''
default:abort();
}}
static impulse_t imp[8];
enum { L=0,R=1,J=2,U=3,D=4,F=5,K=6,COUNT=7 };
static const unsigned codes[COUNT]={0xcb,0xcd,0x1d,0xc8,0xd0,0x38,0x39};
static unsigned checks,frames,edges;
static void check(bool b){++checks;if(!b){fprintf(stderr,"FAIL check %u\n",checks);abort();}}
static void submit(const boot_report &x) {
 transitions(x);check(pending_count<=20);
 for(unsigned i=0;i<pending_count;++i){ ++edges;check(pending[i].repeat==0);key(pending[i]);}
}
static unsigned bits(){
 unsigned b=0;for(unsigned i=0;i<COUNT;++i){check(imp[i].value[0]==(triggers[codes[i]].down?1.f:0.f));if(imp[i].value[0])b|=1u<<i;}
 return b;
}
static unsigned pump(){
 ++frames; ++frame;message_count=0;
 for(auto &x:imp)x.reset();
 inp_event_t *events,*later;int *num_events,*num_later;int i;trigger_t*t;
''',
frag(engine,'\tif (page == 0) {','P3_EXPORT void inp_set_active').split('\n}\n')[0],
r'''
 return bits();
}
static boot_report rpt(unsigned mods, unsigned a=0,unsigned b=0,unsigned c=0,unsigned d=0){
 return {(uint8_t)mods,0,{(uint8_t)a,(uint8_t)b,(uint8_t)c,(uint8_t)d,0,0}};
}
static unsigned bit(unsigned i){return 1u<<i;}
static void quiet(){check(pump()==0);check(pump()==0);}
int main(){
 for(unsigned i=0;i<COUNT;++i){triggers[codes[i]].scale=1.f;triggers[codes[i]].frame=-1;triggers[codes[i]].impulse[0]=&imp[i];imp[i].refs=1;}
 static bind_t skip={};strcpy(skip.command,"skip");skip.always=true;triggers[codes[K]].bind=&skip;
 const unsigned usage[COUNT]={80,79,0xe0,82,81,0xe2,44};
 for(unsigned i=0;i<COUNT;++i) {
   check(pc(usage[i])==codes[i]);
   boot_report down=i==J?rpt(1):i==F?rpt(4):rpt(0,usage[i]);
   for(unsigned rep=0;rep<64;++rep){
     // True separate reports across a single event pump, followed by original deferred release.
     unsigned old_edges=edges;submit(down);submit(down);submit(rpt(0));check(edges==old_edges+2);check(pump()==bit(i));quiet();
     // Held state spans multiple source input frames, release is then immediate.
     submit(down);check(pump()==bit(i));check(pump()==bit(i));submit(rpt(0));quiet();
     // A pair of taps before one original pump cannot be two separate fresh press frames.
     old_edges=edges;submit(down);submit(rpt(0));submit(down);submit(rpt(0));check(edges==old_edges+4);
     check(pump()==bit(i));quiet();
   }
 }
 // source-authentic overlapping movement + separately sampled kick/fire/Up, then neutral.
 for(unsigned rep=0;rep<64;++rep){
   submit(rpt(0,79));check(pump()==bit(R));
   submit(rpt(0,79,44));check(pump()==(bit(R)|bit(K)));
   submit(rpt(0,79));check(pump()==bit(R));
   submit(rpt(4,79));check(pump()==(bit(R)|bit(F)));
   submit(rpt(0,79));check(pump()==bit(R));
   submit(rpt(0,79,82));check(pump()==(bit(R)|bit(U)));
   submit(rpt(0,79));check(pump()==bit(R));
   submit(rpt(0));quiet();
   // Opposing direction chords are independent triggers; no simulated actor behavior.
   submit(rpt(0,79,80));check(pump()==(bit(R)|bit(L)));
   submit(rpt(0,79));check(pump()==bit(R));submit(rpt(0));quiet();
 }
 // Modifier/text exact source on a legal Ctrl+Alt+Right+Up+Space chord.
 transitions(rpt(5,79,82,44));check(pending_count==5);
 for(unsigned i=0;i<pending_count;++i)check(pending[i].ctrl&&pending[i].alt&&!pending[i].shift&&!pending[i].text[0]);
 for(unsigned i=0;i<pending_count;++i)key(pending[i]);
 check(pump()==(bit(R)|bit(U)|bit(J)|bit(F)|bit(K)));
 submit(rpt(0));quiet();
 printf("PASS checks=%u frames=%u edges=%u\n",checks,frames,edges);
}
''']
s='\n'.join(parts).replace('static impulse_t imp[8];\n','static impulse_t imp[8]; \n')
digest=hashlib.sha256(s.encode()).hexdigest()
print('fixture bytes',len(s.encode()),'sha256',digest)
assert digest=='e41eb5d32c8a392201e2ac0dd3fe4245c89d9acb5a03e62284789c65804fe287'
bin=pathlib.Path(sys.argv[1]).resolve()
for opt in ['-O0','-O2','-Os']:
 a=subprocess.run([str(bin/'clang++'),'-std=c++17',opt,'-x','c++','-emit-llvm','-c','-o','-','-'],input=s.encode(),capture_output=True,check=True)
 b=subprocess.run([str(bin/'lli'),'-'],input=a.stdout,capture_output=True,check=True)
 print(opt,b.stdout.decode().strip())
 assert b.stdout==b'PASS checks=52523 frames=5315 edges=4357\n'
