// Narrow SDL2-vs-SDL3 vocabulary bridge for the shared mixer only.
// Hardware and thread/file operations are real calls to the pinned SDK.
#ifndef DUKEMP_XBOX_SDL2_AUDIO_H
#define DUKEMP_XBOX_SDL2_AUDIO_H
#include <SDL.h>
typedef SDL_atomic_t SDL_AtomicInt;
typedef SDL_sem SDL_Semaphore;
inline int SDL_GetAtomicInt(SDL_AtomicInt *p) { return SDL_AtomicGet(p); }
inline void SDL_SetAtomicInt(SDL_AtomicInt *p,int v) { SDL_AtomicSet(p,v); }
inline void SDL_SignalSemaphore(SDL_Semaphore *p) { SDL_SemPost(p); }
inline void SDL_WaitSemaphore(SDL_Semaphore *p) { SDL_SemWait(p); }
inline bool SDL_TryWaitSemaphore(SDL_Semaphore *p) { return SDL_SemTryWait(p)==0; }
inline void SDL_LockAudioStream(SDL_AudioDeviceID p) { SDL_LockAudioDevice(p); }
inline void SDL_UnlockAudioStream(SDL_AudioDeviceID p) { SDL_UnlockAudioDevice(p); }
#define SDL_zeroa(a) SDL_memset((a),0,sizeof(a))
#define SDL_clamp(v,l,h) SDL_min(SDL_max((v),(l)),(h))
#define SDL_Swap64LE SDL_SwapLE64
#endif
