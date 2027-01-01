
struct model_item{char name[64];uint32_t hash,id;};
static model_item model[64];static unsigned model_n,model_alloc,model_free,model_flush;
static unsigned model_retire[2048],model_flush_order[2048];
static unsigned calls,hits,misses,visits,names,zeroes,hit_visits,miss_visits,hit_names,miss_names,
 last_probe,last_hit,last_saved,last_extra,max_scan,previous,inits,closes,evictions,close_removed,max_live,band[6],band_visits[6],pubs;
static unsigned crc(const char*s){uint32_t v=0;while(*s){v^=(uint32_t)(unsigned char)*s++<<8;for(unsigned i=0;i<8;++i)v=((v<<1)^((v&0x8000u)?0x1021u:0u))&0xffffu;}return v;}
static unsigned cohort(unsigned n){return n==1?0:n<=4?1:n<=8?2:n<=16?3:n<=32?4:5;}
static void verify_list(){
 ck(ui_item_list.get_count()==model_n);unsigned j=0;
 for(auto*n=ui_item_list.get_first();n;n=ui_item_list.get_next(n)){
  ck(j<model_n);auto*r=(pml_res_t*)vdatalist_t::get_data(n);
  ck(r->hash==model[j].hash&&!strcmp(r->name,model[j].name)&&r->item==&owners[model[j].id-1]&&r->item->refs==1);++j;
 }
 ck(j==model_n&&allocated==model_alloc&&freed==model_free&&flushed==model_flush&&fixes==model_flush&&unfixes==model_flush&&name_checks==names);
 if(model_free)ck(retire_order[model_free-1]==model_retire[model_free-1]);
 if(model_flush)ck(flush_order[model_flush-1]==model_flush_order[model_flush-1]);
}
static void verify_receipt(){
#if DUKEMP_XBOX_PML_LOOKUP_MEASURE
 const volatile auto &z=duke_xbox_pml_lookup_receipt;
 ck(z.size==188&&z.version==1&&z.sequence==2u*pubs&&z.status==1&&!z.invalid&&z.owner_thread==28&&z.period==128);
 ck(z.lookups==calls&&z.hits==hits&&z.misses==misses&&z.visits==visits&&z.name_tests==names&&z.zero_hash==zeroes);
 ck(z.hit_visits==hit_visits&&z.miss_visits==miss_visits&&z.hit_names==hit_names&&z.miss_names==miss_names);
 ck(z.last_probe==last_probe&&z.last_hit==last_hit&&z.last_gross_saved==last_saved&&z.last_extra==last_extra&&z.max_scan==max_scan);
 ck(z.init_count==inits&&z.shutdown_count==closes&&z.evictions==evictions&&z.insertions==model_alloc&&z.shutdown_removed==close_removed&&z.live==model_n);
 ck(!z.null_hits&&!z.null_misses&&z.max_live==max_live);
 for(unsigned j=0;j<6;++j)ck(z.hit_band[j]==band[j]&&z.hit_band_visits[j]==band_visits[j]);
#endif
}
static void one(const char*name,unsigned short h){
 unsigned want_hash=h?h:crc(name);
 if(!h)++zeroes;
 unsigned i=0,names_here=0;
 for(;i<model_n;++i)if(model[i].hash==want_hash){++names_here;if(!strcasecmp(model[i].name,name))break;}
 bool hit=i<model_n;unsigned seen=hit?i+1:model_n;unsigned id=0;++calls;visits+=seen;names+=names_here;
 if(seen>max_scan)max_scan=seen;
 if(previous){++last_probe;if(hit&&seen==previous){++last_hit;last_saved+=seen-1;}else ++last_extra;}
 if(hit){++hits;hit_visits+=seen;hit_names+=names_here;++band[cohort(seen)];band_visits[cohort(seen)]+=seen;previous=seen;id=model[i].id;}
 else{
  ++misses;miss_visits+=seen;miss_names+=names_here;previous=0;
  if(model_n==64){++evictions;unsigned old=model[0].id;model_retire[model_free++]=old;
    if(old%3u==0)model_flush_order[model_flush++]=old;
    memmove(model,model+1,63*sizeof(model[0]));--model_n;}
  auto&m=model[model_n++];strcpy(m.name,name);m.hash=want_hash;m.id=id=++model_alloc;
  if(model_n>max_live)max_live=model_n;
 }
#if DUKEMP_XBOX_PML_LOOKUP_MEASURE
 unsigned before=duke_xbox_pml_lookup_receipt.sequence;
#endif
 c_item_t*p=get_resource(name,h);ck(p==&owners[id-1]);verify_list();
 if(calls==1||calls%128u==0){++pubs;verify_receipt();}
#if DUKEMP_XBOX_PML_LOOKUP_MEASURE
 else ck(duke_xbox_pml_lookup_receipt.sequence==before&&!duke_xbox_pml_lookup_receipt.invalid);
#endif
}
static void cycle(unsigned n){
 pml_init();++inits;++pubs;previous=0;ck(buffer_count==1);verify_list();verify_receipt();
 char name[24];
 for(unsigned i=0;i<64;++i){snprintf(name,sizeof(name),"r%u_%02u",n,i);one(name,0x1234);}
 for(unsigned j=0;j<384;++j){
  unsigned i=(j/4*13)%64;snprintf(name,sizeof(name),j&1?"R%u_%02u":"r%u_%02u",n,i);
  one(name,0x1234); // four same exact semantic key uses, several ordinal bands
 }
 for(unsigned i=64;i<97;++i){snprintf(name,sizeof(name),"r%u_%02u",n,i);one(name,0x1234);one(name,0x1234);one(name,0x1234);}
 for(unsigned i=0;i<40;++i){snprintf(name,sizeof(name),"h%u_%02u",n,i);one(name,0);one(name,0);one(name,0);}
 for(unsigned i=0;i<model_n;++i)model_retire[model_free++]=model[i].id;
 close_removed+=model_n;model_n=0;previous=0;
 pml_shutdown();++closes;++pubs;ck(buffer_count==0);verify_list();verify_receipt();
}
int main(){
 cycle(0);cycle(1);
 ck(calls==1334&&model_alloc==274&&allocated==freed&&model_flush==fixes&&fixes==unfixes);
 for(unsigned i=0;i<freed;++i)ck(retire_order[i]==model_retire[i]&&!owners[i].refs);
 for(unsigned i=0;i<flushed;++i)ck(flush_order[i]==model_flush_order[i]);
 ck(max_scan==64&&max_live==64&&last_hit>0&&last_extra>0&&last_saved>0&&evictions>0&&zeroes==240);
 printf("PASS %u checks, calls%u hit%u miss%u visits%u names%u lastprobe%u lasthit%u gross%u extra%u evictions%u closed%u allocated%u flushes%u pubs%u\n",checks,calls,hits,misses,visits,names,last_probe,last_hit,last_saved,last_extra,evictions,close_removed,allocated,flushed,pubs);
}
