"""Positive original observer, controlled numeric owner model."""
import pathlib,json,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
edits=json.loads((r/'port/xbox_skmod_animation_cache_measure_overlay.json').read_text())['changes'][0]['edits']
a=edits[2][2];block=a[a.index('// No new registry traversal:'):a.rindex('#endif\n')]
pre=r'''// Positive synthetic ordinary allocation/ref registry lifecycle; no names or actual game handles.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
struct skmod_anim_t {
 uint32_t anim[2];int refs;unsigned char hash;char name[64];unsigned char measure_opened,measure_played;
};
struct vptrlist_t {
 struct node_t{skmod_anim_t *ptr;};uint32_t count;
 uint32_t get_count()const{return count;}
 static void *get_ptr(node_t*n){return n->ptr;}
};
'''
suf=r'''enum {N=32};
struct model_t {bool live,opened,played;int refs;};
static model_t model[N];
static uint32_t checks,events,created,opened,plays,inc,dec,retired,fb,fe,sb,se;
static uint32_t snapshots[4][SAM_NUM];
static void ck(bool b){++checks;if(!b){fprintf(stderr,"HOLD checks%u events%u\n",checks,events);abort();}}
static void expected(uint32_t*m){
 memset(m,0,SAM_NUM*sizeof(uint32_t));
 for(unsigned i=0;i<N;++i)if(model[i].live){
  const model_t &a=model[i];++m[SAM_ENTRIES];
  if(a.refs>0){++m[SAM_POSITIVE];m[SAM_POSITIVE_REFS]+=a.refs;}
  else if(!a.refs)++m[SAM_ZERO];
  else{++m[SAM_NEGATIVE];m[SAM_NEGATIVE_REFS]+=(uint32_t)(-(int64_t)a.refs);}
  if(a.played)++m[SAM_PLAYED];
  if(a.opened){
   ++m[SAM_OPENED];
   if(a.played)++m[SAM_OPENED_PLAYED];else ++m[SAM_OPENED_UNPLAYED];
   if(a.refs>0){++m[SAM_OPENED_POSITIVE];if(!a.played)++m[SAM_OPENED_POSITIVE_UNPLAYED];}
   else if(!a.refs){++m[SAM_OPENED_ZERO];if(!a.played)++m[SAM_OPENED_ZERO_UNPLAYED];}
   else{++m[SAM_OPENED_NEGATIVE];if(!a.played)++m[SAM_OPENED_NEGATIVE_UNPLAYED];}
  }else{++m[SAM_UNOPENED];if(a.played)++m[SAM_UNOPENED_PLAYED];}
 }
}
static void inspect(uint32_t kind,uint32_t count){
 volatile skmod_animation_cache_receipt_t&r=duke_skmod_animation_cache_receipt;
 uint32_t value[SAM_NUM];expected(value);
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x43414d53u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==448&&r.sequence==events*2&&r.events==events&&!r.invalid&&!skanim_busy);
 ck(r.status==(events?1u:0u)&&r.owner_thread==(events?28u:0u)&&r.kind==kind);
 ck(r.created==created&&r.opened==opened&&r.play_success==plays&&r.ref_inc==inc&&r.ref_dec==dec&&r.retired==retired);
 ck(r.flush_started==fb&&r.flush_completed==fe&&r.shutdown_started==sb&&r.shutdown_completed==se);
 ck(created-retired==count&&value[SAM_ENTRIES]==count);
 for(unsigned j=0;j<SAM_NUM;++j){ck(r.live[j]==value[j]);for(unsigned k=0;k<4;++k)ck(r.snapshot[k][j]==snapshots[k][j]);}
}
static void snapshot(uint32_t kind,vptrlist_t *list){
 skanim_snapshot(kind,list,28);++events;
 if(kind==SAE_FLUSH_BEGIN)++fb;else if(kind==SAE_FLUSH_END)++fe;else if(kind==SAE_SHUTDOWN_BEGIN)++sb;else ++se;
 expected(snapshots[kind-SAE_FLUSH_BEGIN]);inspect(kind,list?list->count:0);
}
static void change_ref(vptrlist_t &list,skmod_anim_t*a,unsigned i,bool plus) {
 const skanim_record_t before=skanim_capture(a);
 if(plus){++a->refs;++model[i].refs;++inc;}else{ck(a->refs>0);--a->refs;--model[i].refs;++dec;}
 ck(a->refs==model[i].refs);
 const unsigned kind=plus?SAE_REF_INC:SAE_REF_DEC;
 skanim_note(kind,before,skanim_capture(a),28);++events;inspect(kind,list.count);
}
static void release(vptrlist_t &list,vptrlist_t::node_t &node,unsigned i){
 skmod_anim_t*a=node.ptr;ck(a&&model[i].live);
 const skanim_record_t before=skanim_retiring(&node,a);
 delete a;node.ptr=0;--list.count;model[i].live=false;
 skanim_note(SAE_RETIRE,before,skanim_capture(0),28);++retired;++events;inspect(SAE_RETIRE,list.count);
}
int main(){
 inspect(0,0);
 for(unsigned epoch=0;epoch<16;++epoch){
  vptrlist_t list={0};vptrlist_t::node_t nodes[N]={};
  for(unsigned i=0;i<N;++i){
   skmod_anim_t*a=new skmod_anim_t;
   nodes[i].ptr=a;++list.count;memset(a,0,sizeof(*a));
   model_t fresh={true,false,false,0};model[i]=fresh;
   skanim_note(SAE_CREATE,skanim_capture(0),skanim_capture(a),28);++created;++events;inspect(SAE_CREATE,list.count);
   skanim_mark(a,SAE_OPEN);model[i].opened=true;++opened;++events;ck(a->measure_opened==1&&a->measure_played==0);inspect(SAE_OPEN,list.count);
   const unsigned refs=1+(i+epoch)%5;
   for(unsigned j=0;j<refs;++j)change_ref(list,a,i,true);
   if((i+epoch)%3!=0){
    skanim_mark(a,SAE_PLAY);model[i].played=true;++plays;++events;ck(a->measure_opened==1&&a->measure_played==1);inspect(SAE_PLAY,list.count);
    if(i%2==0){skanim_mark(a,SAE_PLAY);++plays;++events;inspect(SAE_PLAY,list.count);}
   }
   if((i+epoch)%4==0)while(a->refs)change_ref(list,a,i,false);
  }
  snapshot(SAE_FLUSH_BEGIN,&list);
  for(unsigned i=0;i<N;++i)if(nodes[i].ptr&&!nodes[i].ptr->refs)release(list,nodes[i],i);
  snapshot(SAE_FLUSH_END,&list);
  // An ordinary later flush with no further eligible owners changes no counts.
  snapshot(SAE_FLUSH_BEGIN,&list);snapshot(SAE_FLUSH_END,&list);
  snapshot(SAE_SHUTDOWN_BEGIN,&list);
  for(unsigned i=0;i<N;++i)if(nodes[i].ptr)release(list,nodes[i],i);
  ck(list.count==0);snapshot(SAE_SHUTDOWN_END,0);
 }
 ck(created==512&&opened==created&&retired==created&&fb==32&&fe==32&&sb==16&&se==16);
 printf("PASS %u checks %u events created%u opened%u plays%u inc%u dec%u retired%u flush%u shutdown%u\n",checks,events,created,opened,plays,inc,dec,retired,fe,se);
}
'''
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)/'fixture.cpp';p.write_text(pre+block+suf)
    for opt in ('0','2','s'):
        out=pathlib.Path(d)/('fixture-'+opt)
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++','-std=c++11','-O'+opt,str(p),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
