// Passive original source mip-chain lifetime and microsecond accounting.
// No source pixels, texture identities, GL state or synchronization recorded.
#include <stdint.h>
#include <stddef.h>
#include "p3/if_tmr.h"
struct mip_measure_u64 {uint32_t lo,hi;};
struct mip_measure_receipt_t {
    uint32_t magic[4],version,size,sequence,status,reason,phase,samples,
        sets,skips,gens,destroys,active,scratch_allocs,scratch_frees,scratch_current,scratch_peak,
        gen_kind[5],last_input_w,last_input_h,last_output_w,last_output_h,last_bpp,last_kind,last_written;
    mip_measure_u64 gen_logical_pixels,gen_written_pixels,gen_logical_bytes,gen_written_bytes,
        skip_pixels,skip_bytes,scratch_total,logical_pixels_kind[5],written_pixels_kind[5],gen_us_kind[5],
        elapsed_us[4],max_us[4];
};
typedef char mip_measure_receipt_size[(sizeof(mip_measure_receipt_t)==368)?1:-1];
extern "C" { __attribute__((aligned(16))) volatile mip_measure_receipt_t duke_xbox_mip_measure_receipt={
    {0x454b5544,0x4d50494d,0x314c4758,0x54504352},1,sizeof(mip_measure_receipt_t)
};}
struct mip_measure_call {
    const void *owner,*surface,*temp;
    uint32_t w,h,pitch,bpp;
};
static mip_measure_call mmip_last;
static mip_measure_receipt_t mmip;
static uint32_t mmip_seq;
static const uint32_t mmip_limit=64u*1024u*1024u;
static void mmip_bad(unsigned why){if(!mmip.reason)mmip.reason=why;}
static uint64_t mmip_value(const mip_measure_u64 &v){return ((uint64_t)v.hi<<32)|v.lo;}
static void mmip_put(mip_measure_u64 &v,uint64_t n){v.lo=(uint32_t)n;v.hi=(uint32_t)(n>>32);}
static void mmip_add(mip_measure_u64 &v,uint64_t n){
    const uint64_t old=mmip_value(v);
    if(n>~(uint64_t)0-old){mmip_bad(1);return;}
    mmip_put(v,old+n);
}
static void mmip_inc(uint32_t &v){if(v==~(uint32_t)0)mmip_bad(1);else ++v;}
static void mmip_publish(unsigned phase){
    mmip.phase=phase;mmip_inc(mmip.samples);mmip.status=mmip.reason?2u:1u;
    __atomic_store_n(&duke_xbox_mip_measure_receipt.sequence,++mmip_seq,__ATOMIC_SEQ_CST);
    const unsigned char *src=(const unsigned char*)&mmip+7u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_mip_measure_receipt+7u*sizeof(uint32_t);
    for(unsigned n=0;n<sizeof(mmip)-7u*sizeof(uint32_t);++n)dst[n]=src[n];
    __atomic_store_n(&duke_xbox_mip_measure_receipt.sequence,++mmip_seq,__ATOMIC_RELEASE);
}
static uint64_t mmip_now(){if(!tmr_read){mmip_bad(2);return 0;}return tmr_read();}
static uint64_t mmip_clock(unsigned op,uint64_t begin,uint64_t end){
    if(end<begin){mmip_bad(2);return 0;}
    const uint64_t us=end-begin;
    mmip_add(mmip.elapsed_us[op],us);
    if(us>mmip_value(mmip.max_us[op]))mmip_put(mmip.max_us[op],us);
    return us;
}
static bool mmip_extent(uint32_t w,uint32_t h,uint32_t bpp,uint32_t &pixels,uint32_t &bytes){
    if(!w||!h||!bpp||w>mmip_limit/h)return false;
    pixels=w*h;
    if(pixels>mmip_limit/bpp)return false;
    bytes=pixels*bpp;return true;
}
static bool mmip_same(const mip_measure_call &p){
    return mmip.active&&p.owner==mmip_last.owner&&p.surface==mmip_last.surface&&p.temp==mmip_last.temp&&
        p.w==mmip_last.w&&p.h==mmip_last.h&&p.pitch==mmip_last.pitch&&p.bpp==mmip_last.bpp;
}
static bool mmip_next(const mip_measure_call &p,const mip_measure_call &q){
    return q.owner==p.owner&&q.bpp==p.bpp&&q.w==(p.w>1u?p.w>>1:1u)&&q.h==(p.h>1u?p.h>>1:1u)&&q.pitch==(p.pitch>>1);
}
static void mmip_set(const mip_measure_call &q,uint64_t begin,uint64_t end){
    mmip_inc(mmip.sets);mmip_clock(0,begin,end);
    uint32_t pixels=0,bytes=0;
    if(mmip.active||mmip.scratch_current||!q.owner||q.temp||!mmip_extent(q.w,q.h,q.bpp,pixels,bytes)||
       q.pitch!=(uint64_t)q.w*q.bpp)mmip_bad(3);
    mmip_last=q;mmip.active=1;mmip_publish(1);
}
static void mmip_skip(const mip_measure_call &p,const mip_measure_call &q,uint64_t begin,uint64_t end){
    mmip_inc(mmip.skips);mmip_clock(1,begin,end);
    uint32_t pixels=0,bytes=0;
    if(!mmip_same(p)||!mmip_next(p,q)||q.temp!=p.temp||!mmip_extent(p.w,p.h,p.bpp,pixels,bytes)||
       !p.surface||bytes>~(uintptr_t)0-(uintptr_t)p.surface||
       (uintptr_t)q.surface!=(uintptr_t)p.surface+bytes)mmip_bad(4);
    else {mmip_add(mmip.skip_pixels,pixels);mmip_add(mmip.skip_bytes,bytes);}
    mmip_last=q;
    if(mmip.reason)mmip_publish(2);
}
static void mmip_gen(const mip_measure_call &p,const mip_measure_call &q,uint64_t begin,uint64_t end){
    mmip_inc(mmip.gens);const uint64_t us=mmip_clock(2,begin,end);
    uint32_t pixels=0,bytes=0;const bool first=p.temp==0;
    if(!mmip_same(p)||!mmip_next(p,q)||!q.temp||q.surface!=q.temp||
       !mmip_extent(q.w,q.h,q.bpp,pixels,bytes)||(!first&&q.temp!=p.temp)||
       (first?mmip.scratch_current!=0:(!mmip.scratch_current||bytes>mmip.scratch_current)))mmip_bad(5);
    else{
        if(first){
            mmip_inc(mmip.scratch_allocs);mmip.scratch_current=bytes;
            if(bytes>mmip.scratch_peak)mmip.scratch_peak=bytes;
            mmip_add(mmip.scratch_total,bytes);
        }
        // Exact original loops: both dimensions >1 write width*height;
        // the unchanged degenerate branch writes ONLY width pixels.
        const bool rect=p.w>1u&&p.h>1u;
        const unsigned k=p.bpp==3u?(rect?0u:2u):p.bpp==4u?(rect?1u:3u):4u;
        const uint32_t written=k==4u?0u:(rect?pixels:q.w);
        mmip_inc(mmip.gen_kind[k]);mmip_add(mmip.logical_pixels_kind[k],pixels);
        mmip_add(mmip.written_pixels_kind[k],written);mmip_add(mmip.gen_us_kind[k],us);
        mmip_add(mmip.gen_logical_pixels,pixels);mmip_add(mmip.gen_written_pixels,written);
        mmip_add(mmip.gen_logical_bytes,bytes);mmip_add(mmip.gen_written_bytes,(uint64_t)written*p.bpp);
        mmip.last_input_w=p.w;mmip.last_input_h=p.h;mmip.last_output_w=q.w;mmip.last_output_h=q.h;
        mmip.last_bpp=p.bpp;mmip.last_kind=k;mmip.last_written=written;
    }
    mmip_last=q;
    // No per-mip publication except the first actual requested scratch
    // allocation or an invalid observation. Every ordinary destroy publishes.
    if(first||mmip.reason)mmip_publish(3);
}
static void mmip_destroy(const mip_measure_call &p,uint64_t begin,uint64_t end){
    mmip_inc(mmip.destroys);mmip_clock(3,begin,end);
    // Invoked after the original mm_free_mem (when present) returns.
    // The original member is not nulled; only the private observer is reset.
    if(!mmip_same(p)||(p.temp?mmip.scratch_current==0:mmip.scratch_current!=0))mmip_bad(6);
    else if(p.temp){mmip_inc(mmip.scratch_frees);mmip.scratch_current=0;}
    mmip.active=0;memset(&mmip_last,0,sizeof(mmip_last));
    mmip_publish(4);
}
