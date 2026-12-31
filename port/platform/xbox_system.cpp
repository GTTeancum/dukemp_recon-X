// Actual ordinary NXDK timer/lock and engine memory-pool bridge.
// Replaces the remaining non-memory sdl_system.cpp owner on Xbox.
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "port.h"
#include "xbox_system.h"

static uint64_t clock_origin, clock_frequency;
static bool clock_live;
static float sync_rate;
static void *pool; // only source core_t's one actual pool allocation

static void hold(const char *message)
{
    // No fabricated time, unlocked archive or faux resource success.
    fprintf(stderr, "duke xbox platform hold: %s\n", message);
    abort();
}

bool port_xbox_system_start()
{
    if (clock_live) return false;
    LARGE_INTEGER freq, now;
    if (!QueryPerformanceFrequency(&freq) || !QueryPerformanceCounter(&now) ||
        freq.QuadPart < 1000000 || now.QuadPart < 0 ||
        (uint64_t)freq.QuadPart > UINT64_MAX / 1000000ULL)
        return false;
    clock_frequency = (uint64_t)freq.QuadPart;
    clock_origin = (uint64_t)now.QuadPart;
    clock_live = true;
    return true;
}

unsigned long long port_counter()
{
    LARGE_INTEGER now;
    if (!QueryPerformanceCounter(&now) || now.QuadPart < 0) hold("native counter unavailable");
    return (uint64_t)now.QuadPart;
}

unsigned int port_counts_per_us()
{
    if (!clock_live || clock_frequency / 1000000ULL > UINT32_MAX)
        hold("native timer not initialized");
    return (unsigned int)(clock_frequency / 1000000ULL);
}

unsigned long long port_us()
{
    if (!clock_live) hold("native timer not initialized");
    uint64_t now = port_counter();
    if (now < clock_origin) hold("native counter before start");
    uint64_t delta = now - clock_origin;
    // Divide first; avoid overflowing delta*1,000,000 after long sessions.
    uint64_t whole = delta / clock_frequency;
    uint64_t remainder = delta % clock_frequency;
    if (whole > (UINT64_MAX - 999999ULL) / 1000000ULL)
        hold("native elapsed time outside supported range");
    return whole * 1000000ULL + remainder * 1000000ULL / clock_frequency;
}
unsigned int port_ms() { return (unsigned int)(port_us() / 1000ULL); }
const char *port_platform() { return "Xbox"; }

// No synthetic frame-step clock in production Xbox starts; explicit diagnostic
// mode can be added separately if needed, never used as actual elapsed time.
uint64_t fixed_step() { return 0; }

void port_xbox_frame_sync(float actual_refresh_hz, bool waited_for_screen)
{
    if (waited_for_screen && (!isfinite(actual_refresh_hz) || actual_refresh_hz <= 0))
        hold("invalid observed presentation refresh");
    sync_rate = waited_for_screen ? actual_refresh_hz : 0.0f;
}

static double min_d(double a, double b) { return a < b ? a : b; }
static double max_d(double a, double b) { return a > b ? a : b; }
// Source port's existing frame-clock smoothing, driven by actual native time
// and genuine presenter feedback only. Called by the engine frame thread.
#if defined(DUKEMP_XBOX_FRAME_TIMER_MEASURE) && DUKEMP_XBOX_FRAME_TIMER_MEASURE
// Read only the ordinary integer frame-clock return. No clock or camera changes.
struct frame_timer_receipt_t {
    uint32_t magic[4],version,size,sequence,status;
    uint32_t calls,intervals,backwards,zero,over400,atleast500;
    uint32_t last_lo,last_hi,max_lo,max_hi;
    uint32_t block_count,block_max_lo,block_max_hi,prev_block_max_lo,prev_block_max_hi;
    uint32_t slow_run,max_slow_run;
};
static_assert(sizeof(frame_timer_receipt_t)==100,"frame timer receipt ABI");
extern "C" {
alignas(16) volatile frame_timer_receipt_t duke_xbox_frame_timer_receipt={
    {0x454b5544,0x524d5446,0x314c4758,0x54504352},1,sizeof(frame_timer_receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
static void note_frame_timer(uint64_t value)
{
    static uint64_t previous,maximum,block_maximum;
    static uint32_t seq;
    auto&r=duke_xbox_frame_timer_receipt;
    // Keep the seqlock nonwrapping even over exceptionally long sessions.
    if(r.calls>=0x7fffffffu)return;
    __atomic_store_n(&r.sequence,++seq,__ATOMIC_SEQ_CST);
    if(!r.status)r.status=1;
    if(r.calls) {
        ++r.intervals;
        if(value<previous) {
            ++r.backwards;r.status=2;r.slow_run=0;
            r.last_lo=r.last_hi=0;
        } else {
            const uint64_t delta=value-previous;
            r.last_lo=(uint32_t)delta;r.last_hi=(uint32_t)(delta>>32);
            if(!delta)++r.zero;
            if(delta>400000u) {
                ++r.over400;++r.slow_run;
                if(r.slow_run>r.max_slow_run)r.max_slow_run=r.slow_run;
            } else r.slow_run=0;
            if(delta>=500000u)++r.atleast500;
            if(delta>maximum)maximum=delta;
            r.max_lo=(uint32_t)maximum;r.max_hi=(uint32_t)(maximum>>32);
            if(delta>block_maximum)block_maximum=delta;
            ++r.block_count;
            if(r.block_count==16) {
                r.prev_block_max_lo=(uint32_t)block_maximum;
                r.prev_block_max_hi=(uint32_t)(block_maximum>>32);
                block_maximum=0;r.block_count=0;
            }
            r.block_max_lo=(uint32_t)block_maximum;
            r.block_max_hi=(uint32_t)(block_maximum>>32);
        }
    }
    previous=value;++r.calls;
    __atomic_store_n(&r.sequence,++seq,__ATOMIC_RELEASE);
}
#endif

unsigned long long port_frame_us()
{
    static double shown;
    static int good;
    double now = (double)port_us();
    double period = sync_rate > 0.0f ? 1e6 / sync_rate : 0.0;
    double n = period > 0.0 ? round((now - shown) / period) : 0.0;
    if (n <= 4.0 && n >= 1.0 && fabs(now - shown - n * period) < 0.25 * period)
        good = (int)min_d(good + 1, 64);
    else
        good = n <= 4.0 && period > 0.0 ? (int)max_d(good - 4, 0) : 0;
    n = max_d(n, 1.0);
    shown = good > 8 ? shown + n * period + 0.1 * (now - shown - n * period) : max_d(now, shown);
#if defined(DUKEMP_XBOX_FRAME_TIMER_MEASURE) && DUKEMP_XBOX_FRAME_TIMER_MEASURE
    const uint64_t actual=(uint64_t)shown;
    note_frame_timer(actual);
    return actual;
#else
    return (unsigned long long)shown;
#endif
}

void port_xbox_mutex_init(void **owned)
{
    if (!owned) hold("null archive lock owner");
    CRITICAL_SECTION *native = (CRITICAL_SECTION *)malloc(sizeof(CRITICAL_SECTION));
    if (!native) hold("archive lock allocation failed");
    InitializeCriticalSection(native);
    *owned = native;
}
void port_xbox_mutex_delete(void **owned)
{
    if (!owned || !*owned) hold("unowned archive lock delete");
    CRITICAL_SECTION *native = (CRITICAL_SECTION *)*owned;
    DeleteCriticalSection(native);
    free(native);
    *owned = NULL;
}
void port_xbox_mutex_enter(void *owned)
{
    if (!owned) hold("unowned archive lock enter");
    EnterCriticalSection((CRITICAL_SECTION *)owned);
}
void port_xbox_mutex_leave(void *owned)
{
    if (!owned) hold("unowned archive lock leave");
    LeaveCriticalSection((CRITICAL_SECTION *)owned);
}

void *port_xbox_virtual_alloc(void *address, unsigned int bytes, int type, int protection)
{
    // Original core.cpp requests NULL, one ordinary nonexecutable committed
    // pool. Reserve and commit via real native API; the engine may use its own
    // existing malloc fallback on a genuine failure. Never report success
    // until the native allocation returned a real pointer.
    if (address || !bytes || type != MEM_COMMIT || protection != PAGE_READWRITE || pool) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    void *p = VirtualAlloc(NULL, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (p) pool = p;
    return p;
}
bool port_xbox_virtual_free(void *address, unsigned int bytes, int type)
{
    if (!pool || address != pool || bytes || type != MEM_RELEASE) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    if (!VirtualFree(address, 0, MEM_RELEASE)) return false;
    pool = NULL;
    return true;
}
int port_xbox_last_error() { return (int)GetLastError(); }
