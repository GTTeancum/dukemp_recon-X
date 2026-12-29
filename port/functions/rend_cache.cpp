// unit: src/prism3d/rend_cache.cpp
// replaces: void rend_cache_init()
// Port: what a flush has drawn may still be read by another thread (platform/render_batch.h), so the next one goes on behind it, in a buffer of twice the size. Each
// flush has as much room as in the original.
static char *cache_from;  // where this one began
static void cache_open()
{
	cache_buffer = (char *)mem_sys_realloc(cache_buffer, cache_size * 2);
	cache_next = cache_from = cache_buffer;
}
void rend_cache_init()
{
	cvar_register_variable(&r_cache_stats, false);
	cache_buffer = (char *)mem_sys_alloc(cache_size * 2);
	cache_next = cache_from = cache_buffer;
	cache_exceeded = false;
}
// unit: src/prism3d/rend_cache.cpp
// replaces: void cache_reset()
// If the last one had not enough room, the buffer grows.
void cache_reset()
{
	if (cache_exceeded) {
		port_drawn();
		cache_exceeded = false;
		cache_size = cache_size * 3 / 2;
		cache_open();
		message("[r_cache] resizing immediate cache to %d bytes", cache_size);
	}
	if (cache_next > cache_buffer + cache_size) {
		port_drawn();
		cache_next = cache_buffer;
	}
	cache_from = cache_next;
}
// unit: src/prism3d/rend_cache.cpp
// replaces: P3_EXPORT void *rend_cache_alloc(int size)
P3_EXPORT void *rend_cache_alloc(int size)
{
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
}
