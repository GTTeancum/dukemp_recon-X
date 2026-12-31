// Detached native numeric thumbnail parity, no game files or screenshot output.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#define GL_GLEXT_PROTOTYPES
#include <pbgl.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
#include "xbox_pbgl_compat.h"
#include "xbox_thumbnail_rgb.h"
extern "C" void duke_thumbnail_reference(void*,void*);
extern "C" void duke_thumbnail_second_flip(void*);
extern "C" size_t dlmalloc_footprint(void);
extern "C" size_t dlmalloc_usable_size(void*);
extern "C" int dlmalloc_trim(size_t);
extern "C" unsigned port_xbox_gl1_thumbnail_fenced(const port_xbox_gl1_buffer_t *,unsigned char *,size_t,unsigned char *,size_t);
extern "C" void duke_thumbnail_fenced_fixture_counts(uint32_t[3]);

enum{W=640,H=480,TW=128,TH=64,FULL=W*H*3,THUMB=TW*TH*3};
struct Cycle {
    uint32_t before_full,full_live,full_foot_before,full_foot_live,full_usable;
    uint32_t after_full,before_row,row_live,row_foot_before,row_foot_live,row_usable;
    uint32_t rows,compared,bmp_bytes,colors,orientation,draws,closed,presented;
    uint32_t old_runs,new_runs,old_fences,new_fences,old_rows,new_rows,old_lo,old_hi,new_lo,new_hi,extra_compared,source_snapshots;
};
struct Receipt {
    uint32_t magic[4],version,size,seq,status,checks,hold,error,cycles;
    uint32_t frequency_lo,frequency_hi;
    Cycle cycle[2];
};
static_assert(sizeof(Receipt)==304,"thumbnail fixture ABI");
extern "C" {alignas(16) volatile Receipt duke_thumbnail_fenced_native={{0x454b5544,0x434e4654,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_thumbnail_fenced_native;
static bool ck(bool yes){
    ++r.checks;GLenum e=glGetError();
    if(e!=GL_NO_ERROR)r.error=e;
    if(!yes||e!=GL_NO_ERROR){if(!r.hold)r.hold=r.checks;return false;}
    return true;
}
static uint32_t pages(){
    MM_STATISTICS m={};m.Length=sizeof(m);
    return NT_SUCCESS(MmQueryStatistics(&m))&&m.TotalPhysicalPages&&m.AvailablePages<=m.TotalPhysicalPages?m.AvailablePages:UINT32_MAX;
}
struct Vertex {float xyz[3];unsigned char rgba[4];};
static_assert(sizeof(Vertex)==16,"synthetic vertex ABI");
static void color(unsigned col,unsigned row,unsigned phase,unsigned char*out){
    out[0]=(unsigned char)(24+col*48);
    out[1]=(unsigned char)(32+row*49);
    out[2]=(unsigned char)(40+phase*64+col*8+row*4);
}
static bool scene(Vertex*v,unsigned phase,volatile Cycle&c){
    glViewport(0,0,W,H);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,0,H,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
    glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3,GL_FLOAT,sizeof(Vertex),v[0].xyz);
    glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(Vertex),v[0].rgba);
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if(!ck(true))return false;
    for(unsigned y=0;y<4;++y)for(unsigned x=0;x<4;++x){
        const float l=(float)(x*160),b=(float)(y*120),rr=l+160,t=b+120;
        const float p[6][2]={{l,b},{rr,b},{rr,t},{l,b},{rr,t},{l,t}};
        unsigned char rgb[3];color(x,y,phase,rgb);
        glFinish();
        for(unsigned k=0;k<6;++k){
            v[k].xyz[0]=p[k][0];v[k].xyz[1]=p[k][1];v[k].xyz[2]=0;
            memcpy(v[k].rgba,rgb,3);v[k].rgba[3]=255;
        }
        __asm__ volatile("sfence" ::: "memory");
        glDrawArrays(GL_TRIANGLES,0,6);++c.draws;
        if(!ck(true))return false;
    }
    glFinish();return ck(true);
}
static bool read_row(void*state,unsigned y,unsigned char*out,size_t bytes){
    volatile Cycle&c=*(volatile Cycle*)state;
    if(y>=H||bytes!=W*3u||y!=(c.rows*15u)/2u)return false;
    glFinish();glReadPixels(0,(GLint)y,W,1,GL_RGB,GL_UNSIGNED_BYTE,out);
    if(!ck(true))return false;
    duke_thumbnail_second_flip(out);
    ++c.rows;return true;
}
static bool compare(const unsigned char*a,const unsigned char*b,unsigned phase,volatile Cycle&c){
    for(unsigned i=0;i<THUMB;++i){if(a[i]!=b[i])return ck(false);++c.compared;}
    if(!ck(c.compared==THUMB))return false;
    // Verify genuinely different rendered tiles, independent of the row algorithm.
    unsigned char xyz[3];
    color(0,0,phase,xyz);const bool direct=!memcmp(a+(8*TW+16)*3,xyz,3);
    color(0,3,phase,xyz);const bool reverse=!memcmp(a+(8*TW+16)*3,xyz,3);
    if(!ck(direct!=reverse))return false;c.orientation=direct?1:2;
    for(unsigned y=0;y<4;++y)for(unsigned x=0;x<4;++x){
        color(x,direct?y:3-y,phase,xyz);
        if(!ck(!memcmp(a+((8+y*16)*TW+16+x*32)*3,xyz,3)))return false;
        ++c.colors;
    }
    // Original BMP payload's row inversion and RGB->BGR order; no actual files.
    for(unsigned y=0;y<TH;++y)for(unsigned x=0;x<TW;++x)for(unsigned z=0;z<3;++z){
        const unsigned src=((TH-1-y)*TW+x)*3+(2-z);
        if(a[src]!=b[src])return ck(false);++c.bmp_bytes;
    }
    return ck(c.bmp_bytes==THUMB);
}
struct bench_context {uint32_t rows,fences;};
static bool bench_row(void *state,unsigned y,unsigned char *dst,size_t n) {
    auto&c=*(bench_context*)state;
    if(!dst||n!=W*3u||y>=H||y!=c.rows*15u/2u)return false;
    port_xbox_gl1_read(0,(GLint)y,W,1,GL_RGB,GL_UNSIGNED_BYTE,dst);
    duke_thumbnail_second_flip(dst);++c.rows;++c.fences;return true;
}
static bool benchmark(const unsigned char *reference,unsigned char *work,unsigned char *row,volatile Cycle&c) {
    uint64_t ticks[2]={};unsigned total=0;
    for(unsigned i=0;i<16;++i)for(unsigned arm=0;arm<2;++arm){
        const bool candidate=((i+arm)&1)!=0;
        port_xbox_gl1_buffer_t before={},after={};
        if(!ck(port_xbox_gl1_backbuffer(&before)&&before.address&&before.width==W&&before.height==H&&before.pitch==W*4u))return false;
        uint32_t a[3]={},b[3]={};
        duke_thumbnail_fenced_fixture_counts(a);
        bench_context old={};
        const uint64_t start=KeQueryPerformanceCounter();
        bool ok=candidate?port_xbox_gl1_thumbnail_fenced(&before,row,W*3u,work,THUMB)==1:
          port_xbox_thumbnail_rgb(W,H,TW,TH,row,W*3u,work,THUMB,bench_row,&old);
        const uint64_t stop=KeQueryPerformanceCounter();
        duke_thumbnail_fenced_fixture_counts(b);
        if(!ck(ok&&stop>=start&&port_xbox_gl1_backbuffer(&after)&&before.address==after.address&&
               before.width==after.width&&before.height==after.height&&before.pitch==after.pitch))return false;
        const unsigned k=candidate?1:0;
        if(!ck(stop-start<=UINT64_MAX-ticks[k]))return false;ticks[k]+=stop-start;
        if(candidate){
            if(!ck(b[0]-a[0]==3&&b[1]-a[1]==1&&b[2]-a[2]==64&&old.rows==0&&old.fences==0))return false;
            ++c.new_runs;c.new_fences+=b[1]-a[1];c.new_rows+=b[2]-a[2];c.source_snapshots+=b[0]-a[0];
        }else{
            if(!ck(!memcmp(a,b,sizeof(a))&&old.rows==64&&old.fences==64))return false;
            ++c.old_runs;c.old_rows+=old.rows;c.old_fences+=old.fences;
        }
        if(!ck(!memcmp(reference,work,THUMB)))return false;
        c.extra_compared+=THUMB;++total;
        c.old_lo=(uint32_t)ticks[0];c.old_hi=(uint32_t)(ticks[0]>>32);
        c.new_lo=(uint32_t)ticks[1];c.new_hi=(uint32_t)(ticks[1]>>32);
    }
    return ck(total==32&&c.old_runs==16&&c.new_runs==16&&c.old_fences==1024&&
              c.new_fences==16&&c.old_rows==1024&&c.new_rows==1024&&
              c.source_snapshots==48&&c.extra_compared==32*THUMB&&ticks[0]&&ticks[1]);
}
static bool cycle(unsigned index){
    volatile Cycle&c=r.cycle[index];
    if(!ck(port_xbox_gl1_open(W,H)))return false;
    Vertex*v=(Vertex*)pbgl_alloc(6*sizeof(Vertex));
    if(!ck(v!=nullptr)||!scene(v,index,c))return false;
    auto*a=(unsigned char*)malloc(THUMB);
    if(!ck(a!=nullptr))return false;
    (void)dlmalloc_trim(0);
    c.before_full=pages();c.full_foot_before=(uint32_t)dlmalloc_footprint();
    auto*f=(unsigned char*)malloc(FULL);
    if(!ck(f!=nullptr))return false;
    c.full_usable=(uint32_t)dlmalloc_usable_size(f);
    glFinish();glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,f);
    if(!ck(true))return false;
    duke_thumbnail_reference(a,f);
    c.full_live=pages();c.full_foot_live=(uint32_t)dlmalloc_footprint();
    if(!ck(c.before_full!=UINT32_MAX&&c.full_live!=UINT32_MAX&&c.full_usable>=FULL))return false;
    free(f);(void)dlmalloc_trim(0);c.after_full=pages();
    c.before_row=pages();c.row_foot_before=(uint32_t)dlmalloc_footprint();
    if(!ck(c.after_full!=UINT32_MAX&&c.before_row!=UINT32_MAX))return false;
    auto*b=(unsigned char*)malloc(THUMB);
    if(!ck(b!=nullptr))return false;
    c.row_usable=(uint32_t)dlmalloc_usable_size(b);
    unsigned char row[W*3];
    if(!ck(port_xbox_thumbnail_rgb(W,H,TW,TH,row,sizeof(row),b,THUMB,read_row,(void*)&c)&&c.rows==TH))return false;
    c.row_live=pages();c.row_foot_live=(uint32_t)dlmalloc_footprint();
    if(!ck(c.before_row!=UINT32_MAX&&c.row_live!=UINT32_MAX&&c.row_usable>=THUMB))return false;
    if(!compare(a,b,index,c)||!benchmark(a,b,row,c))return false;
    free(a);free(b);(void)dlmalloc_trim(0);
    glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);
    glFinish();pbgl_free(v);
    if(!ck(port_xbox_gl1_present(true)))return false;c.presented=1;
    port_xbox_gl1_close();
    if(!ck(!port_xbox_gl1_live()))return false;c.closed=1;++r.cycles;
    return true;
}
int main(){
    r.status=3;__atomic_store_n(&r.seq,1,__ATOMIC_RELEASE);
    const uint64_t frequency=KeQueryPerformanceFrequency();r.frequency_lo=(uint32_t)frequency;r.frequency_hi=(uint32_t)(frequency>>32);
    const bool started=port_xbox_system_start()&&frequency;if(!started)r.hold=UINT32_MAX;
    const bool ok=started&&cycle(0)&&cycle(1);
    r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
