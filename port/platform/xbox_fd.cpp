// Real native ordinary binary file descriptors for the port's VC6 subset.
// No POSIX fd API is supplied by this NXDK; use checked WinAPI handles.
#include <windows.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "xbox_fd.h"
#include "xbox_paths.h"
#include "xbox_files.h"

static const int fd_limit = 256;
struct owned_fd { HANDLE handle; bool reading, writing, append; };
static owned_fd files[fd_limit];
static CRITICAL_SECTION lock;
static bool initialized;

static int fail(int error) { errno = error; return -1; }
static int native_error(DWORD e)
{
    switch (e) {
    case ERROR_FILE_NOT_FOUND: case ERROR_PATH_NOT_FOUND: return ENOENT;
    case ERROR_ACCESS_DENIED: case ERROR_SHARING_VIOLATION: return EACCES;
    case ERROR_INVALID_HANDLE: return EBADF;
    case ERROR_FILE_EXISTS: case ERROR_ALREADY_EXISTS: return EEXIST;
    case ERROR_DISK_FULL: return ENOSPC;
    case ERROR_NOT_ENOUGH_MEMORY: return ENOMEM;
    case ERROR_INVALID_PARAMETER: case ERROR_NEGATIVE_SEEK: return EINVAL;
    default: return EIO;
    }
}
struct guard {
    guard() { EnterCriticalSection(&lock); }
    ~guard() { LeaveCriticalSection(&lock); }
};
static owned_fd *owned(int fd)
{
    return fd >= 3 && fd < fd_limit && files[fd].handle ? &files[fd] : NULL;
}
static bool path_ok(const char *p)
{
    // This low boundary is for already-selected ordinary absolute drive paths.
    // Reject noncanonical/relative/device paths; actual root policy port_path.
    if (!p || !*p) return false;
    char canon[duke_xbox::path_cap];
    return duke_xbox::absolute_path(p, canon) && !strcmp(canon, p);
}
bool port_xbox_fd_init()
{
    if (initialized) return false;
    memset(files, 0, sizeof(files));
    InitializeCriticalSection(&lock);
    initialized = true;
    return true;
}
bool port_xbox_fd_shutdown()
{
    if (!initialized) return false;
    bool ok = true;
    // Main has already stopped all users of this table.
    {
        guard g;
        for (int fd = 3; fd < fd_limit; ++fd) {
            if (files[fd].handle && !CloseHandle(files[fd].handle)) ok = false;
            files[fd].handle = NULL;
        }
    }
    initialized = false;
    DeleteCriticalSection(&lock);
    return ok;
}
int port_xbox_fd_open(const char *path, int flags, int mode)
{
    (void)mode; // no POSIX protection bits on this filesystem
    const int allowed = _O_WRONLY | _O_RDWR | _O_APPEND | _O_CREAT | _O_TRUNC | _O_EXCL | _O_BINARY;
    if (!initialized || !path_ok(path) || flags & ~allowed ||
        (flags & _O_WRONLY && flags & _O_RDWR)) return fail(EINVAL);
    bool writing = (flags & (_O_WRONLY | _O_RDWR)) != 0;
    bool reading = !(flags & _O_WRONLY);
    if (!port_xbox_path_owned(path, writing)) return fail(EACCES);
    if ((!writing && flags & (_O_APPEND | _O_TRUNC | _O_CREAT)) ||
        (flags & _O_EXCL && !(flags & _O_CREAT))) return fail(EINVAL);
    DWORD disposition = flags & _O_CREAT ?
        (flags & _O_EXCL ? CREATE_NEW : flags & _O_TRUNC ? CREATE_ALWAYS : OPEN_ALWAYS) :
        (flags & _O_TRUNC ? TRUNCATE_EXISTING : OPEN_EXISTING);
    guard g;
    int fd = 3;
    while (fd < fd_limit && files[fd].handle) ++fd;
    if (fd == fd_limit) return fail(EMFILE);
    HANDLE h = CreateFileA(path, (reading ? GENERIC_READ : 0) | (writing ? GENERIC_WRITE : 0),
                           FILE_SHARE_READ, NULL, disposition, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return fail(native_error(GetLastError()));
    files[fd].handle = h;
    files[fd].reading = reading;
    files[fd].writing = writing;
    files[fd].append = (flags & _O_APPEND) != 0;
    return fd;
}
int port_xbox_fd_close(int fd)
{
    if (!initialized) return fail(EBADF);
    guard g;
    owned_fd *f = owned(fd);
    if (!f) return fail(EBADF);
    if (!CloseHandle(f->handle)) return fail(native_error(GetLastError()));
    memset(f, 0, sizeof(*f));
    return 0;
}
int port_xbox_fd_read(int fd, void *buffer, unsigned int bytes)
{
    if (!initialized) return fail(EBADF);
    guard g;
    owned_fd *f = owned(fd);
    if (!f || !f->reading) return fail(EBADF);
    if (bytes > INT_MAX || (bytes && !buffer)) return fail(EINVAL);
    if (!bytes) return 0;
    DWORD count = 0;
    if (!ReadFile(f->handle, buffer, bytes, &count, NULL)) return fail(native_error(GetLastError()));
    return count <= bytes ? (int)count : fail(EIO);
}
int port_xbox_fd_write(int fd, const void *buffer, unsigned int bytes)
{
    if (!initialized) return fail(EBADF);
    guard g;
    owned_fd *f = owned(fd);
    if (!f || !f->writing) return fail(EBADF);
    if (bytes > INT_MAX || (bytes && !buffer)) return fail(EINVAL);
    if (!bytes) return 0;
    if (f->append) {
        LARGE_INTEGER zero; zero.QuadPart = 0;
        if (!SetFilePointerEx(f->handle, zero, NULL, FILE_END)) return fail(native_error(GetLastError()));
    }
    DWORD count = 0;
    if (!WriteFile(f->handle, buffer, bytes, &count, NULL)) return fail(native_error(GetLastError()));
    return count <= bytes ? (int)count : fail(EIO);
}
long port_xbox_fd_lseek(int fd, long offset, int whence)
{
    if (!initialized) return fail(EBADF);
    guard g;
    owned_fd *f = owned(fd);
    if (!f) return fail(EBADF);
    LARGE_INTEGER base, zero, target, actual;
    base.QuadPart = zero.QuadPart = 0;
    if (whence == SEEK_CUR) {
        if (!SetFilePointerEx(f->handle, zero, &base, FILE_CURRENT)) return fail(native_error(GetLastError()));
    } else if (whence == SEEK_END) {
        if (!GetFileSizeEx(f->handle, &base)) return fail(native_error(GetLastError()));
    } else if (whence != SEEK_SET) return fail(EINVAL);
    if (base.QuadPart < 0 || base.QuadPart > INT32_MAX) return fail(EOVERFLOW);
    target.QuadPart = base.QuadPart + (long long)offset;
    if (target.QuadPart < 0 || target.QuadPart > INT32_MAX) return fail(EOVERFLOW);
    if (!SetFilePointerEx(f->handle, target, &actual, FILE_BEGIN)) return fail(native_error(GetLastError()));
    return actual.QuadPart == target.QuadPart ? (long)actual.QuadPart : fail(EIO);
}

static bool timestamp(FILETIME ft, time_t *out)
{
    uint64_t ticks = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    const uint64_t epoch = 116444736000000000ULL;
    const uint64_t second = 10000000ULL;
    int64_t seconds = ticks >= epoch ? (int64_t)((ticks - epoch) / second) :
                      -(int64_t)((epoch - ticks + second - 1) / second);
    if (seconds < INT32_MIN || seconds > INT32_MAX) return false;
    *out = (time_t)seconds;
    return true;
}
static int stat_values(DWORD attributes, DWORD high, DWORD low, FILETIME mtime, port_xbox_stat_t *out)
{
    if (!out) return fail(EINVAL);
    bool dir = (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    time_t t;
    if ((!dir && (high || low > INT_MAX)) || !timestamp(mtime, &t)) return fail(EOVERFLOW);
    port_xbox_stat_t result;
    result.st_mode = dir ? _S_IFDIR : _S_IFREG;
    result.st_size = dir ? 0 : (int)low;
    result.st_mtime = t;
    *out = result;
    return 0;
}
int port_xbox_fd_stat(const char *path, port_xbox_stat_t *out)
{
    if (!path_ok(path) || !out) return fail(EINVAL);
    if (!port_xbox_path_owned(path, false)) return fail(EACCES);
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &a)) return fail(native_error(GetLastError()));
    return stat_values(a.dwFileAttributes, a.nFileSizeHigh, a.nFileSizeLow, a.ftLastWriteTime, out);
}
int port_xbox_fd_fstat(int fd, port_xbox_stat_t *out)
{
    if (!initialized) return fail(EBADF);
    guard g;
    owned_fd *f = owned(fd);
    if (!f || !out) return fail(!f ? EBADF : EINVAL);
    LARGE_INTEGER size;
    FILETIME time;
    // Opened table descriptors are regular files only. Query real size and
    // modification time without depending on volume/index metadata support.
    if (!GetFileSizeEx(f->handle, &size) || !GetFileTime(f->handle, NULL, NULL, &time))
        return fail(native_error(GetLastError()));
    if (size.QuadPart < 0) return fail(EOVERFLOW);
    return stat_values(FILE_ATTRIBUTE_NORMAL, (DWORD)((uint64_t)size.QuadPart >> 32),
                       (DWORD)size.QuadPart, time, out);
}
