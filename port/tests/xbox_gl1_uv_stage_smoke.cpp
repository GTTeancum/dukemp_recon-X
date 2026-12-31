// Synthetic pure layout/copy oracle: no GL, NXDK or game input.
#include "../platform/xbox_gl1_uv_stage.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

struct view { const unsigned char *p; unsigned stride,bytes; bool enabled; };
static unsigned checks,cases,compared,negative;
static bool ck(bool ok) { ++checks;return ok; }
static unsigned char data[8192];
static unsigned char packed[4096];
static bool one(unsigned code,unsigned first,unsigned count) {
    view a[7]={{data,12,12,true},{data,12,12,true},{data+1024,4,4,true},{},{},{},{}};
    unsigned kind[7]={0,0,0,0,0,0,0};
    // Different classes intentionally use the same pointer at differing
    // stride or byte extent, or overlapping shifted pointers.
    for(unsigned i=3;i<7;++i) {
        kind[i]=code%6u;code/=6u;
        switch(kind[i]) {
        case 0:a[i]={nullptr,0,0,false};break;
        case 1:a[i]={data+1024,8,8,true};break;
        case 2:a[i]={data+1028,8,8,true};break;
        case 3:a[i]={data+1024,12,8,true};break;
        case 4:a[i]={data+4096,8,8,true};break;
        case 5:a[i]={data+1024,12,12,true};break;
        }
    }
    duke_gl1_uv_plan_t p={};
    if(!ck(duke_gl1_uv_stage_plan(a,first,count,p)))return false;
    size_t expected[7]={},end=0;
    unsigned owners[7]={};
    // Independent class-based oracle; only classes 1..4 group. Classes
    // 0/5 or any non-UV attribute keep unique ownership.
    for(unsigned i=0;i<7;++i) {
        expected[i]=end;owners[i]=i;
        if(a[i].enabled) {
            if(i>=3&&kind[i]>=1&&kind[i]<=4)
                for(unsigned j=3;j<i;++j)if(kind[j]==kind[i]){
                    owners[i]=j;expected[i]=expected[j];break;
                }
            if(owners[i]==i)end+=((count*a[i].bytes+15u)/16u)*16u;
        }
        if(!ck(p.owner[i]==owners[i]&&p.offsets[i]==expected[i]&&!(p.offsets[i]%16u)))return false;
    }
    if(!ck(p.bytes==end&&p.bytes<=sizeof(packed)))return false;
    memset(packed,0xa5,sizeof(packed));
    // Emulate only the exact packed copy loop and check every logical
    // output, including all aliased bindings, against independent source.
    for(unsigned i=0;i<7;++i)if(a[i].enabled&&p.owner[i]==i)
        for(unsigned j=0;j<count;++j)
            memcpy(packed+p.offsets[i]+j*a[i].bytes,a[i].p+(first+j)*a[i].stride,a[i].bytes);
    for(unsigned i=0;i<7;++i)if(a[i].enabled) {
        for(unsigned j=0;j<count;++j) {
            if(!ck(!memcmp(packed+p.offsets[i]+j*a[i].bytes,a[i].p+(first+j)*a[i].stride,a[i].bytes)))return false;
            compared+=a[i].bytes;
        }
        if(p.owner[i]==i) {
            const size_t used=count*a[i].bytes;
            const size_t span=((used+15u)/16u)*16u;
            for(size_t j=used;j<span;++j)if(!ck(packed[p.offsets[i]+j]==0xa5))return false;
        }
    }
    if(!ck(p.bytes<sizeof(packed)&&packed[p.bytes]==0xa5&&packed[sizeof(packed)-1]==0xa5))return false;
    ++cases;return true;
}
static bool reject(view (&a)[7],unsigned first,unsigned count) {
    duke_gl1_uv_plan_t p,keep;
    memset(&p,0xa5,sizeof(p));memcpy(&keep,&p,sizeof(p));
    if(!ck(!duke_gl1_uv_stage_plan(a,first,count,p)&&!memcmp(&p,&keep,sizeof(p))))return false;
    ++negative;return true;
}
static bool controls() {
    view a[7]={{data,12,12,true},{},{},{data+1024,8,8,true},{data+1024,8,8,true},{},{}};
    if(!reject(a,0,0)||!reject(a,0,65537u)||!reject(a,65536u,1u)||!reject(a,65535u,2u))return false;
    a[0].enabled=false;if(!reject(a,0,1))return false;a[0].enabled=true;
    a[4].p=nullptr;if(!reject(a,0,1))return false;a[4].p=data+1024;
    a[4].stride=0;if(!reject(a,0,1))return false;a[4].stride=8;
    a[4].bytes=0;if(!reject(a,0,1))return false;a[4].bytes=8;
    a[4].p=(const unsigned char*)(UINTPTR_MAX-4u);if(!reject(a,0,1))return false;
    // Disabled invalid view must stay ignored.
    a[4].enabled=false;duke_gl1_uv_plan_t p={};
    if(!ck(duke_gl1_uv_stage_plan(a,0,1,p)&&p.bytes==32&&p.owner[4]==4))return false;
    return true;
}
int main() {
    for(unsigned i=0;i<sizeof(data);++i)data[i]=(unsigned char)(i*37u+i/13u);
    for(unsigned code=0;code<1296u;++code)
        if(!one(code,0,1)||!one(code,1,3)||!one(code,5,17))return 1;
    if(!controls())return 1;
    printf("PASS %u checks, %u layouts, %u compared bytes, %u rejected extents\n",checks,cases,compared,negative);
    return 0;
}
