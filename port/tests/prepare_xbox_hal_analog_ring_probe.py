#!/usr/bin/env python3
"""Test-only standard analog descriptor owner, based on native CIV/LVI receipts.
Keep existing non-standard dual path. No invented completion or new register write.
"""
import hashlib
import pathlib
import sys
if len(sys.argv)!=3:
    raise SystemExit("usage: prepare_xbox_hal_analog_ring_probe.py EXACT_DESCRIPTOR_TRACE_C NEW_OUT_C_OR_DASH")
src=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(src).hexdigest()!="fde14bd591cb78d209187899ad3c23fae967dce4be98f13e6148bf02bf0515ec":
    raise SystemExit("unexpected exact public HAL descriptor trace")
def replace(old,new):
    global src
    if src.count(old)!=1:
        raise SystemExit("unexpected analog ring owner anchor")
    src=src.replace(old,new)
replace(b"\n#define AUDIO_IRQ 6\n",b"""
/* Test-only actual standard analog FIFO. Source descriptor indices are
 * 0..31; keep at most 31 outstanding so modulo progress is unambiguous.
 * Standard SDL backend uses only two physical buffers. */
struct duke_hal_analog_ring_t {
    uint32_t magic[4],version,size,ready,head,issued,retired,cancelled,
        faults,active_irqs,terminal_irqs,empty_irqs,stale_irqs,other_irqs,
        sync_attempt,sync_return,sync_failure,drain_clear,native_lvi;
};
_Static_assert(sizeof(struct duke_hal_analog_ring_t)==88,"analog owner receipt");
__attribute__((aligned(16))) volatile struct duke_hal_analog_ring_t duke_hal_analog_ring={
    .magic={0x454b5544,0x474e4952,0x31545644,0x54504352},.version=1,
    .size=sizeof(struct duke_hal_analog_ring_t)
};
#define AR_GET(f) __atomic_load_n(&duke_hal_analog_ring.f,__ATOMIC_ACQUIRE)
#define AR_SET(f,v) __atomic_store_n(&duke_hal_analog_ring.f,(uint32_t)(v),__ATOMIC_RELEASE)
#define AR_INC(f) ((void)__atomic_add_fetch(&duke_hal_analog_ring.f,1,__ATOMIC_RELAXED))
#define AR_ADD(f,v) ((void)__atomic_add_fetch(&duke_hal_analog_ring.f,(uint32_t)(v),__ATOMIC_RELAXED))

/* Only observed actual source status forms are admitted: BCIS 0x8
 * while CIV is a currently owned active descriptor, or terminal 0xf
 * with CIV==LVI and actual last-valid completion. Distinct FIFO indices
 * prove exactly which prior descriptors became free. Zero is never credit. */
static uint32_t analog_ring_retire(uint32_t count,uint32_t civ,uint32_t lvi,uint32_t status)
{
    if(!AR_GET(ready) || AR_GET(faults) || !(status&8u)) return 0;
    uint32_t head=AR_GET(head);
    if(count==0) { AR_INC(empty_irqs); return 0; }
    if(count>31u || head>31u || civ>31u || lvi>31u || lvi!=((head+count-1u)&31u)) {
        AR_INC(faults); return 0;
    }
    uint32_t distance=(civ-head)&31u;
    uint32_t mode=status&15u;
    uint32_t n;
    if(mode==8u) {
        AR_INC(active_irqs);
        if(distance>=count) { AR_INC(faults); return 0; }
        n=distance;
        if(!n) AR_INC(stale_irqs);
    } else if(mode==15u) {
        AR_INC(terminal_irqs);
        if(civ!=lvi || distance!=count-1u) { AR_INC(faults); return 0; }
        n=distance+1u;
    } else {
        AR_INC(other_irqs); return 0;
    }
    if(n) {
        AR_SET(head,(head+n)&31u);
        AR_ADD(retired,n);
    }
    return n;
}

#define AUDIO_IRQ 6
""")
replace(b"\tbool waitCompleted = false;",b"""\tbool waitCompleted = false;
\tuint32_t standard_matches=0;""")
replace(b"""\t\t// Was the interrupt triggered because we were out of data?
\t\tif ((analogInterrupt & 8) && !analogDrained) {""",b"""\t\t// Standard route uses actual retained descriptor ownership, not stale drain.
\t\tif(standard_analog_only) {
\t\t\tuint32_t n=analog_ring_retire(analogBufferCount,desc_civ,desc_lvi,analogInterrupt);
\t\t\tif(n) {
\t\t\t\tanalogBufferCount-=n;
\t\t\t\tHAL_ADD(analog_consumed,n);
\t\t\t\tdesc_retired=1;
\t\t\t\tstandard_matches=n;
\t\t\t\twaitCompleted=true;
\t\t\t}
\t\t} else if ((analogInterrupt & 8) && !analogDrained) {""")
replace(b"""\t\tHAL_INC(wait_completed);
\t\t/* Never infer completion from raw IRQ or queue result. */
\t\tif(!CR_GET(gate)) {
\t\t\tCR_INC(inactive_matches);
\t\t\treturn TRUE;
\t\t}
\t\tCR_INC(credited);
\t\tCR_INC(pending);""",b"""\t\tuint32_t matches=standard_analog_only?standard_matches:1u;
\t\tif(!matches) return TRUE;
\t\tHAL_ADD(wait_completed,matches);
\t\t/* Never infer completion from raw IRQ or queue result. */
\t\tif(!CR_GET(gate)) {
\t\t\tCR_ADD(inactive_matches,matches);
\t\t\treturn TRUE;
\t\t}
\t\tCR_ADD(credited,matches);
\t\tCR_ADD(pending,matches);""")
replace(b"""\tCR_INC(epochs);
\tDWORD adapter""",b"""\tCR_INC(epochs);
\tAR_SET(ready,0);
\tif(standard_analog_only) AR_ADD(cancelled,analogBufferCount);
\tDWORD adapter""")
replace(b"""\tanalogDrained = false;
\tdigitalDrained = false;""",b"""\tanalogDrained = false;
\tdigitalDrained = false;
\tAR_SET(head,0);
\tAR_SET(native_lvi,0);""")
replace(b"""\tCR_SET(gate,callback!=NULL && CR_GET(connected));""",b"""\tAR_SET(ready,standard_analog_only && CR_GET(connected) && !AR_GET(faults));
\tCR_SET(gate,callback!=NULL && CR_GET(connected));""")
replace(b"""void XAudioProvideSamples(unsigned char *buffer, unsigned short bufferLength, int isFinal)
{
\tAC97_DEVICE *pac97device = &ac97Device;
\tvolatile unsigned char *pb = (unsigned char *)pac97device->mmio;

\tunsigned short bufferControl = 0x8000;
\tif (isFinal) 
\t\tbufferControl |= 0x4000;

\tunsigned int address = MmGetPhysicalAddress((PVOID)buffer);
\tunsigned int wordCount = bufferLength / 2;

""",b"""struct duke_hal_submit_context {
\tunsigned int address,wordCount;
\tunsigned short bufferControl,bufferLength;
};
static BOOLEAN __stdcall source_submit(PVOID context)
{
\tconst struct duke_hal_submit_context *p=context;
\tAC97_DEVICE *pac97device = &ac97Device;
\tvolatile unsigned char *pb = (unsigned char *)pac97device->mmio;
\tunsigned int address=p->address,wordCount=p->wordCount;
\tunsigned short bufferControl=p->bufferControl,bufferLength=p->bufferLength;
\tif(standard_analog_only) {
\t\tuint32_t h=AR_GET(head),n=analogBufferCount;
\t\tif(!AR_GET(ready)||AR_GET(faults)||h>31u||n>=31u||
\t\t   pac97device->nextDescriptor!=((h+n)&31u)) {
\t\t\tAR_INC(faults);
\t\t\treturn FALSE;
\t\t}
\t}
""")
replace(b"""\tanalogBufferCount++;
\tROUTE_INC(analog_submitted);""",b"""\tanalogBufferCount++;
\tROUTE_INC(analog_submitted);
\tif(standard_analog_only) {
\t\tAR_INC(issued);
\t\tuint32_t observed=pb[0x115];
\t\tAR_SET(native_lvi,observed);
\t\tif(observed!=desc_slot) { AR_INC(faults); return FALSE; }
\t\t/* An actual new descriptor has been published/read back. The previous
\t\t * drain state does not own this descriptor, and cannot suppress it. */
\t\tif(analogDrained) { analogDrained=false; AR_INC(drain_clear); }
\t}""")
replace(b"""\tHAL_ADD(provided_bytes,bufferLength);
}""",b"""\tHAL_ADD(provided_bytes,bufferLength);
\treturn TRUE;
}

void XAudioProvideSamples(unsigned char *buffer, unsigned short bufferLength, int isFinal)
{
\tstruct duke_hal_submit_context c={
\t\t.address=MmGetPhysicalAddress((PVOID)buffer),.wordCount=bufferLength/2,
\t\t.bufferControl=(unsigned short)(0x8000u|(isFinal?0x4000u:0u)),
\t\t.bufferLength=bufferLength
\t};
\tif(!standard_analog_only) {
\t\t(void)source_submit(&c);
\t\treturn;
\t}
\t/* Serialize only the actual descriptor/count/LVI publication against
\t * the same genuinely connected ISR. No allocation or callback inside. */
\tAR_INC(sync_attempt);
\tif(!CR_GET(connected)||!KeSynchronizeExecution(&InterruptObject,source_submit,&c)) {
\t\tAR_INC(sync_failure);
\t\treturn;
\t}
\tAR_INC(sync_return);
}""")
if sys.argv[2]=="-":
    sys.stdout.buffer.write(src)
else:
    with pathlib.Path(sys.argv[2]).open("xb") as out:
        out.write(src)
