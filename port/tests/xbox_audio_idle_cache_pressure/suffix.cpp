
static void buffer(port_sound_t&s,int frames,int channels,bool encoded,unsigned voices,unsigned age){
 s={};s.frames=frames;s.channels=channels;s.rate=22050;s.length=frames;s.voices=(int)voices;s.used=age;
 s.file=encoded?&opaque:nullptr;s.size=encoded?1000:0;
 s.all.data=(short*)malloc(bytes_of(&s));ck(s.all.data!=nullptr);++allocated;
 s.all.room=frames;s.all.count=frames;kept+=bytes_of(&s);
}
static void step(){idle_cache_choice c=icp_choose();icp_retire(c);}
static void next_choice(){for(unsigned i=0;i<8u;++i)step();}
#if EXPECT_TIGHT
static constexpr unsigned expect_enter=128,expect_leave=256;
#else
static constexpr unsigned expect_enter=512,expect_leave=768;
#endif
static void gate_matrix(){
 // Exact original candidate selection with empty owner list. Both starting
 // states at all valid pages; these are synthetic numeric memory receipts.
 auto&r=duke_xbox_idle_cache_pressure_receipt;
 for(unsigned initial=0;initial<2;++initial)for(unsigned p=0;p<=16384u;++p){
  icp_pause=0;icp_active=initial!=0;available=p;
  unsigned before=icp_samples,calls=icp_calls;
  auto c=icp_choose();
  const bool active=p<expect_leave&&(initial||p<expect_enter);
  ck(!c.sound&&!icp_attempts&&!icp_completed&&!icp_disabled);
  ck(icp_active==active&&icp_calls==calls+1&&icp_pause==7);
  const unsigned report=active||(initial&&p>=expect_leave);
  ck(icp_samples==before+report);
  if(report)ck(r.status==1&&r.reason==(active?4u:2u)&&r.free_before==p&&r.free_after==p&&r.total_pages==16384u);
 }
 // One actual check per eight ordinary idle-call returns, same in both modes.
 icp_active=true;icp_pause=0;available=0;unsigned before=icp_samples;
 step();ck(icp_samples==before+1);
 for(unsigned i=0;i<7;++i){step();ck(icp_samples==before+1);}
 step();ck(icp_samples==before+2);
 icp_pause=0;icp_active=false;available=expect_enter;
}
int main(){
 gate_matrix();
 port_sound_t s[6]={};
 buffer(s[0],1024,2,true,1,0); // active, even if oldest
 buffer(s[1],1024,1,false,0,0); // decoded-only original WAV
 buffer(s[2],406602,1,true,0,5); // 813204
 buffer(s[3],113664,2,true,0,2); // 454656
 buffer(s[4],32768,1,true,0,2); // tied age; earlier s[3] wins
 s[5].file=&opaque;s[5].size=2000;s[5].frames=100;s[5].channels=1;s[5].used=0; // no decoded backing
 for(unsigned i=0;i<5;++i)s[i].next=&s[i+1];sounds=s;
 // Model a currently open decoder marker on the selected owner; no decoder
 // or media bytes are used. The exact existing forget_data will close once.
 s[3].all.ogg=&decoder_marker;s[3].all.count=123;
 int start=kept;step();ck(!icp_attempts&&!icp_active&&kept==start);
 available=expect_enter-1;next_choice();
 auto&r=duke_xbox_idle_cache_pressure_receipt;
 ck(r.status==3&&r.attempts==1&&r.completed==1&&r.selected_bytes==454656&&r.eligible_count==3&&r.eligible_bytes==1333396);
 ck(r.kept_before==(uint32_t)start&&r.kept_after==(uint32_t)(start-454656)&&r.free_before==expect_enter-1&&r.free_after==expect_enter-1);
 ck(kept==start-454656&&icp_retired==454656&&!s[3].all.data&&!s[3].all.ogg&&s[3].file==&opaque&&s[3].size==1000&&s[3].frames==113664&&s[3].length==113664&&s[3].used==2);
 ck(s[0].all.data&&s[1].all.data&&s[2].all.data&&s[4].all.data&&decoder_marker.closed&&closed==1&&freed==1);
 available=expect_enter;next_choice(); // hysteresis: still below target
 ck(r.status==3&&r.completed==2&&r.selected_bytes==65536&&icp_retired==520192&&!s[4].all.data&&s[2].all.data);
 available=expect_leave;next_choice();ck(!icp_active&&icp_completed==2&&r.reason==2&&s[2].all.data);
 available=expect_enter-1;next_choice();ck(icp_active&&icp_completed==3&&icp_retired==1333396&&!s[2].all.data&&kept==6144);
 next_choice();ck(r.status==1&&r.reason==4&&!r.selected_bytes&&!r.eligible_bytes&&s[0].all.data&&s[1].all.data&&icp_completed==3);
 // Existing encoded owner survives; a modeled ordinary re-decode can fill
 // the same shared buffer later, and the exact old eligible rule can drop it.
 s[2].all.data=(short*)malloc(bytes_of(&s[2]));ck(s[2].all.data!=nullptr);++allocated;
 s[2].all.room=s[2].frames;s[2].all.count=s[2].frames;kept+=bytes_of(&s[2]);
 next_choice();ck(icp_completed==4&&icp_retired==2146600&&kept==6144&&!s[2].all.data);
 ck(s[2].file==&opaque&&s[2].size==1000&&s[0].voices==1&&s[0].all.data&&s[1].all.data);
 // Ordinary fixture final cleanup, not eviction of a live source owner.
 forget_data(&s[0]);forget_data(&s[1]);ck(!kept&&freed==allocated&&closed==1&&!icp_disabled);
 printf("PASS idle-cache %u checks, original forget_data owner retirements %u, logical decoded bytes %llu, real host allocations/frees %u/%u\n",checks,icp_completed,(unsigned long long)icp_retired,allocated,freed);
}
