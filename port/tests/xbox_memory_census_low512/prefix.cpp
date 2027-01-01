
#include <stdint.h>
#include <stddef.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct MM_STATISTICS {
    uint32_t Length,TotalPhysicalPages,AvailablePages,VirtualMemoryBytesCommitted,VirtualMemoryBytesReserved,CachePagesCommitted,PoolPagesCommitted,StackPagesCommitted,ImagePagesCommitted;
};
#define NT_SUCCESS(v) ((v)>=0)
static unsigned first_available,last_available,queries,walks,foot_calls;
static bool first_ok,last_ok,consistent;
static int MmQueryStatistics(MM_STATISTICS*m){
    ++queries;
    if(queries>2 || m->Length!=sizeof(*m))std::abort();
    m->TotalPhysicalPages=16384;
    m->AvailablePages=queries==1?first_available:last_available;
    m->VirtualMemoryBytesCommitted=0x01234000;m->VirtualMemoryBytesReserved=0x02345000;
    m->CachePagesCommitted=16;m->PoolPagesCommitted=5;m->StackPagesCommitted=384;m->ImagePagesCommitted=1322;
    return (queries==1?first_ok:last_ok)?0:-1;
}
