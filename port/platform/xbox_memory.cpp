// Real NXDK ordinary physical-memory capacity and malloc block-size seams.
// Do not substitute upstream SDL unknown-capacity fallback (1024 MB).
#include <xboxkrnl/xboxkrnl.h>
#include <stddef.h>
#include <string.h>
#include "port.h"
#include "xbox_memory.h"

// Export in the pinned NXDK pdclib allocator; takes a live malloc allocation.
extern "C" size_t dlmalloc_usable_size(void *p);

bool port_xbox_memory_info(port_xbox_memory_t *out)
{
    if (!out) return false;
    MM_STATISTICS stats;
    memset(&stats, 0, sizeof(stats));
    stats.Length = sizeof(stats);
    if (!NT_SUCCESS(MmQueryStatistics(&stats)) || !stats.TotalPhysicalPages ||
        stats.AvailablePages > stats.TotalPhysicalPages) return false;
    out->total_pages = stats.TotalPhysicalPages;
    out->available_pages = stats.AvailablePages;
    out->page_bytes = PAGE_SIZE;
    return true;
}

int port_ram_mb()
{
    port_xbox_memory_t info;
    if (!port_xbox_memory_info(&info)) return 0;
    return (int)(((unsigned long long)info.total_pages * info.page_bytes) >> 20);
}

size_t port_block_size(void *p)
{
    return p ? dlmalloc_usable_size(p) : 0;
}
