"""Actual observer with ordinary synthetic allocations and exact usable accounting."""
import pathlib,json,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
edits=json.loads((r/'port/xbox_entity_factory_measure_overlay.json').read_text())['changes'][0]['edits']
a=edits[0][2];block=a[a.index('// Ordinary complete allocation owners'):a.rindex('#endif\n')]
pre='#include <stdint.h>\n#include <stddef.h>\n#include <stdlib.h>\n#include <stdio.h>\n#include <malloc.h>\n'
suf=r'''static uint32_t checks,events;
static entity_factory_cohort_t expected[2];
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD %u events%u\n",checks,events);abort();}}
static unsigned cls(size_t u){
 if(u<=32)return 0;if(u<=64)return 1;if(u<=128)return 2;if(u<=256)return 3;if(u<=512)return 4;if(u<=1024)return 5;
 if(u<=4096)return 6;if(u<=16384)return 7;if(u<=65536)return 8;if(u<=262144)return 9;if(u<=1048576)return 10;if(u<=4194304)return 11;return 12;
}
static void inspect(unsigned origin,unsigned kind){
 volatile entity_factory_receipt_t&r=duke_entity_factory_receipt;
 ck(r.magic[0]==0x454b5544u&&r.magic[1]==0x464e5445u&&r.magic[2]==0x314c4758u&&r.magic[3]==0x54504352u);
 ck(r.version==1&&r.size==756&&r.sequence==events*2&&r.events==events&&!r.invalid&&!entity_factory_busy);
 ck(r.status==(events?1u:0u)&&r.owner_thread==(events?28u:0u)&&r.kind==kind&&r.origin==origin);
 for(unsigned c=0;c<2;++c){
  const entity_factory_cohort_t&e=expected[c];const volatile entity_factory_cohort_t&a=r.cohort[c];
  ck(a.created==e.created&&a.retired==e.retired&&a.count==e.count&&a.bytes==e.bytes);
  ck(a.peak_count==e.peak_count&&a.peak_bytes==e.peak_bytes);
  ck(a.allocated_lo==e.allocated_lo&&a.allocated_hi==e.allocated_hi&&a.freed_lo==e.freed_lo&&a.freed_hi==e.freed_hi);
  uint32_t count=0,bytes=0,created=0,retired=0;
  for(unsigned j=0;j<13;++j){
   const entity_factory_bin_t&x=e.bin[j];const volatile entity_factory_bin_t&y=a.bin[j];
   ck(x.count==y.count&&x.bytes==y.bytes&&x.peak_count==y.peak_count&&x.peak_bytes==y.peak_bytes&&x.created==y.created&&x.retired==y.retired);
   count+=y.count;bytes+=y.bytes;created+=y.created;retired+=y.retired;
  }
  ck(count==a.count&&bytes==a.bytes&&created==a.created&&retired==a.retired&&a.created-a.retired==a.count);
 }
}
static void note(unsigned c,bool add,size_t n){
 entity_factory_cohort_t &e=expected[c];entity_factory_bin_t&b=e.bin[cls(n)];
 ck(n>0&&n<=0xffffffffu);
 uint32_t v=(uint32_t)n;
 if(add){
  ++e.created;++e.count;e.bytes+=v;++b.created;++b.count;b.bytes+=v;
  e.allocated_lo+=v;
  if(e.count>e.peak_count)e.peak_count=e.count;if(e.bytes>e.peak_bytes)e.peak_bytes=e.bytes;
  if(b.count>b.peak_count)b.peak_count=b.count;if(b.bytes>b.peak_bytes)b.peak_bytes=b.bytes;
 }else{
  ck(e.count&&b.count&&e.bytes>=v&&b.bytes>=v);
  ++e.retired;--e.count;e.bytes-=v;++b.retired;--b.count;b.bytes-=v;e.freed_lo+=v;
 }
 duke_entity_factory_note(c,add?1u:0u,n,28);++events;inspect(c,add?1u:2u);
}
int main(){
 inspect(0,0);
 const unsigned size[]={256,436,512,1024,2140,4096,7488,9552,16644,25232,65536,174692};
 for(unsigned c=0;c<32;++c){
  void *p[24];unsigned owner[24];
  for(unsigned j=0;j<24;++j){
   owner[j]=(j+c)%2;const unsigned n=size[(j+5*c)%12];
   p[j]=malloc(n);ck(p[j]!=0);note(owner[j],true,malloc_usable_size(p[j]));
  }
  for(unsigned k=0;k<24;++k){unsigned j=(k*5+c)%24;size_t n=malloc_usable_size(p[j]);free(p[j]);note(owner[j],false,n);}
  ck(!expected[0].count&&!expected[0].bytes&&!expected[1].count&&!expected[1].bytes);
 }
 ck(expected[0].created==384&&expected[1].created==384&&events==1536);
 printf("PASS %u checks %u events %u/%u owner pairs\n",checks,events,expected[0].created,expected[1].created);
}
'''
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)/'fixture.cpp';p.write_text(pre+block+suf)
    for opt in ('0','2','s'):
        out=pathlib.Path(d)/('fixture-'+opt)
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++','-std=c++11','-O'+opt,str(p),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
