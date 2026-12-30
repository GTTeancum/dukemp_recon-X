#ifndef DUKEMP_XBOX_MEMORY_H
#define DUKEMP_XBOX_MEMORY_H
struct port_xbox_memory_t {
    unsigned int total_pages, available_pages;
    unsigned int page_bytes;
};
// Actual native memory manager receipt, false on failed/invalid query.
// Startup must check this and choose a pool budget from actual free pages.
bool port_xbox_memory_info(port_xbox_memory_t *out);
#endif
