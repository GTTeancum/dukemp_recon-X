#!/usr/bin/env python3
"""Generate the opt-in display owner from the exact checked D16 source.
Ownership transfer after a successful ordinary present only; no render or
retirement behavior changes. Receipt contains numeric ownership measurements.
"""
import hashlib,pathlib,sys
if len(sys.argv)!=3: raise SystemExit('usage: INPUT OUTPUT')
a,b=map(pathlib.Path,sys.argv[1:]);s=a.read_text()
assert hashlib.sha256(s.encode()).hexdigest()=='1c4a6373c2335b8e6b086bf9206a18fd2bf009896862d4323e04ae1c8f3953ac'
def one(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new,1)
one('bool port_xbox_gl1_present(bool sync)\n{',r'''
extern "C" int duke_pbkit_hal_detach(void),duke_pbkit_hal_is_borrowed(void);
extern "C" uint32_t duke_hal_surface_owned_bytes(void);
struct HalTransferReceipt {
 uint32_t magic[4],version,size,sequence,status,mode,attempts,successes,
          width,height,surface_bytes,free_before,free_after,hal_before,
          hal_after,borrowed,close_count,closed_bytes,closed_free;
};
static_assert(sizeof(HalTransferReceipt)==88,"HAL transfer receipt ABI");
extern "C" { alignas(16) volatile HalTransferReceipt duke_hal_transfer_game={
 {0x454b5544,0x47544648,0x314c4758,0x54504352},1,sizeof(HalTransferReceipt)
}; }
static volatile HalTransferReceipt& ht=duke_hal_transfer_game;
static uint32_t ht_seq,ht_mode;
static void hal_transfer_present(const VIDEO_MODE& mode){
 if(ht_mode==mode_opens)return;
 ht_mode=mode_opens;
 if(!((mode.width==640&&mode.height==480)||(mode.width==1280&&mode.height==720))||mode.bpp!=32||mode.refresh!=60)return;
 __atomic_store_n(&ht.sequence,++ht_seq,__ATOMIC_SEQ_CST);
 ht.mode=mode_opens;++ht.attempts;ht.width=mode.width;ht.height=mode.height;
 ht.surface_bytes=mode.width*mode.height*4u;
 ht.closed_bytes=0;ht.closed_free=0;
 ht.hal_before=duke_hal_surface_owned_bytes();ht.free_before=port_xbox_gl1_free_pages();
 const bool ok=duke_pbkit_hal_detach()!=0;
 ht.free_after=port_xbox_gl1_free_pages();ht.hal_after=duke_hal_surface_owned_bytes();
 ht.borrowed=duke_pbkit_hal_is_borrowed()!=0;
 ht.status=ok?1:2;
 if(ok)++ht.successes;
 at_present=ht.free_after;
 __atomic_store_n(&ht.sequence,++ht_seq,__ATOMIC_RELEASE);
}
static void hal_transfer_closed(){
 if(ht.mode!=mode_opens||!ht.borrowed)return;
 __atomic_store_n(&ht.sequence,++ht_seq,__ATOMIC_SEQ_CST);
 ht.borrowed=duke_pbkit_hal_is_borrowed()!=0;ht.closed_bytes=duke_hal_surface_owned_bytes();
 ht.closed_free=port_xbox_gl1_free_pages();++ht.close_count;
 ht.status=!ht.borrowed&&ht.closed_bytes==2*ht.surface_bytes?3:4;
 __atomic_store_n(&ht.sequence,++ht_seq,__ATOMIC_RELEASE);
}

bool port_xbox_gl1_present(bool sync)
{''')
one('    ++presents;\n    publish(3,GL_NO_ERROR,&submitted,&next,before,after);','    ++presents;\n    hal_transfer_present(mode);\n    publish(3,GL_NO_ERROR,&submitted,&next,before,after);')
one('    live = false;\n    port_xbox_frame_sync(0.0f, false);','    hal_transfer_closed();\n    live = false;\n    port_xbox_frame_sync(0.0f, false);')
assert not b.exists();b.write_text(s)
print('PASS exact opt-in HAL display insertion',hashlib.sha256(s.encode()).hexdigest())
