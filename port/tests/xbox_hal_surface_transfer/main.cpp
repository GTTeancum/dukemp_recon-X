// Detached ownership lifecycle fixture, synthetic geometry only.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <hal/video.h>
#include <hal/xbox.h>
#include <hal/debug.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#include <GL/gl.h>
#include <stdint.h>
#include <string.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
extern "C" uint32_t duke_pbkit_color_count(void),duke_pbkit_color_allocation_bytes(void),duke_pbkit_depth_allocation_bytes(void),duke_pbkit_dual_state(unsigned);
extern "C" bool port_xbox_gl1_dual_can_close(void);
extern "C" int duke_pbkit_dual_finish_wait(void);
extern "C" int duke_pbgl_context_retained(void),duke_pbkit_hal_detach(void),duke_pbkit_hal_is_borrowed(void);
extern "C" int duke_hal_surface_borrow(void*,void*,uint32_t),duke_hal_surface_adopt(void*,uint32_t);
extern "C" uint32_t duke_hal_surface_owned_bytes(void);
struct Cycle {
    uint32_t width,height,surface_bytes,color_bytes,depth_bytes,hal_before_bytes,hal_live_bytes,hal_closed_bytes;
    uint32_t open_before,open_after,detach_before,detach_after,close_after;
    uint32_t draws,readbacks,presents,retired_samples,distinct_fronts,vblank_delta;
    uint32_t rejects,scanout_preserved,debug_pixels,debug_guard,close_vbl,close_dma;
    uint32_t center_rgb,corner_rgb,read_error;
};
struct Receipt {uint32_t magic[4],version,size,sequence,status,checks,hold,cycles,negative;Cycle row[4];};
static_assert(sizeof(Receipt)==496,"HAL transfer fixture ABI");
extern "C" {alignas(16) volatile Receipt duke_hal_surface_transfer={{0x454b5544,0x52544648,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt &r=duke_hal_surface_transfer;
static bool ck(bool yes){++r.checks;if(!yes){if(!r.hold)r.hold=r.checks;return false;}return true;}
static uint32_t phys(uintptr_t a){return (uint32_t)a&0x03ffffffu;}
static uint32_t scanout(){return VIDEOREG(0x00600800)&0x03ffffffu;}
struct Vertex{float x,y,z;unsigned char color[4];};
static uint32_t color_at(unsigned x,unsigned y,volatile Cycle&c){unsigned char p[4]={};glReadPixels((GLint)x,(GLint)y,1,1,GL_RGB,GL_UNSIGNED_BYTE,p);GLenum e=glGetError();if(e!=GL_NO_ERROR)c.read_error=e;return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);}
static bool sample_front(uint32_t base,uint32_t n,volatile Cycle&c,uint32_t submitted){
    const uint32_t front=duke_pbkit_dual_state(4);++c.retired_samples;
    if(front==base)c.distinct_fronts|=1;else if(front==base+n)c.distinct_fronts|=2;
    return ck(front==submitted&&scanout()==front&&(front==base||front==base+n)&&duke_pbkit_dual_state(0)==0&&duke_pbkit_dual_state(1)==duke_pbkit_dual_state(3));
}
static bool cycle(unsigned index,unsigned w,unsigned h){
    volatile Cycle&c=r.row[index];unsigned n=w*h*4u;c.width=w;c.height=h;c.surface_bytes=n;
    c.open_before=port_xbox_gl1_free_pages();
    // pbgl_init itself retires one frame in pbgl_target_back_buffer.
    // Test inactive rejection before open, not after that actual retirement.
    auto*before_open=XVideoGetFB();const uint32_t before_owner=duke_hal_surface_owned_bytes();
    if(!ck(!duke_pbkit_hal_detach()&&XVideoGetFB()==before_open&&duke_hal_surface_owned_bytes()==before_owner))return false;++c.rejects;
    if(!ck(!port_xbox_gl1_live()&&!duke_pbgl_context_retained())||!ck(port_xbox_gl1_open(w,h)))return false;
    c.open_after=port_xbox_gl1_free_pages();
    VIDEO_MODE m=XVideoGetMode();auto*old=XVideoGetFB();if(!ck(old!=nullptr))return false;
    c.hal_before_bytes=duke_hal_surface_owned_bytes();c.color_bytes=duke_pbkit_color_allocation_bytes();c.depth_bytes=duke_pbkit_depth_allocation_bytes();
    if(!ck(m.width==(int)w&&m.height==(int)h&&m.bpp==32&&m.refresh==60&&c.hal_before_bytes==n&&MmQueryAllocationSize(old)==n&&c.color_bytes==2*n&&duke_pbkit_color_count()==2&&!duke_pbkit_hal_is_borrowed()))return false;
    if(!ck(duke_pbkit_dual_state(0)==0&&duke_pbkit_dual_state(1)>0&&duke_pbkit_dual_state(1)==duke_pbkit_dual_state(3)))return false;
    ++r.negative; // number of verified actual initialization retirements
    // Use the existing public present path to issue one not-yet-consumed
    // retirement. Even if vblank arrives immediately, the checked owner
    // remains non-idle until the normal finish waiter consumes it.
    const uint32_t sent=duke_pbkit_dual_state(1);
    if(!ck(pb_finished()!=0&&duke_pbkit_dual_state(0)!=0&&
           duke_pbkit_dual_state(1)==sent+1&&!port_xbox_gl1_dual_can_close()))return false;
    if(!ck(!duke_pbkit_hal_detach()&&XVideoGetFB()==old&&
           duke_hal_surface_owned_bytes()==n&&!duke_pbkit_hal_is_borrowed()))return false;
    ++c.rejects;
    if(!ck(duke_pbkit_dual_finish_wait()&&port_xbox_gl1_dual_can_close()&&
           duke_pbkit_dual_state(0)==0&&duke_pbkit_dual_state(3)==sent+1))return false;
    port_xbox_gl1_buffer_t back={};if(!ck(port_xbox_gl1_backbuffer(&back)&&back.width==w&&back.height==h&&back.pitch==w*4u&&back.address))return false;
    uintptr_t submitted_address=back.address;uint32_t submitted=phys(submitted_address),vb=pb_get_vbl_counter();
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if(!ck(port_xbox_gl1_present(true)&&port_xbox_gl1_backbuffer(&back)&&pb_get_vbl_counter()!=vb&&glGetError()==GL_NO_ERROR))return false;++c.presents;
    uintptr_t baseptr=submitted<phys(back.address)?submitted_address:back.address;uint32_t base=phys(baseptr),hbase=phys((uintptr_t)old);
    if(!ck(base<=0x04000000u-2*n&&(hbase+n<=base||base+2*n<=hbase)&&submitted!=phys(back.address)&&(submitted>phys(back.address)?submitted-phys(back.address):phys(back.address)-submitted)==n)||!sample_front(base,n,c,submitted))return false;
    if(!ck(!duke_hal_surface_borrow(old,(void*)baseptr,n-4096)&&XVideoGetFB()==old&&duke_hal_surface_owned_bytes()==n))return false;++c.rejects;
    uint32_t original_scan=scanout();c.detach_before=port_xbox_gl1_free_pages();
    if(!ck(duke_pbkit_hal_detach()))return false;
    c.detach_after=port_xbox_gl1_free_pages();c.hal_live_bytes=duke_hal_surface_owned_bytes();
    if(!ck(c.detach_after==c.detach_before+n/4096u&&c.hal_live_bytes==0&&duke_pbkit_hal_is_borrowed()&&XVideoGetFB()==(void*)baseptr&&MmQueryAllocationSize((void*)baseptr)==2*n&&scanout()==original_scan&&duke_pbkit_color_allocation_bytes()==2*n))return false;c.scanout_preserved=1;
    if(!ck(!duke_pbkit_hal_detach()&&duke_pbkit_hal_is_borrowed()&&XVideoGetFB()==(void*)baseptr&&!duke_hal_surface_owned_bytes()))return false;++c.rejects;
    if(!ck(!duke_hal_surface_adopt((void*)baseptr,n-4096)&&!duke_hal_surface_owned_bytes()))return false;++c.rejects;
    if(!ck(!XVideoSetMode(w,h,32,REFRESH_DEFAULT)&&XVideoGetFB()==(void*)baseptr&&duke_pbkit_hal_is_borrowed()&&scanout()==original_scan))return false;++c.rejects;
    Vertex*v=(Vertex*)pbgl_alloc(6*sizeof(Vertex));if(!ck(v!=nullptr))return false;
    const float l=w*.25f,rr=w*.75f,b=h*.25f,t=h*.75f;const Vertex vertices[6]={{l,b,0,{255,0,0,255}},{rr,b,0,{255,0,0,255}},{rr,t,0,{255,0,0,255}},{l,b,0,{255,0,0,255}},{rr,t,0,{255,0,0,255}},{l,t,0,{255,0,0,255}}};memcpy(v,vertices,sizeof(vertices));
    __asm__ volatile("sfence" ::: "memory");
    glViewport(0,0,w,h);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,0,h,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glPixelStorei(GL_PACK_ALIGNMENT,4);
    glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY);glVertexPointer(3,GL_FLOAT,sizeof(Vertex),&v[0].x);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(Vertex),v[0].color);
    if(!ck(glGetError()==GL_NO_ERROR))return false;
    for(unsigned k=0;k<12;++k){
        if(!ck(port_xbox_gl1_backbuffer(&back)&&XVideoGetFB()==(void*)baseptr&&duke_pbkit_hal_is_borrowed()))return false;
        submitted=phys(back.address);uint32_t before=pb_get_vbl_counter();
        glClearColor(0,(k&1)?1.f:0.f,(k&1)?0.f:1.f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,6);++c.draws;glFinish();
        c.center_rgb=color_at(w/2,h/2,c);c.corner_rgb=color_at(2,h-2,c);
        if(!ck(c.read_error==0&&c.center_rgb==0xffu&&c.corner_rgb==((k&1)?0xff00u:0xff0000u)))return false;c.readbacks+=2;
        if(!ck(port_xbox_gl1_present(true)&&pb_get_vbl_counter()!=before))return false;++c.presents;if(!sample_front(base,n,c,submitted))return false;
    }
    c.vblank_delta=pb_get_vbl_counter()-vb;
    if(!ck(c.distinct_fronts==3&&c.retired_samples==13&&c.presents==13&&c.vblank_delta>=13))return false;
    glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_VERTEX_ARRAY);glFinish();pbgl_free(v);glFinish();
    if(!ck(glGetError()==GL_NO_ERROR&&port_xbox_gl1_dual_can_close()))return false;
    port_xbox_gl1_close();c.close_after=port_xbox_gl1_free_pages();c.close_vbl=duke_pbkit_dual_state(6);c.close_dma=duke_pbkit_dual_state(7);c.hal_closed_bytes=duke_hal_surface_owned_bytes();
    if(!ck(!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&!duke_pbkit_hal_is_borrowed()&&!duke_pbkit_color_allocation_bytes()&&!duke_pbkit_depth_allocation_bytes()&&XVideoGetFB()==(void*)baseptr&&c.hal_closed_bytes==2*n&&MmQueryAllocationSize((void*)baseptr)==2*n&&scanout()==base&&c.close_vbl==1&&c.close_dma==1))return false;
    if(!ck(!duke_hal_surface_adopt((void*)baseptr,n)&&duke_hal_surface_owned_bytes()==2*n))return false;++c.rejects;
    // The existing HAL debug owner must follow the adopted surface 0 and
    // not write into the second half. No game content is used in this test.
    volatile uint32_t *owned=(volatile uint32_t*)baseptr;owned[n/4]=0x5544aabb;owned[2*n/4-1]=0x11223344;
    debugClearScreen();debugPrint("HAL test\n");
    for(unsigned i=0;i<n/4;++i) if(owned[i])++c.debug_pixels;
    c.debug_guard=owned[n/4]==0x5544aabb&&owned[2*n/4-1]==0x11223344;
    if(!ck(c.debug_pixels>0&&c.debug_guard&&scanout()==base))return false;
    ++r.cycles;return true;
}
int main(){__atomic_store_n(&r.sequence,1u,__ATOMIC_RELEASE);bool ok=ck(port_xbox_system_start())&&cycle(0,640,480)&&cycle(1,1280,720)&&cycle(2,1280,720)&&cycle(3,640,480);r.status=ok?1u:2u;__atomic_store_n(&r.sequence,2u,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
