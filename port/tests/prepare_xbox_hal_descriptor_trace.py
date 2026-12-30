#!/usr/bin/env python3
"""Test-only observation of named AC97 source descriptor/status registers.
No new register writes, no changed completion decisions, no audio bytes.
"""
import hashlib
import pathlib
import sys
if len(sys.argv) != 3:
    raise SystemExit("usage: prepare_xbox_hal_descriptor_trace.py EXACT_TEST_HAL_C NEW_OUT_C_OR_DASH")
src=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(src).hexdigest() not in {
    "7fa93a14b6e0b6c02047faeced7e9910ac159080b114e6f487bda4e76c55348f",
    "26ab89297e836d8ac51ddc255b9719fd97f05ce5d25f9182b51457d543f13db7"
}:
    raise SystemExit("unexpected tested HAL source")
def replace(old,new):
    global src
    if src.count(old)!=1:
        raise SystemExit("unexpected source trace anchor")
    src=src.replace(old,new)
replace(b"\n#define AUDIO_IRQ 6\n",b"""
/* DukeMP test-only last 128 source observations. Named CIV/LVI/SR/CR from
 * existing XDumpAudioStatus. Each read is an individual volatile observation,
 * not an asserted simultaneous hardware snapshot. Never modify completion. */
#define DESC_N 128u
struct duke_hal_desc_row_t {
    uint32_t serial,kind,index,status,civ,lvi,control,
        drained_before,drained_after,count_before,count_after,flags;
};
struct duke_hal_desc_receipt_t {
    uint32_t magic[4],version,size,rows,row_size,next;
    struct duke_hal_desc_row_t rec[DESC_N];
};
_Static_assert(sizeof(struct duke_hal_desc_row_t)==48,"row receipt ABI");
_Static_assert(sizeof(struct duke_hal_desc_receipt_t)==6180,"descriptor receipt ABI");
__attribute__((aligned(16))) volatile struct duke_hal_desc_receipt_t duke_hal_descriptor_trace={
    .magic={0x454b5544,0x43534544,0x31545644,0x54504352},.version=1,
    .size=sizeof(struct duke_hal_desc_receipt_t),.rows=DESC_N,
    .row_size=sizeof(struct duke_hal_desc_row_t)
};
static void desc_record(uint32_t kind,uint32_t index,uint32_t status,
        uint32_t civ,uint32_t lvi,uint32_t control,uint32_t before_drained,
        uint32_t after_drained,uint32_t before_count,uint32_t after_count,uint32_t flags)
{
    uint32_t s=__atomic_add_fetch(&duke_hal_descriptor_trace.next,1,__ATOMIC_RELAXED);
    volatile struct duke_hal_desc_row_t *r=&duke_hal_descriptor_trace.rec[(s-1u)%DESC_N];
    __atomic_store_n(&r->serial,0,__ATOMIC_RELEASE);
    r->kind=kind; r->index=index; r->status=status; r->civ=civ; r->lvi=lvi;
    r->control=control; r->drained_before=before_drained; r->drained_after=after_drained;
    r->count_before=before_count; r->count_after=after_count; r->flags=flags;
    __atomic_store_n(&r->serial,s,__ATOMIC_RELEASE);
}
static void desc_provide(uint32_t kind,uint32_t index,volatile unsigned char *pb,
        uint32_t before_drained,uint32_t after_drained,
        uint32_t before_count,uint32_t after_count)
{
    uint32_t status=pb[0x116],civ=pb[0x114],lvi=pb[0x115],control=pb[0x11B];
    desc_record(kind,index,status,civ,lvi,control,before_drained,after_drained,
        before_count,after_count,0);
}
#define AUDIO_IRQ 6
""")
replace(b"""\tif (analogInterrupt) {
\t\tbool waitingForAnalog = (analogBufferCount > digitalBufferCount);""",b"""\tif (analogInterrupt) {
\t\tuint32_t desc_civ=pb[0x114],desc_lvi=pb[0x115],desc_control=pb[0x11B];
\t\tuint32_t desc_old_count=analogBufferCount,desc_old_drained=analogDrained;
\t\tuint32_t desc_retired=0;
\t\tbool waitingForAnalog = (analogBufferCount > digitalBufferCount);""")
replace(b"""\t\t\t\tHAL_INC(analog_consumed);""",b"""\t\t\t\tHAL_INC(analog_consumed);
\t\t\t\tdesc_retired=1;""")
replace(b"""\t\tanalogDrained = analogInterrupt & 4;

\t\tpb[0x116]=0xFF;""",b"""\t\tanalogDrained = analogInterrupt & 4;
\t\tdesc_record(3,pac97device->nextDescriptor,analogInterrupt,desc_civ,desc_lvi,
\t\t\tdesc_control,desc_old_drained,analogDrained,desc_old_count,analogBufferCount,
\t\t\tdesc_retired | (waitCompleted?2u:0u));

\t\tpb[0x116]=0xFF;""")
replace(b"""\tpac97device->pcmOutDescriptor[pac97device->nextDescriptor].bufferStartAddress    = address;""",b"""\tuint32_t desc_slot=pac97device->nextDescriptor;
\tuint32_t desc_pre_count=analogBufferCount,desc_pre_drained=analogDrained;
\tdesc_provide(1,desc_slot,pb,desc_pre_drained,desc_pre_drained,desc_pre_count,desc_pre_count);
\tpac97device->pcmOutDescriptor[pac97device->nextDescriptor].bufferStartAddress    = address;""")
replace(b"""\tROUTE_INC(analog_submitted);""",b"""\tROUTE_INC(analog_submitted);
\tdesc_provide(2,desc_slot,pb,desc_pre_drained,analogDrained,desc_pre_count,analogBufferCount);""")
replace(b"""\tanalogDrained = false;
\tdigitalDrained = false;""",b"""\tanalogDrained = false;
\tdigitalDrained = false;
\tdesc_provide(4,pac97device->nextDescriptor,pb,0,0,0,0);""")
if sys.argv[2]=="-":
    sys.stdout.buffer.write(src)
else:
    with pathlib.Path(sys.argv[2]).open("xb") as out:
        out.write(src)
