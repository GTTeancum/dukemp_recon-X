// Records actual formatted source lines into a fixed private ring so the
// coordinator can inspect startup even before the ordinary disk log opens.
// No source log file, console output or original message hook is replaced.
#include "xbox_runtime_receipts.h"
#include <stdint.h>
#include <stddef.h>

struct xbox_log_record_t {
    uint32_t serial, bytes, truncated;
    char text[244];
};
static_assert(sizeof(xbox_log_record_t)==256,"log ring record layout");
struct xbox_log_receipt_t {
    uint32_t magic[4],version,size,sequence,total_lines,latest_slot,capacity;
    xbox_log_record_t records[16];
};
static_assert(sizeof(xbox_log_receipt_t)==4136,"log ring receipt layout");
extern "C" {
alignas(16) volatile xbox_log_receipt_t duke_xbox_log_receipt={
    {0x454b5544,0x474f4c58,0x314d434c,0x54504352},1,sizeof(xbox_log_receipt_t),0,0,0,16,{}
};
}
static uint32_t serial,sequence;
static volatile int writer;
void port_xbox_log_line(const char *line)
{
    if (!line) return;
    // Original engine message callbacks are synchronous on its source
    // thread; a concurrent optional producer must not tear this receipt.
    // If one is already writing, do not block or mutate source logging.
    if (__atomic_exchange_n(&writer,1,__ATOMIC_ACQUIRE)) return;
    uint32_t seq=++sequence;
    __atomic_store_n(&duke_xbox_log_receipt.sequence,seq,__ATOMIC_SEQ_CST);
    uint32_t n=++serial,slot=(n-1)%16;
    volatile xbox_log_record_t &r=duke_xbox_log_receipt.records[slot];
    r.serial=n;
    uint32_t bytes=0;
    while (bytes<sizeof(r.text)-1 && line[bytes]) { r.text[bytes]=line[bytes]; ++bytes; }
    r.truncated=line[bytes]?1:0;
    r.bytes=bytes;
    for (uint32_t i=bytes;i<sizeof(r.text);++i) r.text[i]=0;
    duke_xbox_log_receipt.latest_slot=slot;
    duke_xbox_log_receipt.total_lines=n;
    __atomic_store_n(&duke_xbox_log_receipt.sequence,++sequence,__ATOMIC_RELEASE);
    __atomic_store_n(&writer,0,__ATOMIC_RELEASE);
}
