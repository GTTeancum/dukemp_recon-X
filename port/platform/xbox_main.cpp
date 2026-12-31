// Native OG Xbox port entry. The reconstructed source main is called by the
// same real module table/constructor order as upstream sdl_main.cpp.
// No renderer or audio readiness is synthesized here.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <hal/debug.h>
#include <hal/video.h>
#include <nxdk/mount.h>
#include <nxdk/path.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "port.h"
#include "xbox_files.h"
#include "xbox_fd.h"
#include "xbox_paths.h"
#include "xbox_memory.h"
#include "xbox_system.h"

#ifndef DUKEMP_XBOX_DATA_ROOT
#define DUKEMP_XBOX_DATA_ROOT "D:\\"
#endif
#ifndef DUKEMP_XBOX_HOME_ROOT
#define DUKEMP_XBOX_HOME_ROOT "E:\\DukeMP-port"
#endif
// Generated port module table, not the NXDK dynamic-loader API.
void *GetProcAddress(HINSTANCE__ *module, const char *name);

// Stable self-owned progress receipt. Stage means only the named real
// entry work, never source menu, game or renderer success. Even sequence
// is committed; odd sequence means a writer is in progress.
struct entry_receipt {
    uint32_t magic[4], version, size, sequence, stage, status, native_error;
    uint32_t total_pages, available_pages, page_bytes, result;
    uint32_t video_mode_ok, framebuffer, width, height, bpp, refresh;
    uint32_t stack_base, stack_limit, stack_local, stack_span;
};
static_assert(sizeof(entry_receipt) == 96, "entry receipt layout");
extern "C" {
alignas(16) volatile entry_receipt duke_xbox_entry_receipt = {
    {0x454b5544, 0x58424f58, 0x52544e45, 0x54504352}, 2, sizeof(entry_receipt),
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
}
struct source_boot_receipt {
    uint32_t magic[4],version,size,sequence,count,last_stage,last_detail,dropped,reserved;
    uint32_t history[64][4]; // actual stage, detail or UINT32_MAX, available pages, valid sample
};
static_assert(sizeof(source_boot_receipt)==1072,"source receipt layout");
extern "C" {
alignas(16) volatile source_boot_receipt duke_xbox_source_receipt={
    {0x454b5544,0x45435253,0x544f4f42,0x54504352},2,sizeof(source_boot_receipt),0,0,0,0,0,0,{}
};
}
static uint32_t source_seq;
extern "C" void port_xbox_startup_mark(unsigned stage,unsigned detail)
{
    ++source_seq; __atomic_store_n(&duke_xbox_source_receipt.sequence,source_seq,__ATOMIC_SEQ_CST);
    uint32_t pages=UINT32_MAX,valid=0;
    if(stage==4||stage==20||stage==120||stage==121){port_xbox_memory_t mem;if(port_xbox_memory_info(&mem)){pages=mem.available_pages;valid=1;}}
    uint32_t i=duke_xbox_source_receipt.count;
    if(i<64){
        duke_xbox_source_receipt.history[i][0]=stage;duke_xbox_source_receipt.history[i][1]=detail;
        duke_xbox_source_receipt.history[i][2]=pages;duke_xbox_source_receipt.history[i][3]=valid;
        duke_xbox_source_receipt.count=i+1;
    }else ++duke_xbox_source_receipt.dropped;
    duke_xbox_source_receipt.last_stage=stage;duke_xbox_source_receipt.last_detail=detail;
    ++source_seq;__atomic_store_n(&duke_xbox_source_receipt.sequence,source_seq,__ATOMIC_RELEASE);
}

struct pool_snapshot {
    uint32_t magic[4], version, size, sequence, samples, valid, cap, used, free_bytes,
             largest, overhead, available_pages, page_valid, min_free, max_used;
};
static_assert(sizeof(pool_snapshot)==72,"pool snapshot");
extern "C" {
alignas(16) volatile pool_snapshot duke_xbox_pool_receipt={
    {0x454b5544,0x4c4f4f50,0x31504352,0x54504352},1,sizeof(pool_snapshot),0,0,0,0,0,0,0,0,0,0,UINT32_MAX,0
};
}
static uint32_t pool_seq;
extern "C" void port_xbox_pool_observe(unsigned valid,unsigned cap,unsigned used,unsigned free_bytes,unsigned largest,unsigned overhead)
{
    ++pool_seq; __atomic_store_n(&duke_xbox_pool_receipt.sequence,pool_seq,__ATOMIC_SEQ_CST);
    duke_xbox_pool_receipt.samples++;
    duke_xbox_pool_receipt.valid=valid;
    if(valid){
        duke_xbox_pool_receipt.cap=cap;duke_xbox_pool_receipt.used=used;
        duke_xbox_pool_receipt.free_bytes=free_bytes;duke_xbox_pool_receipt.largest=largest;
        duke_xbox_pool_receipt.overhead=overhead;
        if(free_bytes<duke_xbox_pool_receipt.min_free)duke_xbox_pool_receipt.min_free=free_bytes;
        if(used>duke_xbox_pool_receipt.max_used)duke_xbox_pool_receipt.max_used=used;
    }
    port_xbox_memory_t mem;
    duke_xbox_pool_receipt.page_valid=port_xbox_memory_info(&mem)?1:0;
    duke_xbox_pool_receipt.available_pages=duke_xbox_pool_receipt.page_valid?mem.available_pages:0;
    ++pool_seq;__atomic_store_n(&duke_xbox_pool_receipt.sequence,pool_seq,__ATOMIC_RELEASE);
}

static uint32_t receipt_seq;
static void publish(uint32_t stage, uint32_t status, uint32_t native_error, int result,
                    const port_xbox_memory_t *mem = NULL)
{
    ++receipt_seq;
    __atomic_store_n(&duke_xbox_entry_receipt.sequence, receipt_seq, __ATOMIC_SEQ_CST);
    if (mem) {
        duke_xbox_entry_receipt.total_pages = mem->total_pages;
        duke_xbox_entry_receipt.available_pages = mem->available_pages;
        duke_xbox_entry_receipt.page_bytes = mem->page_bytes;
    }
    // Once original source is handed control the diagnostic framebuffer
    // is not a verified current renderer buffer; clear the pointer.
    if (stage >= 7) duke_xbox_entry_receipt.framebuffer = 0;
    duke_xbox_entry_receipt.stage = stage;
    duke_xbox_entry_receipt.status = status;
    duke_xbox_entry_receipt.native_error = native_error;
    duke_xbox_entry_receipt.result = (uint32_t)result;
    ++receipt_seq;
    __atomic_store_n(&duke_xbox_entry_receipt.sequence, receipt_seq, __ATOMIC_RELEASE);
}
static bool diagnostic_video;
static void note(const char *message)
{
    fprintf(stdout, "duke xbox: %s\n", message);
    if (diagnostic_video) debugPrint("%s\n", message);
}
static int hold(uint32_t stage, const char *why, DWORD error, const port_xbox_memory_t *mem = NULL)
{
    fprintf(stderr, "duke xbox HOLD %u: %s (err=%u)\n", (unsigned)stage, why, (unsigned)error);
    if (diagnostic_video) debugPrint("HOLD %u: %s (%u)\n", (unsigned)stage, why, (unsigned)error);
    publish(stage, 2, error, 1, mem);
#ifdef DUKEMP_XBOX_HOLD_SCREEN
    // Explicit first-bring-up diagnostic option, not a source/game result.
    if (diagnostic_video) XVideoFlushFB();
    while (true) Sleep(1000);
#endif
    return 1;
}

static bool file(const char *root, const char *relative)
{
    char path[duke_xbox::path_cap], name[duke_xbox::path_cap];
    if (!duke_xbox::relative_path(relative, name) || !duke_xbox::join(root, name, path))
        return false;
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool adequate_arguments(int argc, char **argv)
{
    if (argc < 1 || argc > 128 || !argv) return false;
    size_t used = 0;
    for (int i = 0; i < argc; ++i) {
        if (!argv[i]) return false;
        size_t n = strlen(argv[i]);
        if (n >= 2048 || used + n + 1 > 2048) return false;
        used += n + 1;
    }
    return true;
}

#if defined(DUKEMP_XBOX_ALLOC_MMAP_128K)
extern "C" int dlmallopt(int,int);
extern "C" size_t dlmalloc_footprint(void);
struct allocator_threshold_receipt_t {
    uint32_t magic[4],version,size,sequence,status,threshold,result,
        footprint_before,footprint_after,pages_before,pages_after;
};
static_assert(sizeof(allocator_threshold_receipt_t)==56,"allocator threshold receipt ABI");
extern "C" {alignas(16) volatile allocator_threshold_receipt_t duke_xbox_allocator_threshold_receipt={
    {0x454b5544,0x50414d41,0x31545243,0x54504352},1,sizeof(allocator_threshold_receipt_t)
};}
static bool configure_allocator_threshold() {
    // The original source's public global allocator is exclusively linked.
    // This opt-in is applied once at native main entry, before any engine or
    // SDL worker. Does not relocate existing objects or change granularity.
    MM_STATISTICS first={},after={};first.Length=sizeof(first);after.Length=sizeof(after);
    const bool have_before=NT_SUCCESS(MmQueryStatistics(&first));
    const auto before=dlmalloc_footprint();
    const int result=dlmallopt(-3,131072);
    const auto footprint_after=dlmalloc_footprint();
    const bool have_after=NT_SUCCESS(MmQueryStatistics(&after));
    auto&r=duke_xbox_allocator_threshold_receipt;
    __atomic_store_n(&r.sequence,1,__ATOMIC_SEQ_CST);
    r.threshold=131072;r.result=(uint32_t)result;r.footprint_before=(uint32_t)before;
    r.footprint_after=(uint32_t)footprint_after;
    r.pages_before=have_before?first.AvailablePages:UINT32_MAX;r.pages_after=have_after?after.AvailablePages:UINT32_MAX;
    r.status=result==1?1u:2u;
    __atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);return result==1;
}
#endif

int main(int argc, char **argv)
{
#if defined(DUKEMP_XBOX_ALLOC_MMAP_128K)
    if(!configure_allocator_threshold())return hold(1,"native allocator threshold rejected",ERROR_INVALID_PARAMETER);
#endif
    // Actual SDK diagnostic video mode is not the engine renderer.
    diagnostic_video = XVideoSetMode(640, 480, 32, REFRESH_DEFAULT) != 0;
    duke_xbox_entry_receipt.video_mode_ok = diagnostic_video ? 1 : 0;
    if (diagnostic_video) {
        VIDEO_MODE mode = XVideoGetMode();
        duke_xbox_entry_receipt.framebuffer = (uint32_t)(uintptr_t)XVideoGetFB();
        duke_xbox_entry_receipt.width = (uint32_t)mode.width;
        duke_xbox_entry_receipt.height = (uint32_t)mode.height;
        duke_xbox_entry_receipt.bpp = (uint32_t)mode.bpp;
        duke_xbox_entry_receipt.refresh = (uint32_t)mode.refresh;
        debugPrint("DukeMP Xbox native startup\n");
    }
    // Verify current real thread's kernel-reported stack extent before the
    // original engine can reach the largest actual compiled stack frames.
    const PKTHREAD thread = KeGetCurrentThread();
    const uintptr_t stack_local = (uintptr_t)&thread;
    if (thread) {
        const uintptr_t base = (uintptr_t)thread->StackBase;
        const uintptr_t limit = (uintptr_t)thread->StackLimit;
        duke_xbox_entry_receipt.stack_base = base;
        duke_xbox_entry_receipt.stack_limit = limit;
        duke_xbox_entry_receipt.stack_local = stack_local;
        if (base > limit) duke_xbox_entry_receipt.stack_span = base - limit;
#if defined(DUKEMP_XBOX_PRIMARY_STACK_1152_DIAG)
        // Explicit source-shaped diagnostic with measured lower margin;
        // not a normal or campaign-wide stack guarantee.
        if (base <= stack_local || stack_local <= limit || base - limit < 1152u * 1024u)
            return hold(1, "real main thread stack below required diagnostic 1152 KiB", ERROR_NOT_ENOUGH_MEMORY);
#elif defined(DUKEMP_XBOX_PRIMARY_STACK_1280_DIAG)
        // Detached source-shape qualification only; normal 2 MiB stays the default.
        if (base <= stack_local || stack_local <= limit || base - limit < 1280u * 1024u)
            return hold(1, "real main thread stack below required diagnostic 1280 KiB", ERROR_NOT_ENOUGH_MEMORY);
#elif defined(DUKEMP_XBOX_PRIMARY_STACK_1536_DIAG)
        // Separately qualified 1.5 MiB test variant; require the actual kernel
        // stack extent and local probe, preserving the ordinary 2 MiB default.
        if (base <= stack_local || stack_local <= limit || base - limit < 1536u * 1024u)
            return hold(1, "real main thread stack below required diagnostic 1536 KiB", ERROR_NOT_ENOUGH_MEMORY);
#else
        if (base <= stack_local || stack_local <= limit || base - limit < 2u * 1024u * 1024u)
            return hold(1, "real main thread stack below required 2 MiB", ERROR_NOT_ENOUGH_MEMORY);
#endif
    } else return hold(1, "thread/stack query failed", ERROR_INVALID_PARAMETER);
    publish(1, 0, 0, 0);
    // Exact NXDK CRT provides argc=0/argv={NULL}. Source cdl_init/cdl_param
    // expects argv[0], so provide the actual loaded XBE pathname only.
    // No fabricated game switches, map choice or host scripted input.
    char program[MAX_PATH];
    char *native_argv[5] = { program, NULL, NULL, NULL, NULL };
#ifdef DUKEMP_XBOX_DIAGNOSTIC_MAP
    char map_switch[]="-map";
    char map_name[]=DUKEMP_XBOX_DIAGNOSTIC_MAP;
#endif
#ifdef DUKEMP_XBOX_DIAGNOSTIC_NOSOUND
    char nosound_switch[]="-nosound";
#endif
    if (!argc) {
        nxGetCurrentXbeNtPath(program);
        if (!*program) return hold(1, "no loaded XBE pathname", GetLastError());
        argc = 1;
#ifdef DUKEMP_XBOX_DIAGNOSTIC_NOSOUND
        // Existing source option, explicit test-only separation of audio.
        note("explicit original -nosound diagnostic");
        native_argv[argc++] = nosound_switch;
#endif
#ifdef DUKEMP_XBOX_DIAGNOSTIC_MAP
        // Explicit separate developer diagnostic through the game's own
        // original -map CLI parser, never a manual game routine or state edit.
        note("explicit original -map diagnostic");
        native_argv[argc++] = map_switch;
        native_argv[argc++] = map_name;
#endif
        native_argv[argc] = NULL;
        argv = native_argv;
    }
    if (!adequate_arguments(argc, argv)) return hold(1, "unsupported argument extent", ERROR_INVALID_PARAMETER);

    char data[duke_xbox::path_cap], home[duke_xbox::path_cap];
    if (!duke_xbox::absolute_path(DUKEMP_XBOX_DATA_ROOT, data) ||
        !duke_xbox::absolute_path(DUKEMP_XBOX_HOME_ROOT, home) ||
        !duke_xbox::disjoint(data, home))
        return hold(2, "invalid explicit data/home roots", ERROR_INVALID_PARAMETER);
    // Same installed-data markers as upstream sdl_main.cpp, no synthetic
    // empty startup accepted in this production entry.
    if (!file(data, "prism3d.ini") || !file(data, "sys/sys.ini") ||
        !file(data, "duke/base/db_cor.zipfs"))
        return hold(2, "installed game files missing", GetLastError());
    bool own_e_mount = false;
    if (home[0] == 'E' && !nxIsDriveMounted('E')) {
        if (!nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\"))
            return hold(2, "E ordinary volume mount failed", GetLastError());
        own_e_mount = true;
    }
    // Only create the explicitly selected home, not an entire new tree;
    // preserve existing settings/saves. No format or delete.
    DWORD before = GetFileAttributesA(home);
    if (before == INVALID_FILE_ATTRIBUTES) {
        if (!CreateDirectoryA(home, NULL)) {
            DWORD error = GetLastError();
            if (own_e_mount) nxUnmountDrive('E');
            return hold(2, "create writable home failed", error);
        }
    } else if (!(before & FILE_ATTRIBUTE_DIRECTORY)) {
        if (own_e_mount) nxUnmountDrive('E');
        return hold(2, "home is not a directory", ERROR_INVALID_PARAMETER);
    }
    if (!port_xbox_set_paths(data, home)) {
        DWORD error = GetLastError();
        if (own_e_mount) nxUnmountDrive('E');
        return hold(2, "native root/write probe failed", error);
    }
    publish(2, 0, 0, 0);
    note("data and writable home ready");

    if (!port_xbox_fd_init()) {
        if (own_e_mount) nxUnmountDrive('E');
        return hold(3, "native fd initialization failed", GetLastError());
    }
    port_xbox_memory_t mem;
    bool memory_ok = port_xbox_memory_info(&mem);
    // The source default pool is at least 32 MiB absent its own cvar
    // override. Do not invent memory or silently choose a different pool.
    const char *platform_failure = NULL;
    DWORD platform_error = 0;
    if (!memory_ok) platform_failure = "native memory query failed";
    else if ((uint64_t)mem.available_pages * mem.page_bytes < 32ULL * 1024 * 1024) {
        platform_failure = "available RAM below source default minimum";
        platform_error = ERROR_NOT_ENOUGH_MEMORY;
    } else if (!port_xbox_system_start()) {
        platform_failure = "native timer initialization failed";
        platform_error = GetLastError();
    }
    if (platform_failure) {
        port_xbox_fd_shutdown();
        if (own_e_mount) nxUnmountDrive('E');
        return hold(3, platform_failure, platform_error, memory_ok ? &mem : NULL);
    }
    publish(3, 0, 0, 0, &mem);
    note("native memory, clock and fd owner ready");

    // Upstream optional helpers start with their options absent; Xbox
    // first runs the existing synchronous engine path.
    port_trace_start();
    port_trace_thread("engine");
    port_speed_thread("engine");
    port_aside_start();

    HINSTANCE__ *shared = port_open_module("p3shared");
    if (!shared) {
        port_xbox_fd_shutdown();
        if (own_e_mount) nxUnmountDrive('E');
        return hold(4, "p3shared source module unavailable", 0);
    }
    publish(4, 0, 0, 0);
    note("p3shared source module constructors returned");
    HINSTANCE__ *engine = port_open_module("");
    if (!engine) {
        port_xbox_fd_shutdown();
        if (own_e_mount) nxUnmountDrive('E');
        return hold(5, "engine source module unavailable", 0);
    }
    publish(5, 0, 0, 0);
    note("engine source module constructors returned");
    void *entry = GetProcAddress(engine, "port_main");
    if (!entry) {
        port_xbox_fd_shutdown();
        if (own_e_mount) nxUnmountDrive('E');
        return hold(6, "source port_main export unavailable", 0);
    }
    publish(6, 0, 0, 0);
    note("source port_main resolved, calling original flow");
    int (*start)(int, char **) = (int (*)(int, char **))entry;
    publish(7, 0, 0, 0);
    int result = start(argc, argv); // real original-style port entry; no skip
    publish(8, 0, 0, result);
    port_trace_save();
    bool ok = port_xbox_fd_shutdown();
    if (own_e_mount && !nxUnmountDrive('E')) ok = false;
    if (!ok) return hold(9, "native shutdown failed", GetLastError());
    publish(9, 1, 0, result); // actual source return, NOT gameplay PASS
    return result;
}
