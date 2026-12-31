// Detached fixture-only C++ allocation owner; no game allocator linkage.
#include <stddef.h>
#include <stdlib.h>
void *operator new(size_t n) {
    void *p=malloc(n?n:1);
    if(!p)abort();
    return p;
}
void operator delete(void *p) { free(p); }
