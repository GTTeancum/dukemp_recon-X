// Standalone, test-only include appended to a private verified sdl_sound.cpp
// copy. It exercises the ordinary production CPU mix function on actual SDL
// threads; it never opens an audio device or submits any data to the HAL.
#if !defined(DUKEMP_XBOX) || !defined(DUKEMP_XBOX_AUDIO_THREAD_TRACE)
#error Native mixer stack probe needs target and existing thread receipt
#endif

namespace stack_probe {
enum { FRAMES=1024, WORDS=FRAMES*2, LIMIT=32 };
struct row_t {
    uint32_t requested,before,owned,after,tid,lower,upper,min_sample,stack_bytes;
    uint32_t checks,calls,frames,comparisons,posts,entered,returned,status,hold;
};
struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,hold;
    row_t row[2];
    uint32_t selector_checks,selector_hold;
};
static_assert(sizeof(receipt_t)==192,"stack probe receipt");
}
extern "C" {
alignas(16) volatile stack_probe::receipt_t duke_mixer_stack_probe={
    {0x454b5544,0x43415453,0x31584d4b,0x54504352},1,sizeof(stack_probe::receipt_t),
    0,0,0,0,{},0,0
};
}

namespace stack_probe {
static SDL_sem *ready,*release_worker;
static bool worker_live; // main-owned, true until actual SDL_WaitThread returns
static port_voice_t tv[LIMIT];
static port_sound_t ts;
static Sint16 source[FRAMES*2*2];
static struct alignas(16) {
    uint32_t before[4];Sint16 words[WORDS];uint32_t after[4];
} native;
static constexpr uint32_t guard=0x4653544bu;

static bool check(volatile row_t &r,bool yes) {
    if (yes) { ++r.checks;return true; }
    if(!r.hold)r.hold=r.checks+1;
    return false;
}
static bool pages(uint32_t &value) {
    MM_STATISTICS s={};s.Length=sizeof(s);
    if(!NT_SUCCESS(MmQueryStatistics(&s))||!s.TotalPhysicalPages||
       s.AvailablePages>s.TotalPhysicalPages)return false;
    value=s.AvailablePages;return true;
}
static bool sample(volatile row_t &r,uintptr_t marker) {
    if(marker<r.lower||marker>=r.upper)return false;
    if(!r.min_sample||marker<r.min_sample)r.min_sample=(uint32_t)marker;
    return true;
}
enum mode_t { MONO,STEREO,RING,UNDERFLOW,SILENT,END,SATURATION,RAMP,CASES };
static void prepare(mode_t mode) {
    SDL_memset(tv,0,sizeof(tv));ts={};
    const bool stereo=mode==STEREO;
    const int n=mode==SATURATION?LIMIT:1;
    const int frames=mode==END?2:FRAMES*2;
    ts.channels=stereo?2:1;ts.rate=48000;ts.frames=ts.length=mode==RING?FRAMES:frames;
    ts.all={nullptr,source,frames,0,mode==UNDERFLOW?0:frames};
    for(int i=0;i<frames;++i) {
        if(stereo){source[i*2]=2000;source[i*2+1]=-2000;}
        else source[i]=(Sint16)(mode==SATURATION?2000:mode==RAMP?1024:1000);
    }
    for(int i=0;i<n;++i) {
        port_voice_t &v=tv[i];
        v.next=i+1<n?&tv[i+1]:nullptr;
        v.sound=&ts;v.from=&ts.all;v.playing=true;v.step=stereo?0.5f:1.f;
        v.part=1.f;v.turn=9;
        v.gain[0]=v.gain[1]=stereo?0.5f:1.f;
        v.now[0]=v.now[1]=mode==RAMP?0.f:v.gain[0];
        if(mode==RING) {
            v.loop=true;v.own={nullptr,source,FRAMES*2,0,FRAMES*2};v.from=&v.own;
        }
    }
    voices=&tv[0];SDL_SetAtomicInt(&silent,mode==SILENT?1:0);
}
static Sint16 expected(mode_t mode,int frame,int side) {
    if(frame==0||mode==SILENT||mode==UNDERFLOW)return 0;
    if(mode==STEREO) {
        const int a=frame==1?500:1000;return (Sint16)(side?-a:a);
    }
    if(mode==END)return frame<=2?1000:0;
    if(mode==SATURATION)return 32767;
    if(mode==RAMP)return (Sint16)(frame<512?2*(frame+1):1024);
    return 1000;
}
static bool one(volatile row_t &r,mode_t mode) {
    prepare(mode);
    for(unsigned i=0;i<4;++i)native.before[i]=native.after[i]=guard;
    SDL_memset(native.words,0xa5,sizeof(native.words));
    const uint32_t enter=duke_xbox_mix_thread_receipt.entered;
    const uint32_t returned=duke_xbox_mix_thread_receipt.returned;
    mix(nullptr,(Uint8*)native.words,sizeof(native.words)); // detached real CPU callback
    ++r.calls;r.frames+=FRAMES;
    const auto &t=duke_xbox_mix_thread_receipt;
    if(!check(r,t.entered==enter+1&&t.returned==returned+1&&t.phase==MIX_RETURN&&
       t.thread_id==r.tid&&t.stack_limit==r.lower&&t.stack_base==r.upper&&
       t.stack_size==r.stack_bytes&&t.stack_valid&&sample(r,t.stack_local)))return false;
    r.entered++;r.returned++;
    for(unsigned i=0;i<4;++i)if(!check(r,native.before[i]==guard&&native.after[i]==guard))return false;
    for(int i=0;i<FRAMES;++i)for(int s=0;s<2;++s) {
        if(native.words[i*2+s]!=expected(mode,i,s))return check(r,false);
        ++r.comparisons;
    }
    ++r.checks;
    if(!check(r,SDL_SemTryWait(wake)==0&&SDL_SemTryWait(wake)==SDL_MUTEX_TIMEDOUT))return false;
    ++r.posts;
    const int pos=mode==STEREO?FRAMES/2:mode==UNDERFLOW?0:mode==END?2:FRAMES;
    const int published=mode==RING?0:pos;
    const int count=mode==SATURATION?LIMIT:1;
    for(int i=0;i<count;++i) {
        port_voice_t &v=tv[i];
        if(!check(r,v.position==pos&&SDL_AtomicGet(&v.at)==published&&
           v.playing==(mode!=END)&&SDL_AtomicGet(&v.finished)==(mode==END?9:0)))return false;
    }
    voices=nullptr;SDL_SetAtomicInt(&silent,0);
    return true;
}
static int SDLCALL worker(void *arg) {
    volatile row_t &r=*static_cast<volatile row_t*>(arg);
    const PKTHREAD th=KeGetCurrentThread();
    uint32_t local=0;
    r.tid=GetCurrentThreadId();r.lower=th?(uint32_t)(uintptr_t)th->StackLimit:0;
    r.upper=th?(uint32_t)(uintptr_t)th->StackBase:0;
    r.stack_bytes=r.upper>r.lower?r.upper-r.lower:0;
    bool ok=check(r,r.tid&&r.stack_bytes==r.requested&&sample(r,(uintptr_t)&local));
    if(ok) {
        for(int i=0;ok&&i<CASES;++i)ok=one(r,(mode_t)i);
        // Repeating the same mature callback on this same native thread
        // measures actual source calls; no SDK/device progress is invented.
        for(int i=0;ok&&i<32;++i)ok=one(r,SATURATION);
    }
    voices=nullptr;SDL_SetAtomicInt(&silent,0);
    if(!check(r,r.min_sample>=r.lower+128*1024u))ok=false;
    r.status=ok?1:2;
    if(SDL_SemPost(ready)!=0)return 2;
    if(SDL_SemWait(release_worker)!=0)return 2;
    return ok?0:1;
}

// Only a different function identity for the selector negative control;
// it is never invoked and is not an audio driver or fabricated callback event.
static void SDLCALL unrelated(void *,Uint8 *,int) {}
static bool selector_controls(volatile receipt_t &r) {
    SDL_AudioSpec request={},device={};
    request.freq=48000;request.format=AUDIO_S16LSB;request.channels=2;
    request.samples=1024;request.size=4096;request.callback=mix;
    device=request;
    auto test=[&](size_t original,int capture,int stream,const SDL_AudioSpec *a,
                  const SDL_AudioSpec *b,size_t want) {
        if(port_xbox_sdl_audio_stack_size(original,capture,stream,a,b)!=want) {
            if(!r.selector_hold)r.selector_hold=r.selector_checks+1;
            return false;
        }
        ++r.selector_checks;return true;
    };
    if(!test(0,0,0,&request,&device,256u<<10) ||
       !test(64u<<10,0,0,&request,&device,64u<<10) ||
       !test(2u<<20,0,0,&request,&device,2u<<20) ||
       !test(0,1,0,&request,&device,0) ||
       !test(0,0,1,&request,&device,0))return false;
    SDL_AudioSpec wrong=request;
    int local=0;wrong.userdata=&local;
    if(!test(0,0,0,&wrong,&device,0))return false;
    wrong=request;wrong.callback=unrelated;
    if(!test(0,0,0,&wrong,&device,0))return false;
    wrong=request;wrong.callback=nullptr;
    if(!test(0,0,0,&wrong,&device,0)||
       !test(0,0,0,nullptr,&device,0)||
       !test(0,0,0,&request,nullptr,0)||
       !test(0,0,0,nullptr,nullptr,0))return false;
    for(unsigned which=0;which<2;++which)for(unsigned field=0;field<5;++field) {
        wrong=which?device:request;
        switch(field) {
        case 0:wrong.freq=44100;break;
        case 1:wrong.format=AUDIO_S16MSB;break;
        case 2:wrong.channels=1;break;
        case 3:wrong.samples=512;break;
        default:wrong.size=4092;break;
        }
        if(!test(0,0,0,which?&request:&wrong,which?&wrong:&device,0))return false;
    }
    return r.selector_checks==21;
}

static bool cycle(volatile row_t &r,uint32_t size) {
    r.requested=size;
    uint32_t n=0;if(!pages(n))return false;r.before=n;
    SDL_Thread *t=SDL_CreateThreadWithStackSize(worker,"mixer-cpu-stack",size,(void*)&r);
    if(!t)return false;
    worker_live=true;
    // Worker remains genuinely live on its stack while main observes pages.
    if(SDL_SemWaitTimeout(ready,10000)!=0)return false;
    const bool observed=pages(n);r.owned=observed?n:0;
    if(SDL_SemPost(release_worker)!=0)return false;
    int status=-1;SDL_WaitThread(t,&status);worker_live=false;
    const bool freed=pages(n);r.after=freed?n:0;
    return observed&&freed&&status==0&&r.status==1&&r.calls==40&&
        r.entered==40&&r.returned==40&&r.frames==40960&&r.comparisons==81920&&r.posts==40;
}
} // namespace stack_probe

// Existing optional platform unit refers to these engine-owned globals;
 // the detached harness owns only their legitimate unused null state.
unsigned int (*port_work)(void (*)(void *),void*,const char*);
void (*port_aside)(void (*)());

int main() {
    using namespace stack_probe;
    auto&r=duke_mixer_stack_probe;__atomic_store_n(&r.sequence,1,__ATOMIC_SEQ_CST);
    bool ok=output==0&&thread==nullptr&&wake==nullptr&&voices==nullptr&&sounds==nullptr&&
            kept==0&&!port_trace_on&&SDL_Init(0)==0;
    if(ok)++r.checks;else r.hold=1;
    if(ok) {
        ok=selector_controls(r);
        if(!ok)r.hold=5;
    }
    if(ok) {
        wake=SDL_CreateSemaphore(0);ready=SDL_CreateSemaphore(0);release_worker=SDL_CreateSemaphore(0);
        ok=wake&&ready&&release_worker;
        if(ok)++r.checks;else r.hold=2;
    }
    if(ok) {
        ok=cycle(r.row[0],512u<<10);
        if(ok)++r.checks;else r.hold=3;
    }
    if(ok) {
        ok=cycle(r.row[1],256u<<10);
        if(ok)++r.checks;else r.hold=4;
    }
    // Keep failed or timed-out worker-owned state intact for diagnosis.
    if(ok) {
        SDL_DestroySemaphore(wake);SDL_DestroySemaphore(ready);SDL_DestroySemaphore(release_worker);
        wake=nullptr;ready=release_worker=nullptr;SDL_Quit();
    }
    r.status=ok?1:2;
    // A timed-out worker may still write its row: never publish false terminal stability.
    if(!worker_live)__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
