"""Original source mip-chain observer test with synthetic finite numeric pixels."""
import json,pathlib,subprocess,sys,tempfile
r=pathlib.Path(__file__).resolve().parents[3]
source=(r/'src/p3shared/r_device.cpp').read_text()
for f,old,new in json.loads((r/'port/xbox_mip_measure_overlay.json').read_text())['changes'][0]['edits']:
    assert f=='src/p3shared/r_device.cpp' and source.count(old)==1
    source=source.replace(old,new)
body=source[source.index('unsigned int r_device_t::mip_set_ptr('):source.index('// Returns a vertex buffer with room for the vertices;')]
# If the earlier guard is adjacent to method declaration it is not part
# of the method slice; the separate include is assembled below.
hbmp=(r/'src/p3shared/hbmp.cpp').read_text()
p1=hbmp[hbmp.index('unsigned int hbmp_pixel_size('):hbmp.index('unsigned int hbmp_mem_size(')]
p2=hbmp[hbmp.index('unsigned int hbmp_mip_count(unsigned int size)'):hbmp.index('// Sizes for a device')]
inc=(r/'port/include/xbox_mip_measure.inc').read_text().replace('#include "p3/if_tmr.h"\n','')
pre=r'''
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
static unsigned checks,allocs,frees;
static uint64_t fake_now_value,tick;
static void ck(bool b){++checks;if(!b){fprintf(stderr,"HOLD %u\n",checks);abort();}}
static uint64_t fake_now(){fake_now_value+=tick;return fake_now_value;}
static uint64_t (*tmr_read)()=fake_now;
static void *mm_alloc_mem(unsigned n){void*p=malloc(n);ck(p!=0);memset(p,0xa5,n);++allocs;return p;}
static void mm_free_mem(void*p){ck(p!=0);++frees;free(p);}
enum hbmp_type {PALLETIZED_RGBA,PALLETIZED_RGB,RGB,RGBA,BGR,BGRA,PACKED_5551,LUMINANCE,LUMINANCE_ALPHA,ALPHA,INTENSITY};
struct hbmp_t {unsigned x_size,y_size;hbmp_type type;};
static unsigned bit_size(unsigned n){unsigned k=0;while(n>1){n>>=1;++k;}return k;}
static unsigned v_max(unsigned a,unsigned b){return a>b?a:b;}
struct r_device_t {
 void *mip_surface,*mip_temp;
 unsigned mip_width,mip_height,mip_pitch,mip_pixel_size;
 unsigned mip_set_ptr(hbmp_t*,void*);
 void mip_gen_next();void mip_skip_next();void mip_destroy();
};
'''
suf=r'''
struct expectations {
 uint32_t calls[4],kinds[5],allocs,frees,peak;
 uint64_t logical_pixels,written_pixels,logical_bytes,written_bytes,skip_pixels,skip_bytes,scratch;
 uint64_t logical_kind[5],written_kind[5],us_kind[5],time[4],max[4];
};
static expectations e;
static void stamp(unsigned op,uint64_t t){
 tick=t;++e.calls[op];e.time[op]+=t;if(t>e.max[op])e.max[op]=t;
}
static uint32_t half(uint32_t n){return n>1?n>>1:1;}
static void check_totals(){
 volatile auto&r=duke_xbox_mip_measure_receipt;
 ck(r.status==1&&!r.reason&&!(r.sequence&1)&&r.phase==4&&!r.active&&!r.scratch_current);
 ck(r.sets==e.calls[0]&&r.skips==e.calls[1]&&r.gens==e.calls[2]&&r.destroys==e.calls[3]);
 ck(r.scratch_allocs==e.allocs&&r.scratch_frees==e.frees&&r.scratch_peak==e.peak);
 ck(mmip_value(mmip.gen_logical_pixels)==e.logical_pixels&&mmip_value(mmip.gen_written_pixels)==e.written_pixels);
 ck(mmip_value(mmip.gen_logical_bytes)==e.logical_bytes&&mmip_value(mmip.gen_written_bytes)==e.written_bytes);
 ck(mmip_value(mmip.skip_pixels)==e.skip_pixels&&mmip_value(mmip.skip_bytes)==e.skip_bytes&&mmip_value(mmip.scratch_total)==e.scratch);
 for(unsigned k=0;k<5;++k){
  ck(r.gen_kind[k]==e.kinds[k]&&mmip_value(mmip.logical_pixels_kind[k])==e.logical_kind[k]&&mmip_value(mmip.written_pixels_kind[k])==e.written_kind[k]);
  ck(mmip_value(mmip.gen_us_kind[k])==e.us_kind[k]);
 }
 for(unsigned k=0;k<4;++k)ck(mmip_value(mmip.elapsed_us[k])==e.time[k]&&mmip_value(mmip.max_us[k])==e.max[k]);
 ck(allocs==frees&&allocs==e.allocs);
}
static void generate(unsigned w,unsigned h,hbmp_type type,unsigned steps){
 const unsigned bpp=hbmp_pixel_size(type);std::vector<unsigned char> ref(w*h*bpp);
 for(unsigned i=0;i<ref.size();++i)ref[i]=(unsigned char)((i*37u+19u)^(i>>3));
 hbmp_t bitmap={w,h,type};r_device_t d={};stamp(0,5);ck(d.mip_set_ptr(&bitmap,ref.data())==hbmp_mip_count(w,h));
 ck(d.mip_surface==ref.data()&&!d.mip_temp);
 unsigned pitch=w*bpp,first=0;
 for(unsigned n=0;n<steps;++n){
  const unsigned nw=half(w),nh=half(h),pix=nw*nh,bytes=pix*bpp;const bool rect=w>1&&h>1;
  const unsigned k=bpp==3?(rect?0u:2u):bpp==4?(rect?1u:3u):4u, written=k==4?0u:(rect?pix:nw);
  std::vector<unsigned char> next(bytes,0xa5);
  if(k!=4){
   for(unsigned y=0;y<(rect?nh:1u);++y)for(unsigned x=0;x<nw;++x)for(unsigned c=0;c<bpp;++c){
    const unsigned at=rect?2*y*pitch+2*x*bpp+c:2*x*bpp+c;
    unsigned sum=ref[at]+ref[at+bpp];
    if(rect)sum+=ref[at+pitch]+ref[at+pitch+bpp];
    next[(y*nw+x)*bpp+c]=(unsigned char)(sum/(rect?4:2));
   }
  }
  ++e.kinds[k];e.logical_pixels+=pix;e.written_pixels+=written;e.logical_bytes+=bytes;e.written_bytes+=written*bpp;
  e.logical_kind[k]+=pix;e.written_kind[k]+=written;
  const uint64_t duration=17+n+k;e.us_kind[k]+=duration;stamp(2,duration);
  if(!n){first=bytes;++e.allocs;e.scratch+=bytes;if(bytes>e.peak)e.peak=bytes;}
  void *prior=d.mip_temp;d.mip_gen_next();
  ck(d.mip_width==nw&&d.mip_height==nh&&d.mip_pitch==(pitch>>1)&&d.mip_surface==d.mip_temp&&d.mip_temp);
  ck(!prior||prior==d.mip_temp);ck(mmip.scratch_current==first&&mmip.last_written==written);
  const unsigned char* actual=(const unsigned char*)d.mip_surface;
  for(unsigned i=0;i<written*bpp;++i)ck(actual[i]==next[i]);
  if(written<pix){ck(n==0&&steps==1);for(unsigned i=written*bpp;i<bytes;++i)ck(actual[i]==0xa5);}
  ref.swap(next);w=nw;h=nh;pitch>>=1;
 }
 stamp(3,7);d.mip_destroy();++e.frees;check_totals();
}
static void skip_chain(unsigned w,unsigned h,hbmp_type type){
 const unsigned bpp=hbmp_pixel_size(type),steps=hbmp_mip_count(w,h)-1;
 unsigned total=0,x=w,y=h;
 for(unsigned i=0;i<=steps;++i){total+=x*y*bpp;x=half(x);y=half(y);}
 std::vector<unsigned char> b(total,0x41);hbmp_t bitmap={w,h,type};r_device_t d={};
 stamp(0,6);ck(d.mip_set_ptr(&bitmap,b.data())==steps+1);
 unsigned offset=0,pitch=w*bpp;
 for(unsigned i=0;i<steps;++i){
  e.skip_pixels+=w*h;e.skip_bytes+=w*h*bpp;offset+=w*h*bpp;w=half(w);h=half(h);pitch>>=1;
  stamp(1,3+i);d.mip_skip_next();
  ck(d.mip_surface==b.data()+offset&&!d.mip_temp&&d.mip_width==w&&d.mip_height==h&&d.mip_pitch==pitch);
 }
 stamp(3,8);d.mip_destroy();check_totals();
}
int main(){
 ck(duke_xbox_mip_measure_receipt.size==368&&!duke_xbox_mip_measure_receipt.sequence);
 generate(32,32,RGB,5);generate(32,32,RGBA,5);
 generate(16,8,BGR,4);generate(16,8,BGRA,4);
 generate(8,1,RGB,3);generate(8,1,RGBA,3);
 generate(1,8,RGB,1);generate(1,8,RGBA,1);
 generate(4,4,PACKED_5551,1);
 skip_chain(16,8,RGB);skip_chain(32,32,RGBA);
 ck(e.calls[0]==11&&e.calls[3]==11&&e.calls[2]==27&&e.calls[1]==9&&e.allocs==9&&e.frees==9);
 ck(e.logical_pixels>e.written_pixels&&e.logical_bytes>e.written_bytes);
 printf("PASS source mip observer %u checks, chains %u, gen %u skip %u, generated logical/written pixels %llu/%llu bytes %llu/%llu, scratch alloc/free %u/%u peak %u, modeled gen us %llu\n",
 checks,e.calls[0],e.calls[2],e.calls[1],(unsigned long long)e.logical_pixels,(unsigned long long)e.written_pixels,
 (unsigned long long)e.logical_bytes,(unsigned long long)e.written_bytes,e.allocs,e.frees,e.peak,(unsigned long long)e.time[2]);
}
'''
with tempfile.TemporaryDirectory() as t:
    d=pathlib.Path(t);f=d/'mip.cpp';f.write_text(pre+p1+p2+inc+body+suf)
    for opt in ('-O0','-O2'):
        out=d/'fixture'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++','-std=c++17',opt,'-DDUKEMP_XBOX_MIP_MEASURE=1','-fsanitize=address,undefined','-fsanitize-trap=undefined',str(f),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
