"""Numeric original component-owner/cleanup test; no decoder input or assets."""
import json, pathlib, subprocess, sys, tempfile
root=pathlib.Path(__file__).resolve().parents[3]
source=(root/'src/p3shared/jpeg.cpp').read_text()
overlay=json.loads((root/'port/xbox_jpeg_owner_measure_overlay.json').read_text())
for f,old,new in overlay['changes'][0]['edits']:
    assert f=='src/p3shared/jpeg.cpp' and source.count(old)==1
    source=source.replace(old,new)
types=source[source.index('struct jpeg_scan_t {'):source.index('struct jpeg_block_t {')]
cleanup=source[source.index('void free_components() {'):source.index('void jpeg_free() {')]
inc=(root/'port/include/xbox_jpeg_owner_measure.inc').read_text().replace('#include "xbox_memory.h"\n','')
pre=r'''#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
static unsigned checks,actual_allocs,actual_frees,available=1000;
static bool memory_ok=true;
static void ck(bool b){++checks;if(!b){fprintf(stderr,"HOLD %u\n",checks);abort();}}
size_t port_block_size(void*p){return malloc_usable_size(p);}
struct port_xbox_memory_t{uint32_t total_pages,available_pages,page_bytes;};
bool port_xbox_memory_info(port_xbox_memory_t*m){if(!memory_ok)return false;*m={16384,available,4096};return true;}
static void mem_sys_free(void*p){ck(p!=0);++actual_frees;free(p);}
'''
suf=r'''
static uint32_t req[4],use[4];
static void alloc(unsigned i,unsigned k,unsigned requested){
    void *p=malloc(requested);ck(p!=0);++actual_allocs;
    switch(k){case 0:comp[i].dc=(unsigned short*)p;break;case 1:comp[i].ac=(unsigned short*)p;break;
              case 2:comp[i].coef=(int*)p;break;default:comp[i].pixels=(int*)p;}
    req[k]+=requested;use[k]+=(uint32_t)malloc_usable_size(p);
    jpm_alloc(i,k,requested);
    volatile auto&r=duke_xbox_jpeg_owner_receipt;
    ck(!(r.sequence&1)&&r.status==1&&!r.reason&&r.phase==2&&r.requested[k]==req[k]&&r.usable[k]==use[k]);
}
static void sums(uint32_t want,uint32_t duplicate){
    volatile auto&r=duke_xbox_jpeg_owner_receipt;
    ck(r.current_requested==want&&req[0]+req[1]+req[2]+req[3]==want);
    ck(r.current_usable==use[0]+use[1]+use[2]+use[3]);
    ck(r.duplicate_peak_requested>=duplicate&&r.peak_requested>=want&&r.peak_usable>=r.current_usable);
}
static void shape(unsigned units,bool subsampled,bool first){
    memset(req,0,sizeof(req));memset(use,0,sizeof(use));
    scan.components=3;jpm_begin();
    for(unsigned i=0;i<3;++i){
        comp[i].h=comp[i].v=(subsampled&&!i)?2:1;
        alloc(i,0,131072);alloc(i,1,131072);alloc(i,2,jpm_plane(comp[i],(int)units));
    }
    const uint32_t planes=units*256u*(subsampled?6u:3u);
    sums(6u*131072u+planes,0);
    jpm_phase(1);
    for(unsigned i=0;i<3;++i)alloc(i,3,jpm_plane(comp[i],(int)units));
    sums(6u*131072u+2u*planes,planes);
    if(first){
        ck(planes==1572864u);
        ck(jpm.duplicate_peak_requested==planes&&jpm.peak_requested==3932160u);
        available=71;
    }
    jpm_phase(2);jpm_phase(3);free_components();jpm_finish(true);
    ck(jpm_empty()&&!jpm_active&&!jpm_pending&&jpm_cleaned);
    for(unsigned k=0;k<4;++k)ck(jpm.allocs[k]==jpm.frees[k]&&!jpm.live[k]&&!jpm.requested[k]&&!jpm.usable[k]);
}
int main(){
    volatile auto&r=duke_xbox_jpeg_owner_receipt;
    ck(r.size==208&&!r.sequence&&!r.status&&!r.calls&&!r.samples);
    shape(1024,true,true);
    ck(r.success==1&&r.calls==1&&r.scan_ok==1&&r.transform_ok==1&&r.convert_ok==1&&r.cleanups==1&&!r.failed);
    available=500;
    shape(64,false,false);
    ck(r.success==2&&r.calls==2&&r.scan_ok==2&&r.transform_ok==2&&r.convert_ok==2&&r.cleanups==2&&r.minimum_free==71);
    memset(req,0,sizeof(req));memset(use,0,sizeof(use));
    jpm_begin();comp[0].h=comp[0].v=1;
    alloc(0,0,131072);alloc(0,1,131072);alloc(0,2,jpm_plane(comp[0],4));
    memory_ok=false;free_components();jpm_finish(false);
    ck(jpm_empty()&&r.status==1&&r.calls==3&&r.success==2&&r.failed==1&&r.cleanups==3&&!r.memory_valid);
    memory_ok=true;available=600;free_components();
    ck(r.empty_cleanups==1&&r.cleanups==4&&r.minimum_free==71&&r.memory_valid==1&&r.available_pages==600);
    ck(actual_allocs==actual_frees&&actual_allocs==27&&!r.reason&&r.duplicate_peak_requested==1572864u&&r.peak_requested==3932160u);
    ck(r.allocs[0]==7&&r.allocs[1]==7&&r.allocs[2]==7&&r.allocs[3]==6);
    ck(r.frees[0]==7&&r.frees[1]==7&&r.frees[2]==7&&r.frees[3]==6);
    printf("PASS JPEG owned metadata %u checks, real host alloc/free %u/%u, peak requested %u, duplicate requested %u, cleanup %u\n",checks,actual_allocs,actual_frees,r.peak_requested,r.duplicate_peak_requested,r.cleanups);
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d); src=d/'jpeg.cpp';src.write_text(pre+types+'\nstatic jpeg_scan_t scan;\nstatic jpeg_comp_t comp[4];\n'+inc+cleanup+suf)
    for opt in ('-O0','-O2'):
        exe=d/'sample'
        subprocess.run([sys.argv[1] if len(sys.argv)>1 else 'clang++',opt,'-std=c++17','-DDUKEMP_XBOX_JPEG_OWNER_MEASURE=1','-fsanitize=address,undefined','-fsanitize-trap=undefined',str(src),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
