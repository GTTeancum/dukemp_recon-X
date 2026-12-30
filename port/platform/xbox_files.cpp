// OG Xbox native ordinary files, replacing sdl_files.cpp in the Xbox target.
// NXDK chdir is not a working directory owner (D:\\ only); use explicit roots.
// No SDL or original data mutation. Existing engine port_path/list API retained.
#include <windows.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "xbox_files.h"
#include "xbox_paths.h"

using namespace duke_xbox;
static char data_root[path_cap], home_root[path_cap];
static_assert(path_cap == MAX_PATH, "NXDK path limit changed");

static DWORD attributes(const char *path)
{
    return GetFileAttributesA(path);
}
static bool directory(const char *path)
{
    DWORD a = attributes(path);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
static bool exists(const char *path)
{
    return attributes(path) != INVALID_FILE_ATTRIBUTES;
}
static bool ready()
{
    return *data_root && *home_root;
}

bool port_xbox_path_owned(const char *path, bool writing)
{
    char canonical[path_cap];
    if (!ready() || !absolute_path(path, canonical) || strcmp(canonical, path)) return false;
    return within(home_root, canonical) || (!writing && within(data_root, canonical));
}
static bool writable_probe(const char *home)
{
    char path[path_cap];
    if (!join(home, "~dukemp-probe.tmp", path)) return false;
    // Never overwrite a pre-existing file, even one with the probe name.
    HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    const char value = 'D';
    bool ok = WriteFile(file, &value, 1, &wrote, NULL) && wrote == 1;
    if (!CloseHandle(file)) ok = false;
    if (!DeleteFileA(path)) ok = false;
    return ok;
}

bool port_xbox_set_paths(const char *data, const char *home)
{
    char d[path_cap], h[path_cap];
    if (!absolute_path(data, d) || !absolute_path(home, h) ||
        !disjoint(d, h) || !directory(d) || !directory(h) ||
        !writable_probe(h)) {
        fprintf(stderr, "duke xbox: missing/disallowed data or writable home root\n");
        return false;
    }
    strcpy(data_root, d);
    strcpy(home_root, h);
    return true;
}

void port_set_data(const char *dir)
{
    char candidate[path_cap];
    // Xbox startup should use port_xbox_set_paths, not this legacy void setter.
    // If called after setup, require the same ordinary root contract.
    if (!absolute_path(dir, candidate) || !directory(candidate) ||
        (*home_root && !disjoint(candidate, home_root))) {
        fprintf(stderr, "duke xbox: invalid data root\n");
        return;
    }
    strcpy(data_root, candidate);
}

static const char *failure(char *buf, size_t size)
{
    errno = EINVAL;
    if (buf && size) { buf[0] = 0; return buf; }
    return "";
}
static const char *publish(char *buf, size_t size, const char *path)
{
    size_t n = strlen(path);
    if (!buf || n >= size) return failure(buf, size);
    memcpy(buf, path, n + 1);
    return buf;
}

// Existing source behavior: if data has an ancestor directory missing at
// home, make its corresponding ordinary home directory before a write.
// Do not make arbitrary missing parents or touch the original data root.
static bool home_parents(const char *relative)
{
    char part[path_cap];
    strcpy(part, relative);
    for (char *slashp = strchr(part, '\\'); slashp; slashp = strchr(slashp + 1, '\\')) {
        *slashp = 0;
        char own[path_cap], data[path_cap];
        bool ok = join(home_root, part, own) && join(data_root, part, data);
        if (ok && !directory(own)) {
            ok = !exists(own) && directory(data) &&
                 (CreateDirectoryA(own, NULL) || directory(own));
        }
        *slashp = '\\';
        if (!ok) return false;
    }
    return true;
}

// Copy-on-change from the immutable data file. Use real source/target handles;
// CREATE_NEW means cleanup can only remove the new home file we created.
static bool copy_for_change(const char *src, const char *dst)
{
    HANDLE from = CreateFileA(src, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (from == INVALID_HANDLE_VALUE) return false;
    HANDLE to = CreateFileA(dst, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL, NULL);
    if (to == INVALID_HANDLE_VALUE) { CloseHandle(from); return false; }
    bool ok = true;
    char bytes[4096];
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(from, bytes, sizeof(bytes), &got, NULL) || got > sizeof(bytes)) { ok = false; break; }
        if (!got) break;
        DWORD sent = 0;
        while (sent < got) {
            DWORD wrote = 0;
            if (!WriteFile(to, bytes + sent, got - sent, &wrote, NULL) ||
                !wrote || wrote > got - sent) { ok = false; break; }
            sent += wrote;
        }
        if (!ok) break;
    }
    if (!CloseHandle(to)) ok = false;
    if (!CloseHandle(from)) ok = false;
    if (!ok) DeleteFileA(dst);
    return ok;
}

const char *port_path(char *buf, size_t size, const char *name, int use)
{
    if (!ready() || !name || (use != PORT_READ && use != PORT_REPLACE && use != PORT_CHANGE))
        return failure(buf, size);
    char rel[path_cap], home[path_cap], data[path_cap];
    if (drive_path(name)) {
        if (!absolute_path(name, home) ||
            (use == PORT_READ ? !within(home_root, home) && !within(data_root, home)
                              : !within(home_root, home)))
            return failure(buf, size);
        return publish(buf, size, home);
    }
    if (!relative_path(name, rel) || !*rel ||
        !join(home_root, rel, home) || !join(data_root, rel, data))
        return failure(buf, size);
    if (exists(home)) return publish(buf, size, home);
    if (use == PORT_READ)
        return publish(buf, size, exists(data) ? data : home); // missing path gets a real open error
    if (!buf || strlen(home) >= size || !home_parents(rel)) return failure(buf, size);
    if (use == PORT_CHANGE && exists(data) &&
        (directory(data) || !copy_for_change(data, home))) return failure(buf, size);
    return publish(buf, size, home);
}

static bool home_file(const char *name, char path[path_cap])
{
    char rel[path_cap];
    if (!ready() || !name) return false;
    if (drive_path(name))
        return absolute_path(name, path) && within(home_root, path) && path_cmp(home_root, path);
    return relative_path(name, rel) && *rel && join(home_root, rel, path);
}

char *port_xbox_getcwd(char *buf, size_t size)
{
    // Compatibility for the original screenshot helper, not an OS chdir.
    if (!ready() || !buf || strlen(home_root) >= size) { errno = EINVAL; return NULL; }
    strcpy(buf, home_root);
    return buf;
}

int port_xbox_rename(const char *from, const char *to)
{
    char a[path_cap], b[path_cap];
    if (!home_file(from, a) || !home_file(to, b)) { errno = EINVAL; return -1; }
    if (MoveFileA(a, b)) return 0;
    errno = EACCES;
    return -1;
}

int port_xbox_mkdir(const char *resolved)
{
    if (!port_xbox_path_owned(resolved, true)) { errno = EACCES; return -1; }
    if (CreateDirectoryA(resolved, NULL)) return 0;
    DWORD e = GetLastError();
    errno = (e == ERROR_ALREADY_EXISTS || e == ERROR_FILE_EXISTS) ? EEXIST :
            (e == ERROR_PATH_NOT_FOUND) ? ENOENT : EACCES;
    return -1;
}

int port_xbox_rmdir(const char *name)
{
    char path[path_cap];
    if (!home_file(name, path)) { errno = EINVAL; return -1; }
    if (RemoveDirectoryA(path)) return 0;
    DWORD e = GetLastError();
    errno = (e == ERROR_PATH_NOT_FOUND || e == ERROR_FILE_NOT_FOUND) ? ENOENT :
            e == ERROR_DIR_NOT_EMPTY ? ENOTEMPTY : EACCES;
    return -1;
}

int port_xbox_unlink(const char *name)
{
    char path[path_cap];
    if (!home_file(name, path)) { errno = EINVAL; return -1; }
    if (DeleteFileA(path)) return 0;
    DWORD error = GetLastError();
    errno = (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) ? ENOENT :
            (error == ERROR_INVALID_PARAMETER || error == ERROR_BAD_PATHNAME) ? EINVAL : EACCES;
    return -1;
}

struct name_list {
    char **names;
    size_t count, cap;
};
static void release(name_list &list)
{
    for (size_t i = 0; i < list.count; ++i) free(list.names[i]);
    free(list.names);
}
static bool add(name_list &list, const char *name)
{
    if (!strcmp(name, ".") || !strcmp(name, "..")) return true;
    for (size_t i = 0; i < list.count; ++i)
        if (!path_cmp(list.names[i], name)) return true;
    if (list.count == list.cap) {
        size_t cap = list.cap ? list.cap * 2 : 16;
        if (cap < list.cap || cap > (size_t)-1 / sizeof(char *)) return false;
        char **next = (char **)realloc(list.names, cap * sizeof(char *));
        if (!next) return false;
        list.names = next;
        list.cap = cap;
    }
    size_t n = strlen(name);
    char *copy = (char *)malloc(n + 1);
    if (!copy) return false;
    memcpy(copy, name, n + 1);
    list.names[list.count++] = copy;
    return true;
}
static int order(const void *a, const void *b)
{
    return path_cmp(*(char *const *)a, *(char *const *)b);
}
static bool collect(const char *folder, name_list &list)
{
    char mask[path_cap];
    if (!join(folder, "*", mask)) return false;
    WIN32_FIND_DATAA found;
    HANDLE h = FindFirstFileA(mask, &found);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        return error == ERROR_NO_MORE_FILES || error == ERROR_FILE_NOT_FOUND;
    }
    bool ok = true;
    do {
        if (!add(list, found.cFileName)) { ok = false; break; }
    } while (FindNextFileA(h, &found));
    if (ok && GetLastError() != ERROR_NO_MORE_FILES) ok = false;
    if (!FindClose(h)) ok = false;
    return ok;
}

bool port_list(const char *name, void (*each)(void *, const char *), void *user)
{
    if (!ready() || !name || !each) return false;
    char rel[path_cap], home[path_cap], data[path_cap];
    bool use_home = false, use_data = false;
    if (drive_path(name)) {
        if (!absolute_path(name, home) ||
            (!within(home_root, home) && !within(data_root, home))) return false;
        use_home = directory(home);
    } else {
        if (!relative_path(name, rel) || !join(home_root, rel, home) ||
            !join(data_root, rel, data)) return false;
        use_home = directory(home);
        use_data = directory(data);
    }
    if (!use_home && !use_data) return false;
    name_list names = { NULL, 0, 0 };
    bool ok = (!use_home || collect(home, names)) && (!use_data || collect(data, names));
    if (ok) {
        if (names.count > 1) qsort(names.names, names.count, sizeof(char *), order);
        for (size_t i = 0; i < names.count; ++i) each(user, names.names[i]);
    }
    release(names);
    return ok;
}
