// Detached native NXDK ordinary platform smoke; no game or original assets.
// Disc contains only synthetic seed.txt and only-data.txt under the data root.
// The dedicated E: directory must NOT already exist. Never overwrite old data.
#include <windows.h>
#include <hal/debug.h>
#include <hal/video.h>
#include <nxdk/mount.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "xbox_fd.h"
#include "xbox_files.h"
#include "xbox_memory.h"
#include "xbox_system.h"

static const char *data = "D:\\duke-platform-smoke-data";
static const char *home = "E:\\DukeMP-platform-smoke-v3";
static const char seed[] = "DUKE-SYNTHETIC-SEED\n";
static const char suffix[] = "HOME-ONLY\n";
// Self-owned stable diagnostic receipt. No original game memory or metadata.
// Dwords in little endian; release publication via sequence=1 is last.
struct platform_receipt {
    uint32_t magic[4], version, size, sequence, status, checks, hold_stage, expected;
    uint32_t mode_ok, framebuffer, width, height, bpp, refresh;
    uint32_t total_pages, available_pages, page_bytes;
    uint32_t native_error, e_before, mount_attempted, mount_ok, mount_error;
    uint32_t e_attributes, e_attribute_error, logical_drives;
    uint32_t clock_delta_low, clock_delta_high, counts_per_us, native_pool_bytes;
};
static_assert(sizeof(platform_receipt) == 128, "receipt layout");
extern "C" {
alignas(16) volatile platform_receipt duke_platform_receipt = {
    {0x464b5544, 0x54414c50, 0x334b4d53, 0x54504352}, 3, sizeof(platform_receipt),
    0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
}
static int checks;
static const char *held;
static bool check(bool ok, const char *what)
{
    if (ok) { ++checks; debugPrint("ok %s\n", what); }
    else { held = what; duke_platform_receipt.native_error = GetLastError(); debugPrint("HOLD %s (err=%u)\n", what, duke_platform_receipt.native_error); }
    return ok;
}
struct list_receipt { int n; bool right; };
static void list_name(void *user, const char *name)
{
    list_receipt *list = (list_receipt *)user;
    const char *expected[] = {"only-data.txt", "only-home.txt", "seed.txt"};
    if (list->n >= 3 || _stricmp(name, expected[list->n])) list->right = false;
    ++list->n;
}
static bool exercise()
{
    port_xbox_memory_t memory;
    if (!check(port_xbox_memory_info(&memory), "real memory query")) return false;
    duke_platform_receipt.total_pages = memory.total_pages;
    duke_platform_receipt.available_pages = memory.available_pages;
    duke_platform_receipt.page_bytes = memory.page_bytes;
    debugPrint("total=%u free=%u pages, page=%u\n",
               memory.total_pages, memory.available_pages, memory.page_bytes);
    if (!check(port_ram_mb() == (int)(((unsigned long long)memory.total_pages * memory.page_bytes) >> 20),
               "real total MiB")) return false;
    void *allocation = malloc(97);
    bool block_ok = allocation && port_block_size(allocation) >= 97;
    free(allocation);
    if (!check(block_ok, "allocator block size")) return false;
    // Official pinned NXDK winapi_drivelist sample uses E: -> Partition1.
    // Only create the ordinary drive link when missing; never remount or
    // format a volume, never touch user assets. Verify the real directory.
    bool before = nxIsDriveMounted('E');
    duke_platform_receipt.e_before = before ? 1 : 0;
    bool mounted = before;
    if (!before) {
        duke_platform_receipt.mount_attempted = 1;
        mounted = nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\");
        duke_platform_receipt.mount_ok = mounted ? 1 : 0;
        duke_platform_receipt.mount_error = mounted ? 0 : GetLastError();
    }
    if (!check(mounted && nxIsDriveMounted('E'), "ordinary E drive link")) return false;
    DWORD attrs = GetFileAttributesA("E:\\");
    duke_platform_receipt.e_attributes = attrs;
    duke_platform_receipt.e_attribute_error = attrs == INVALID_FILE_ATTRIBUTES ? GetLastError() : 0;
    if (!check(attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY),
               "actual E root directory")) return false;
    duke_platform_receipt.logical_drives = GetLogicalDrives();
    if (!check(CreateDirectoryA(home, NULL), "new dedicated home (must not exist)")) return false;
    if (!check(port_xbox_set_paths(data, home), "roots and native write probe")) return false;
    if (!check(port_xbox_fd_init(), "native fd table init")) return false;
    char path[260], bytes[64];
    const char *r = port_path(path, sizeof(path), "seed.txt", PORT_READ);
    int fd = port_xbox_fd_open(r, _O_RDONLY | _O_BINARY, 0);
    if (!check(fd >= 3, "read original synthetic file")) return false;
    port_xbox_stat_t st;
    if (!check(port_xbox_fd_fstat(fd, &st) == 0 && st.st_size == (int)sizeof(seed) - 1 &&
               st.st_mode == _S_IFREG, "real fd metadata")) return false;
    if (!check(port_xbox_fd_read(fd, bytes, sizeof(seed)-1) == (int)sizeof(seed)-1 &&
               !memcmp(bytes, seed, sizeof(seed)-1), "exact seed bytes")) return false;
    if (!check(port_xbox_fd_read(fd, bytes, 1) == 0 &&
               port_xbox_fd_lseek(fd, 0, SEEK_SET) == 0 &&
               port_xbox_fd_close(fd) == 0, "EOF seek close")) return false;
    r = port_path(path, sizeof(path), "seed.txt", PORT_CHANGE);
    fd = port_xbox_fd_open(r, _O_RDWR | _O_APPEND | _O_BINARY, 0);
    if (!check(fd >= 3, "actual copy-on-change")) return false;
    if (!check(port_xbox_fd_write(fd, suffix, sizeof(suffix)-1) == (int)sizeof(suffix)-1 &&
               port_xbox_fd_lseek(fd, 0, SEEK_SET) == 0, "append and seek home copy")) return false;
    if (!check(port_xbox_fd_read(fd, bytes, sizeof(seed)+sizeof(suffix)-2) ==
               (int)(sizeof(seed)+sizeof(suffix)-2) &&
               !memcmp(bytes, seed, sizeof(seed)-1) &&
               !memcmp(bytes+sizeof(seed)-1, suffix, sizeof(suffix)-1) &&
               port_xbox_fd_close(fd) == 0, "home copy exact bytes")) return false;
    r = port_path(path, sizeof(path), "D:\\duke-platform-smoke-data\\seed.txt", PORT_READ);
    fd = port_xbox_fd_open(r, _O_RDONLY, 0);
    if (!check(fd >= 3 && port_xbox_fd_read(fd, bytes, sizeof(seed)-1) == (int)sizeof(seed)-1 &&
               !memcmp(bytes, seed, sizeof(seed)-1) &&
               port_xbox_fd_read(fd, bytes, 1) == 0 && port_xbox_fd_close(fd) == 0,
               "data source unchanged")) return false;
    if (!check(port_xbox_fd_open("D:\\duke-platform-smoke-data\\seed.txt", _O_WRONLY, 0) < 0 &&
               !*port_path(path, sizeof(path), "../escape", PORT_REPLACE),
               "data write and escape rejected")) return false;
    r = port_path(path, sizeof(path), "only-home.txt", PORT_REPLACE);
    fd = port_xbox_fd_open(r, _O_WRONLY | _O_CREAT | _O_EXCL, 0);
    if (!check(fd >= 3 && port_xbox_fd_write(fd, "H", 1) == 1 &&
               port_xbox_fd_close(fd) == 0, "new home file")) return false;
    list_receipt list = {0, true};
    if (!check(port_list(".", list_name, &list) && list.right && list.n == 3,
               "actual merged sorted directory list")) return false;
    if (!check(port_xbox_unlink("seed.txt") == 0 &&
               port_xbox_unlink("only-home.txt") == 0 && port_xbox_fd_shutdown(),
               "owned files/handles cleanup")) return false;
    if (!check(RemoveDirectoryA(home), "remove dedicated home")) return false;
    if (!check(before ? nxIsDriveMounted('E') : nxUnmountDrive('E'),
               "restore E mount lifecycle")) return false;

    if (!check(port_xbox_system_start(), "native timer init")) return false;
    unsigned long long u0 = port_us(), c0 = port_counter(), f0 = port_frame_us();
    Sleep(20);
    unsigned long long u1 = port_us(), c1 = port_counter(), f1 = port_frame_us();
    unsigned long long delta = u1 >= u0 ? u1 - u0 : 0;
    duke_platform_receipt.clock_delta_low = (uint32_t)delta;
    duke_platform_receipt.clock_delta_high = (uint32_t)(delta >> 32);
    duke_platform_receipt.counts_per_us = port_counts_per_us();
    if (!check(delta > 0 && c1 > c0 && f1 >= f0 && duke_platform_receipt.counts_per_us,
               "actual elapsed counter/frame time")) return false;
    void *mutex = NULL;
    port_xbox_mutex_init(&mutex);
    port_xbox_mutex_enter(mutex);
    port_xbox_mutex_leave(mutex);
    port_xbox_mutex_delete(&mutex);
    if (!check(!mutex, "real native archive lock lifecycle")) return false;

    unsigned char *block = (unsigned char *)port_xbox_virtual_alloc(NULL, 4096, MEM_COMMIT, PAGE_READWRITE);
    if (!check(block != NULL, "real ordinary virtual allocation")) return false;
    duke_platform_receipt.native_pool_bytes = 4096;
    bool zero = true;
    for (unsigned i = 0; i < 4096; ++i) if (block[i] != 0) { zero = false; break; }
    block[0] = 0x53; block[4095] = 0x91;
    bool write_ok = block[0] == 0x53 && block[4095] == 0x91;
    bool released = port_xbox_virtual_free(block, 0, MEM_RELEASE);
    if (!check(zero && write_ok && released, "native pool zero/write/release")) return false;
    return true;
}
int main()
{
    bool mode_ok = XVideoSetMode(640, 480, 32, REFRESH_DEFAULT) != 0;
    duke_platform_receipt.mode_ok = mode_ok ? 1 : 0;
    bool pass = false;
    if (mode_ok) {
        debugPrint("DUKE PLATFORM SMOKE (NO GAME)\n");
        pass = exercise();
        if (pass) debugPrint("PASS %d actual native checks\n", checks);
        else debugPrint("STOP %d actual native checks, %s\n", checks, held ? held : "unknown");
        // Report only the actual visible mode/framebuffer returned by NXDK.
        VIDEO_MODE mode = XVideoGetMode();
        duke_platform_receipt.framebuffer = (uint32_t)(uintptr_t)XVideoGetFB();
        duke_platform_receipt.width = (uint32_t)mode.width;
        duke_platform_receipt.height = (uint32_t)mode.height;
        duke_platform_receipt.bpp = (uint32_t)mode.bpp;
        duke_platform_receipt.refresh = (uint32_t)mode.refresh;
        XVideoFlushFB();
    }
    duke_platform_receipt.checks = (uint32_t)checks;
    duke_platform_receipt.hold_stage = pass ? 0 : mode_ok ? (uint32_t)checks + 1 : 0xffffffffu;
    duke_platform_receipt.status = pass ? 1 : 2; // 0=running, 1=PASS, 2=HOLD
    __atomic_store_n(&duke_platform_receipt.sequence, 1u, __ATOMIC_RELEASE);
    // Keep this detached diagnostic screen available to the coordinator.
    // On a hold, home is left for inspection, not recursively deleted.
    while (true) Sleep(1000);
}
