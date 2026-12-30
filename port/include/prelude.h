// First header of every unit of src/ in the port (compiler option -include). It says in terms of a 64-bit compiler what Visual C++ 6 and
// its library gave without being asked, so that src/ compiles unmodified. Nothing here changes what the game does.
#ifndef PORT_PRELUDE_H
#define PORT_PRELUDE_H

#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <ctype.h>
#if defined(DUKEMP_XBOX)
#include <direct.h>
#include <malloc.h>
#include "xbox_fd.h"
#include "xbox_files.h"
#include "xbox_memory.h"
#include "xbox_numeric.h"
#include "xbox_calendar.h"
#define gmtime port_xbox_gmtime
#define localtime port_xbox_localtime
#define asctime port_xbox_asctime
#define ctime port_xbox_ctime
#define strtod port_xbox_strtod
#define strtof port_xbox_strtof
#define atof port_xbox_atof
#define sscanf port_xbox_sscanf
#define _open port_xbox_fd_open
#define _read port_xbox_fd_read
#define _write port_xbox_fd_write
#define _close port_xbox_fd_close
#define _lseek port_xbox_fd_lseek
#define _getcwd port_xbox_getcwd
#define _iobuf _PDCLIB_file_t
static int _fmode; // Xbox native file adapters are binary
#include "crt_strings.h"
#define _strlwr port_strlwr
#define strlwr port_strlwr
#define _strupr port_strupr
#define strupr port_strupr
#define _strrev port_strrev
#define strrev port_strrev
#define _itoa port_itoa
#define itoa port_itoa
#define stricmp _stricmp
#define strcmpi _stricmp
#define strnicmp _strnicmp
#define strncmpi _strnicmp
#define _isnan __builtin_isnan
#define _copysign copysign
#define _exit _Exit // actual native fatal exit; PDCLib closes streams first
inline int port_posix_flags(int flags) { return flags; }
#elif defined(_WIN32)
#include <direct.h>
#include <io.h>
#include <malloc.h>
inline int port_posix_flags(int flags) { return flags; }
#else
#include <alloca.h>
#include <strings.h>
#include <unistd.h>
#include "crt_posix.h"
#endif

// Files of the game go through port_path (port.h): the folder where the port writes, then the folder with the data.
#include "port.h"
inline FILE *port_fopen(const char *name, const char *mode)
{
	char buf[1024];
	const char *path = port_path(buf, sizeof(buf), name, strchr(mode, '+') || *mode == 'a' ? PORT_CHANGE : *mode == 'w' ? PORT_REPLACE : PORT_READ);
#if defined(DUKEMP_XBOX)
	if (!path || !*path) return NULL;
#endif
	return fopen(path, mode);
}
inline int port_open(const char *name, int flags, int mode = 0)
{
	char buf[1024];
	const char *path = port_path(buf, sizeof(buf), name, !(flags & (_O_WRONLY | _O_RDWR)) ? PORT_READ : flags & _O_TRUNC ? PORT_REPLACE : PORT_CHANGE);
#if defined(DUKEMP_XBOX)
	if (!path || !*path) return -1;
#endif
	return _open(path, port_posix_flags(flags), mode);
}
#if defined(DUKEMP_XBOX)
inline int port_unlink(const char *name) { return port_xbox_unlink(name); }
#define _unlink port_unlink
#else
inline int port_unlink(const char *name) { return _unlink(name); }
#endif
#define fopen port_fopen
#undef _open
inline int port_mkdir(const char *path)
{
	char buf[1024];
	const char *resolved = port_path(buf, sizeof(buf), path, PORT_REPLACE);
#if defined(DUKEMP_XBOX)
	if (!resolved || !*resolved) return -1;
    return port_xbox_mkdir(resolved);
#else
	return _mkdir(resolved);
#endif
}
#define mkdir port_mkdir
#define _mkdir port_mkdir
#define _open port_open
// As in Visual C++ 6: the game writes st_size into its files.
#if defined(DUKEMP_XBOX)
struct port_stat_t { int st_mode, st_size; time_t st_mtime; };
inline int port_stat_copy(struct port_stat_t *d, const port_xbox_stat_t &s) {
    d->st_mode = s.st_mode; d->st_size = s.st_size; d->st_mtime = s.st_mtime; return 0;
}
inline int port_stat_t(const char *name, struct port_stat_t *d)
{
    char buf[1024];
    const char *path = port_path(buf, sizeof(buf), name, PORT_READ);
    if (!path || !*path || !d) return -1;
    port_xbox_stat_t s;
    int r = port_xbox_fd_stat(path, &s);
    return r ? r : port_stat_copy(d, s);
}
inline int port_fstat(int fd, struct port_stat_t *d)
{
    if (!d) return -1;
    port_xbox_stat_t s;
    int r = port_xbox_fd_fstat(fd, &s);
    return r ? r : port_stat_copy(d, s);
}
#else
inline time_t port_mtime(const struct stat &s) { return s.st_mtime; }
#undef st_mtime  // a macro in bionic
struct port_stat_t { int st_mode, st_size; time_t st_mtime; };
inline int port_stat_copy(struct port_stat_t *d, const struct stat &s, int r) { d->st_mode = s.st_mode; d->st_size = (int)s.st_size; d->st_mtime = port_mtime(s); return r; }
inline int port_stat_t(const char *name, struct port_stat_t *d)
{
	char buf[1024];
	struct stat s;
	int r = stat(port_path(buf, sizeof(buf), name, PORT_READ), &s);
	return r ? r : port_stat_copy(d, s, r);
}
inline int port_fstat(int fd, struct port_stat_t *d)
{
	struct stat s;
	int r = fstat(fd, &s);
	return r ? r : port_stat_copy(d, s, r);
}
#endif
#undef _stat
#undef _fstat
#define _fstat port_fstat
#define _stat port_stat_t

#ifndef __min
#define __min(a, b) (((a) < (b)) ? (a) : (b))
#define __max(a, b) (((a) > (b)) ? (a) : (b))
#endif
// A word of the compiler with -fms-extensions; the headers of MinGW make a macro of it, which the next definition would break.
#undef __int64

// The engine has a function of this name, and so has the C library of Android, for which the compiler replaces a pair of sin and cos by a call of it.
#define sincos port_sincos

// All modules are one program: nothing is imported from a library. Units of p3shared and prism3d define P3_API themselves.
#ifndef P3_API
#define P3_API
#endif
#undef __declspec
#define __declspec(x)

// For the operators new of the engine (overlay.json): a member that no constructor sets is 0 on every device, as a local variable is (CMakeLists.txt).
// Not for MemorySanitizer, which looks for them.
#if __has_feature(memory_sanitizer)
inline void *port_zeroed(void *p, size_t) { return p; }
#else
inline void *port_zeroed(void *p, size_t size) { return p ? memset(p, 0, size) : 0; }
#endif

// Visual C++ 6 has one operator new for objects and arrays: the module's own.
inline void *operator new[](size_t size) { return operator new(size); }
inline void operator delete[](void *p) { operator delete(p); }

// The generator of the C library of Visual C++, 0 to 32767. Other systems give 0 to 2147483647, which the entity rnd took for nearly always more than half,
// and on Android the rest of the process draws from the same sequence.
inline void port_srand(unsigned int seed) { port_random = seed; }
inline int port_rand()
{
	port_random = port_random * 214013 + 2531011;
	return port_random >> 16 & 0x7fff;
}
#define srand port_srand
#define rand port_rand

// The order of equal elements is that of Microsoft's library: platform/sort.cpp.
void port_qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *));
#define qsort port_qsort

// What a value is that Visual C++ 6 keeps in a register of the x87: a double (the original sets it to 53 bits). prism3d, input and loaders were built with
// /Op, which rounds a value where it is stored and where the source has a cast (docs/toolchain.md, docs/ROUNDING.md).
#ifdef DUKEMP_OP
typedef float x87_t;
#else
typedef double x87_t;
#endif

// (int)(...) in the code of the game (overlay.json, docs/ROUNDING.md): what is cut to a whole number is worked out in double precision, as the original does. (0.6f - 0.3f) * 100.0f is 29 there and 30 in single precision.
#define PORT_CUT(...) __extension__({ _Pragma("clang fp eval_method(double)") (int)(__VA_ARGS__); })

// A number with a point by way of 64 bits, as Visual C++ 6 converts it: the x86 gives -2^63 for infinity, for what is too large and for no number, of which
// the callers keep the lower half, 0. ARM gives 2^63 - 1 for the first two, so -1. port/tools/overlay.py writes it for (__int64).
struct port_int64 {
	long long value;
	port_int64(double v) : value(v >= -9223372036854775808.0 && v < 9223372036854775808.0 ? (long long)v : -9223372036854775807LL - 1) {}
	operator long long() const { return value; }
};

// 32 bits, as with Visual C++. After the headers of the system, which must see the real type.
#define long int

// p3_types.h declares this enumeration without its enumerators, which are unknown.
enum room_type_t { room_type_t_port_first = 0, room_type_t_port_last = 0x7fffffff };

#endif
