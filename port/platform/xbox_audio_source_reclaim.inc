// Optional single outstanding original source-owned sound retirement.
#if !defined(DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE) || !DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE
#error "sound source reclamation requires exact source cache measurement"
#endif
extern "C" int port_xbox_sound_encoded_bytes(const port_sound_t*,uint32_t*);
// Main source thread owns arm/next/posted, worker owns pending. The existing
// queue publication and SDL atomics transfer only the ticket, never a new owner.
static port_sound_t *psr_armed;
static uint32_t psr_next,psr_posted;
static SDL_AtomicInt psr_done,psr_bad;
static port_sound_t *psr_worker_owner;
static uint32_t psr_worker_ticket;
extern "C" uint32_t port_xbox_sound_pressure_arm(port_sound_t *s) {
    uint32_t bytes=0;
    if(!output||!s||psr_armed||psr_next>=0x7fffffffu||
       SDL_GetAtomicInt(&psr_bad)||(uint32_t)SDL_GetAtomicInt(&psr_done)!=psr_next||
       !port_xbox_sound_encoded_bytes(s,&bytes)||!bytes)return 0;
    const uint32_t n=(uint32_t)SDL_GetAtomicInt(&written),t=(uint32_t)SDL_GetAtomicInt(&taken);
    // One producer, worker only advances taken; the immediately following
    // original callback will enqueue exactly one original ORDER_FORGET.
    if(n-t>=ORDERS)return 0;
    psr_armed=s;return ++psr_next;
}
extern "C" unsigned port_xbox_sound_pressure_state(uint32_t ticket) {
    if(!ticket||ticket!=psr_next||SDL_GetAtomicInt(&psr_bad))return 0;
    if((uint32_t)SDL_GetAtomicInt(&psr_done)==ticket)return 3u;
    if(psr_posted==ticket)return 2u;
    return psr_armed?1u:0u;
}
static void psr_take_forget(port_sound_t *s,int number) {
    if(!number)return; // all original non-pressure forgets remain unchanged
    if(number<0||!s||s->given_back||psr_worker_owner||psr_worker_ticket){
        SDL_SetAtomicInt(&psr_bad,1);return;
    }
    psr_worker_owner=s;psr_worker_ticket=(uint32_t)number;
}
static uint32_t psr_drop_ticket(port_sound_t *s) {
    return s==psr_worker_owner?psr_worker_ticket:0u;
}
static void psr_drop_complete(uint32_t ticket,bool removed) {
    if(!ticket)return;
    if(!removed||ticket!=psr_worker_ticket){
        psr_worker_owner=0;psr_worker_ticket=0;SDL_SetAtomicInt(&psr_bad,1);return;
    }
    psr_worker_owner=0;psr_worker_ticket=0;
    // Only the original drop's actual unlink and completed SDL_free calls
    // can reach this. A ticket acknowledges logical retirement, not pages.
    SDL_SetAtomicInt(&psr_done,(int)ticket);
}
