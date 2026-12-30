#!/usr/bin/env python3
"""Read-only diagnostic for actual PBKit software push-buffer extents.
Exact source copy only. No command byte reads, hardware register changes,
new device accesses, altered buffer size, resets, waits, or source decisions.
"""
import hashlib
import pathlib
import sys

SHA = "69984d6e98e246eaeeda183be6206f548a6df3603a66ef8794dc421551ad84b9"
NOTE = b"""
/* Optional DukeMP diagnostic: actual PBKit-owned software pointer extent,
 * not GPU retirement, command contents, or a proposed allocation policy. */
struct duke_pbkit_push_note {
    uint32_t magic[4],version,size,sequence,status,epochs,nominal_bytes,
        request_bytes,blocks,resets,software_head_returns,invalid,overruns,
        latest_end,latest_block,epoch_peak_end,all_peak_end,all_peak_block,
        max_reset_entry,published;
};
_Static_assert(sizeof(struct duke_pbkit_push_note)==92,"push note layout");
__attribute__((aligned(16))) volatile struct duke_pbkit_push_note duke_pbkit_push_highwater={
    .magic={0x454b5544,0x48535550,0x314b4250,0x54504352},.version=1,
    .size=sizeof(struct duke_pbkit_push_note)
};
static struct duke_pbkit_push_note duke_push;
static uint32_t duke_push_seq;

static void duke_push_count(uint32_t *v) {
    if (*v != UINT32_MAX) ++*v;
}
static void duke_push_publish(void) {
    duke_push_count(&duke_push.published);
    duke_push.status=duke_push.invalid?2u:duke_push.overruns?3u:1u;
    __atomic_store_n(&duke_pbkit_push_highwater.sequence,++duke_push_seq,__ATOMIC_SEQ_CST);
    /* Source observer is on the ordinary PBKit call thread; receipt readers
     * use two same even sequence reads. Only exact metadata is published. */
    const unsigned char *src=(const unsigned char *)&duke_push+7u*4u;
    volatile unsigned char *dst=(volatile unsigned char *)&duke_pbkit_push_highwater+7u*4u;
    for(unsigned i=0;i<sizeof(duke_push)-7u*4u;++i) dst[i]=src[i];
    __atomic_store_n(&duke_pbkit_push_highwater.sequence,++duke_push_seq,__ATOMIC_RELEASE);
}
static bool duke_push_offset(const uint32_t *p,uint32_t *offset) {
    uintptr_t base=(uintptr_t)pb_Head,tail=(uintptr_t)pb_Tail,at=(uintptr_t)p;
    uint32_t size=pb_Size;
    /* pb_init owns exactly nominal_size+8192 bytes. Accept metadata in the
     * actual padded backing to record nominal overflow, never read its bytes. */
    if(!base||!p||size<65536u||(size&(size-1u))||size>UINT32_MAX-8192u||
       base>UINTPTR_MAX-(uintptr_t)(size+8192u)||tail!=base+size||
       (base&3u)||(at&3u)||at<base||at>base+size+8192u) return false;
    *offset=(uint32_t)(at-base);
    return true;
}
static void duke_push_open(void) {
    duke_push_count(&duke_push.epochs);
    duke_push.nominal_bytes=pb_Size;
    duke_push.request_bytes=pb_Size<=UINT32_MAX-8192u?pb_Size+8192u:0;
    duke_push.epoch_peak_end=duke_push.latest_end=duke_push.latest_block=0;
    uint32_t offset=0;
    if(!duke_push_offset(pb_Put,&offset)||offset) duke_push_count(&duke_push.invalid);
    duke_push_publish();
}
static void duke_push_end(const uint32_t *end) {
    duke_push_count(&duke_push.blocks);
    uint32_t begin=0,finish=0;
    if(!duke_push_offset(pb_Put,&begin)||!duke_push_offset(end,&finish)||finish<begin) {
        duke_push_count(&duke_push.invalid);duke_push_publish();return;
    }
    uint32_t span=finish-begin;
    duke_push.latest_end=finish;duke_push.latest_block=span;
    bool new_peak=false;
    if(finish>duke_push.epoch_peak_end) {duke_push.epoch_peak_end=finish;new_peak=true;}
    if(finish>duke_push.all_peak_end) duke_push.all_peak_end=finish;
    if(span>duke_push.all_peak_block) {duke_push.all_peak_block=span;new_peak=true;}
    if(finish>pb_Size) {duke_push_count(&duke_push.overruns);new_peak=true;}
    if(new_peak||!(duke_push.blocks&63u)) duke_push_publish();
}
static void duke_push_reset(const uint32_t *before) {
    duke_push_count(&duke_push.resets);
    uint32_t offset=0,after=0;
    if(!duke_push_offset(before,&offset)||!duke_push_offset(pb_Put,&after)) {
        duke_push_count(&duke_push.invalid);duke_push_publish();return;
    }
    bool peak=offset>duke_push.max_reset_entry;
    if(peak) duke_push.max_reset_entry=offset;
    /* Existing source pb_jump_to_head sets the software Put before waiting.
     * This is strictly a source software-pointer observation, no GPU ACK. */
    if(!after) duke_push_count(&duke_push.software_head_returns);
    if(peak||!(duke_push.resets&15u)||offset>pb_Size) duke_push_publish();
}

"""

ALLOCATION_RECEIPT = b"uint32_t duke_pbkit_push_allocation_bytes(void) { return pb_running && pb_Head ? (uint32_t)MmQueryAllocationSize(pb_Head) : 0u; }\n"

def generate(src, fixture=False):
    if hashlib.sha256(src).hexdigest()!=SHA:
        raise ValueError("unexpected exact PBKit source")
    def once(old,new):
        nonlocal src
        if src.count(old)!=1: raise ValueError("ambiguous push metadata anchor")
        src=src.replace(old,new,1)
    a=b"static  uint32_t        *pb_Put=NULL;   //where next command+params are to be written\n"
    once(a,a+NOTE)
    once(b"    pb_Put=pEnd;\n",b"    duke_push_end(pEnd);\n    pb_Put=pEnd;\n")
    once(b"void pb_reset(void)\n{\n    pb_jump_to_head();\n}",b"void pb_reset(void)\n{\n    const uint32_t *before=pb_Put;\n    pb_jump_to_head();\n    duke_push_reset(before);\n}")
    once(b"    pb_Tail=pb_Head+pb_Size/4;\n\n    pb_Put=pb_Head;\n",b"    pb_Tail=pb_Head+pb_Size/4;\n\n    pb_Put=pb_Head;\n    duke_push_open();\n")
    return src + ALLOCATION_RECEIPT if fixture else src

if __name__=="__main__":
    if len(sys.argv) not in (3,4) or (len(sys.argv)==4 and sys.argv[3]!="--allocation-fixture"):
        raise SystemExit("usage: prepare_xbox_pbkit_push_note.py EXACT_PBKIT_C NEW_C_OR_DASH [--allocation-fixture]")
    result=generate(pathlib.Path(sys.argv[1]).read_bytes(), len(sys.argv)==4)
    if sys.argv[2]=="-":sys.stdout.buffer.write(result)
    else:
        with pathlib.Path(sys.argv[2]).open("xb") as out:out.write(result)
