#!/usr/bin/env python3
"""Generate the pinned public MIT NXDK HAL audio owner.
Standard AV qualifies analog ownership; other packs retain original dual
endpoint operations. Keep actual matched completion credits and connection
lifetime. No game, sample, or diagnostic data in this generated owner.
"""
import hashlib
import pathlib
import subprocess
import sys
if len(sys.argv)!=3:
    raise SystemExit("usage: prepare_xbox_hal_audio.py NXDK NEW_OUT_C_OR_DASH")
root=pathlib.Path(sys.argv[1])
if subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip()!="112f0f4a52076a6db1f8f67c6ca7b118cc9341e9":
    raise SystemExit("unexpected pinned NXDK revision")
src=(root/"lib/hal/audio.c").read_bytes()
if hashlib.sha256(src).hexdigest()!="6cf57fc5946c614acdae37194a03cb2b850f722e160bbcf43b84d15646b335ec":
    raise SystemExit("unexpected pinned HAL audio source")
def replace(old,new):
    global src
    if src.count(old)!=1:
        raise SystemExit("unexpected HAL audio owner anchor")
    src=src.replace(old,new)
replace(b"#include <xboxkrnl/xboxkrnl.h>\n",b"""#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <hal/video.h>

/* DukeMP alteration: retain actual completion credits across DPC queue
 * coalescing and use real analog ownership for a standard AV pack only.
 * No digital descriptor is submitted on that analog-only route. */
static bool standard_analog_only;
static uint32_t callback_gate,interrupt_connected,completion_pending;
static uint32_t ring_ready,ring_head,ring_fault;
#define GET(v) __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define SET(v,n) __atomic_store_n(&(v),(uint32_t)(n),__ATOMIC_RELEASE)

/* Source descriptor indices 0..31; maximum 31 outstanding for an
 * unambiguous modulo interval. Native-qualified active status 8 advances
 * CIV; terminal status 15 proves CIV==LVI including that retired index.
 * Never credit unowned or uncertain descriptors. */
static uint32_t analog_ring_retire(uint32_t count,uint32_t civ,uint32_t lvi,uint32_t status)
{
    if(!GET(ring_ready)||GET(ring_fault)||!(status&8u)) return 0;
    uint32_t head=GET(ring_head);
    if(!count) return 0;
    if(count>31u||head>31u||civ>31u||lvi>31u||lvi!=((head+count-1u)&31u)) {
        SET(ring_fault,1); return 0;
    }
    uint32_t distance=(civ-head)&31u;
    uint32_t mode=status&15u,n;
    if(mode==8u) {
        if(distance>=count) { SET(ring_fault,1); return 0; }
        n=distance;
    } else if(mode==15u) {
        if(civ!=lvi||distance!=count-1u) { SET(ring_fault,1); return 0; }
        n=distance+1u;
    } else {
        return 0;
    }
    if(n) SET(ring_head,(head+n)&31u);
    return n;
}
""")
replace(b"""\tif (pac97device)
\t\tif (pac97device->callback)
\t\t\t(pac97device->callback)((void *)pac97device, pac97device->callbackData);""",b"""\t/* On Xbox's single CPU the driver init/close thread cannot preempt
\t * this DPC. Exchange claims actual previously matched completions;
\t * an empty queued DPC cannot issue a callback. */
\tif(GET(callback_gate) && pac97device->callback) {
\t\tuint32_t batch=__atomic_exchange_n(&completion_pending,0,__ATOMIC_ACQ_REL);
\t\twhile(batch--)
\t\t\t(pac97device->callback)((void *)pac97device, pac97device->callbackData);
\t}""")
replace(b"\tbool waitCompleted = false;",b"""\tbool waitCompleted = false;
\tuint32_t standard_matches=0;""")
replace(b"""\t\t// Was the interrupt triggered because we were out of data?
\t\tif ((analogInterrupt & 8) && !analogDrained) {""",b"""\t\tif(standard_analog_only) {
\t\t\tuint32_t civ=pb[0x114],lvi=pb[0x115];
\t\t\tuint32_t n=analog_ring_retire(analogBufferCount,civ,lvi,analogInterrupt);
\t\t\tif(n) {
\t\t\t\tanalogBufferCount-=n;
\t\t\t\tstandard_matches=n;
\t\t\t\twaitCompleted=true;
\t\t\t}
\t\t} else if ((analogInterrupt & 8) && !analogDrained) {""")
replace(b"""\tif (waitCompleted) {
\t\t//KeInsertQueueDpc""",b"""\tif (waitCompleted) {
\t\tuint32_t matches=standard_analog_only?standard_matches:1u;
\t\tif(!matches||!GET(callback_gate)) return TRUE;
\t\t__atomic_add_fetch(&completion_pending,matches,__ATOMIC_RELEASE);
\t\t//KeInsertQueueDpc""")
replace(b"""\tULONG vector;

\t// Hack""",b"""\tULONG vector;
\t/* Explicit destructive source reset: retire old callback ownership
\t * before changing callbacks/descriptor storage. Never deliver old
\t * pending credits to a new callback owner. */
\tSET(callback_gate,0);
\t(void)__atomic_exchange_n(&completion_pending,0,__ATOMIC_ACQ_REL);
\tSET(ring_ready,0);
\tstandard_analog_only=(XVideoGetEncoderSettings()&VIDEO_ADAPTER_MASK)==AV_PACK_STANDARD;

\t// Hack""")
replace(b"""\tpac97device->mmio[0x170>>2] = MmGetPhysicalAddress((void *)spdifAddress);""",b"""\tif(!standard_analog_only)
\t\tpac97device->mmio[0x170>>2] = MmGetPhysicalAddress((void *)spdifAddress);""")
replace(b"""\tanalogDrained = false;
\tdigitalDrained = false;""",b"""\tanalogDrained = false;
\tdigitalDrained = false;
\tSET(ring_head,0);""")
replace(b"""\t// Register our ISR
\tvector = HalGetInterruptVector(AUDIO_IRQ, &irql);""",b"""\t// Keep the actually connected ISR/DPC object across destructive resets.
\t// Never reinitialize an already connected/possibly queued object.
\tif(!GET(interrupt_connected)) {
\tvector = HalGetInterruptVector(AUDIO_IRQ, &irql);""")
replace(b"""\tKeConnectInterrupt(&InterruptObject);
}""",b"""\tif(KeConnectInterrupt(&InterruptObject)) SET(interrupt_connected,1);
\t}
\tSET(ring_ready,standard_analog_only && GET(interrupt_connected) && !GET(ring_fault));
\tSET(callback_gate,callback!=NULL && GET(interrupt_connected));
}""")
replace(b"""\tpb[0x17B] = 0x1d; // PCM out - run, allow interrupts""",b"""\tif(!standard_analog_only)
\t\tpb[0x17B] = 0x1d; // PCM out - run, allow interrupts""")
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
\tunsigned short bufferControl;
};
static BOOLEAN __stdcall source_submit(PVOID context)
{
\tconst struct duke_hal_submit_context *p=context;
\tAC97_DEVICE *pac97device = &ac97Device;
\tvolatile unsigned char *pb = (unsigned char *)pac97device->mmio;
\tunsigned int address=p->address,wordCount=p->wordCount;
\tunsigned short bufferControl=p->bufferControl;
\tif(standard_analog_only) {
\t\tuint32_t h=GET(ring_head),n=analogBufferCount;
\t\tif(!GET(ring_ready)||GET(ring_fault)||h>31u||n>=31u||
\t\t   pac97device->nextDescriptor!=((h+n)&31u)) {
\t\t\tSET(ring_fault,1);
\t\t\treturn FALSE;
\t\t}
\t}
""")
replace(b"""\tanalogBufferCount++;

\tpac97device->pcmSpdifDescriptor[pac97device->nextDescriptor].bufferStartAddress    = address;
\tpac97device->pcmSpdifDescriptor[pac97device->nextDescriptor].bufferLengthInSamples = wordCount;
\tpac97device->pcmSpdifDescriptor[pac97device->nextDescriptor].bufferControl         = bufferControl;
\tpb[0x175] = pac97device->nextDescriptor; // set last active descriptor
\tdigitalBufferCount++;""",b"""\tanalogBufferCount++;
\tif(standard_analog_only) {
\t\tuint32_t observed=pb[0x115];
\t\tif(observed!=pac97device->nextDescriptor) { SET(ring_fault,1); return FALSE; }
\t\t/* Actual new descriptor LVI readback, not an invented event. */
\t\tif(analogDrained) analogDrained=false;
\t} else {
\t\tpac97device->pcmSpdifDescriptor[pac97device->nextDescriptor].bufferStartAddress    = address;
\t\tpac97device->pcmSpdifDescriptor[pac97device->nextDescriptor].bufferLengthInSamples = wordCount;
\t\tpac97device->pcmSpdifDescriptor[pac97device->nextDescriptor].bufferControl         = bufferControl;
\t\tpb[0x175] = pac97device->nextDescriptor; // set last active descriptor
\t\tdigitalBufferCount++;
\t}""")
replace(b"""\tpac97device->nextDescriptor = (pac97device->nextDescriptor + 1) % 32;
}""",b"""\tpac97device->nextDescriptor = (pac97device->nextDescriptor + 1) % 32;
\treturn TRUE;
}

void XAudioProvideSamples(unsigned char *buffer, unsigned short bufferLength, int isFinal)
{
\tstruct duke_hal_submit_context c={
\t\t.address=MmGetPhysicalAddress((PVOID)buffer),.wordCount=bufferLength/2,
\t\t.bufferControl=(unsigned short)(0x8000u|(isFinal?0x4000u:0u))
\t};
\tif(!standard_analog_only) {
\t\t(void)source_submit(&c);
\t\treturn;
\t}
\t/* Serialize the actual descriptor/count/LVI publication with its
\t * genuinely connected ISR. No allocation or callback inside. */
\tif(GET(interrupt_connected))
\t\t(void)KeSynchronizeExecution(&InterruptObject,source_submit,&c);
}""")
if sys.argv[2]=="-":
    sys.stdout.buffer.write(src)
else:
    with pathlib.Path(sys.argv[2]).open("xb") as out:
        out.write(src)
