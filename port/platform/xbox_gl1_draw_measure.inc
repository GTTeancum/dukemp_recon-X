// Sparse passive timings of the ordinary checked GL1 draw path only.
// No draw, fence, client data or backend ownership is changed.
#if (defined(DUKEMP_XBOX_STAGE_APPEND_EPOCH) && DUKEMP_XBOX_STAGE_APPEND_EPOCH) || defined(DUKEMP_XBOX_STAGE_UV_DEDUP)
#error "draw phase measurement requires the ordinary stock stage path"
#endif
struct gl1_draw_u64 {uint32_t lo,hi;};
struct gl1_draw_bucket {
    uint32_t attempts,completed,sampled,valid;
    gl1_draw_u64 stage_bytes,stage_vertices,submitted,
        sample_bytes,sample_vertices,sample_submitted,
        ticks[5],maximum[5],total,max_total;
};
struct gl1_draw_measure_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,sample_period,publish_period;
    gl1_draw_u64 frequency;
    gl1_draw_bucket kind[2];
};
static_assert(sizeof(gl1_draw_measure_receipt_t)==376,"GL1 draw measurement receipt ABI");
extern "C" {alignas(16) volatile gl1_draw_measure_receipt_t duke_xbox_gl1_draw_measure_receipt={
    {0x454b5544,0x4d575244,0x314c4758,0x54504352},1,sizeof(gl1_draw_measure_receipt_t)
};}
struct gl1_draw_measure_call {
    bool active,sample;
    unsigned kind,point;
    uint32_t bytes,vertices,submitted;
    uint64_t stamp[6];
};
static gl1_draw_measure_receipt_t gdm;
static gl1_draw_measure_call gdm_call;
static uint32_t gdm_seq,gdm_thread,gdm_done;
static const unsigned gdm_sample_period=16,gdm_publish_period=64;
static uint64_t gdm_value(const gl1_draw_u64 &v){return ((uint64_t)v.hi<<32)|v.lo;}
static void gdm_put(gl1_draw_u64 &v,uint64_t n){v.lo=(uint32_t)n;v.hi=(uint32_t)(n>>32);}
static void gdm_bad(unsigned why){__atomic_fetch_or(&duke_xbox_gl1_draw_measure_receipt.invalid,why,__ATOMIC_RELEASE);}
static bool gdm_ok(){return !__atomic_load_n(&duke_xbox_gl1_draw_measure_receipt.invalid,__ATOMIC_ACQUIRE);}
static void gdm_inc(uint32_t &v){if(v==~(uint32_t)0)gdm_bad(1);else ++v;}
static void gdm_add(gl1_draw_u64 &v,uint64_t n){
    const uint64_t old=gdm_value(v);
    if(n>~(uint64_t)0-old)gdm_bad(1);else gdm_put(v,old+n);
}
static void gdm_max(gl1_draw_u64 &v,uint64_t n){if(n>gdm_value(v))gdm_put(v,n);}
static bool gdm_thread_ok(){
    if(!gdm_ok())return false;
    const uint32_t tid=(uint32_t)GetCurrentThreadId();
    uint32_t owner=__atomic_load_n(&gdm_thread,__ATOMIC_ACQUIRE);
    if(!tid){gdm_bad(2);return false;}
    if(!owner){
        __atomic_compare_exchange_n(&gdm_thread,&owner,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
        owner=__atomic_load_n(&gdm_thread,__ATOMIC_ACQUIRE);
    }
    if(owner!=tid){gdm_bad(2);return false;}
    return gdm_ok();
}
static bool gdm_now(uint64_t &out){
    LARGE_INTEGER q={};
    if(!QueryPerformanceCounter(&q)||q.QuadPart<0){gdm_bad(4);return false;}
    out=(uint64_t)q.QuadPart;return true;
}
static void gdm_publish(){
    for(unsigned k=0;k<2;++k){
        const gl1_draw_bucket &b=gdm.kind[k];
        const uint32_t want=b.completed?1u+(b.completed-1u)/gdm_sample_period:0u;
        uint64_t sum=0;
        for(unsigned i=0;i<5;++i){
            const uint64_t n=gdm_value(b.ticks[i]);
            if(n>~(uint64_t)0-sum)gdm_bad(1);else sum+=n;
            if(gdm_value(b.maximum[i])>n||gdm_value(b.maximum[i])>gdm_value(b.max_total))gdm_bad(8);
        }
        if(b.attempts!=b.completed||b.sampled!=want||b.valid!=want||sum!=gdm_value(b.total)||
           gdm_value(b.sample_bytes)>gdm_value(b.stage_bytes)||
           gdm_value(b.sample_vertices)>gdm_value(b.stage_vertices)||
           gdm_value(b.sample_submitted)>gdm_value(b.submitted))gdm_bad(8);
    }
    if((uint64_t)gdm.kind[0].completed+gdm.kind[1].completed!=gdm_done)gdm_bad(8);
    gdm.owner_thread=gdm_thread;gdm.sample_period=gdm_sample_period;gdm.publish_period=gdm_publish_period;
    if(gdm_seq>=0xfffffffdu){gdm_bad(1);return;}
    __atomic_store_n(&duke_xbox_gl1_draw_measure_receipt.sequence,++gdm_seq,__ATOMIC_SEQ_CST);
    duke_xbox_gl1_draw_measure_receipt.status=gdm_ok()?1u:2u;
    const unsigned char *s=(const unsigned char*)&gdm+9u*sizeof(uint32_t);
    volatile unsigned char *d=(volatile unsigned char*)&duke_xbox_gl1_draw_measure_receipt+9u*sizeof(uint32_t);
    for(unsigned i=0;i<sizeof(gdm)-9u*sizeof(uint32_t);++i)d[i]=s[i];
    __atomic_store_n(&duke_xbox_gl1_draw_measure_receipt.sequence,++gdm_seq,__ATOMIC_RELEASE);
}
static void gdm_begin(unsigned kind,unsigned submitted){
    if(!gdm_thread_ok())return;
    if(kind>=2u||!submitted||gdm_call.active){gdm_bad(8);return;}
    gl1_draw_bucket &b=gdm.kind[kind];gdm_inc(b.attempts);
    if(!gdm_ok())return;
    if(!gdm_value(gdm.frequency)){
        LARGE_INTEGER f={};
        if(!QueryPerformanceFrequency(&f)||f.QuadPart<=0){gdm_bad(4);return;}
        gdm_put(gdm.frequency,(uint64_t)f.QuadPart);
    }
    gdm_call.active=true;gdm_call.kind=kind;gdm_call.point=0;
    gdm_call.submitted=submitted;gdm_call.bytes=gdm_call.vertices=0;
    gdm_call.sample=!((b.attempts-1u)&(gdm_sample_period-1u));
    if(gdm_call.sample){gdm_inc(b.sampled);gdm_now(gdm_call.stamp[0]);}
}
static void gdm_point(unsigned point){
    if(!gdm_ok())return;
    if(!gdm_call.active||point!=gdm_call.point+1u||point>=6u){gdm_bad(8);return;}
    gdm_call.point=point;
    if(gdm_call.sample&&gdm_now(gdm_call.stamp[point])&&
       gdm_call.stamp[point]<gdm_call.stamp[point-1u])gdm_bad(4);
}
static void gdm_shape(unsigned vertices,size_t bytes){
    if(!gdm_ok())return;
    if(!vertices||!bytes||bytes>0xffffffffu){gdm_bad(8);return;}
    gdm_call.vertices=vertices;gdm_call.bytes=(uint32_t)bytes;gdm_point(1);
}
static void gdm_finish(){
    // Original checked backend submission and source note_draw already returned.
    if(!gdm_ok())return;
    if(!gdm_call.active||gdm_call.point!=5u||!gdm_call.vertices||!gdm_call.bytes){gdm_bad(8);return;}
    gl1_draw_bucket &b=gdm.kind[gdm_call.kind];gdm_inc(b.completed);gdm_inc(gdm_done);
    gdm_add(b.stage_bytes,gdm_call.bytes);gdm_add(b.stage_vertices,gdm_call.vertices);gdm_add(b.submitted,gdm_call.submitted);
    if(gdm_call.sample){
        const uint64_t total=gdm_call.stamp[5]-gdm_call.stamp[0];
        for(unsigned i=0;i<5;++i){
            const uint64_t n=gdm_call.stamp[i+1]-gdm_call.stamp[i];gdm_add(b.ticks[i],n);gdm_max(b.maximum[i],n);
        }
        gdm_add(b.total,total);gdm_max(b.max_total,total);gdm_inc(b.valid);
        gdm_add(b.sample_bytes,gdm_call.bytes);gdm_add(b.sample_vertices,gdm_call.vertices);gdm_add(b.sample_submitted,gdm_call.submitted);
    }
    gdm_call.active=false;
    if(gdm_done==1u||!(gdm_done&(gdm_publish_period-1u))||!gdm_ok())gdm_publish();
}
