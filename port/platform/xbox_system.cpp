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
    return (unsigned long long)shown;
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
