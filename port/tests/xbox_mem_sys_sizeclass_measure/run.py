"""Positive exact original ordinary wrapper, real host heap, synthetic bytes only."""
import pathlib,json,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
edits=json.loads((r/'port/xbox_mem_sys_sizeclass_measure_overlay.json').read_text())['changes'][0]['edits']
assert len(edits)==4
funcs='\nvoid *mem_sys_alloc(unsigned int size)\n{\n'+edits[1][2]+'\n}\nvoid *mem_sys_realloc(void *p,unsigned int size)\n{\n'+edits[2][2]+'\n}\nvoid mem_sys_free(void *p)\n{\n'+edits[3][2]+'\n}\n'
block=(r/'port/include/xbox_mem_sys_sizeclass_measure.inc').read_text()
pre=r'''
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_MEM_SYS_SIZECLASS_MEASURE 1
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
static unsigned int mem_sys_allocated;
static unsigned int mem_sys_size(void*p){return p?(unsigned int)malloc_usable_size(p):0;}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
'''
suf=r'''
static uint64_t checks,verified;
static uint32_t events,allocs,reallocs,frees,live_blocks,live_bytes,peak_blocks,peak_bytes;
static uint32_t bins[13][6];
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD positive sizeclass %llu event%u\n",(unsigned long long)checks,events);abort();}}
static unsigned klass(uint32_t n){
 if(n<=32)return 0;if(n<=64)return 1;if(n<=128)return 2;if(n<=256)return 3;
 if(n<=512)return 4;if(n<=1024)return 5;if(n<=4096)return 6;if(n<=16384)return 7;
 if(n<=65536)return 8;if(n<=262144)return 9;if(n<=1048576)return 10;
 if(n<=4194304)return 11;return 12;
}
static void model_remove(unsigned n){
 unsigned *b=bins[klass(n)];ck(live_blocks&&live_bytes>=n&&b[0]&&b[1]>=n);
 --live_blocks;live_bytes-=n;--b[0];b[1]-=n;++b[5];
}
static void model_add(unsigned n){
 unsigned *b=bins[klass(n)];++live_blocks;live_bytes+=n;++b[0];b[1]+=n;++b[4];
 if(b[0]>b[2])b[2]=b[0];if(b[1]>b[3])b[3]=b[1];
}
static void inspect(){
 volatile mem_sys_sizeclass_receipt_t &r=duke_mem_sys_sizeclass_receipt;
 if(live_blocks>peak_blocks)peak_blocks=live_blocks;if(live_bytes>peak_bytes)peak_bytes=live_bytes;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x4c43534du&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==400&&r.sequence==2*events&&r.events==events&&!r.invalid);
 ck(r.status==(events?1u:0u)&&r.owner_thread==(events?28u:0u)&&!mem_sys_sizeclass_busy);
 ck(r.alloc_ok==allocs&&!r.alloc_fail&&r.realloc_ok==reallocs&&r.free_ok==frees);
 ck(r.live_blocks==live_blocks&&r.live_bytes==live_bytes&&r.source_bytes==mem_sys_allocated&&mem_sys_allocated==live_bytes);
 ck(r.peak_blocks==peak_blocks&&r.peak_bytes==peak_bytes&&r.classes==13&&r.unclassified==12);
 uint32_t nb=0,nu=0;
 for(unsigned j=0;j<13;++j){
  const volatile mem_sys_sizeclass_bin_t&b=r.bin[j];
  ck(b.blocks==bins[j][0]&&b.bytes==bins[j][1]&&b.peak_blocks==bins[j][2]&&b.peak_bytes==bins[j][3]);
  ck(b.in_events==bins[j][4]&&b.out_events==bins[j][5]&&b.in_events-b.out_events==b.blocks);
  nb+=b.blocks;nu+=b.bytes;
 }
 ck(nb==live_blocks&&nu==live_bytes);
}
struct slot {unsigned char*p;unsigned n,usable,tag;};
static unsigned char pattern(unsigned tag,unsigned i){return (unsigned char)(tag*23u+i*17u);}
static void fill(slot&s){for(unsigned i=0;i<s.n;++i)s.p[i]=pattern(s.tag,i);}
static void readback(const slot&s,unsigned n){
 for(unsigned i=0;i<n;++i){ck(s.p[i]==pattern(s.tag,i));++verified;}
}
static void create(slot &s,unsigned n,unsigned tag){
 ck(!s.p&&n>0);s.p=(unsigned char*)mem_sys_alloc(n);ck(s.p!=0);
 s.n=n;s.tag=tag;s.usable=(unsigned)malloc_usable_size(s.p);ck(s.usable>=n);
 ++events;++allocs;model_add(s.usable);fill(s);inspect();
}
static void resize(slot &s,unsigned n,unsigned tag){
 ck(n>0);
 const bool had=s.p!=0;const unsigned oldn=s.n,oldu=s.usable;
 if(had)readback(s,oldn);
 s.p=(unsigned char*)mem_sys_realloc(s.p,n);ck(s.p!=0);
 const unsigned oldtag=s.tag;s.usable=(unsigned)malloc_usable_size(s.p);ck(s.usable>=n);
 ++events;++reallocs;if(had)model_remove(oldu);model_add(s.usable);
 if(had){s.tag=oldtag;readback(s,oldn<n?oldn:n);}
 s.n=n;s.tag=tag;fill(s);inspect();
}
static void destroy(slot &s){
 ck(s.p!=0);readback(s,s.n);const unsigned u=s.usable;
 mem_sys_free(s.p);s.p=0;s.n=s.usable=0;
 ++events;++frees;model_remove(u);inspect();
}
int main(){
 inspect();slot keeper={},work={},pair[3]={};create(keeper,17,1);
 const unsigned sizes[]={1,33,65,129,257,513,1025,4097,16385,65537,262145,1048577,4194305};
 for(unsigned i=0;i<13;++i)resize(work,sizes[i],i+2);
 for(unsigned i=13;i>0;--i)resize(work,sizes[i-1],i+30);
 destroy(work);
 for(unsigned seed=0;seed<64;++seed){
  for(unsigned j=0;j<3;++j)create(pair[j],1+(seed*127+j*419)%8192u,seed*3+j);
  for(unsigned j=0;j<3;++j)resize(pair[j],1+(seed*79+j*131)%4096u,seed*7+j);
  for(unsigned j=3;j>0;--j)destroy(pair[j-1]);
  mem_sys_free(0);inspect();
 }
 destroy(keeper);ck(!live_blocks&&!live_bytes&&events==605&&allocs==193&&reallocs==218&&frees==194);
 for(unsigned j=0;j<13;++j)ck(bins[j][2]>0&&!bins[j][0]&&!bins[j][1]);
 printf("PASS %llu checks %llu exact bytes %u events\n",(unsigned long long)checks,(unsigned long long)verified,events);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
    d=pathlib.Path(t);f=d/'fixture.cpp';f.write_text(pre+block+funcs+suf)
    for opt in ('-O0','-O2','-Os'):
        out=d/'fixture'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++',opt,'-std=gnu++98','-Wall','-Wextra','-Werror','-Wno-missing-field-initializers',str(f),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
