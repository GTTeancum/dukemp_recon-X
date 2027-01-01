// Passive elapsed ticks around the existing checked GL1 texture fences.
// No GL call, texture data, resource owner or synchronization is changed.
struct gl1_fence_u64 {uint32_t lo,hi;};
struct gl1_fence_receipt_t {
    uint32_t magic[4],version,size,sequence,status,reason,samples,attempts,completed,last_kind,invalid;
    gl1_fence_u64 frequency;
    uint32_t entered[5],returned[5],valid[5];
    gl1_fence_u64 ticks[5],maximum[5],last_ticks;
};
static_assert(sizeof(gl1_fence_receipt_t)==212,"GL1 fence timing receipt ABI");
extern "C" {alignas(16) volatile gl1_fence_receipt_t duke_xbox_gl1_fence_receipt={
    {0x454b5544,0x45434e46,0x314c4758,0x54504352},1,sizeof(gl1_fence_receipt_t)
};}
struct gl1_fence_tick {uint64_t value;bool valid;};
static gl1_fence_receipt_t gft;
static uint32_t gft_seq;
static bool gft_clock_checked;
static uint64_t gft_value(const gl1_fence_u64 &v){return ((uint64_t)v.hi<<32)|v.lo;}
static void gft_put(gl1_fence_u64 &v,uint64_t n){v.lo=(uint32_t)n;v.hi=(uint32_t)(n>>32);}
static void gft_bad(unsigned why){if(!gft.reason)gft.reason=why;}
static void gft_inc(uint32_t &v){if(v==~(uint32_t)0)gft_bad(1);else ++v;}
static void gft_publish(){
    gft_inc(gft.samples);gft.status=gft.reason?2u:1u;
    __atomic_store_n(&duke_xbox_gl1_fence_receipt.sequence,++gft_seq,__ATOMIC_SEQ_CST);
    const unsigned char *s=(const unsigned char*)&gft+7u*sizeof(uint32_t);
    volatile unsigned char *d=(volatile unsigned char*)&duke_xbox_gl1_fence_receipt+7u*sizeof(uint32_t);
    for(unsigned i=0;i<sizeof(gft)-7u*sizeof(uint32_t);++i)d[i]=s[i];
    __atomic_store_n(&duke_xbox_gl1_fence_receipt.sequence,++gft_seq,__ATOMIC_RELEASE);
}
static gl1_fence_tick gft_now(){
    if(!gft_clock_checked){
        LARGE_INTEGER f={};gft_clock_checked=true;
        if(!QueryPerformanceFrequency(&f)||f.QuadPart<=0)gft_bad(2);
        else gft_put(gft.frequency,(uint64_t)f.QuadPart);
    }
    if(!gft_value(gft.frequency))return {0,false};
    LARGE_INTEGER q={};
    if(!QueryPerformanceCounter(&q)||q.QuadPart<0){gft_bad(3);return {0,false};}
    return {(uint64_t)q.QuadPart,true};
}
static gl1_fence_tick gft_begin(unsigned kind){
    gft_inc(gft.attempts);
    if(kind>=5u){gft_bad(4);return {0,false};}
    gft_inc(gft.entered[kind]);return gft_now();
}
static void gft_end(unsigned kind,const gl1_fence_tick &a,const gl1_fence_tick &b){
    // Only called after the original glFinish and its original checked return.
    gft_inc(gft.completed);gft.last_kind=kind;
    if(kind>=5u){gft_bad(4);gft_inc(gft.invalid);gft_publish();return;}
    gft_inc(gft.returned[kind]);
    if(!a.valid||!b.valid||b.value<a.value||gft.returned[kind]>gft.entered[kind]){
        gft_bad(5);gft_inc(gft.invalid);gft_put(gft.last_ticks,0);
    }else{
        const uint64_t dt=b.value-a.value,old=gft_value(gft.ticks[kind]);
        if(dt>~(uint64_t)0-old){gft_bad(1);gft_inc(gft.invalid);}
        else{
            gft_inc(gft.valid[kind]);gft_put(gft.ticks[kind],old+dt);gft_put(gft.last_ticks,dt);
            if(dt>gft_value(gft.maximum[kind]))gft_put(gft.maximum[kind],dt);
        }
    }
    // All calls are counted; publish sparsely to avoid per-mip full receipt overhead.
    if(gft.completed==1u||!(gft.completed&63u)||gft.reason)gft_publish();
}
