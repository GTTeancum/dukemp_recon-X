#include <stdint.h>
#include <string.h>
namespace {
uint16_t source_index[4096];
uint32_t marked[128];
const void *manager;
uint32_t calls,unique_count;
bool invalid;
}
extern "C" void duke_xbox_draw_mark(uint32_t id,uint32_t index,const void *owner) {
    ++calls;
    if(!id||id>=4096u||index>65535u||!owner||(manager&&manager!=owner)){invalid=true;return;}
    if(invalid)return;
    manager=owner;
    uint32_t &word=marked[id>>5],bit=1u<<(id&31);
    if(!(word&bit)){word|=bit;++unique_count;}
    source_index[id]=(uint16_t)index;
}
extern "C" int duke_xbox_draw_marked(uint32_t id,uint32_t index,const void *owner) {
    if(invalid||!id||id>=4096u||index>65535u||!owner||(manager&&manager!=owner))return -1;
    return (marked[id>>5]&(1u<<(id&31)))&&source_index[id]==index?1:0;
}
extern "C" int duke_xbox_draw_counts(const void *owner,uint32_t *out_calls,uint32_t *out_unique) {
    if(!out_calls||!out_unique||!owner||invalid||(manager&&manager!=owner))return 0;
    *out_calls=calls;*out_unique=unique_count;return 1;
}
extern "C" void duke_xbox_draw_next() {memset(marked,0,sizeof(marked));manager=0;calls=0;unique_count=0;invalid=false;}
