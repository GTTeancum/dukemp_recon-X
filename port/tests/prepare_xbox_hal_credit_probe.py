#!/usr/bin/env python3
"""Test-only credit ownership for the previously qualified public HAL trace.
Does not read or change game files; input is the exact generated HAL test source.
"""
import hashlib
import pathlib
import sys

if len(sys.argv) != 3:
    raise SystemExit("usage: prepare_xbox_hal_credit_probe.py EXACT_ANALOG_TRACE_C NEW_OUT_C_OR_DASH")
src = pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(src).hexdigest() != "7fa93a14b6e0b6c02047faeced7e9910ac159080b114e6f487bda4e76c55348f":
    raise SystemExit("unexpected tested public HAL trace")
def replace(old, new):
    global src
    if src.count(old) != 1:
        raise SystemExit("unexpected HAL credit anchor")
    src = src.replace(old, new)
replace(b"\n// The foundation for this file", b"""
/* DukeMP test-only completion credits. One credit per real matched retirement. */
struct duke_hal_credit_t {
    uint32_t magic[4],version,size,gate,connected,epochs,credited,claimed,
        delivered,discarded,max_batch,pending,empty_dpc,inactive_matches,
        connection_reuses,disable_count;
};
_Static_assert(sizeof(struct duke_hal_credit_t)==76,"credit receipt");
__attribute__((aligned(16))) volatile struct duke_hal_credit_t duke_hal_completion_credit={
    .magic={0x454b5544,0x44455243,0x31545644,0x54504352},.version=1,
    .size=sizeof(struct duke_hal_credit_t)
};
#define CR_GET(f) __atomic_load_n(&duke_hal_completion_credit.f,__ATOMIC_ACQUIRE)
#define CR_SET(f,v) __atomic_store_n(&duke_hal_completion_credit.f,(uint32_t)(v),__ATOMIC_RELEASE)
#define CR_INC(f) ((void)__atomic_add_fetch(&duke_hal_completion_credit.f,1,__ATOMIC_RELAXED))
#define CR_ADD(f,v) ((void)__atomic_add_fetch(&duke_hal_completion_credit.f,(uint32_t)(v),__ATOMIC_RELAXED))

// The foundation for this file""")
replace(b"""\tif (pac97device)
\t\tif (pac97device->callback) {
\t\t\tHAL_INC(callback_begin);
\t\t\t(pac97device->callback)((void *)pac97device, pac97device->callbackData);
\t\t\tHAL_INC(callback_return);
\t\t}
""", b"""\t/* Xbox single processor: DPC runs above the PASSIVE_LEVEL init/close owner.
\t * ISR may preempt us. Exchange claims only real previously credited matches.
\t * A later ISR queues another DPC; an extra DPC without a credit is a no-op. */
\tif(CR_GET(gate) && pac97device->callback) {
\t\tuint32_t batch=__atomic_exchange_n(&duke_hal_completion_credit.pending,0,__ATOMIC_ACQ_REL);
\t\tCR_ADD(claimed,batch);
\t\tif(batch>CR_GET(max_batch)) CR_SET(max_batch,batch);
\t\tif(!batch) CR_INC(empty_dpc);
\t\twhile(batch--) {
\t\t\tHAL_INC(callback_begin);
\t\t\t(pac97device->callback)((void *)pac97device, pac97device->callbackData);
\t\t\tHAL_INC(callback_return);
\t\t\tCR_INC(delivered);
\t\t}
\t}
""")
replace(b"""\t\tHAL_INC(wait_completed);
\t\t//KeInsertQueueDpc""", b"""\t\tHAL_INC(wait_completed);
\t\t/* Never infer completion from raw IRQ or queue result. */
\t\tif(!CR_GET(gate)) {
\t\t\tCR_INC(inactive_matches);
\t\t\treturn TRUE;
\t\t}
\t\tCR_INC(credited);
\t\tCR_INC(pending);
\t\t//KeInsertQueueDpc""")
replace(b"""\tDWORD adapter=XVideoGetEncoderSettings()&VIDEO_ADAPTER_MASK;""", b"""\t/* Source init is a destructive device reset, so no old callback credit
\t * may reach a new callback. SDL's existing close joins its worker first.
\t * Stop admitting credits before replacing the old callback or descriptors.
\t * A previously queued DPC alone is not a completion. */
\tCR_SET(gate,0);
\tCR_INC(disable_count);
\tCR_ADD(discarded,__atomic_exchange_n(&duke_hal_completion_credit.pending,0,__ATOMIC_ACQ_REL));
\tCR_INC(epochs);
\tDWORD adapter=XVideoGetEncoderSettings()&VIDEO_ADAPTER_MASK;""")
replace(b"""\t// Register our ISR
\tvector = HalGetInterruptVector(AUDIO_IRQ, &irql);""", b"""\t// Retain the actually connected single ISR/DPC object across resets.
\t// A queued object must not be reinitialized at close/reopen.
\tif(!CR_GET(connected)) {
\tvector = HalGetInterruptVector(AUDIO_IRQ, &irql);""")
replace(b"""\t\tif(connected)HAL_INC(connect_success);else HAL_INC(connect_failure);
\t}
\tHAL_INC(init_return);""", b"""\t\tif(connected) { HAL_INC(connect_success); CR_SET(connected,1); }
\t\telse HAL_INC(connect_failure);
\t}
\t} else {
\t\tCR_INC(connection_reuses);
\t}
\t/* Source reset and descriptor counters are now complete. A real callback
\t * owner is visible only after successful actual interrupt connection. */
\tCR_SET(gate,callback!=NULL && CR_GET(connected));
\tHAL_INC(init_return);""")
if sys.argv[2] == "-":
    sys.stdout.buffer.write(src)
else:
    with pathlib.Path(sys.argv[2]).open("xb") as out:
        out.write(src)
