// Included by the optional exact checked display observer only. Aggregate
// observations, no memory or display mutation, no pointer or pixel output.
extern "C" uint32_t duke_pbkit_color_count(void),duke_pbkit_color_allocation_bytes(void),duke_pbkit_dual_state(unsigned);
struct hal_measure_t {
    uint32_t magic[4],version,size,sequence,status;
    uint32_t modes,epoch,width,height,hal_bytes,color_bytes,presents,hash_checks,
             changed_hash,hal_scanouts,invalid,first_available,last_available,
             close_attempts,close_success,active,last_invalid;
};
static_assert(sizeof(hal_measure_t)==100,"HAL surface measurement ABI");
extern "C" {alignas(16) volatile hal_measure_t duke_xbox_hal_surface_measure_receipt={
    {0x454b5544,0x4d4c4148,0x314c4758,0x54504352},1,sizeof(hal_measure_t)
};}
static uint32_t hm_seq,hm_begin_hash0,hm_begin_hash1,hm_base,hm_size,hm_owner_presents;
static uintptr_t hm_fb;
static bool hm_valid;
static volatile hal_measure_t &hm=duke_xbox_hal_surface_measure_receipt;
static uint32_t hm_phys(uintptr_t p){return (uint32_t)p&0x03ffffffu;}
static bool hm_outside(uint32_t a,uint32_t b,uint32_t n){return a<b||a-b>=n;}
static bool hm_fail(uint32_t reason){hm_valid=false;++hm.invalid;hm.last_invalid=reason;hm.status=2;return false;}
static void hm_start_seq(){__atomic_store_n(&hm.sequence,++hm_seq,__ATOMIC_SEQ_CST);}
static void hm_end_seq(){__atomic_store_n(&hm.sequence,++hm_seq,__ATOMIC_RELEASE);}
static void hm_hash(bool first){
    if(!hm_valid)return;
    if((uintptr_t)XVideoGetFB()!=hm_fb||MmQueryAllocationSize((void*)hm_fb)!=hm_size){hm_fail(4);return;}
    // Two independent 32-bit fingerprints over current full extent; only
    // the equality result is published. This cannot prove no transient write.
    const volatile uint32_t *p=(const volatile uint32_t*)hm_fb;
    uint32_t a=2166136261u,b=0x9e3779b9u;
    for(uint32_t i=0;i<hm_size/4;++i){const uint32_t x=p[i];a=(a^x)*16777619u;b=((b<<7)|(b>>25))+(x^i);}
    ++hm.hash_checks;
    if(first){hm_begin_hash0=a;hm_begin_hash1=b;}
    else if(a!=hm_begin_hash0||b!=hm_begin_hash1)++hm.changed_hash;
}
static bool hm_scan(uint32_t submitted,uint32_t next){
    if(!hm_valid)return false;
    const uint32_t hbase=hm_phys(hm_fb),front=duke_pbkit_dual_state(4);
    if(!hm_outside(front,hbase,hm_size)){++hm.hal_scanouts;return hm_fail(5);}
    if((uintptr_t)XVideoGetFB()!=hm_fb||submitted==next||front!=submitted||
       (submitted!=hm_base&&submitted!=hm_base+hm_size)||
       (next!=hm_base&&next!=hm_base+hm_size))return hm_fail(6);
    return true;
}
static void hal_measure_present(const port_xbox_gl1_buffer_t &submitted,const port_xbox_gl1_buffer_t &next,uint32_t epoch){
    hm_start_seq();
    const uint32_t a=hm_phys(submitted.address),b=hm_phys(next.address),base=a<b?a:b;
    if(!hm.active||hm.epoch!=epoch){
        if(hm.active)hm_fail(1);
        ++hm.modes;hm.epoch=epoch;hm.active=1;hm.status=1;hm_valid=true;hm_owner_presents=0;
        hm.width=submitted.width;hm.height=submitted.height;hm_fb=(uintptr_t)XVideoGetFB();hm_base=base;
        const uint32_t w=submitted.width,h=submitted.height;
        if(!((w==640&&h==480)||(w==1280&&h==720))||submitted.pitch!=4*w||next.width!=w||next.height!=h||next.pitch!=4*w||!hm_fb||!submitted.address||!next.address){hm_fail(2);hm_end_seq();return;}
        hm_size=4*w*h;const uint32_t hbase=hm_phys(hm_fb);
        hm.hal_bytes=(uint32_t)MmQueryAllocationSize((void*)hm_fb);hm.color_bytes=duke_pbkit_color_allocation_bytes();
        if(hm.hal_bytes!=hm_size||duke_pbkit_color_count()!=2||hm.color_bytes!=2*hm_size||
           (hbase&4095)||hbase>0x04000000u-hm_size||base>0x04000000u-2*hm_size||
           (a>b?a-b:b-a)!=hm_size||!(hbase+hm_size<=base||base+2*hm_size<=hbase)){hm_fail(3);hm_end_seq();return;}
        hm.first_available=at_present;
        if(hm_scan(a,b))hm_hash(true);
    }else if(hm_scan(a,b)&&hm_owner_presents%120==0)hm_hash(false);
    ++hm_owner_presents;++hm.presents;hm.last_available=at_present;hm_end_seq();
}
static void hal_measure_before_close(){
    hm_start_seq();++hm.close_attempts;
    if(hm_valid&&hm.active){const uint32_t front=duke_pbkit_dual_state(4);if(!hm_outside(front,hm_phys(hm_fb),hm_size)){++hm.hal_scanouts;hm_fail(7);}else if(front!=hm_base&&front!=hm_base+hm_size)hm_fail(8);else hm_hash(false);}
    hm_end_seq();
}
static void hal_measure_closed(){hm_start_seq();++hm.close_success;hm.active=0;hm_valid=false;hm_end_seq();}
