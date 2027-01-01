// What src/granny asks of Windows: files that are only read, clocks, memory. The names belong to this module alone (port/tools/modules.py).
#include <windows.h>
#include "port.h"
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_HEAP_MEASURE) && DUKEMP_XBOX_GRANNY_HEAP_MEASURE
#include <stdint.h>
// Pinned NXDK processthreadsapi.h/thread.c uses C linkage, DWORD unsigned long.
extern "C" unsigned long GetCurrentThreadId(void);
// Only this module's completed allocation/deallocation events; not a heap scan.
struct granny_heap_receipt_t {
    uint32_t magic[4],version,size,sequence,status;
    uint32_t invalid,owner_thread,events,alloc_ok,free_ok,alloc_fail,live_blocks,peak_blocks;
    uint32_t live_lo,live_hi,peak_lo,peak_hi,allocated_lo,allocated_hi,freed_lo,freed_hi;
    uint32_t requested_lo,requested_hi,max_requested,max_usable;
};
typedef char granny_heap_width[(sizeof(granny_heap_receipt_t)==112)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile granny_heap_receipt_t duke_granny_heap_receipt={
    {0x454b5544u,0x4d414e47u,0x314c4758u,0x54504352u},1,112
};
}
static volatile uint32_t granny_heap_busy;
static uint64_t granny_heap_join(uint32_t lo,uint32_t hi) {
    return ((uint64_t)hi<<32)|lo;
}
static void granny_heap_split(uint64_t n,volatile uint32_t &lo,volatile uint32_t &hi) {
    lo=(uint32_t)n;hi=(uint32_t)(n>>32);
}
#if defined(DUKEMP_XBOX_GRANNY_HEAP_BINS) && DUKEMP_XBOX_GRANNY_HEAP_BINS
// Classify only the usable extent already obtained by the real module owner.
// No new CRT queries, pointer table or additional source allocation.
enum { granny_heap_bin_count=10 };
struct granny_heap_bins_t {
    uint32_t magic[4],version,size,sequence,status,events,total_blocks,total_usable,invalid;
    uint32_t live_count[granny_heap_bin_count],peak_count[granny_heap_bin_count];
    uint32_t live_usable[granny_heap_bin_count],peak_usable[granny_heap_bin_count];
};
typedef char granny_heap_bins_width[(sizeof(granny_heap_bins_t)==208)?1:-1];
extern "C" {
__attribute__((aligned(16))) volatile granny_heap_bins_t duke_granny_heap_bins_receipt={
    {0x454b5544u,0x4e494247u,0x314c4758u,0x54504352u},1,sizeof(granny_heap_bins_t)
};
}
static unsigned granny_heap_bin(uint32_t usable) {
    if(usable<=32u)return 0;
    if(usable<=64u)return 1;
    if(usable<=128u)return 2;
    if(usable<=256u)return 3;
    if(usable<=512u)return 4;
    if(usable<=1024u)return 5;
    if(usable<=4096u)return 6;
    if(usable<=16384u)return 7;
    if(usable<=65536u)return 8;
    return 9;
}
// Called only under the original aggregate's nonblocking writer guard.
// Readers accept matching even sequences and a valid original aggregate.
static void note_granny_heap_bins(uint32_t kind,uint32_t usable,uint32_t seq,
                                  uint64_t live,uint32_t blocks) {
    volatile granny_heap_bins_t &b=duke_granny_heap_bins_receipt;
    if(b.invalid)return;
    if(b.sequence!=seq||b.events!=seq/2u||live>64u*1024u*1024u){
        __atomic_store_n(&b.invalid,1u,__ATOMIC_RELEASE);return;
    }
    const unsigned k=granny_heap_bin(usable);
    const uint32_t cap=64u*1024u*1024u;
    uint32_t next_bytes=b.total_usable,next_count=b.total_blocks;
    bool ok=true;
    if(kind==1u){
        ok=usable&&usable<=cap&&next_bytes<=cap-usable&&next_count<0xffffffffu&&
           b.live_usable[k]<=cap-usable&&b.live_count[k]<0xffffffffu;
        if(ok){next_bytes+=usable;++next_count;}
    }else if(kind==2u){
        ok=usable&&usable<=next_bytes&&next_count&&b.live_count[k]&&b.live_usable[k]>=usable;
        if(ok){next_bytes-=usable;--next_count;}
    }else ok=kind==3u&&!usable;
    if(!ok||next_bytes!=live||next_count!=blocks){
        __atomic_store_n(&b.invalid,2u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&b.sequence,seq+1u,__ATOMIC_SEQ_CST);
    if(kind==1u){
        ++b.live_count[k];b.live_usable[k]+=usable;
        if(b.live_count[k]>b.peak_count[k])b.peak_count[k]=b.live_count[k];
        if(b.live_usable[k]>b.peak_usable[k])b.peak_usable[k]=b.live_usable[k];
    }else if(kind==2u){
        --b.live_count[k];b.live_usable[k]-=usable;
    }
    b.total_blocks=next_count;b.total_usable=next_bytes;++b.events;b.status=1;
    __atomic_store_n(&b.sequence,seq+2u,__ATOMIC_RELEASE);
}
#endif
static void note_granny_heap(uint32_t kind,size_t requested,size_t usable,uint32_t tid) {
    volatile granny_heap_receipt_t &r=duke_granny_heap_receipt;
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE))return;
    if(__atomic_exchange_n(&granny_heap_busy,1u,__ATOMIC_ACQUIRE)){
        __atomic_fetch_or(&r.invalid,1u,__ATOMIC_RELEASE);return;
    }
    if(__atomic_load_n(&r.invalid,__ATOMIC_ACQUIRE)){
        __atomic_store_n(&granny_heap_busy,0u,__ATOMIC_RELEASE);return;
    }
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    const uint64_t max64=~(uint64_t)0;
    uint64_t live=granny_heap_join(r.live_lo,r.live_hi);
    uint64_t allocated=granny_heap_join(r.allocated_lo,r.allocated_hi);
    uint64_t freed=granny_heap_join(r.freed_lo,r.freed_hi);
    uint64_t requests=granny_heap_join(r.requested_lo,r.requested_hi);
    uint32_t bad=0;
    if(!tid||(r.owner_thread&&r.owner_thread!=tid))bad|=2u;
    if(seq>=0xfffffffcu||r.events>=0x7ffffffeu)bad|=16u;
    if(kind==1){
        if(!requested||requested>0xffffffffu||usable<requested||usable>0xffffffffu)bad|=4u;
        if(live>max64-usable||allocated>max64-usable||requests>max64-requested||
            r.live_blocks==0xffffffffu)bad|=8u;
    }else if(kind==2){
        if(requested||!usable||usable>0xffffffffu)bad|=4u;
        if(!r.live_blocks||live<usable||freed>max64-usable)bad|=8u;
    }else if(kind==3){
        if(!requested||usable)bad|=4u;
    }else bad|=4u;
    if(bad){
        __atomic_fetch_or(&r.invalid,bad,__ATOMIC_RELEASE);
        __atomic_store_n(&granny_heap_busy,0u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    r.owner_thread=tid;++r.events;r.status=1;
    if(kind==1){
        ++r.alloc_ok;++r.live_blocks;
        live+=usable;allocated+=usable;requests+=requested;
        if(r.live_blocks>r.peak_blocks)r.peak_blocks=r.live_blocks;
        if(live>granny_heap_join(r.peak_lo,r.peak_hi))granny_heap_split(live,r.peak_lo,r.peak_hi);
        if(requested>r.max_requested)r.max_requested=(uint32_t)requested;
        if(usable>r.max_usable)r.max_usable=(uint32_t)usable;
    }else if(kind==2){
        ++r.free_ok;--r.live_blocks;live-=usable;freed+=usable;
    }else ++r.alloc_fail;
    granny_heap_split(live,r.live_lo,r.live_hi);
    granny_heap_split(allocated,r.allocated_lo,r.allocated_hi);
    granny_heap_split(freed,r.freed_lo,r.freed_hi);
    granny_heap_split(requests,r.requested_lo,r.requested_hi);
#if defined(DUKEMP_XBOX_GRANNY_HEAP_BINS) && DUKEMP_XBOX_GRANNY_HEAP_BINS
    note_granny_heap_bins(kind,(uint32_t)usable,seq,live,r.live_blocks);
#endif
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
    __atomic_store_n(&granny_heap_busy,0u,__ATOMIC_RELEASE);
}
#endif

// In Visual C++ 6 operator new gives 0 when there is no memory, and Granny asks for that.
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_HEAP_MEASURE) && DUKEMP_XBOX_GRANNY_HEAP_MEASURE
void *operator new(size_t size) {
    const size_t requested=size?size:1;
    void *p=malloc(requested);
    const size_t usable=p?port_block_size(p):0;
    note_granny_heap(p?1u:3u,requested,usable,(uint32_t)GetCurrentThreadId());
    return p;
}
void operator delete(void *p) {
    const bool had=p!=0;
    const size_t usable=had?port_block_size(p):0;
    free(p);
    if(had)note_granny_heap(2u,0,usable,(uint32_t)GetCurrentThreadId());
}
#else
void *operator new(size_t size) { return malloc(size ? size : 1); }
void operator delete(void *p) { free(p); }
#endif

BOOL QueryPerformanceFrequency(LARGE_INTEGER *per_second)
{
	per_second->QuadPart = port_counts_per_us() * (int64_t)1000000;
	return TRUE;
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *now)
{
	now->QuadPart = port_counter();
	return TRUE;
}

unsigned int timeGetTime(void) { return port_ms(); }

void Sleep(unsigned int ms)
{
	unsigned int start = port_ms();
	while (port_ms() - start < ms) {}
}

HANDLE CreateFileA(const char *name, unsigned int, unsigned int, void *, unsigned int, unsigned int, HANDLE)
{
	FILE *file = fopen(name, "rb");
	return file ? (HANDLE)file : INVALID_HANDLE_VALUE;
}

BOOL ReadFile(HANDLE file, void *to, unsigned int size, DWORD *read, void *)
{
	*read = (DWORD)fread(to, 1, size, (FILE *)file);
	return !ferror((FILE *)file);
}

DWORD SetFilePointer(HANDLE file, int position, int *, unsigned int from)
{
	return fseek((FILE *)file, position, from == FILE_CURRENT ? SEEK_CUR : SEEK_SET) ? 0xffffffff : (DWORD)ftell((FILE *)file);
}

BOOL CloseHandle(HANDLE file) { return !fclose((FILE *)file); }

static void convert_time(SYSTEMTIME *to, const struct tm *t)
{
#ifdef DUKEMP_XBOX
	if (!t) { fprintf(stderr, "Xbox native calendar conversion failed\n"); abort(); }
#endif
	to->wYear = (unsigned short)(t->tm_year + 1900);
	to->wMonth = (unsigned short)(t->tm_mon + 1);
	to->wDayOfWeek = (unsigned short)t->tm_wday;
	to->wDay = (unsigned short)t->tm_mday;
	to->wHour = (unsigned short)t->tm_hour;
	to->wMinute = (unsigned short)t->tm_min;
	to->wSecond = (unsigned short)t->tm_sec;
	to->wMilliseconds = 0;
}

void GetLocalTime(SYSTEMTIME *to)
{
	time_t now = time(0);
	convert_time(to, localtime(&now));
}

void GetSystemTime(SYSTEMTIME *to)
{
	time_t now = time(0);
	convert_time(to, gmtime(&now));
}
