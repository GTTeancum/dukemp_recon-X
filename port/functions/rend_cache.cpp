// unit: src/prism3d/rend_cache.cpp
// replaces: void rend_cache_init()
// Port: what a flush has drawn may still be read by another thread (platform/render_batch.h), so the next one goes on behind it, in a buffer of twice the size. Each
// flush has as much room as in the original.
static char *cache_from;  // where this one began
#if defined(DUKEMP_XBOX)
#include <limits.h>
#include <stdlib.h>
static void cache_sync_hold(const char *why) { message("[r_cache] Xbox synchronous cache hold: %s",why); abort(); }
static void cache_require_sync() {
 if (port_batches.own || port_batches.left || port_batches.scene || port_batches.flush) cache_sync_hold("unexpected asynchronous owner");
}
static unsigned int cache_backing_size() {
 cache_require_sync(); if(!cache_size || cache_size>(unsigned int)INT_MAX-7u)cache_sync_hold("invalid extent");
 return (cache_size+7u)&~7u;
}
#endif
static void cache_open()
{
#if defined(DUKEMP_XBOX)
 char *next=(char*)mem_sys_realloc(cache_buffer,cache_backing_size());
 if(!next)cache_sync_hold("actual grow failed");
 cache_buffer=next;
#else
	cache_buffer = (char *)mem_sys_realloc(cache_buffer, cache_size * 2);
#endif
	cache_next = cache_from = cache_buffer;
}
void rend_cache_init()
{
	cvar_register_variable(&r_cache_stats, false);
#if defined(DUKEMP_XBOX)
 cache_buffer=(char*)mem_sys_alloc(cache_backing_size());
 if(!cache_buffer)cache_sync_hold("actual allocation failed");
#else
	cache_buffer = (char *)mem_sys_alloc(cache_size * 2);
#endif
	cache_next = cache_from = cache_buffer;
	cache_exceeded = false;
}
// unit: src/prism3d/rend_cache.cpp
// replaces: void cache_reset()
// If the last one had not enough room, the buffer grows.
void cache_reset()
{
#if defined(DUKEMP_XBOX)
 cache_require_sync();
#endif
	if (cache_exceeded) {
#if defined(DUKEMP_XBOX)
 if(cache_size>UINT_MAX/3u)cache_sync_hold("resize overflow");
#endif
		port_drawn();
		cache_exceeded = false;
		cache_size = cache_size * 3 / 2;
		cache_open();
		message("[r_cache] resizing immediate cache to %d bytes", cache_size);
	}
#if defined(DUKEMP_XBOX)
 cache_next=cache_from=cache_buffer;
#else
	if (cache_next > cache_buffer + cache_size) {
		port_drawn();
		cache_next = cache_buffer;
	}
	cache_from = cache_next;
#endif
}
// unit: src/prism3d/rend_cache.cpp
// replaces: P3_EXPORT void *rend_cache_alloc(int size)
P3_EXPORT void *rend_cache_alloc(int size)
{
#if defined(DUKEMP_XBOX)
 cache_require_sync();
 if(!cache_buffer || cache_from!=cache_buffer || size<0)cache_sync_hold("invalid synchronous cache request");
 unsigned used=(unsigned)(cache_next-cache_buffer),raw=(unsigned)size;
 if(used>cache_size || raw>cache_size-used){cache_exceeded=true;return 0;}
 char *p=cache_next;cache_next=p+((raw+7u)&~7u);return p;
#else
	if (cache_next == cache_from && cache_from != cache_buffer && !(port_batches.left && port_batches.left()))
		cache_next = cache_from = cache_buffer;
	char *p = cache_next;

	if (p + size > cache_from + cache_size) {
		if (!cache_exceeded)
			cache_exceeded = true;
		return 0;
	}
	cache_next = p + ((size + 7) & ~7);
	return p;
#endif
}
