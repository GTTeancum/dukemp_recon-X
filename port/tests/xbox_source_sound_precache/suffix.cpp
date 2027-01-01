static void call_check(snd_element_t &e,unsigned expected_pages,unsigned band,unsigned calls,unsigned samples){
 pages=expected_pages;unsigned before=nev;d.snd_precache_sound(&e);
 ck(nev==before&&e.item->refs==1&&e.item->mem_data&&e.item->atime==e.item->manager->ticker);
#if defined(DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE) && DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE
 const volatile source_sound_precache_t &r=duke_xbox_source_sound_precache_receipt;
 ck(!r.invalid&&!r.reason&&r.status==1&&r.sequence==samples*2&&r.samples==samples);
 ck(r.calls==calls&&r.queries==calls&&r.total_pages==16384&&r.available_pages==expected_pages);
 ck(r.band==band&&r.thread==28&&r.limit==2048&&r.tracked==9&&r.items==9&&r.encoded_items==8);
 ck(r.encoded_bytes==41u*65536u&&r.eligible_items==3&&r.eligible_bytes==7u*65536u);
 ck(r.referenced_items==1&&r.referenced_bytes==65536u&&r.unref_items==8&&r.unref_bytes==40u*65536u);
 ck(r.excluded_unref_items==5&&r.excluded_unref_bytes==33u*65536u&&r.zero_encoded==1);
 ck(r.slabs==1&&r.ticker==777u);
#endif
}
int main(){
 memory_manager m={};c_item_t slab[256]={};c_item_t*tab[]={slab};m.citems=tab;m.num_citas=1;m.ticker=777;
 for(unsigned i=0;i<256;++i){slab[i].manager=&m;slab[i].index=i;slab[i].atime=1;slab[i].flags=CI_USED;slab[i].ci_ops=&ops;}
 slab[0].refs=1;snd_element_t current={SEF_STREAM,&slab[0]};
 d.snd_precache_sound(&current);ck(!slab[0].mem_data&&nev==0);
 current.flags=0;d.state=HS_idle;source_bytes=65536;d.snd_precache_sound(&current);ck(slab[0].mem_data&&nev==3&&ssc_tracked==1);
 for(unsigned i=1;i<9;++i){source_bytes=(i+1)*65536u;source_wav=i==3;source_voices=0;ck(d.ci_mem_load(&slab[i])!=0);}
 slab[2].fixed=1;slab[5].atime=777;slab[6].locked=1;slab[7].hw_refs=1;slab[8].parent=slab;
 ck(ssc_tracked==9&&nev==27&&written.v==0&&taken.v==0);
 d.state=HS_running;
 call_check(current,2048,4,1,1);ck(m.mem_lru.first==&slab[0]&&precache_moves==1);call_check(current,2047,3,2,2);call_check(current,1023,2,3,3);
 call_check(current,511,1,4,4);call_check(current,127,0,5,5);
 for(unsigned i=6;i<=2048;++i){
  pages=(i%32==0&&i%64!=0)?2048u:(i%2?2048u:127u);
  d.snd_precache_sound(&current);ck(current.item->refs==1&&current.item->mem_data);
#if defined(DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE) && DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE
  ck(duke_xbox_source_sound_precache_receipt.samples==5u+i/16u);
#endif
 }
 ck(written.v==0&&taken.v==0&&nev==27&&ssc_calls==0&&ssc_samples==0&&ssc_seq==0);
#if defined(DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE) && DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE
 const volatile source_sound_precache_t&r=duke_xbox_source_sound_precache_receipt;
 ck(r.status==3&&!r.invalid&&!r.reason&&r.calls==2048&&r.queries==2048&&r.sequence==266&&r.samples==133);
 ck(r.available_pages==127&&r.eligible_items==3&&r.eligible_bytes==7u*65536u);
 ck(queries==2048u&&threads==2048u&&spp_done==1u);
#endif
 for(unsigned i=0;i<32;++i)d.snd_precache_sound(&current);
#if defined(DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE) && DUKEMP_XBOX_SOURCE_SOUND_PRECACHE_MEASURE
 ck(r.status==3&&r.sequence==266&&r.calls==2048&&queries==2048u&&threads==2048u);
#else
 ck(!queries&&!threads);
#endif
 ck(written.v==0&&taken.v==0&&nev==27);
 for(unsigned i=0;i<9;++i)d.ci_mem_free(&slab[i]);
 ck(ssc_tracked==0&&!ssc_manager&&written.v==9&&nev==45);
 printf("PASS %u original loads%u frees%u queued%u precache_moves%u queries%u threads%u\n",checks,next_owner,written.v,written.v,precache_moves,queries,threads);
}
