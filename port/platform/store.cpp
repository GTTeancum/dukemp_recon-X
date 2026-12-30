// What the engine writes to files. The state of a level is stored in tens of thousands of writes of a few bytes, and each is a call of the system: a small device
// stood still for a third of a second at each save. Between port_store_begin and port_store_end they are collected. The engine never looks whether a write went
// well, so port_store_end says it for all of them.
#if defined(DUKEMP_XBOX) && !defined(DUKEMP_XBOX_LAZY_STORE)
#define DUKEMP_XBOX_LAZY_STORE 1
#endif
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

#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_LAZY_STORE)
#include <windows.h>
static const unsigned int store_capacity=1u<<16;
#endif
static struct {
    bool open,failed;
    int fd;
    unsigned int used;
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_LAZY_STORE)
    char *data;
    bool unusable; // exact live allocation could not be released; don't reuse
#else
    char data[1 << 16];
#endif
} store;

static long write_now(int fd, const void *data, unsigned int size)
{
	long r = write(fd, data, size);

#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_LAZY_STORE)
    if(r<0||(unsigned long)r!=size) {
#else
    if (r != (long)size) {
#endif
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
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_LAZY_STORE)
    if(!store.data&&!store.unusable)
        store.data=(char*)VirtualAlloc(0,store_capacity,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    // If no real owner, all writes go through direct actual fd.
#endif
}

bool port_store_end()
{
	port_store_flush();
	store.open = false;
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_LAZY_STORE)
    if(store.data&&!store.unusable){
        if(VirtualFree(store.data,0,MEM_RELEASE))store.data=0;
        else {store.unusable=true;fprintf(stderr,"store buffer release failed (%lu)\n",(unsigned long)GetLastError());}
    }
#endif
	return !store.failed;
}

long port_store_write(int fd, const void *data, unsigned int size)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_LAZY_STORE)
    if(store.fd!=fd||size>store_capacity-store.used)port_store_flush();
    if(size&&!data){port_store_flush();return write_now(fd,data,size);}
    if(!store.open||!store.data||store.unusable||size>store_capacity)return write_now(fd,data,size);
    if(size)memcpy(store.data+store.used,data,size);
    store.fd=fd;store.used+=size;return size;
#else
	if (store.fd != fd || store.used + size > sizeof(store.data))
		port_store_flush();
	if (!store.open || size > sizeof(store.data))
		return write_now(fd, data, size);
	memcpy(store.data + store.used, data, size);
	store.fd = fd;
	store.used += size;
	return size;
#endif
}
