
extern "C" port_dlmallinfo_t dlmallinfo(void){
    ++walks;
    port_dlmallinfo_t h={};
    h.arena=0x200000;h.hblkhd=0x100000;h.usmblks=0x340000;
    h.uordblks=0x2a0000;h.fordblks=0x60000;h.keepcost=0x10000;h.ordblks=13;
    return h;
}
extern "C" size_t dlmalloc_footprint(void){++foot_calls;return (!consistent&&(foot_calls&1u)==0u)?0x301000:0x300000;}
static unsigned checks;
static void ck(bool cond){if(!cond){std::fprintf(stderr,"HOLD %u\n",checks+1);std::abort();}++checks;}
#if defined(DUKEMP_XBOX_MEMORY_CENSUS_LOW512)&&DUKEMP_XBOX_MEMORY_CENSUS_LOW512
static constexpr bool enabled=true;
static bool low(){return census_low512_attempted;}
static void reset_low(){census_low512_attempted=false;}
#else
static constexpr bool enabled=false;
static bool low(){return false;}
static void reset_low(){}
#endif
static void fresh(){
    census_last_present=census_last_band=UINT32_MAX;
    reset_low();
    duke_xbox_memory_census_receipt.sequence=0;
    duke_xbox_memory_census_receipt.status=0;
    duke_xbox_memory_census_receipt.samples=0;
    duke_xbox_memory_census_receipt.presents=0;
    queries=walks=foot_calls=0;
}
static void call(unsigned frame,bool force,unsigned avail,unsigned after,bool ok1,bool ok2,bool stable,unsigned expect_walk,unsigned expect_publish){
    first_available=avail;last_available=after;first_ok=ok1;last_ok=ok2;consistent=stable;
    queries=0;foot_calls=0;
    unsigned old_walk=walks,old_seq=duke_xbox_memory_census_receipt.sequence,old_samples=duke_xbox_memory_census_receipt.samples;
    const auto old_frame=duke_xbox_memory_census_receipt.presents;
    sample_memory_census(frame,force);
    ck(queries==1+expect_walk&&walks==old_walk+expect_walk&&foot_calls==2*expect_walk);
    ck(duke_xbox_memory_census_receipt.sequence==old_seq+2*expect_publish&&!(duke_xbox_memory_census_receipt.sequence&1u));
    ck(duke_xbox_memory_census_receipt.samples==old_samples+expect_publish);
    if(expect_publish){
        auto&r=duke_xbox_memory_census_receipt;
        ck(r.magic[0]==0x454b5544&&r.magic[1]==0x534e434d&&r.magic[2]==0x314c4758&&r.magic[3]==0x54504352);
        ck(r.version==1&&r.size==116&&r.status==1&&r.presents==frame);
        ck(r.total==16384&&r.available==avail&&r.available_after==after&&r.vm_committed==0x01234000&&r.vm_reserved==0x02345000);
        ck(r.cache_pages==16&&r.pool_pages==5&&r.stack_pages==384&&r.image_pages==1322);
        ck(r.arena==0x200000&&r.mmapped==0x100000&&r.max_footprint==0x340000&&r.used==0x2a0000&&r.free_bytes==0x60000&&r.top_bytes==0x10000&&r.free_chunks==13);
        ck(r.footprint_before==0x300000&&r.footprint_after==(stable?0x300000u:0x301000u)&&r.valid_heap==(unsigned)stable);
    }else ck(duke_xbox_memory_census_receipt.presents==old_frame);
}
int main(){
 fresh();
 call(0,true,500,500,1,1,1,1,1);ck(!low());
 call(0,true,6400,6400,1,1,1,1,1);ck(!low()&&census_last_present==0);
 call(13,false,1984,1984,1,1,1,1,1);ck(census_last_present==13&&census_last_band==3&&!low());
 call(14,false,513,513,1,1,1,0,0);ck(!low());
 call(16,false,512,491,1,1,1,enabled,enabled);ck(low()==enabled&&census_last_present==13&&census_last_band==3);
 call(17,false,0,0,1,1,1,0,0);ck(low()==enabled);
 call(20,false,37,37,1,1,1,0,0);
 call(21,false,37,40,1,1,1,1,1);ck(census_last_present==21&&census_last_band==0);
 call(22,false,300,300,1,1,1,0,0);
 call(21+120,false,37,40,1,1,0,1,1);ck(!duke_xbox_memory_census_receipt.valid_heap);
 ck(walks==5+(unsigned)enabled);
 fresh();
 call(0,true,6000,6000,1,1,1,1,1);
 call(1,false,1,1,0,1,1,0,0);ck(!low());
 call(2,false,20000,20000,1,1,1,0,0);ck(!low());
 call(3,false,0,0,1,0,1,enabled,0);ck(low()==enabled&&census_last_present==0);
 call(4,false,0,0,1,1,1,0,0);
 call(8,false,0,0,1,1,1,1,1);ck(census_last_present==8);
 ck(walks==2+(unsigned)enabled);
 fresh();
 call(0,false,512,512,1,1,1,1,1);ck(low()==enabled&&census_last_present==0);
 call(1,false,500,500,1,1,1,0,0);
 call(8,false,37,37,1,1,1,1,1);ck(census_last_present==8);
 call(9,true,37,37,1,1,1,1,1);ck(low()==enabled);
 ck(walks==3);
 std::printf("PASS %u source numeric checks low512=%u; ordinary cadence unchanged\n",checks,unsigned(enabled));
}
