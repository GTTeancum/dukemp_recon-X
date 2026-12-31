// Numeric ranges of the actual source-owned c_item slabs. No item dereference.
#ifndef DUKEMP_XBOX_SOURCE_SLAB_LOOKUP_H
#define DUKEMP_XBOX_SOURCE_SLAB_LOOKUP_H
#include <stdint.h>
namespace {
struct port_xbox_slab_span {
    uintptr_t first,end;
    uint32_t stride,slab;
};
struct port_xbox_slab_hit {
    uintptr_t first;
    uint32_t stride,slab,slot;
};
struct port_xbox_slab_lookup {
    enum { limit=64, slots=256 };
    port_xbox_slab_span spans[limit];
    unsigned count;
    void clear(){count=0;}
    bool add(uintptr_t first,uint32_t stride,uint32_t slab) {
        if(count>=limit||!first||(stride!=88u&&stride!=152u)||slab>=limit)return false;
        const uintptr_t bytes=(uintptr_t)stride*slots;
        if(first>((uintptr_t)-1)-bytes)return false;
        const uintptr_t end=first+bytes;
        unsigned pos=0;while(pos<count&&spans[pos].first<first)++pos;
        if((pos&&spans[pos-1].end>first)||(pos<count&&end>spans[pos].first))return false;
        for(unsigned k=count;k>pos;--k)spans[k]=spans[k-1];
        port_xbox_slab_span s={first,end,stride,slab};spans[pos]=s;++count;
        return true;
    }
    template<bool Count> bool find(uintptr_t address,port_xbox_slab_hit &out,uint32_t *probes) const {
        unsigned lo=0,hi=count;
        while(lo<hi) {
            unsigned mid=lo+(hi-lo)/2;
            if(Count)++*probes;
            const port_xbox_slab_span&s=spans[mid];
            if(address<s.first)hi=mid;
            else if(address>=s.end)lo=mid+1;
            else {
                const uintptr_t off=address-s.first;
                if(off%s.stride)return false;
                port_xbox_slab_hit h={s.first,s.stride,s.slab,(uint32_t)(off/s.stride)};
                out=h;return true;
            }
        }
        return false;
    }
};
} // namespace
#endif
