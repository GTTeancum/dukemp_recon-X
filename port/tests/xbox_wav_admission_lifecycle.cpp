// Detached ordinary application WAV-only lifecycle; synthetic nonmusical scalars.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <SDL.h>
#include <stdint.h>
#include <string.h>
#include "port.h"
#include "xbox_audio_receipt.h"
#include "xbox_audio_threads.h"
#include "xbox_audio_cache_split.h"
#include "xbox_sdl_audio_thread_trace.h"
#include "xbox_audio_admission.h"
#include <limits.h>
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
 port_xbox_sdl_audio_thread_receipt_t sdk;
 Driver driver;
};
struct Cycle {
 uint32_t phase,checks,hold,device;
 uint32_t callbacks,frames,nonzero,clip_count,first_nonzero,second_nonzero,mute_nonzero;
 uint32_t shared_bytes,one_voice_bytes,empty_bytes;
 Point before,after,idle;
};
struct Receipt {uint32_t magic[4],version,size,sequence,status,cycle; Cycle row[2];};
static_assert(sizeof(Point)==556&&sizeof(Cycle)==1724&&sizeof(Receipt)==3484,"receipt ABI");
extern "C" {alignas(16) volatile Receipt duke_wav_audio_lifecycle_receipt={
 {0x454b5544,0x56415750,0x3146494c,0x54504352},1,sizeof(Receipt),0,0,0,{}
};}
static uint32_t seq;
static void publish(unsigned i,const Cycle&r,uint32_t status) {
 auto&p=duke_wav_audio_lifecycle_receipt;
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
 copy(p.sdk,duke_xbox_sdl_audio_thread_receipt);
 copy(p.driver,duke_sdl_audio_device_trace);
 return !(p.mix.sequence&1)&&!(p.worker.sequence&1)&&!(p.sdk.sequence&1)&&p.driver.version==1&&p.driver.size==128;
}
static bool exact(const port_xbox_audio_receipt_t&a) {
 return a.device&&a.rate==48000&&a.format==AUDIO_S16LSB&&a.channels==2&&a.block_samples==1024;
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
 D(play_device_return)==w&&w>=calls&&p>w&&p-w==1;
#undef D
}
static bool done(const Point&a,const Point&b) {
 if(b.initialized||!b.none||b.app.device||b.app.rate||b.app.format||b.app.channels||
 b.app.block_samples||b.app.nonzero_samples!=8||b.app.callbacks<32||b.app.callbacks>4096||
 b.app.frames!=1024u*b.app.callbacks)return false;
 const auto&m=b.mix;const auto&n=a.mix;const auto&w=b.worker;const auto&v=a.worker;
 const auto&s=b.sdk;const auto&t=a.sdk;
 const unsigned c=b.app.callbacks;
 return identity(m,1,MIX_RETURN)&&identity(w,2,WORK_EXIT)&&m.thread_id!=w.thread_id&&
 m.stack_size==131072&&w.stack_size==262144&&
 m.entered-n.entered==c&&m.returned-n.returned==c&&m.frames-n.frames==1024u*c&&
 m.work_started-n.work_started==2u*c&&m.work_returned-n.work_returned==2u*c&&
 m.auxiliary-n.auxiliary==c&&w.entered-v.entered==1&&w.returned-v.returned==1&&
 w.work_started-v.work_started>0&&
 w.work_started-v.work_started==w.work_returned-v.work_returned&&
 w.work_started-v.work_started==w.auxiliary-v.auxiliary&&
 w.lock_started-v.lock_started==w.lock_returned-v.lock_returned&&
 w.wait_started-v.wait_started==w.wait_returned-v.wait_returned&&
 w.decode_started==v.decode_started&&w.decode_returned==v.decode_returned&&w.frames==v.frames&&
 !w.cache_bytes&&w.cache_peak==2048&&
 s.version==1&&s.size==128&&s.phase==SDL_AUDIO_TRACE_EXIT&&s.device!=0&&
 s.thread_id==m.thread_id&&s.stack_valid==1&&s.stack_size==131072&&
 s.stack_base-s.stack_limit==131072&&s.stack_local>=s.stack_limit&&s.stack_local<s.stack_base&&
 s.epochs-t.epochs==1&&s.entered-t.entered==1&&s.returned-t.returned==1&&
 s.callback_begin-t.callback_begin==c&&s.callback_return-t.callback_return==c&&s.dropped==t.dropped&&
 s.lock_begin-t.lock_begin==s.lock_return-t.lock_return&&
 s.play_begin-t.play_begin==s.play_return-t.play_return&&
 s.wait_begin-t.wait_begin==s.wait_return-t.wait_return&&
 s.getbuf_begin-t.getbuf_begin==s.getbuf_return-t.getbuf_return&&
 s.play_return-t.play_return==b.driver.play_device_return-a.driver.play_device_return&&
 s.wait_return-t.wait_return==b.driver.wait_success-a.driver.wait_success&&
 s.getbuf_return-t.getbuf_return==b.driver.getbuf-a.driver.getbuf&&closed(a.driver,b.driver,c);
}
static void put16(unsigned char*p,uint32_t x){p[0]=x&255;p[1]=(x>>8)&255;}
static void put32(unsigned char*p,uint32_t x){put16(p,x);put16(p+2,x>>16);}
static unsigned char wav[44+2048],unchanged[44+2048];
static void make_wav() {
 memset(wav,0,sizeof(wav));memcpy(wav,"RIFF",4);put32(wav+4,36+2048);
 memcpy(wav+8,"WAVEfmt ",8);put32(wav+16,16);
 put16(wav+20,1);put16(wav+22,1);put32(wav+24,48000);
 put32(wav+28,96000);put16(wav+32,2);put16(wav+34,16);
 memcpy(wav+36,"data",4);put32(wav+40,2048);
 // Same two nonmusical scalar pulses as the qualified app-sustain probe.
 put16(wav+44,256);put16(wav+46,(uint16_t)-256);
 memcpy(unchanged,wav,sizeof(wav));
}
static bool live_app(port_xbox_audio_receipt_t&a,unsigned device) {
 port_xbox_audio_receipt(&a);
 return exact(a)&&a.device==device&&a.callbacks<=4096&&a.frames==1024u*a.callbacks;
}
static bool wait_cache(unsigned device,unsigned voices,unsigned bytes,uint32_t&observed) {
 const uint32_t begin=GetTickCount();
 for(unsigned spin=0;spin<500&&GetTickCount()-begin<5000;++spin) {
  port_xbox_audio_cache_split_t r={};
  SDL_LockAudioDevice(device); // actual worker's same lock; metadata only
  copy(r,duke_xbox_audio_cache_split_receipt);
  SDL_UnlockAudioDevice(device);
  const unsigned owners=bytes?1u:0u;
  if(r.sequence&&!(r.sequence&1)&&r.valid==1&&!r.invalid&&!r.overflow&&
     r.accounted==bytes&&r.kept==bytes&&r.decoded_only==bytes&&
     !r.eligible&&!r.referenced&&!r.encoded_copy_bytes&&!r.private_ring_bytes&&
     r.shared_sound_count==owners&&r.decoded_only_count==owners&&
     r.voice_count==voices&&r.shared_voice_count==voices&&!r.playing_shared&&
     !r.ring_voice_count&&!r.allocated_ring_count) {observed=r.kept;return true;}
  Sleep(10);
 }
 return false;
}
static bool finite(port_voice_t*v,unsigned device,bool mute,uint32_t&count) {
 port_xbox_audio_receipt_t a={},b={};
 port_sound_silence(mute);
 if(!live_app(a,device))return false;
 port_voice_gain(v,1.f,1.f);port_voice_play(v,true,false);
 const uint32_t begin=GetTickCount();
 for(unsigned spin=0;port_voice_playing(v);++spin) {
  if(spin>=500||GetTickCount()-begin>=5000)return false;
  Sleep(10);
 }
 // Finished is posted by the genuine mixer; snapshot waits for its callback
 // lock, not merely the immediately returned requested voice position.
 if(!live_app(b,device)||b.callbacks<=a.callbacks||b.nonzero_samples<a.nonzero_samples)return false;
 int rate=0,frames=0,pos=0;port_voice_info(v,&rate,&frames,&pos);
 count=b.nonzero_samples-a.nonzero_samples;
 return rate==48000&&frames==1024&&pos==1024&&count==(mute?0u:4u);
}
static bool admission_counts(unsigned cycle,bool queued) {
 port_xbox_audio_admission_receipt_t r={};
 copy(r,duke_xbox_audio_admission_receipt);
 const unsigned q=cycle+(queued?1u:0u),total=5u*cycle+4u+(queued?1u:0u);
 return r.magic[0]==0x454b5544&&r.magic[1]==0x4d444141&&r.magic[2]==0x314c4758&&r.magic[3]==0x54504352&&
        r.version==1&&r.size==76&&r.sequence==2u*total&&r.returns==total&&
        r.owner_tid==GetCurrentThreadId()&&!r.omitted&&
        r.counts[0]==3u*(cycle+1u)&&r.counts[1]==cycle+1u&&
        !r.counts[2]&&!r.counts[3]&&!r.counts[4]&&r.counts[5]==q&&
        r.last_status==(queued?AUDIO_ADMISSION_SOUND_QUEUED:AUDIO_ADMISSION_NO_DEVICE)&&
        r.last_failure==AUDIO_ADMISSION_NO_DEVICE&&r.last_failure_return==5u*cycle+4u;
}
int main(){
 make_wav();
 for(unsigned i=0;i<2;++i){
  Cycle r={};
  if(!check(r,point(r.before)&&!r.before.initialized&&r.before.none&&!r.before.app.device))hold(i,r,1);
  if(!check(r,!port_sound_new(nullptr,1)&&!port_sound_new(wav,0)&&
       !port_sound_new(wav,INT_MAX)&&!port_sound_new(wav,sizeof(wav))&&
       admission_counts(i,false)))hold(i,r,17);
  r.phase=1;publish(i,r,0);
  if(!check(r,port_sound_open(44100)==nullptr&&!strcmp(port_sound_driver(),"xbox")))hold(i,r,2);
  port_xbox_audio_receipt_t a={};port_xbox_audio_receipt(&a);r.device=a.device;
  if(!check(r,exact(a)&&!a.nonzero_samples))hold(i,r,3);
  port_sound_silence(false);
  port_sound_t*s=port_sound_new(wav,sizeof(wav));
  if(!check(r,s!=nullptr&&!memcmp(wav,unchanged,sizeof(wav))&&admission_counts(i,true)))hold(i,r,4);
  port_voice_t*v1=port_voice_new(s),*v2=port_voice_new(s);
  if(!check(r,v1&&v2&&v1!=v2))hold(i,r,5);
  // Both live voices retain the sound after the ordinary source gives it back.
  port_sound_delete(s);
  if(!check(r,wait_cache(r.device,2,2048,r.shared_bytes)))hold(i,r,6);
  r.phase=2;publish(i,r,0);
  if(!check(r,finite(v1,r.device,false,r.first_nonzero)))hold(i,r,7);
  ++r.clip_count;port_voice_delete(v1);
  if(!check(r,wait_cache(r.device,1,2048,r.one_voice_bytes)))hold(i,r,8);
  if(!check(r,finite(v2,r.device,false,r.second_nonzero)))hold(i,r,9);
  ++r.clip_count;
  // Normal play-after-ended reopens the position; mute changes output only.
  if(!check(r,finite(v2,r.device,true,r.mute_nonzero)))hold(i,r,10);
  ++r.clip_count;port_voice_delete(v2);
  if(!check(r,wait_cache(r.device,0,0,r.empty_bytes)))hold(i,r,11);
  port_sound_silence(false);
  const uint32_t begin=GetTickCount();
  for(unsigned spin=0;;++spin){
   if(!live_app(a,r.device)||a.nonzero_samples!=8)hold(i,r,12);
   if(a.callbacks>=32)break;
   if(spin>=500||GetTickCount()-begin>=5000)hold(i,r,13);
   Sleep(10);
  }
  r.callbacks=a.callbacks;r.frames=a.frames;r.nonzero=a.nonzero_samples;
  if(!check(r,a.callbacks>=32&&!memcmp(wav,unchanged,sizeof(wav))))hold(i,r,14);
  r.phase=3;publish(i,r,0);port_sound_close(); // real worker+SDK join and release
  if(!check(r,point(r.after)&&done(r.before,r.after)))hold(i,r,15);
  r.phase=4;publish(i,r,0);port_sound_close();Sleep(100);
  if(!check(r,point(r.idle)&&!r.idle.initialized&&r.idle.none&&
      !memcmp(&r.after.app,&r.idle.app,sizeof(r.idle.app))&&
      !memcmp(&r.after.mix,&r.idle.mix,sizeof(r.idle.mix))&&
      !memcmp(&r.after.worker,&r.idle.worker,sizeof(r.idle.worker))&&
      !memcmp(&r.after.sdk,&r.idle.sdk,sizeof(r.idle.sdk))&&
      !memcmp(&r.after.driver,&r.idle.driver,sizeof(r.idle.driver))))hold(i,r,16);
  r.phase=5;publish(i,r,i==1?1u:0u);
 }
 for(;;)Sleep(100);
}
