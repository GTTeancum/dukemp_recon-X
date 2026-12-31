// Detached owner-only audio lifecycle fixture. No voices, media, or decoder input.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <SDL.h>
#include <stdint.h>
#include <string.h>
#include "port.h"
#include "xbox_audio_receipt.h"
#include "xbox_audio_threads.h"
unsigned int (*port_work)(void (*)(void *),void*,const char*);
void (*port_aside)(void (*)());
struct Driver {
 uint32_t magic[4],version,size,open_enter,hidden_alloc,sem_created,hal_init_return,
 buffers_allocated,buffer_alloc_failure,buffer_bytes,prequeued,play_return,open_return,
 hal_callback_enter,post_success,post_failure,wait_enter,wait_return,wait_success,wait_failure,
 getbuf,play_device_return,close_enter,close_return,last_post_result,last_wait_result,
 last_next_buffer,buffers_released,sem_destroyed;
};
static_assert(sizeof(Driver)==128,"driver ABI");
extern "C" volatile Driver duke_sdl_audio_device_trace;
struct Point {
 uint32_t pages,initialized,none;
 port_xbox_audio_receipt_t app;
 port_xbox_audio_thread_receipt_t mix,worker;
 Driver driver;
};
struct Cycle {
 uint32_t phase,checks,hold,invalid_ok,duplicate_ok,device;
 uint32_t callbacks,frames,nonzero;
 Point before,after,idle;
};
struct Receipt {uint32_t magic[4],version,size,sequence,status,cycle; Cycle row[2];};
static_assert(sizeof(Point)==428&&sizeof(Cycle)==1320&&sizeof(Receipt)==2676,"receipt ABI");
extern "C" {alignas(16) volatile Receipt duke_empty_audio_lifecycle_receipt={
 {0x454b5544,0x4d504d45,0x3146494c,0x54504352},1,sizeof(Receipt),0,0,0,{}
};}
static uint32_t seq;
static void publish(unsigned i,const Cycle&r,uint32_t status) {
 auto&p=duke_empty_audio_lifecycle_receipt;
 __atomic_store_n(&p.sequence,++seq,__ATOMIC_SEQ_CST);
 p.cycle=i+1;
 const unsigned char*s=reinterpret_cast<const unsigned char*>(&r);
 volatile unsigned char*d=reinterpret_cast<volatile unsigned char*>(&p.row[i]);
 for(unsigned j=0;j<sizeof(r);++j)d[j]=s[j];
 p.status=status;__atomic_store_n(&p.sequence,++seq,__ATOMIC_RELEASE);
}
[[noreturn]] static void hold(unsigned i,Cycle&r,uint32_t why) {
 r.hold=why;publish(i,r,2);for(;;)Sleep(100);
}
static bool check(Cycle&r,bool ok){if(ok)++r.checks;return ok;}
// Only copy thread and driver records when closed: their actual writers have
// returned and joined. Never sample a live multiword thread record here.
template<class T> static void copy(T&out,const volatile T&in) {
 auto*d=reinterpret_cast<unsigned char*>(&out);
 auto*s=reinterpret_cast<const volatile unsigned char*>(&in);
 for(unsigned i=0;i<sizeof(T);++i)d[i]=s[i];
}
static bool point(Point&p) {
 MM_STATISTICS m={};m.Length=sizeof(m);
 if(MmQueryStatistics(&m)!=0||!m.TotalPhysicalPages||m.AvailablePages>m.TotalPhysicalPages)return false;
 p.pages=m.AvailablePages;p.initialized=!!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO);
 p.none=!strcmp(port_sound_driver(),"none");port_xbox_audio_receipt(&p.app);
 copy(p.mix,duke_xbox_mix_thread_receipt);copy(p.worker,duke_xbox_decoder_thread_receipt);
 copy(p.driver,duke_sdl_audio_device_trace);
 return !(p.mix.sequence&1)&&!(p.worker.sequence&1)&&p.driver.version==1&&p.driver.size==128;
}
static bool exact(const port_xbox_audio_receipt_t&a) {
 return a.device&&a.rate==48000&&a.format==AUDIO_S16LSB&&a.channels==2&&a.block_samples==1024&&
 !a.nonzero_samples;
}
static bool identity(const port_xbox_audio_thread_receipt_t&r,unsigned role,unsigned phase) {
 return r.version==1&&r.size==128&&r.role==role&&r.phase==phase&&r.stack_valid==1&&
 r.thread_id&&r.stack_base>r.stack_limit&&r.stack_local>=r.stack_limit&&r.stack_local<r.stack_base&&
 r.stack_size==r.stack_base-r.stack_limit;
}
static bool closed(const Driver&a,const Driver&b,unsigned calls) {
#define D(f) (b.f-a.f)
 if(D(open_enter)!=1||D(hidden_alloc)!=1||D(sem_created)!=1||D(hal_init_return)!=1||
 D(buffers_allocated)!=2||D(buffer_alloc_failure)!=0||b.buffer_bytes!=4096||D(prequeued)!=1||
 D(play_return)!=1||D(open_return)!=1||D(close_enter)!=1||D(close_return)!=1||
 D(buffers_released)!=2||D(sem_destroyed)!=1||D(post_failure)||D(wait_failure)||
 b.last_post_result||b.last_wait_result||b.last_next_buffer>1)return false;
 const auto p=D(post_success),w=D(wait_success);
 return D(hal_callback_enter)==p&&D(wait_enter)==w&&D(wait_return)==w&&D(getbuf)==w&&
 D(play_device_return)==w&&w>=calls&&p>=w&&p-w<=1;
#undef D
}
static bool done(const Point&a,const Point&b) {
 if(b.initialized||!b.none||b.app.device||b.app.rate||b.app.format||b.app.channels||
 b.app.block_samples||b.app.nonzero_samples||b.app.callbacks<32||b.app.callbacks>4096||
 b.app.frames!=1024u*b.app.callbacks)return false;
 const auto&m=b.mix;const auto&n=a.mix;const auto&w=b.worker;const auto&v=a.worker;
 const unsigned c=b.app.callbacks;
 return identity(m,1,MIX_RETURN)&&identity(w,2,WORK_EXIT)&&m.thread_id!=w.thread_id&&
 m.stack_size==262144&&w.stack_size==262144&&
 m.entered-n.entered==c&&m.returned-n.returned==c&&m.frames-n.frames==1024u*c&&
 m.work_started-n.work_started==2u*c&&m.work_returned-n.work_returned==2u*c&&
 m.auxiliary-n.auxiliary==c&&w.entered-v.entered==1&&w.returned-v.returned==1&&
 w.work_started-v.work_started>0&&
 w.work_started-v.work_started==w.work_returned-v.work_returned&&
 w.work_started-v.work_started==w.auxiliary-v.auxiliary&&
 w.lock_started-v.lock_started==w.lock_returned-v.lock_returned&&
 w.wait_started-v.wait_started==w.wait_returned-v.wait_returned&&
 w.decode_started==v.decode_started&&w.decode_returned==v.decode_returned&&w.frames==v.frames&&
 !w.cache_bytes&&!w.cache_peak&&closed(a.driver,b.driver,c);
}
int main(){
 for(unsigned i=0;i<2;++i){
  Cycle r={};
  if(!check(r,point(r.before)&&!r.before.initialized&&r.before.none&&!r.before.app.device))hold(i,r,1);
  r.phase=1;publish(i,r,0);
  r.invalid_ok=port_sound_open(0)!=nullptr;
  if(!check(r,r.invalid_ok&&!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)&&!strcmp(port_sound_driver(),"none")))hold(i,r,2);
  port_sound_close(); // already closed, no extra ownership
  r.phase=2;publish(i,r,0);
  if(!check(r,port_sound_open(44100)==nullptr&&!strcmp(port_sound_driver(),"xbox")))hold(i,r,3);
  port_xbox_audio_receipt_t a={};port_xbox_audio_receipt(&a);r.device=a.device;
  if(!check(r,exact(a)))hold(i,r,4);
  r.duplicate_ok=port_sound_open(48000)==nullptr;port_xbox_audio_receipt(&a);
  if(!check(r,r.duplicate_ok&&exact(a)&&a.device==r.device))hold(i,r,5);
  r.phase=3;publish(i,r,0);
  const uint32_t begin=GetTickCount();
  for(unsigned spin=0;;++spin){
   port_xbox_audio_receipt(&a);r.callbacks=a.callbacks;r.frames=a.frames;r.nonzero=a.nonzero_samples;
   if(!exact(a)||a.device!=r.device||a.callbacks>4096||a.frames!=1024u*a.callbacks)hold(i,r,6);
   publish(i,r,0);
   if(a.callbacks>=32)break;
   if(spin>=500||GetTickCount()-begin>=5000)hold(i,r,7);
   Sleep(10);
  }
  if(!check(r,a.callbacks>=32))hold(i,r,8);
  r.phase=4;publish(i,r,0);port_sound_close(); // genuine worker join, SDL join, sem release
  if(!check(r,point(r.after)&&done(r.before,r.after)))hold(i,r,9);
  r.phase=5;publish(i,r,0);port_sound_close();Sleep(100);
  if(!check(r,point(r.idle)&&!r.idle.initialized&&r.idle.none&&
      !memcmp(&r.after.app,&r.idle.app,sizeof(r.idle.app))&&
      !memcmp(&r.after.mix,&r.idle.mix,sizeof(r.idle.mix))&&
      !memcmp(&r.after.worker,&r.idle.worker,sizeof(r.idle.worker))&&
      !memcmp(&r.after.driver,&r.idle.driver,sizeof(r.idle.driver))))hold(i,r,10);
  r.phase=6;publish(i,r,i==1?1u:0u);
 }
 for(;;)Sleep(100);
}
