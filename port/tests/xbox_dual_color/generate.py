from pathlib import Path
import hashlib,sys
if len(sys.argv) not in (5,6) or (len(sys.argv)==6 and sys.argv[5]!="--game-display"):
 raise SystemExit("usage: generate.py ROOT NXDK PBGL NEW_OUT [--game-display]")
game_display=len(sys.argv)==6
P=Path;root=P(sys.argv[1]);sdk=P(sys.argv[2]);pbgl=P(sys.argv[3]);out=P(sys.argv[4]);out.mkdir(exist_ok=False)
import importlib.util
sp=importlib.util.spec_from_file_location('n',root/'port/tools/prepare_xbox_pbkit_push_note.py'); n=importlib.util.module_from_spec(sp);sp.loader.exec_module(n)
s=n.generate((sdk/'lib/pbkit/pbkit.c').read_bytes(),True).decode(); assert hashlib.sha256(s.encode()).hexdigest()=='a4d590d7e36be7bfb9ec29e8a51c3c53473579eb124bbdde978d303fd8b35c35'
def once(a,b):
 global s
 if s.count(a)!=1:raise ValueError(('anchor',a,s.count(a)))
 s=s.replace(a,b,1)
# New explicit dual mode, transaction and live owner -- stock public path retained.
a='static  int         pb_back_index;';once(a,a+'''
enum { D_IDLE,D_ISSUED,D_READY,D_RETIRED,D_HELD };
static int d_request; static volatile int d_active,d_live;
static uint32_t d_phase,d_index,d_sent,d_queued,d_retired,d_close_vbl,d_close_dma;
static uint32_t dphase(void){return __atomic_load_n(&d_phase,__ATOMIC_ACQUIRE);}
static void dset(uint32_t v){__atomic_store_n(&d_phase,v,__ATOMIC_RELEASE);}
static int dqueue_empty(void){return pb_BackBufferNxt>=0&&pb_BackBufferNxt<3&&pb_BackBufferNxtVBL==pb_BackBufferNxt&&!__atomic_load_n(&pb_BackBufferbReady[0],__ATOMIC_ACQUIRE)&&!__atomic_load_n(&pb_BackBufferbReady[1],__ATOMIC_ACQUIRE)&&!__atomic_load_n(&pb_BackBufferbReady[2],__ATOMIC_ACQUIRE);}
int duke_pbkit_color_request(unsigned n){if(pb_running||(n!=2&&n!=3))return 0;d_request=n==2;return 1;}
int duke_pbkit_dual_active(void){return d_active&&d_live;}
uint32_t duke_pbkit_color_allocation_bytes(void){return pb_running&&pb_FrameBuffersAddr?(uint32_t)MmQueryAllocationSize((PVOID)pb_FrameBuffersAddr):0u;}
uint32_t duke_pbkit_depth_allocation_bytes(void){return pb_running&&pb_DepthStencilAddr?(uint32_t)MmQueryAllocationSize((PVOID)pb_DepthStencilAddr):0u;}
uint32_t duke_pbkit_color_count(void){return pb_running?pb_FrameBuffersCount:0u;}
''')
# The fields referenced by helper are already declared above pb_back_index.
once('    if (pb_running) return -8;','''    if (pb_running) return -8;
    if(d_request){VIDEO_MODE dmode=XVideoGetMode();if(dmode.width!=640||dmode.height!=480||dmode.bpp!=32||pb_ColorFmt!=NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8)return -31;}
    d_active=d_request;d_live=0;dset(D_IDLE);d_index=UINT32_MAX;d_sent=d_queued=d_retired=d_close_vbl=d_close_dma=0;''')
once('    pb_BackBufferNxt=0;\n    for(i=0;i<5;i++) pb_BackBufferbReady[i]=0;','''    pb_BackBufferNxt=pb_BackBufferNxtVBL=0;
    for(i=0;i<3;i++){pb_BackBufferbReady[i]=0;pb_BackBufferIndex[i]=-1;if(d_active)pb_FBAddr[i]=0;}''')
once('    BackBufferCount=2;          //triple buffering technic!','    BackBufferCount=d_active?1:2; // explicit dual or original triple')
once('    pb_show_front_screen();     //show it','    pb_show_front_screen();     //show it\n    d_live=d_active;')
# Real GPU-finished callback publishes a verified buffer index only once.
a='''        case PB_FINISHED: //warns that all drawing has been finished for the frame
            next=pb_BackBufferNxt;''';once(a,'''        case PB_FINISHED: //warns that all drawing has been finished for the frame
            if(d_active&&d_live){
                next=pb_BackBufferNxt;
                if(dphase()!=D_ISSUED||paramA>=2||d_index!=paramA||!dqueue_empty()||d_queued+1!=d_sent||d_retired!=d_queued){dset(D_HELD);break;}
                pb_BackBufferIndex[next]=paramA;
                pb_BackBufferNxt=(next+1)%3;
                ++d_queued;dset(D_READY);
                __atomic_store_n(&pb_BackBufferbReady[next],1,__ATOMIC_RELEASE);
                break;
            }
            next=pb_BackBufferNxt;''')
# Actual stock ISR selects scanout, retaining legacy branch.
a='''        if (pb_debug_screen_active==0)
        if (pb_BackBufferbReady[pb_BackBufferNxtVBL]==1) VIDEOREG(PCRTC_START)=pb_FBAddr[pb_BackBufferIndex[pb_BackBufferNxtVBL]]&0x03FFFFFF;''';once(a,'''        if(d_active&&d_live){
            int i=pb_BackBufferNxtVBL;
            if(i<0||i>=3)dset(D_HELD);
            else if(!pb_debug_screen_active&&__atomic_load_n(&pb_BackBufferbReady[i],__ATOMIC_ACQUIRE)==1){
                int index=pb_BackBufferIndex[i];
                if(dphase()==D_READY&&index>=0&&index<2&&(unsigned)index==d_index)VIDEOREG(PCRTC_START)=pb_FBAddr[index]&0x03FFFFFF;
                else dset(D_HELD);
            }
        }else{
'''+a+'''
        }''')
# Restrict DPC retirement to exact real scanout comparison already present.
a='''    //Is the next back buffer to show up is ready?
    if (pb_BackBufferbReady[next]==1)
    {
        DWORD next_frame=pb_FBAddr[pb_BackBufferIndex[next]]&0x03FFFFFF;''';once(a,'''    //Is the next back buffer to show up is ready?
    if(d_active&&d_live&&(next<0||next>=3)){dset(D_HELD);goto d_vbl_ack;}
    if (__atomic_load_n(&pb_BackBufferbReady[next],__ATOMIC_ACQUIRE)==1)
    {
        int actual_index=pb_BackBufferIndex[next];
        if(d_active&&d_live&&(dphase()!=D_READY||actual_index<0||actual_index>=2||(unsigned)actual_index!=d_index||d_queued!=d_sent||d_retired+1!=d_queued)){dset(D_HELD);goto d_vbl_ack;}
        DWORD next_frame=pb_FBAddr[actual_index]&0x03FFFFFF;''')
once('            pb_BackBufferbReady[next]=0;','            __atomic_store_n(&pb_BackBufferbReady[next],0,__ATOMIC_RELEASE);',)
once('            pb_BackBufferNxtVBL=next;\n        }','''            pb_BackBufferNxtVBL=next;
            if(d_active&&d_live){pb_front_index=actual_index;++d_retired;dset(D_RETIRED);}
        }''')
once('''    do
    {
        VIDEOREG(PCRTC_INTR)=PCRTC_INTR_VBLANK_RESET;''','''d_vbl_ack:
    do
    {
        VIDEOREG(PCRTC_INTR)=PCRTC_INTR_VBLANK_RESET;''')
# One outstanding frame. Source selects old front only after actual retire.
a='    if (pb_BackBufferbReady[pb_BackBufferNxt]) return 1; //table is full, retry later';once(a,'''    if(d_active){
        if(!d_live||dphase()==D_HELD||dphase()==D_ISSUED||dphase()==D_READY)return 1;
        if(dphase()==D_RETIRED){
            if(d_index>=2||pb_front_index!=(int)d_index||d_sent!=d_queued||d_sent!=d_retired||!dqueue_empty()||pb_debug_screen_active||(VIDEOREG(PCRTC_START)&0x03ffffff)!=(pb_FBAddr[d_index]&0x03ffffff)){dset(D_HELD);return 1;}
            pb_back_index=1-pb_front_index;
            pb_target_back_buffer();d_index=UINT32_MAX;dset(D_IDLE);return 0;
        }
        if(dphase()!=D_IDLE||!dqueue_empty()||d_sent!=d_queued||d_sent!=d_retired||d_sent==UINT32_MAX||pb_front_index<0||pb_front_index>=2||pb_back_index!=1-pb_front_index||pb_debug_screen_active||(VIDEOREG(PCRTC_START)&0x03ffffff)!=(pb_FBAddr[pb_front_index]&0x03ffffff)){dset(D_HELD);return 1;}
        d_index=pb_back_index;++d_sent;dset(D_ISSUED);
    }
'''+a)
a='''    pb_end(p);

    //insert in push buffer the commands to trigger selection of next back buffer''';once(a,'''    pb_end(p);
    if(d_active)return 1;

    //insert in push buffer the commands to trigger selection of next back buffer''')
# Actual bounded readiness/fence checks used by checked PBGL, no alternate render operations.
a='void pb_kill(void)\n{';once(a,'''static void dshort_wait(void){LARGE_INTEGER t;t.QuadPart=-200000;(void)NtWaitForSingleObject(pb_VBlankEvent,FALSE,&t);}
int duke_pbkit_dual_wait_vbl(DWORD before){for(unsigned i=0;i<64;++i){if(pb_vbl_counter!=before)return 1;dshort_wait();}dset(D_HELD);return 0;}
static int d_genuine_idle(void){for(unsigned i=0;i<64;++i){DWORD get=*(pb_DmaUserAddr+0x44/4);if(get>0x04000000||!pb_Head||!pb_Put||(uintptr_t)pb_Put<(uintptr_t)pb_Head||(uintptr_t)pb_Put>(uintptr_t)pb_Head+pb_Size+8192u)return 0;if(!pb_busy()&&(VIDEOREG8(NV_PFIFO_CACHE1_STATUS)&NV_PFIFO_CACHE1_STATUS_LOW_MARK_EMPTY)&&(VIDEOREG8(NV_PFIFO_RUNOUT_STATUS)&NV_PFIFO_RUNOUT_STATUS_LOW_MARK_EMPTY)&&!(VIDEOREG8(NV_PFIFO_CACHE1_DMA_PUSH)&NV_PFIFO_CACHE1_DMA_PUSH_STATE_BUSY))return 1;dshort_wait();}return 0;}
int duke_pbkit_dual_idle(void){if(d_genuine_idle())return 1;dset(D_HELD);return 0;}
int duke_pbkit_dual_finish_wait(void){for(unsigned i=0;i<64;++i){if(dphase()==D_HELD)return 0;if(!pb_finished())return 1;dshort_wait();}dset(D_HELD);return 0;}
int duke_pbkit_dual_reset_checked(void){if(!d_genuine_idle()||(uintptr_t)pb_Put>(uintptr_t)pb_Head+pb_Size+8188u){dset(D_HELD);return 0;}pb_reset();if(pb_Put!=pb_Head||!d_genuine_idle()||((*(pb_DmaUserAddr+0x44/4)^(DWORD)pb_Head)&0x0fffffffu)){dset(D_HELD);return 0;}return 1;}
int duke_pbkit_dual_can_close(void){return !d_active||(d_live&&dphase()==D_IDLE&&d_index==UINT32_MAX&&d_sent==d_queued&&d_sent==d_retired&&dqueue_empty()&&!pb_debug_screen_active);}
uint32_t duke_pbkit_dual_state(unsigned which){switch(which){case 0:return dphase();case 1:return d_sent;case 2:return d_queued;case 3:return d_retired;case 4:return pb_running?(VIDEOREG(PCRTC_START)&0x03ffffff):0;case 5:return d_live;case 6:return d_close_vbl;case 7:return d_close_dma;default:return UINT32_MAX;}}
static int d_prepare_close(void){if(!duke_pbkit_dual_can_close()||!d_genuine_idle()||(uintptr_t)pb_Put>(uintptr_t)pb_Head+pb_Size+8188u)return 0;VIDEO_MODE m=XVideoGetMode();uintptr_t f=(uintptr_t)XVideoGetFB();DWORD phys=f&0x03ffffff,base=pb_FrameBuffersAddr&0x03ffffff;
 if(m.width!=640||m.height!=480||m.bpp!=32||!f||(f&4095)||phys!=pb_OldVideoStart||MmQueryAllocationSize((PVOID)f)!=1228800u||pb_FrameBuffersCount!=2||pb_FBGlobalSize!=2457600u||phys>0x04000000u-1228800u||base>0x04000000u-pb_FBGlobalSize||!(phys+1228800u<=base||base+pb_FBGlobalSize<=phys))return 0;
 pb_show_debug_screen();DWORD v=pb_vbl_counter;for(unsigned i=0;i<64;++i){if(pb_vbl_counter!=v&&(VIDEOREG(PCRTC_START)&0x03ffffff)==phys&&pb_debug_screen_active){d_close_vbl=1;return d_genuine_idle();}dshort_wait();}return 0;}
int duke_pbkit_checked_kill(void)
{''')
# Replace only function span, retain legacy partial init path and post-release cleanup.
start=s.index('int duke_pbkit_checked_kill(void)');end=s.index('void pb_set_color_format',start);k=s[start:end]
def krep(a,b):
 global k
 assert k.count(a)==1,(a,k.count(a));k=k.replace(a,b,1)
krep('    HalRegisterShutdownNotification(&pb_shutdown_registration, FALSE);','''    const int dual=d_active&&d_live;
    if(dual&&!duke_pbkit_dual_can_close())return 0;
    if(dual&&!d_prepare_close()){dset(D_HELD);return 0;}
    if(!dual)HalRegisterShutdownNotification(&pb_shutdown_registration,FALSE);''')
krep('        pb_wait_until_gr_not_busy();','        if(!dual)pb_wait_until_gr_not_busy();')
krep('''        }
    }
#ifdef DBG
//  if (KeTickCount-TimeStampTicks''','''        }
        if(dual){DWORD get=*(pb_DmaUserAddr+0x44/4);if(get>0x04000000||((get^(DWORD)pb_Head)&0x0fffffffu)||!d_genuine_idle()){dset(D_HELD);return 0;}d_close_dma=1;}
    }
#ifdef DBG
//  if (KeTickCount-TimeStampTicks''')
krep('    while(pb_BackBufferbReady[pb_BackBufferNxt]);','    if(dual)HalRegisterShutdownNotification(&pb_shutdown_registration,FALSE);\n    if(!dual)while(pb_BackBufferbReady[pb_BackBufferNxt]);')
krep('    NtClose(pb_VBlankEvent);\n}','''    NtClose(pb_VBlankEvent);
    if(d_active){d_live=d_active=0;pb_FrameBuffersAddr=pb_DepthStencilAddr=0;pb_Head=pb_Tail=pb_Put=NULL;pb_VBlankEvent=NULL;}
    return 1;
}
void pb_kill(void){(void)duke_pbkit_checked_kill();}''')
s=s[:start]+k+s[end:]
(out/'pbkit.c').write_text(s)
# PBGL checked target wrappers, preserving ordinary API.
s=(pbgl/'src/pbgl.c').read_text();assert hashlib.sha256(s.encode()).hexdigest()=='b1993b5fd5b4f6bf643193349824932a1c08f0de0c9e1cd79af6bb6eb4f0592b'
a='static GLboolean pbkit_initialized = GL_FALSE;';once(a,'''extern int duke_pbkit_dual_active(void),duke_pbkit_dual_finish_wait(void),duke_pbkit_dual_idle(void),duke_pbkit_dual_reset_checked(void),duke_pbkit_dual_can_close(void),duke_pbkit_checked_kill(void),duke_pbkit_dual_wait_vbl(DWORD before);
int duke_pbgl_shutdown_checked(void);
int duke_pbgl_swap_buffers_checked(void);
'''+a)
once('static inline void pbgl_target_back_buffer(void) {\n  while (pb_finished());','''static inline int pbgl_target_back_buffer(void) {
  if(duke_pbkit_dual_active()){if(!duke_pbkit_dual_finish_wait())return 0;}else while (pb_finished());''')
once('''  p = push_command_parameter(p, NV097_SET_CONTROL0, PBGL_CTRL0);
  pb_end(p);
}''','''  p = push_command_parameter(p, NV097_SET_CONTROL0, PBGL_CTRL0);
  pb_end(p);
  return 1;
}''')
once('''  // prepare for drawing the first frame
  pbgl_target_back_buffer();''','''  // prepare for drawing the first frame
  if(!pbgl_target_back_buffer())return -32;''')
once('void pbgl_swap_buffers(void) {','''int duke_pbgl_swap_buffers_checked(void) {
  if(!duke_pbkit_dual_active()){pbgl_swap_buffers();return 1;}
  if(!pbgl.active)return 0;
  GLint now=pb_get_vbl_counter();
  while((now-pbgl.last_swap)<pbgl.swap_interval){if(!duke_pbkit_dual_wait_vbl(now))return 0;now=pb_get_vbl_counter();}
  pbgl.last_swap=now;
  return pbgl_target_back_buffer()&&duke_pbkit_dual_idle()&&duke_pbkit_dual_reset_checked();
}
void pbgl_swap_buffers(void) {
  if(duke_pbkit_dual_active()){(void)duke_pbgl_swap_buffers_checked();return;}''')
once('void pbgl_shutdown(void) {','''int duke_pbgl_shutdown_checked(void) {
  if(!duke_pbkit_dual_active()){pbgl_shutdown();return 1;}
  if(!pbgl.active||!pbkit_initialized||!pbkit_do_deinit||!duke_pbkit_dual_can_close()||!duke_pbkit_checked_kill())return 0;
  pbkit_initialized=GL_FALSE;pbkit_do_deinit=GL_FALSE;
  pbgl_tex_free();pbgl_mem_shutdown();pbgl.active=GL_FALSE;return 1;
}
void pbgl_shutdown(void) {
  if(duke_pbkit_dual_active()){(void)duke_pbgl_shutdown_checked();return;}''')
once('  if (!pbgl_tex_init()) {\n    pb_kill();','  if (!pbgl_tex_init()) {\n    if (duke_pbkit_dual_active()) { if(!duke_pbkit_checked_kill())return -41; }\n    else pb_kill();')
# On dual-only init, verify real idle and reset; stock original loops stay unchanged.
once('  while (pb_busy());\n\n  // init texture manager','  if(duke_pbkit_dual_active()){if(!duke_pbkit_dual_idle())return -42;}else while (pb_busy());\n\n  // init texture manager')
once('  while (pb_busy());\n\n  // prepare for drawing the first frame','  if(duke_pbkit_dual_active()){if(!duke_pbkit_dual_idle())return -42;}else while (pb_busy());\n\n  // prepare for drawing the first frame')
once('  while (pb_busy());\n\n  pb_reset();\n\n  // restore vars','  if(duke_pbkit_dual_active()){if(!duke_pbkit_dual_idle()||!duke_pbkit_dual_reset_checked())return -42;}else {while (pb_busy());pb_reset();}\n\n  // restore vars')
s+='\nint duke_pbgl_context_retained(void){return pbgl.active||duke_pbkit_dual_active();}\n'
(out/'pbgl.c').write_text(s)
# Fixture-only use of checked display APIs. Exact current published source.
s=(root/'port/platform/xbox_pbgl_display.cpp').read_text();assert hashlib.sha256(s.encode()).hexdigest() in ('6cfaeddb5c8a048300821e811d22ca28984ce0d1b5e3fa1aec7294ece4969bba','55f243583bc68f623cbc8adee8b5dbcdae27106db6807c1779dad964522b8ff2')
# add checked prototypes without changing headers or default build path
anchor='static bool live;';once(anchor,anchor+'\nstatic bool held;\nextern "C" int duke_pbgl_swap_buffers_checked(void);\nextern "C" int duke_pbgl_shutdown_checked(void);\nextern "C" int duke_pbgl_context_retained(void);\nextern "C" int duke_pbkit_dual_can_close(void);\nextern "C" int duke_pbkit_color_request(unsigned);')
once('if (live || width <= 0 || height <= 0)', 'if (live || held || duke_pbgl_context_retained() || width <= 0 || height <= 0)')
once('    if (init_result) {\n        after_mode=', '    if (init_result) {\n        held=duke_pbgl_context_retained()!=0;\n        live=held;\n        after_mode=')
once('    if (!live || !out) return false;', '    if (!live || held || !out) return false;')
once('''        pbgl_shutdown();\n        live = false;\n        init_result = -102;''','''        if(duke_pbgl_shutdown_checked())live=false;else held=true;\n        init_result = -102;''')
once('    if (!live) return false;', '    if (!live || held) return false;')
# Generic query for final optional source path. Fixture test-only until actual validation.
s+='\nextern "C" bool port_xbox_gl1_dual_can_close(void){return !held&&duke_pbkit_dual_can_close()!=0;}\n'
once('    pbgl_swap_buffers();','    if(!duke_pbgl_swap_buffers_checked()){held=true;at_present=port_xbox_gl1_free_pages();publish(4,GL_NO_ERROR,nullptr,&submitted,before,pb_get_vbl_counter());return false;}')
a='''    pbgl_shutdown();
    live = false;
    port_xbox_frame_sync''';once(a,'''    if(!duke_pbgl_shutdown_checked()){held=true;at_present=port_xbox_gl1_free_pages();publish(4,GL_NO_ERROR,nullptr,nullptr,0,0);return;}
    live = false;
    port_xbox_frame_sync''')
if game_display:
 once('    if (!XVideoSetMode(width, height, 32, REFRESH_DEFAULT)) {','    if (!duke_pbkit_color_request(width==640&&height==480?2u:3u)) {\n        init_result=-103;\n        publish(4,GL_NO_ERROR,nullptr,nullptr,0,0);\n        return false;\n    }\n    if (!XVideoSetMode(width, height, 32, REFRESH_DEFAULT)) {')
(out/'xbox_pbgl_display.cpp').write_text(s)
for f in out.iterdir():print(f.name,hashlib.sha256(f.read_bytes()).hexdigest())
