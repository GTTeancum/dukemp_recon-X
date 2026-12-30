#ifndef DUKEMP_XBOX_FILES_H
#define DUKEMP_XBOX_FILES_H
#include <stddef.h>
// Both absolute, existing, case-insensitively disjoint directories.
// The home directory must be writable; native CREATE_NEW probe is deleted.
// Failure leaves the previous configuration unchanged.
bool port_xbox_set_paths(const char *data, const char *home);
// Verify a resolved canonical path against the active roots; writes home-only.
bool port_xbox_path_owned(const char *path, bool writing);
// Delete only an explicitly home-owned file. No copy or data fallback.
int port_xbox_unlink(const char *name);
int port_xbox_rename(const char *from, const char *to);
int port_xbox_mkdir(const char *resolved);
int port_xbox_rmdir(const char *name);
char *port_xbox_getcwd(char *buf, size_t size);
#endif
