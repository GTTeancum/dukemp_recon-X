// Ordinary VC6-style binary fd subset backed by actual NXDK WinAPI handles.
#ifndef DUKEMP_XBOX_FD_H
#define DUKEMP_XBOX_FD_H
#include <stddef.h>
#include <time.h>
#ifndef _O_RDONLY
#define _O_RDONLY 0
#define _O_WRONLY 1
#define _O_RDWR 2
#define _O_APPEND 8
#define _O_CREAT 0x100
#define _O_TRUNC 0x200
#define _O_EXCL 0x400
#define _O_BINARY 0x8000
#endif
#ifndef _S_IFMT
#define _S_IFMT 0170000
#define _S_IFDIR 0040000
#define _S_IFREG 0100000
#endif
// Source's existing portable stat layout, not an emulated full POSIX stat.
struct port_xbox_stat_t { int st_mode, st_size; time_t st_mtime; };
// Startup/shutdown on the sole main thread, before/after all file workers.
bool port_xbox_fd_init();
bool port_xbox_fd_shutdown();
// Paths must already be resolved by port_path. No chdir, stdio fd alias,
// device access or implicit access beyond one's explicit roots.
int port_xbox_fd_open(const char *path, int flags, int mode);
int port_xbox_fd_close(int fd);
int port_xbox_fd_read(int fd, void *buffer, unsigned int bytes);
int port_xbox_fd_write(int fd, const void *buffer, unsigned int bytes);
long port_xbox_fd_lseek(int fd, long offset, int whence);
int port_xbox_fd_fstat(int fd, port_xbox_stat_t *out);
int port_xbox_fd_stat(const char *path, port_xbox_stat_t *out);
#endif
