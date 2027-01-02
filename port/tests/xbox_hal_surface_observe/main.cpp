// Detached numeric HAL allocation observation. No game data, no owner edits.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <hal/video.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#include <GL/gl.h>
#include <stdint.h>
#include <string.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"

extern "C" uint32_t duke_pbkit_color_count(void),duke_pbkit_color_allocation_bytes(void),duke_pbkit_depth_allocation_bytes(void),duke_pbkit_dual_state(unsigned);
extern "C" bool port_xbox_gl1_dual_can_close(void);
extern "C" int duke_pbgl_context_retained(void);

struct Cycle {
    uint32_t width,height,surface_bytes,color_bytes,depth_bytes,hal_bytes;
    uint32_t open_before,open_after,close_after,retired_samples,distinct_fronts;
    uint32_t vblank_delta,words_written,words_checked,mismatches,hal_scanout_samples;
    uint32_t exact_readbacks,draws,presented,close_vbl,close_dma,retained_hal_bytes;
    uint32_t center_rgb,corner_rgb,read_error;
};
struct Receipt {uint32_t magic[4],version,size,sequence,status,checks,hold,cycles;Cycle row[4];};
static_assert(sizeof(Receipt)==444,"HAL surface observation ABI");
extern "C" {alignas(16) volatile Receipt duke_hal_surface_observe={{0x454b5544,0x464c4148,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt &r=duke_hal_surface_observe;
static bool ck(bool yes){++r.checks;if(!yes){if(!r.hold)r.hold=r.checks;return false;}return true;}
static bool outside(uint32_t a,uint32_t b,uint32_t n){return a<b||a-b>=n;}
static uint32_t phys(uintptr_t a){return (uint32_t)a&0x03ffffffu;}
static uint32_t pattern(unsigned i,unsigned cycle){return (i*0x9e3779b9u)^(0x5a65c3f7u+cycle*0x1020304u);}
static bool sample_front(uint32_t hbase,uint32_t n,uint32_t cbase,volatile Cycle &c,uint32_t submitted){
    const uint32_t front=duke_pbkit_dual_state(4);
    ++c.retired_samples;if(!outside(front,hbase,n))++c.hal_scanout_samples;
    if(front==cbase)c.distinct_fronts|=1;else if(front==cbase+n)c.distinct_fronts|=2;
    return ck(outside(front,hbase,n)&&front==submitted&&(front==cbase||front==cbase+n)&&duke_pbkit_dual_state(0)==0&&duke_pbkit_dual_state(1)==duke_pbkit_dual_state(3));
}
struct Vertex {float x,y,z;unsigned char color[4];};
static uint32_t color_at(unsigned x,unsigned y,volatile Cycle&c){
    unsigned char p[4]={};glReadPixels((GLint)x,(GLint)y,1,1,GL_RGB,GL_UNSIGNED_BYTE,p);
    GLenum err=glGetError();if(err!=GL_NO_ERROR)c.read_error=err;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);
}
static bool cycle(unsigned index,unsigned w,unsigned h){
    volatile Cycle&c=r.row[index];c.width=w;c.height=h;c.surface_bytes=w*h*4u;
    c.open_before=port_xbox_gl1_free_pages();
    if(!ck(!port_xbox_gl1_live()&&!duke_pbgl_context_retained())||!ck(port_xbox_gl1_open(w,h)))return false;
    c.open_after=port_xbox_gl1_free_pages();
    VIDEO_MODE m=XVideoGetMode();auto*hal=(volatile uint32_t*)XVideoGetFB();
    if(!ck(hal!=nullptr))return false;
    c.hal_bytes=(uint32_t)MmQueryAllocationSize((void*)(uintptr_t)hal);c.color_bytes=duke_pbkit_color_allocation_bytes();c.depth_bytes=duke_pbkit_depth_allocation_bytes();
    const unsigned n=w*h*4u;const uint32_t hbase=phys((uintptr_t)hal);
    if(!ck(m.width==(int)w&&m.height==(int)h&&m.bpp==32&&m.refresh==60&&hal&&!(hbase&4095)&&hbase<=0x04000000u-n&&c.hal_bytes==n&&c.color_bytes==2*n&&duke_pbkit_color_count()==2))return false;
    port_xbox_gl1_buffer_t back={};if(!ck(port_xbox_gl1_backbuffer(&back)&&back.width==w&&back.height==h&&back.pitch==w*4u&&back.address))return false;
    // The first ordinary checked present must have actually retired before
    // the test touches the separate, intentionally unused HAL allocation.
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    uint32_t submitted=phys(back.address),vb=pb_get_vbl_counter();
    if(!ck(port_xbox_gl1_present(true)&&port_xbox_gl1_backbuffer(&back)&&pb_get_vbl_counter()!=vb&&glGetError()==GL_NO_ERROR))return false;
    ++c.presented;const uint32_t other=phys(back.address),base=submitted<other?submitted:other;
    if(!ck(base<=0x04000000u-2*n&&submitted!=other&&(submitted>other?submitted-other:other-submitted)==n&&(hbase+n<=base||base+2*n<=hbase))||!sample_front(hbase,n,base,c,submitted))return false;
    for(unsigned i=0;i<n/4;++i){hal[i]=pattern(i,index);++c.words_written;}
    __asm__ volatile("sfence" ::: "memory");
    // Only synthetic colors and an ordinary triangle, no real game content.
    Vertex*v=(Vertex*)pbgl_alloc(6*sizeof(Vertex));if(!ck(v!=nullptr))return false;
    const float l=w*.25f,rr=w*.75f,b=h*.25f,t=h*.75f;
    const Vertex vertices[6]={{l,b,0,{255,0,0,255}},{rr,b,0,{255,0,0,255}},{rr,t,0,{255,0,0,255}},{l,b,0,{255,0,0,255}},{rr,t,0,{255,0,0,255}},{l,t,0,{255,0,0,255}}};memcpy(v,vertices,sizeof(vertices));
    __asm__ volatile("sfence" ::: "memory");
    glViewport(0,0,w,h);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,0,h,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
    glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY);glVertexPointer(3,GL_FLOAT,sizeof(Vertex),&v[0].x);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(Vertex),v[0].color);
    if(!ck(glGetError()==GL_NO_ERROR))return false;
    for(unsigned k=0;k<12;++k){
        if(!ck(port_xbox_gl1_backbuffer(&back)&&XVideoGetFB()==(void*)(uintptr_t)hal))return false;
        submitted=phys(back.address);uint32_t before=pb_get_vbl_counter();
        glClearColor(0,(k&1)?1.f:0.f,(k&1)?0.f:1.f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES,0,6);++c.draws;glFinish();
        c.center_rgb=color_at(w/2,h/2,c);c.corner_rgb=color_at(2,h-2,c);
        if(!ck(c.read_error==0&&c.center_rgb==0xffu&&c.corner_rgb==((k&1)?0xff00u:0xff0000u)))return false;
        c.exact_readbacks+=2;
        if(!ck(port_xbox_gl1_present(true)&&pb_get_vbl_counter()!=before))return false;
        ++c.presented;if(!sample_front(hbase,n,base,c,submitted))return false;
        // Two spot checks on each actual retired front; full extent checked below.
        if(!ck(hal[k]==pattern(k,index)&&hal[n/4-1-k]==pattern(n/4-1-k,index)))return false;
    }
    c.vblank_delta=pb_get_vbl_counter()-vb;
    for(unsigned i=0;i<n/4;++i){if(hal[i]!=pattern(i,index))++c.mismatches;++c.words_checked;}
    if(!ck(c.words_written==n/4&&c.words_checked==n/4&&c.mismatches==0&&c.hal_scanout_samples==0&&c.distinct_fronts==3&&c.retired_samples==13&&c.presented==13&&c.vblank_delta>=13))return false;
    // Restore a plain black detached debug surface for the existing close;
    // absolutely no free/adopt/transfer, timing-policy or register writes.
    for(unsigned i=0;i<n/4;++i)hal[i]=0;
    __asm__ volatile("sfence" ::: "memory");
    glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);glFinish();pbgl_free(v);glFinish();
    if(!ck(glGetError()==GL_NO_ERROR&&port_xbox_gl1_dual_can_close()))return false;
    port_xbox_gl1_close();c.close_after=port_xbox_gl1_free_pages();c.close_vbl=duke_pbkit_dual_state(6);c.close_dma=duke_pbkit_dual_state(7);
    c.retained_hal_bytes=(uint32_t)MmQueryAllocationSize((void*)(uintptr_t)hal);
    if(!ck(!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&!duke_pbkit_color_allocation_bytes()&&!duke_pbkit_depth_allocation_bytes()&&XVideoGetFB()==(void*)(uintptr_t)hal&&c.retained_hal_bytes==n&&c.close_after>c.open_after&&c.close_vbl==1&&c.close_dma==1))return false;
    ++r.cycles;return true;
}
int main(){
    __atomic_store_n(&r.sequence,1u,__ATOMIC_RELEASE);
    bool ok=ck(port_xbox_system_start())&&cycle(0,640,480)&&cycle(1,1280,720)&&cycle(2,1280,720)&&cycle(3,640,480);
    r.status=ok?1u:2u;__atomic_store_n(&r.sequence,2u,__ATOMIC_RELEASE);for(;;)Sleep(1000);
}
