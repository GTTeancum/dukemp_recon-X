#!/usr/bin/env python3
"""Detached exact pinned HAL/PBKit ownership-only candidate. No production flag.
Preserve all original retirement, DMA, idle, vblank and checked-close code.
"""
import hashlib,pathlib,sys
if len(sys.argv)!=4: raise SystemExit('usage: generate.py video.c checked_pbkit_d16.c NEW_OUT')
v,p,out=map(pathlib.Path,sys.argv[1:]); video=v.read_text(); pbkit=p.read_text()
assert hashlib.sha256(video.encode()).hexdigest()=='3441a2d933b475a05d4edb1ff02bcdbc160f76b970d847169c0c4ca7d261dc2f'
assert hashlib.sha256(pbkit.encode()).hexdigest()=='518147e130ef0f69f64fef059ac927c2bf56ae5cd594df04ed435703b0c71f0a'
assert not out.exists();out.mkdir(parents=True)
def one(s,a,b):
 assert s.count(a)==1,(a,s.count(a));return s.replace(a,b,1)
video=one(video,'#include <stdbool.h>','#include <stdbool.h>\n#include <stdint.h>')
video=one(video,'static unsigned char*\t_fb = NULL;','static unsigned char*\t_fb = NULL;\n/* Detached explicit borrowed view, never an owned allocation. */\nstatic unsigned char *duke_hal_borrowed = NULL;')
video=one(video,'void XVideoSetFB(unsigned char *fb)\n{','void XVideoSetFB(unsigned char *fb)\n{\n    if (duke_hal_borrowed != NULL) return; /* active PBKit owns scanout */')
video=one(video,'void XVideoInit(DWORD dwMode, int width, int height, int bpp)\n{','void XVideoInit(DWORD dwMode, int width, int height, int bpp)\n{\n    if (duke_hal_borrowed != NULL) return; /* no active borrow mode reinit */')
video=one(video,'BOOL XVideoSetMode(int width, int height, int bpp, int refresh)\n{','BOOL XVideoSetMode(int width, int height, int bpp, int refresh)\n{\n    if (duke_hal_borrowed != NULL) return FALSE;')
video+=r'''
/* Detached HAL ownership extension: no framebuffer register write here.
   The caller is the checked, active two-surface PBKit owner. */
static int dh_mode(uint32_t surface) {
    return vmCurrent.bpp==32 && vmCurrent.refresh==60 &&
        ((vmCurrent.width==640 && vmCurrent.height==480 && surface==1228800u) ||
         (vmCurrent.width==1280 && vmCurrent.height==720 && surface==3686400u));
}
static uint32_t dh_phys(const void *p) { return (uint32_t)(uintptr_t)p&0x03ffffffu; }
int duke_hal_surface_can_borrow(void *old,void *base,uint32_t surface) {
    if(!dh_mode(surface)||!old||!base||duke_hal_borrowed||framebufferMemory!=old||_fb!=old||AvGetSavedDataAddress()!=NULL)return 0;
    uint32_t a=dh_phys(old),b=dh_phys(base),scan=VIDEOREG(PCRTC_START)&0x03ffffffu;
    if((a&4095u)||(b&0x3fffu)||a>0x04000000u-surface||b>0x04000000u-2*surface||
       !(a+surface<=b||b+2*surface<=a)||(scan!=b&&scan!=b+surface))return 0;
    return MmQueryAllocationSize(old)==surface&&MmQueryAllocationSize(base)==2*surface;
}
int duke_hal_surface_borrow(void *old,void *base,uint32_t surface) {
    if(!duke_hal_surface_can_borrow(old,base,surface))return 0;
    /* Both surfaces are live. Publish the borrowed view before retiring the
       prior separate owner; _fb is never left pointing to freed memory. */
    duke_hal_borrowed=(unsigned char*)base;_fb=(unsigned char*)base;framebufferMemory=NULL;
    MmFreeContiguousMemory(old);return 1;
}
int duke_hal_surface_is_borrowed(void *base,uint32_t surface) {
    return dh_mode(surface)&&base&&duke_hal_borrowed==base&&_fb==base&&!framebufferMemory&&AvGetSavedDataAddress()==NULL&&
        MmQueryAllocationSize(base)==2*surface;
}
int duke_hal_surface_adopt(void *base,uint32_t surface) {
    if(!duke_hal_surface_is_borrowed(base,surface)||
       (VIDEOREG(PCRTC_START)&0x03ffffffu)!=dh_phys(base))return 0;
    /* No allocation or scanout write: take the complete checked PBKit base. */
    framebufferMemory=(unsigned char*)base;duke_hal_borrowed=NULL;return 1;
}
uint32_t duke_hal_surface_owned_bytes(void) {
    return framebufferMemory?(uint32_t)MmQueryAllocationSize(framebufferMemory):0;
}
'''
pbkit=one(pbkit,'static int d_request; static volatile int d_active,d_live;','''static int d_request; static volatile int d_active,d_live;
/* Detached ownership option, independent of checked retirement state. */
static int d_hal_borrowed;
extern int duke_hal_surface_can_borrow(void*,void*,uint32_t);
extern int duke_hal_surface_borrow(void*,void*,uint32_t);
extern int duke_hal_surface_is_borrowed(void*,uint32_t);
extern int duke_hal_surface_adopt(void*,uint32_t);''')
anchor='static int d_prepare_close(void){'
prefix=r'''int duke_pbkit_hal_detach(void) {
 if(d_hal_borrowed||!d_active||!d_live||!duke_pbkit_dual_can_close()||!d_sent||
    !pb_FrameBuffersAddr||!pb_DepthStencilAddr||pb_debug_screen_active||
    pb_front_index<0||pb_front_index>=2||pb_back_index!=1-pb_front_index||
    (VIDEOREG(PCRTC_START)&0x03ffffffu)!=(pb_FBAddr[pb_front_index]&0x03ffffffu))return 0;
 VIDEO_MODE m=XVideoGetMode();uint32_t surface=pb_FBSize,base=pb_FrameBuffersAddr&0x03ffffffu;
 uintptr_t f=(uintptr_t)XVideoGetFB();uint32_t old=pb_OldVideoStart;
 if(m.bpp!=32||m.refresh!=60||!f||(f&0x03ffffffu)!=old||pb_FrameBuffersCount!=2||
    pb_FrameBuffersWidth!=m.width||pb_FrameBuffersHeight!=m.height||pb_FrameBuffersPitch!=4*m.width||
    !((m.width==640&&m.height==480&&surface==1228800u)||(m.width==1280&&m.height==720&&surface==3686400u))||
    pb_FBGlobalSize!=2*surface||pb_FBAddr[0]!=pb_FrameBuffersAddr||pb_FBAddr[1]!=pb_FrameBuffersAddr+surface||pb_FBAddr[2]||
    !duke_hal_surface_can_borrow((void*)f,(void*)pb_FrameBuffersAddr,surface))return 0;
 /* Mark the ownership relation before releasing; any intervening close
    observes the mismatch until HAL has actually published the borrow and
    refuses rather than destructing. Default retirement checks are unchanged. */
 d_hal_borrowed=1;pb_OldVideoStart=base;
 if(!duke_hal_surface_borrow((void*)f,(void*)pb_FrameBuffersAddr,surface)){
    pb_OldVideoStart=old;d_hal_borrowed=0;return 0;
 }
 return 1;
}
int duke_pbkit_hal_is_borrowed(void){return d_hal_borrowed;}
'''
pbkit=one(pbkit,anchor,prefix+anchor)
# Only the explicit owned-versus-borrowed allocation relation changes.
# Both existing D16 and non-D16 720 branches have the same exact old check.
old='     !(phys+surface<=base||base+color_bytes<=phys)||';new='     (d_hal_borrowed?(phys!=base||!duke_hal_surface_is_borrowed((void*)pb_FrameBuffersAddr,surface)):!(phys+surface<=base||base+color_bytes<=phys))||'
assert pbkit.count(old)==2;pbkit=pbkit.replace(old,new)
old='     MmQueryAllocationSize((PVOID)f)!=surface||';new='     MmQueryAllocationSize((PVOID)f)!=(d_hal_borrowed?color_bytes:surface)||'
assert pbkit.count(old)==2;pbkit=pbkit.replace(old,new)
old='if(m.width!=640||m.height!=480||m.bpp!=32||!f||(f&4095)||phys!=pb_OldVideoStart||MmQueryAllocationSize((PVOID)f)!=1228800u||pb_FrameBuffersCount!=2||pb_FBGlobalSize!=2457600u||phys>0x04000000u-1228800u||base>0x04000000u-pb_FBGlobalSize||!(phys+1228800u<=base||base+pb_FBGlobalSize<=phys))return 0;'
new='if(m.width!=640||m.height!=480||m.bpp!=32||!f||(f&4095)||phys!=pb_OldVideoStart||MmQueryAllocationSize((PVOID)f)!=(d_hal_borrowed?2457600u:1228800u)||pb_FrameBuffersCount!=2||pb_FBGlobalSize!=2457600u||phys>0x04000000u-1228800u||base>0x04000000u-pb_FBGlobalSize||(d_hal_borrowed?(phys!=base||!duke_hal_surface_is_borrowed((void*)pb_FrameBuffersAddr,1228800u)):!(phys+1228800u<=base||base+pb_FBGlobalSize<=phys)))return 0;'
pbkit=one(pbkit,old,new)
# Existing checked close has already selected restoration scanout and
# verified DMA/idle. Preflight adoption before any irreversible frees.
pbkit=one(pbkit,'    if(dual)HalRegisterShutdownNotification(&pb_shutdown_registration,FALSE);','''    const int hal_handoff=d_hal_borrowed;
    if(hal_handoff){
        if(!dual||!duke_hal_surface_adopt((void*)pb_FrameBuffersAddr,pb_FBSize)){dset(D_HELD);return 0;}
        d_hal_borrowed=0;
    }
    if(dual)HalRegisterShutdownNotification(&pb_shutdown_registration,FALSE);''')
pbkit=one(pbkit,'    if (pb_FrameBuffersAddr) MmFreeContiguousMemory((PVOID)pb_FrameBuffersAddr);','    if (pb_FrameBuffersAddr && !hal_handoff) MmFreeContiguousMemory((PVOID)pb_FrameBuffersAddr);')
# No new ownership can survive a subsequent init. The HAL mode setter
# above rejects while borrowed; still reject an unexpected stale state.
old='    d_active=d_request;d_live=0;dset(D_IDLE);d_index=UINT32_MAX;d_sent=d_queued=d_retired=d_close_vbl=d_close_dma=0;'
pbkit=one(pbkit,old,'    if(d_hal_borrowed)return -32;\n'+old)
(out/'video.c').write_text(video);(out/'pbkit.c').write_text(pbkit)
print('exact pinned detached ownership sources',hashlib.sha256(video.encode()).hexdigest(),hashlib.sha256(pbkit.encode()).hexdigest())
