
static const unsigned max_id=768;
struct expected_t {texture_t *p;int internal;int width;int height;bool mips;bool eligible;uint8_t levels,mode;};
static expected_t exp[max_id+1];static unsigned order[max_id],live;
static unsigned model_cache[16];
static uint32_t lookups,hits,misses,scans1,scans2,nodes1,nodes2,created,retired,invalidations,closures;
static bool enabled(unsigned id){return id&&id<=max_id&&exp[id].p;}
static void lookup_expected(unsigned id){
 bool found=enabled(id),hit=found&&model_cache[id&15u]==id;
 ++lookups;if(hit)++hits;else ++misses;
 uint32_t n=0;for(unsigned j=0;j<live;++j){++n;if(order[j]==id)break;}
 ++scans1;nodes1+=n;
 if(!hit){++scans2;nodes2+=n;}
 if(found)model_cache[id&15u]=id;
}
static void check_meta(unsigned id,texture_t*t){
 auto&e=exp[id];ck(t==e.p);if(t){
 ck(t->name==id&&t->internal==e.internal&&t->base_width==e.width&&t->base_height==e.height&&
     t->expected_mips==e.mips&&t->dxt_eligible==e.eligible&&t->dxt_levels==e.levels&&t->dxt_mode==e.mode);
 }
}
static void dofind(unsigned id){
 lookup_expected(id);check_meta(id,find(id));
}
static void dorecord(unsigned id,bool update,unsigned value){
 lookup_expected(id);auto&e=exp[id];bool had=e.p!=nullptr;texture_t*t=record(id);
 if(!had){
  ck(t!=nullptr&&t->name==id&&!t->internal&&!t->base_width&&!t->base_height&&!t->expected_mips&&!t->dxt_eligible&&!t->dxt_levels&&!t->dxt_mode);
  e.p=t;for(unsigned j=live;j>0;--j)order[j]=order[j-1];order[0]=id;++live;++created;model_cache[id&15u]=id;
 }else ck(t==e.p);
 check_meta(id,t);
 if(update){
  e.internal=t->internal=(int)(value&1023u)+1;
  e.width=t->base_width=(int)(value&255u)+1;e.height=t->base_height=(int)((value>>8)&255u)+1;
  e.mips=t->expected_mips=(value&1u)!=0;e.eligible=t->dxt_eligible=(value&2u)!=0;
  e.levels=t->dxt_levels=(uint8_t)(value%12u);e.mode=t->dxt_mode=(uint8_t)(value%3u);
 }
}
static void doforget(unsigned id){
 if(enabled(id)){
  if(model_cache[id&15u]==id){model_cache[id&15u]=0;++invalidations;}
  unsigned at=0;while(at<live&&order[at]!=id)++at;ck(at<live);
  for(unsigned j=at+1;j<live;++j)order[j-1]=order[j];--live;++retired;exp[id]={};
 }
 forget(id);
}
static void check_order(){
 unsigned j=0;for(texture_t*t=textures;t;t=t->next){ck(j<live);check_meta(order[j++],t);}ck(j==live);
}
static void close_all(){
 while(live)doforget(order[0]);ck(textures==nullptr);
 ++closures;
#if defined(DUKEMP_XBOX_GL1_TEXTURE_META) && DUKEMP_XBOX_GL1_TEXTURE_META
 meta_close();auto&r=duke_xbox_texture_lookup_receipt;
 ck(r.status==1&&r.mode==DUKEMP_XBOX_GL1_TEXTURE_META&&r.sequence%2u==0&&r.lookups==lookups&&r.hits==hits&&r.misses==misses);
 ck(r.created==created&&r.retired==retired&&r.invalidated==invalidations&&r.entries==0&&!r.mismatch&&!r.overflow);
 #if DUKEMP_XBOX_GL1_TEXTURE_META==1
 ck(r.scans==scans1&&r.nodes==nodes1);
 #else
 ck(r.scans==scans2&&r.nodes==nodes2);
 #endif
 ck(r.observations==1u+lookups/128u+closures);
#endif
}
int main(){
 uint32_t rng=0x66fe521u;
 for(unsigned cycle=0;cycle<2;++cycle){
  for(unsigned i=1;i<=64;++i)dorecord(i,true,i+cycle);
  check_order();
  for(unsigned j=0;j<5000;++j)dofind(1);
  dorecord(17,true,cycle+234);dofind(17);doforget(1);dofind(17);dofind(1);dorecord(1,false,0);dofind(1);
  doforget(17);dofind(17);doforget(1);dofind(1);dorecord(17,true,1338);dorecord(1,true,1337);
  dofind(0);doforget(0);
  for(unsigned j=0;j<16000;++j){
   rng=rng*1664525u+1013904223u;unsigned id=((rng>>8)%max_id)+1;
   unsigned op=(rng>>3)&7u;
   if(op<3)dorecord(id,true,rng);
   else if(op<6)dofind(id);
   else doforget(id);
   if(!(j&127u))check_order();
  }
  check_order();close_all();
 }
 ck(created==retired&&lookups==hits+misses&&scans2==misses&&scans1==lookups);
 printf("PASS compatibility texture metadata %u checks, lookups%u hits%u misses%u nodes list/cache%u/%u owners%u/%u invalidations%u\n",checks,lookups,hits,misses,nodes1,nodes2,created,retired,invalidations);
}
