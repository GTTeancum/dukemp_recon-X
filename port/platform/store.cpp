// What the engine writes to files. The state of a level is stored in tens of thousands of writes of a few bytes, and each is a call of the system: a small device
// stood still for a third of a second at each save. Between port_store_begin and port_store_end they are collected. The engine never looks whether a write went
// well, so port_store_end says it for all of them.
#if defined(DUKEMP_XBOX)
#include <stdio.h>
#include "xbox_fd.h"
#else
#include <SDL3/SDL.h>
#endif
#include <errno.h>
#include <string.h>
#if defined(DUKEMP_XBOX)
#define write port_xbox_fd_write
#elif defined(_WIN32)
#include <io.h>
#define write _write
#else
#include <unistd.h>
#endif
#include "port.h"

static struct {
	bool open, failed;
	int fd;
	unsigned int used;
	char data[1 << 16];
} store;

static long write_now(int fd, const void *data, unsigned int size)
{
	long r = write(fd, data, size);

	if (r != (long)size) {
		if (!store.failed) {
#if defined(DUKEMP_XBOX)
			fprintf(stderr, "cannot write: %s\n", r < 0 ? strerror(errno) : "no space");
#else
			SDL_Log("cannot write: %s", r < 0 ? strerror(errno) : "no space");
#endif
		}
		store.failed = true;
	}
	return r;
}

void port_store_flush()
{
	if (store.used)
		write_now(store.fd, store.data, store.used);
	store.used = 0;
}

void port_store_begin()
{
	store.open = true;
	store.failed = false;
}

bool port_store_end()
{
	port_store_flush();
	store.open = false;
	return !store.failed;
}

long port_store_write(int fd, const void *data, unsigned int size)
{
	if (store.fd != fd || store.used + size > sizeof(store.data))
		port_store_flush();
	if (!store.open || size > sizeof(store.data))
		return write_now(fd, data, size);
	memcpy(store.data + store.used, data, size);
	store.fd = fd;
	store.used += size;
	return size;
}
