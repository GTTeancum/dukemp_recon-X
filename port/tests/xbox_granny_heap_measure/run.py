"""Positive exact ordinary module allocation-accounting fixture using host malloc."""
import pathlib, subprocess, tempfile, sys
root=pathlib.Path(__file__).resolve().parents[3]
source=(root/'port/granny/win32.cpp').read_text()
guard='#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_GRANNY_HEAP_MEASURE) && DUKEMP_XBOX_GRANNY_HEAP_MEASURE\n'
assert source.count(guard)==2
a,b=source.split(guard)[1:]
block=a.split('#endif\n',1)[0]
ops=b.split('#else\n',1)[0]
# Replace the operators by ordinary fixture-call names; substance is exact.
ops=ops.replace('void *operator new(', 'static void *fixture_new(').replace('void operator delete(', 'static void fixture_delete(')
pre=r'''#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_HEAP_MEASURE 1
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
static size_t port_block_size(void *p){return p?malloc_usable_size(p):0;}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
'''
suf=r'''
static uint64_t checks,verified,events,allocs,frees,live,peak,allocated,freed,requests;
static uint32_t blocks,peakblocks,maxreq,maxusable;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD positive heap %llu\n",(unsigned long long)checks);abort();}}
static uint64_t join(uint32_t lo,uint32_t hi){return ((uint64_t)hi<<32)|lo;}
struct slot { unsigned char *p;size_t n,usable;unsigned tag; };
static unsigned char pattern(unsigned tag,size_t i){return (unsigned char)(tag*37u+(unsigned)i*17u);}
static void inspect(){
 volatile granny_heap_receipt_t &r=duke_granny_heap_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x4d414e47u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==112&&r.sequence==2*events&&r.events==events&&!r.invalid&&!r.alloc_fail);
 ck(r.status==(events?1u:0u)&&r.owner_thread==(events?28u:0u)&&!granny_heap_busy);
 ck(r.alloc_ok==allocs&&r.free_ok==frees&&r.live_blocks==blocks&&r.peak_blocks==peakblocks&&allocs-frees==blocks);
 ck(join(r.live_lo,r.live_hi)==live&&join(r.peak_lo,r.peak_hi)==peak);
 ck(join(r.allocated_lo,r.allocated_hi)==allocated&&join(r.freed_lo,r.freed_hi)==freed&&allocated-freed==live);
 ck(join(r.requested_lo,r.requested_hi)==requests&&r.max_requested==maxreq&&r.max_usable==maxusable);
}
static void create(slot &s,size_t n,unsigned tag){
 ck(!s.p);s.p=(unsigned char*)fixture_new(n);ck(s.p!=0);
 s.n=n?n:1;s.usable=malloc_usable_size(s.p);s.tag=tag;
 ck(s.usable>=s.n&&s.usable<=0xffffffffu);
 ++events;++allocs;++blocks;live+=s.usable;allocated+=s.usable;requests+=s.n;
 if(live>peak)peak=live;if(blocks>peakblocks)peakblocks=blocks;
 if(s.n>maxreq)maxreq=(uint32_t)s.n;if(s.usable>maxusable)maxusable=(uint32_t)s.usable;
 for(size_t i=0;i<s.n;++i)s.p[i]=pattern(tag,i);
 inspect();
}
static void destroy(slot &s){
 ck(s.p!=0&&malloc_usable_size(s.p)==s.usable);
 for(size_t i=0;i<s.n;++i){ck(s.p[i]==pattern(s.tag,i));++verified;}
 const size_t usable=s.usable;
 fixture_delete(s.p);s.p=0;
 ++events;++frees;--blocks;live-=usable;freed+=usable;
 inspect();
}
int main(){
 inspect();slot keeper[2]={},slots[17]={};
 create(keeper[0],11,1);create(keeper[1],4096,2);
 for(unsigned cycle=0;cycle<64;++cycle){
  for(unsigned j=0;j<17;++j)create(slots[j],(cycle*137u+j*419u)%8193u,cycle*17u+j+3u);
  for(unsigned j=0;j<17;j+=2)destroy(slots[j]);
  for(unsigned j=0;j<17;j+=2)create(slots[j],(cycle*509u+j*73u+17u)%4097u,cycle*23u+j+100u);
  for(unsigned j=17;j>0;--j)destroy(slots[j-1]);
  fixture_delete(0);inspect();
 }
 destroy(keeper[0]);destroy(keeper[1]);ck(!blocks&&!live&&allocs==frees&&allocs==1666&&events==3332);
 printf("PASS %llu checks %llu exact bytes %llu events\n",(unsigned long long)checks,(unsigned long long)verified,(unsigned long long)events);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d); src=d/'heap.cpp'; src.write_text(pre+block+ops+suf)
    for opt in ('-O0','-O2','-Os'):
        print(opt,flush=True)
        exe=d/'heap'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++','-std=gnu++98','-fms-extensions',opt,'-Wall','-Wextra','-Werror','-Wno-missing-field-initializers','-fsanitize=address,undefined',str(src),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
