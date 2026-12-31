#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <SDL_atomic.h>
constexpr unsigned N=2048,R=32,TOTAL=2*N;
static SDL_atomic_t adds={},cases={},sets={},race={};
static uint32_t tokens[TOTAL+1];
static void *ptrset,*ptrrace;
static volatile LONG ready=0,arrived[R]={},finished[R]={};
static HANDLE gate;
struct Worker {uint32_t id,error,loops,cas_retries,int_first_fail,ptr_first_fail,rounds,tid;
    unsigned adds[N],cases[N],sets[N],ptrs[N];};
static Worker workers[2];
struct Receipt {uint32_t magic[4],version,size,sequence,status,checks,hold,
    handles,ready_count,thread0,thread1,loops0,loops1,error0,error1,
    add_count,cas_count,set_count,ptr_count,cas_retries,forced_int_fail,
    forced_ptr_fail,rounds0,rounds1,elapsed,closed,barriers,ordered;};
static_assert(sizeof(Receipt)==124,"atomic fixture ABI");
extern "C" {alignas(16) volatile Receipt duke_sdl_atomic_fixture={{0x454b5544,0x4d4f5441,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_sdl_atomic_fixture;
static bool ck(bool ok){++r.checks;if(!ok){r.hold=r.checks;return false;}return true;}
static unsigned ptr_id(void*p){
    uintptr_t a=(uintptr_t)p,b=(uintptr_t)tokens;
    if(a<b||a-b>=sizeof(tokens)||(a-b)%sizeof(tokens[0]))return UINT32_MAX;
    return (unsigned)((a-b)/sizeof(tokens[0]));
}
static bool await(volatile LONG *p,LONG n){
    DWORD begin=GetTickCount();
    while(InterlockedCompareExchange(p,0,0)<n){
        if(GetTickCount()-begin>10000u)return false;
        Sleep(1);
    }
    return true;
}
static DWORD WINAPI worker(void*arg){
    Worker&w=*(Worker*)arg;
    w.tid=GetCurrentThreadId();
    InterlockedIncrement(&ready);
    if(WaitForSingleObject(gate,10000)!=WAIT_OBJECT_0){w.error=1;return w.error;}
    for(unsigned i=0;i<N;++i){
        int v=SDL_AtomicAdd(&adds,1);
        int now=SDL_AtomicGet(&adds);
        if(v<0||(unsigned)v>=TOTAL||now<v+1||(unsigned)now>TOTAL){w.error=2;return w.error;}
        w.adds[i]=(unsigned)v;
        unsigned tries=0;
        for(;;){
            v=SDL_AtomicGet(&cases);
            if(v<0||(unsigned)v>=TOTAL||++tries>100000u){w.error=3;return w.error;}
            if(SDL_AtomicCAS(&cases,v,v+1))break;
            ++w.cas_retries;
        }
        w.cases[i]=(unsigned)v;
        unsigned value=w.id*N+i+1;
        v=SDL_AtomicSet(&sets,(int)value);
        now=SDL_AtomicGet(&sets);
        if(v<0||(unsigned)v>TOTAL||now<=0||(unsigned)now>TOTAL){w.error=4;return w.error;}
        w.sets[i]=(unsigned)v;
        w.ptrs[i]=ptr_id(SDL_AtomicSetPtr(&ptrset,&tokens[value]));
        unsigned p=ptr_id(SDL_AtomicGetPtr(&ptrset));
        if(w.ptrs[i]>TOTAL||!p||p>TOTAL){w.error=5;return w.error;}
        ++w.loops;
        if((i&31u)==31u)Sleep(0);
    }
    // Both threads capture the same old values before either can attempt CAS.
    // One first attempt MUST fail each round for both int and pointer. The
    // losing thread then succeeds using the genuinely changed value.
    for(unsigned j=0;j<R;++j){
        int v=SDL_AtomicGet(&race);
        void *p=SDL_AtomicGetPtr(&ptrrace);
        if(v!=(int)(2*j)||p!=&tokens[0]){w.error=6;return w.error;}
        SDL_MemoryBarrierReleaseFunction();
        InterlockedIncrement(&arrived[j]);
        if(!await(&arrived[j],2)){w.error=7;return w.error;}
        SDL_MemoryBarrierAcquireFunction();
        if(!SDL_AtomicCAS(&race,v,v+1)){
            ++w.int_first_fail;
            if(SDL_AtomicGet(&race)!=v+1||!SDL_AtomicCAS(&race,v+1,v+2)){w.error=8;return w.error;}
        }
        if(!SDL_AtomicCASPtr(&ptrrace,p,&tokens[1])){
            ++w.ptr_first_fail;
            if(SDL_AtomicGetPtr(&ptrrace)!=&tokens[1]||!SDL_AtomicCASPtr(&ptrrace,&tokens[1],p)){w.error=9;return w.error;}
        }
        ++w.rounds;
        SDL_MemoryBarrierReleaseFunction();
        InterlockedIncrement(&finished[j]);
        if(!await(&finished[j],2)){w.error=10;return w.error;}
        SDL_MemoryBarrierAcquireFunction();
    }
    return 0;
}
static unsigned char seen[TOTAL+1];
static bool permutation(unsigned which,unsigned final,bool has_final){
    memset(seen,0,sizeof(seen));
    for(unsigned t=0;t<2;++t)for(unsigned i=0;i<N;++i){
        Worker&w=workers[t];
        unsigned x=which==0?w.adds[i]:which==1?w.cases[i]:which==2?w.sets[i]:w.ptrs[i];
        if(x>=TOTAL+(has_final?1u:0u)||seen[x])return false;
        seen[x]=1;
    }
    if(has_final){if(final>TOTAL||seen[final])return false;seen[final]=1;}
    for(unsigned i=0;i<TOTAL+(has_final?1u:0u);++i)if(!seen[i])return false;
    return true;
}
static bool run(){
    SDL_atomic_t a={};void*p=nullptr;
    if(!ck(SDL_AtomicGet(&a)==0)||!ck(SDL_AtomicSet(&a,17)==0)||
       !ck(!SDL_AtomicCAS(&a,16,8)&&SDL_AtomicGet(&a)==17)||
       !ck(SDL_AtomicCAS(&a,17,-4)&&SDL_AtomicGet(&a)==-4)||
       !ck(SDL_AtomicAdd(&a,7)==-4&&SDL_AtomicAdd(&a,-5)==3&&SDL_AtomicAdd(&a,0)==-2&&SDL_AtomicGet(&a)==-2)||
       !ck(SDL_AtomicSet(&a,0)==-2&&SDL_AtomicGet(&a)==0)||
       !ck(SDL_AtomicGetPtr(&p)==nullptr&&SDL_AtomicSetPtr(&p,&tokens[1])==nullptr)||
       !ck(!SDL_AtomicCASPtr(&p,nullptr,&tokens[2])&&SDL_AtomicGetPtr(&p)==&tokens[1])||
       !ck(SDL_AtomicCASPtr(&p,&tokens[1],&tokens[2])&&SDL_AtomicGetPtr(&p)==&tokens[2])||
       !ck(SDL_AtomicSetPtr(&p,nullptr)==&tokens[2]&&SDL_AtomicGetPtr(&p)==nullptr))return false;
    ptrset=ptrrace=&tokens[0];
    gate=CreateEventA(nullptr,TRUE,FALSE,nullptr);if(!ck(gate!=nullptr))return false;
    ++r.handles;
    HANDLE h[2]={};DWORD id[2]={};DWORD begin=GetTickCount();
    for(unsigned i=0;i<2;++i){workers[i].id=i;h[i]=CreateThread(nullptr,128*1024,worker,&workers[i],0,&id[i]);if(!ck(h[i]!=nullptr))return false;++r.handles;}
    if(!ck(await(&ready,2)))return false;
    r.ready_count=2;
    if(!ck(SetEvent(gate)!=FALSE))return false;
    // On timeout no cleanup of possibly live worker storage/handles.
    if(!ck(WaitForSingleObject(h[0],30000)==WAIT_OBJECT_0)||!ck(WaitForSingleObject(h[1],30000)==WAIT_OBJECT_0))return false;
    r.elapsed=GetTickCount()-begin;
    auto &w0=workers[0];auto&w1=workers[1];
    r.thread0=w0.tid;r.thread1=w1.tid;r.loops0=w0.loops;r.loops1=w1.loops;r.error0=w0.error;r.error1=w1.error;
    r.cas_retries=w0.cas_retries+w1.cas_retries;r.forced_int_fail=w0.int_first_fail+w1.int_first_fail;r.forced_ptr_fail=w0.ptr_first_fail+w1.ptr_first_fail;
    r.rounds0=w0.rounds;r.rounds1=w1.rounds;
    if(!ck(id[0]&&id[1]&&id[0]!=id[1]&&w0.tid==id[0]&&w1.tid==id[1])||
       !ck(!w0.error&&!w1.error&&w0.loops==N&&w1.loops==N&&w0.rounds==R&&w1.rounds==R)||
       !ck(SDL_AtomicGet(&adds)==(int)TOTAL&&permutation(0,0u,false))||
       !ck(SDL_AtomicGet(&cases)==(int)TOTAL&&permutation(1,0u,false))||
       !ck(permutation(2,(unsigned)SDL_AtomicGet(&sets),true))||
       !ck(permutation(3,ptr_id(SDL_AtomicGetPtr(&ptrset)),true))||
       !ck(SDL_AtomicGet(&race)==(int)(2*R)&&SDL_AtomicGetPtr(&ptrrace)==&tokens[0]&&r.forced_int_fail==R&&r.forced_ptr_fail==R))return false;
    r.add_count=TOTAL;r.cas_count=TOTAL;r.set_count=TOTAL;r.ptr_count=TOTAL;r.ordered=4;
    for(unsigned i=0;i<R;++i)if(!ck(arrived[i]==2&&finished[i]==2))return false;
    r.barriers=2*R;
    if(!ck(CloseHandle(h[0])&&CloseHandle(h[1])&&CloseHandle(gate)))return false;
    r.closed=3;return true;
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.sequence,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
