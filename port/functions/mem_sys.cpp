// unit: src/prism3d/mem_sys.cpp
// replaces: P3_EXPORT void mem_info(unsigned long *phys_total, unsigned long *virt_total, unsigned long *phys_used, unsigned long *page_used)
// Port: core.cpp only reads the first number, for the size of its pool (at most 100 MB); the system does not tell the others.
P3_EXPORT void mem_info(unsigned long *phys_total, unsigned long *virt_total, unsigned long *phys_used, unsigned long *page_used)
{
#if defined(DUKEMP_XBOX)
    // Actual source caller core_t names these four pointers physical total,
    // physical free, virtual total, virtual free, in that order. NXDK gives
    // physical pages; unknown virtual capacity is not represented as total.
    port_xbox_memory_t info;
    *phys_total = *virt_total = *phys_used = *page_used = 0;
    if (port_xbox_memory_info(&info)) {
        *phys_total = (unsigned long)info.total_pages * info.page_bytes;
        *virt_total = (unsigned long)info.available_pages * info.page_bytes;
    }
#else
	int mb = port_ram_mb();

	*phys_total = *virt_total = *phys_used = *page_used = (unsigned long)(mb < 1024 ? mb : 1024) << 20;
#endif
}
// unit: src/prism3d/mem_sys.cpp
// replaces: unsigned int mem_sys_size(void *p)
unsigned int mem_sys_size(void *p)
{
	if (!p)
		return 0;
	return port_block_size(p);
}
