// Mixer on an SDL3 audio stream, and Ogg Vorbis through Xiph's vorbisfile, the library of the original (not in this repository, docs/BUILD.md; the
// sounds of the game are from 2000 and 2001 and use floor 0, which small decoders like stb_vorbis do not have).
// See port.h. One thread owns the sounds: their list, the voices, the decoders and the memory. The engine only writes down what it wants (order_t) and never waits.
// SDL calls mix() on another thread, which has to be in time for the device, so it only mixes what is decoded already. Between these two there is the lock of
// the stream: mix() has it, the sound thread takes it for a moment to carry out orders and to hand over a piece, never while it decodes.
#if defined(DUKEMP_XBOX)
#include "xbox_sdl2_audio.h"
#include <limits.h>
#else
#include <SDL3/SDL.h>
#endif
#include <stdio.h>
#include <vorbis/vorbisfile.h>
#include "port.h"
#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE) && (!defined(DUKEMP_XBOX) || !defined(DUKEMP_XBOX_AUDIO_THREAD_TRACE))
#error "stream source metadata requires native audio thread trace"
#endif
#if defined(DUKEMP_XBOX_AUDIO_DECODE_DEPTH) && (!defined(DUKEMP_XBOX) || !defined(DUKEMP_XBOX_AUDIO_THREAD_TRACE))
#error "decode-depth metadata requires native audio thread trace"
#endif

struct ogg_t {
	OggVorbis_File vf;
	const char *data;
	ogg_int64_t size, at;
};

static size_t ogg_read(void *to, size_t size, size_t count, void *user)
{
	ogg_t *o = (ogg_t *)user;
	size_t n = (size_t)SDL_min((ogg_int64_t)(size * count), o->size - o->at);
	SDL_memcpy(to, o->data + o->at, n);
	o->at += n;
	return n / size;
}

static int ogg_seek(void *user, ogg_int64_t offset, int whence)
{
	ogg_t *o = (ogg_t *)user;
	offset += whence == SEEK_CUR ? o->at : whence == SEEK_END ? o->size : 0;
	if (offset < 0 || offset > o->size)
		return -1;
	o->at = offset;
	return 0;
}

static long ogg_tell(void *user) { return (long)((ogg_t *)user)->at; }

static ogg_t *ogg_open(const void *file, int size)
{
	ov_callbacks callbacks = { ogg_read, ogg_seek, 0, ogg_tell };
	ogg_t *o = (ogg_t *)SDL_calloc(1, sizeof(ogg_t));
	if (!o)
		return 0;
	o->data = (const char *)file;
	o->size = size;
	if (ov_open_callbacks(o, &o->vf, 0, 0, callbacks) < 0) {
		SDL_free(o);
		return 0;
	}
	return o;
}

static void ogg_close(ogg_t *o)
{
	ov_clear(&o->vf);
	SDL_free(o);
}

// Fills samples with up to count frames; fewer only at the end of the file or behind an error.
static int ogg_decode(ogg_t *o, short *samples, int count)
{
	int frame = ov_info(&o->vf, -1)->channels * sizeof(short), done = 0, bitstream;
	while (done < count * frame) {
		long n = ov_read(&o->vf, (char *)samples + done, count * frame - done, 0, 2, 1, &bitstream);
		if (n <= 0)
			break;
		done += n;
	}
	return done / frame;
}

// Decoded frames. For a sound that is kept: from its beginning on, `room' for all. For a long stream a ring with what comes next.
struct decoded_t {
	ogg_t *ogg;               // while there is more to come
	short *data;
	int room;
	Sint64 start, count;
};

// A sound of a file. The engine makes it and gives it back, and looks at the first three only.
struct port_sound_t {
	int channels, rate, frames;
	const void *file;         // Ogg Vorbis; 0: a .wav, which is there from the beginning
	int size;
	port_sound_t *next;
	decoded_t all;            // decoded once for all voices, and kept as long as there is room
	int length;               // of what can be decoded: less than frames if the file is damaged
	int voices;
	unsigned int used;        // when a voice began last
	bool given_back;
};

// A loop of a stream does not begin again: its position goes on, and the ring already has the next round.
struct port_voice_t {
	port_voice_t *next;
	port_sound_t *sound;
	decoded_t own, *from;     // from: the ring of the voice or what the sound keeps
	Sint64 position;          // the next one to read
	bool playing, loop, ended;
	float step, part;         // frames of the source for one of the output; way between a and b
	float a[2], b[2];
	float gain[2], now[2];    // now follows gain within one call, without a click
	int turn;                 // the order to play that holds

	SDL_AtomicInt at, sought, finished;  // for the engine: position; the last order to seek that was carried out; the turn that came to its end
	// Of the engine only: what it has asked for last
	bool on;
	int asked_turn, asked_seek, asked_position;
	float asked_gain[2], asked_step;
#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)
    unsigned char source_request_kind; // 1 effect, 2 nonloop stream, 3 loop stream
#endif
};

enum order_kind_t { ORDER_SOUND, ORDER_FORGET, ORDER_ADD, ORDER_DELETE, ORDER_PLAY, ORDER_STOP, ORDER_GAIN, ORDER_STEP, ORDER_SEEK };
struct order_t {
	order_kind_t kind;
	port_sound_t *sound;
	port_voice_t *voice;
	int number, value;
	float gain[2];
};
enum { ORDERS = 512 };
static order_t orders[ORDERS];
static SDL_AtomicInt written, taken;  // how many ever

enum { PIECE = 1024, AHEAD = 16384 };  // frames that are decoded at once; that a voice has before it, a third of a second
#if defined(DUKEMP_XBOX)
// Native 64 MiB budget: actual normal game decoder reported 7,192,714
// shared decoded bytes at the first map's avatar/HUD stage with only
// 493 physical pages available. Retain the original soft LRU policy:
// never reject a live voice, and no substitute audio or asset content.
enum { MOST_KEPT = 2 << 20 };
#else
enum { MOST_KEPT = 16 << 20 };         // bytes of decoded sounds; those that nobody plays make room
#endif
#if defined(DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M)
#if !defined(DUKEMP_XBOX)
#error "native loop stream budget only"
#endif
// Two genuine sole encoded original loop-stream requests measured 3665918
// decoded bytes; the existing bounded ring path needs only 131072 aggregate.
// This opt-in changes only admission, not effect owners or decoding behavior.
enum { LONG_STREAM = 1 << 20 };
#else
enum { LONG_STREAM = 4 << 20 };        // bytes; from there on a loop is not kept but decoded again in each round
#endif

#if defined(DUKEMP_XBOX)
static SDL_AudioDeviceID output;
static SDL_AudioSpec native_spec;
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
#include "xbox_audio_receipt.h"
static SDL_atomic_t callback_count, callback_frames, callback_nonzero;
void port_xbox_audio_receipt(port_xbox_audio_receipt_t *out)
{
    if (!out) return;
    // SDL's actual callback lock gives one consistent snapshot.
    if (output) SDL_LockAudioDevice(output);
    *out={output,(uint32_t)native_spec.freq,native_spec.format,native_spec.channels,
          native_spec.samples,(uint32_t)SDL_AtomicGet(&callback_count),
          (uint32_t)SDL_AtomicGet(&callback_frames),(uint32_t)SDL_AtomicGet(&callback_nonzero)};
    if (output) SDL_UnlockAudioDevice(output);
}
#endif
#else
static SDL_AudioStream *output;
#endif
static int output_rate;
static port_voice_t *voices;
static port_sound_t *sounds;
static int kept;                       // bytes
static unsigned int started;
static SDL_Thread *thread;
static SDL_Semaphore *wake;
static SDL_AtomicInt stop;

#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_AUDIO_THREAD_TRACE)
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include "xbox_audio_threads.h"
extern "C" {
alignas(16) volatile port_xbox_audio_thread_receipt_t duke_xbox_mix_thread_receipt={
    {0x454b5544,0x54445541,0x3158494d,0x54504352},1,sizeof(port_xbox_audio_thread_receipt_t),0,1,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
alignas(16) volatile port_xbox_audio_thread_receipt_t duke_xbox_decoder_thread_receipt={
    {0x454b5544,0x54445541,0x31434544,0x54504352},1,sizeof(port_xbox_audio_thread_receipt_t),0,2,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
// Each slot has exactly one application-owned writer: the actual SDL2
// callback or actual decoder worker. Reopening audio joins/stops the old
// owner before a new one can enter. No engine/audio lock, I/O, allocations
// or source media is touched by the diagnostic itself.
static void audio_thread_trace(volatile port_xbox_audio_thread_receipt_t &r,
                               port_xbox_audio_phase_t phase,int32_t arg,int32_t cache)
{
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    uint32_t local;
    const uintptr_t marker=(uintptr_t)&local;
    // Only the calling thread's own actual kernel-reported stack bounds
    // and a real local address. Never read arbitrary stack data.
    if (phase==MIX_ENTER || phase==WORK_ENTER) {
        const PKTHREAD thread=KeGetCurrentThread();
        const uint32_t tid=GetCurrentThreadId();
        const uintptr_t lower=thread?(uintptr_t)thread->StackLimit:0;
        const uintptr_t upper=thread?(uintptr_t)thread->StackBase:0;
        if (!r.identity_epochs || r.thread_id!=tid || r.stack_limit!=lower || r.stack_base!=upper)
            ++r.identity_epochs;
        r.thread_id=tid;r.stack_limit=(uint32_t)lower;r.stack_base=(uint32_t)upper;
        r.stack_size=upper>lower?(uint32_t)(upper-lower):0;
    }
    r.stack_local=(uint32_t)marker;
    r.stack_valid=r.stack_limit!=0 && r.stack_base>r.stack_limit &&
        marker>=r.stack_limit && marker<r.stack_base;
    r.phase=(uint32_t)phase;r.phase_arg=arg;
    // Existing worker-owned cache accounting only, excludes private rings,
    // encoded copies, decoder workspaces, device and thread allocations.
    if (cache>=0) {
        r.cache_bytes=(uint32_t)cache;
        if (r.cache_bytes>r.cache_peak)r.cache_peak=r.cache_bytes;
    }
    switch(phase) {
    case MIX_ENTER: case WORK_ENTER: ++r.entered;break;
    case MIX_RETURN: case MIX_EMPTY_RETURN: case WORK_EXIT: ++r.returned;break;
    case MIX_BLOCK_BEGIN: case WORK_GO_BEGIN: ++r.work_started;break;
    case MIX_FRAMES_RETURN: if(arg>0)r.frames+=(uint32_t)arg;break;
    case MIX_BLOCK_RETURN: case WORK_GO_TRUE: ++r.work_returned;break;
    case WORK_GO_FALSE: ++r.work_returned;++r.auxiliary;break;
    case MIX_POSITIONS_RETURN: ++r.auxiliary;break;
    case WORK_WAIT_BEGIN: ++r.wait_started;break;
    case WORK_WAIT_RETURN: ++r.wait_returned;break; // actual wait call returned, not assumed success
    case WORK_DRAIN_ONE: ++r.drained;break; // original TryWait returned true
    case WORK_LOCK_BEGIN: ++r.lock_started;break;
    case WORK_LOCK_RETURN: ++r.lock_returned;break;
    case WORK_DECODE_BEGIN: ++r.decode_started;break;
    case WORK_DECODE_RETURN: ++r.decode_returned;if(arg>0)r.frames+=(uint32_t)arg;break;
    default: break;
    }
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
}
#define DUKE_MIX_TRACE(phase,arg) audio_thread_trace(duke_xbox_mix_thread_receipt,phase,arg,-1)
#define DUKE_WORK_TRACE(phase,arg) audio_thread_trace(duke_xbox_decoder_thread_receipt,phase,arg,kept)
#else
#define DUKE_MIX_TRACE(phase,arg) ((void)0)
#define DUKE_WORK_TRACE(phase,arg) ((void)0)
#endif

static void rewind(port_voice_t *v, int position)
{
	v->position = position;
	v->ended = false;
	v->part = 1.0f;
	SDL_zeroa(v->a);
	SDL_zeroa(v->b);
}

static bool at_end(const port_voice_t *v) { return v->position >= v->sound->length && (!v->loop || !v->sound->length); }

// How many frames are decoded from the position on; 0: none yet
static int decoded(const port_voice_t *v)
{
	const decoded_t *d = v->from;
	if (d != &v->own) {
		int at = (int)(v->position % SDL_max(v->sound->length, 1));
		return (int)SDL_max(d->count - at, 0);
	}
	return v->position < d->start ? 0 : (int)SDL_max(d->start + d->count - v->position, 0);
}

// Nobody hears it: only its place moves on. The game plays the tune of the level at volume 0 below that of a fight.
static bool unheard(const port_voice_t *v) { return !v->now[0] && !v->now[1] && !v->gain[0] && !v->gain[1] && !v->ended; }

static void mix_voice(port_voice_t *v, float *out, int frames)
{
	const float scale = 1.0f / 32768.0f;
	float now[2] = { v->now[0], v->now[1] }, change[2] = { (v->gain[0] - now[0]) / frames, (v->gain[1] - now[1]) / frames };
	const decoded_t *d = v->from;
	int channels = v->sound->channels, second = channels > 1;

	if (unheard(v)) {
		float way = v->part + v->step * frames;
		int whole = (int)way;
		if (v->position + whole < v->sound->length || v->loop && v->sound->length) {
			v->part = way - whole;
			v->position += whole;
			SDL_zeroa(v->a);
			SDL_zeroa(v->b);
			return;
		}
	}
	v->now[0] = v->gain[0];
	v->now[1] = v->gain[1];
	while (frames) {
		bool end = v->ended || at_end(v);
		int left = end ? 0 : decoded(v);
		if (v->part >= 1.0f && !left) {
			if (!end)
				return;        // the thread is not so far yet: a moment of silence, and nothing is lost
			if (v->ended) {
				v->playing = false;
				SDL_SetAtomicInt(&v->finished, v->turn);
				return;
			}
			v->ended = true;   // the last frame fades to nothing
			v->a[0] = v->b[0];
			v->a[1] = v->b[1];
			v->b[0] = v->b[1] = 0.0f;
			v->part -= 1.0f;
			continue;
		}
		int at = left ? (int)(v->position % (d == &v->own ? d->room : v->sound->length)) : 0, done = 0, read = 0;
		const short *s = d->data + at * channels;
		left = SDL_min(left, d->room - at);
		if (v->step == 1.0f && v->part == 1.0f) {  // the frames as they are, one later
			done = SDL_min(frames, left);
			out[0] += v->b[0] * (now[0] + change[0]);
			out[1] += v->b[1] * (now[1] + change[1]);
			for (int i = 1; i < done; i++) {
				out[i * 2] += s[(i - 1) * channels] * scale * (now[0] + change[0] * (i + 1));
				out[i * 2 + 1] += s[(i - 1) * channels + second] * scale * (now[1] + change[1] * (i + 1));
			}
			read = done;
			for (int c = 0; c < 2; c++) {
				v->a[c] = read > 1 ? s[(read - 2) * channels + c * second] * scale : v->b[c];
				v->b[c] = s[(read - 1) * channels + c * second] * scale;
			}
		} else {
			float part = v->part, step = v->step, a0 = v->a[0], a1 = v->a[1], b0 = v->b[0], b1 = v->b[1];
			for (; done < frames; done++) {
				for (; part >= 1.0f && read < left; read++, part -= 1.0f) {
					a0 = b0;
					a1 = b1;
					b0 = s[read * channels] * scale;
					b1 = s[read * channels + second] * scale;
				}
				if (part >= 1.0f)
					break;
				out[done * 2] += (a0 + (b0 - a0) * part) * (now[0] + change[0] * (done + 1));
				out[done * 2 + 1] += (a1 + (b1 - a1) * part) * (now[1] + change[1] * (done + 1));
				part += step;
			}
			v->part = part;
			v->a[0] = a0;
			v->a[1] = a1;
			v->b[0] = b0;
			v->b[1] = b1;
		}
		v->position += read;
		out += done * 2;
		frames -= done;
		now[0] += change[0] * done;
		now[1] += change[1] * done;
	}
}

static SDL_AtomicInt silent;
void port_sound_silence(bool on) { SDL_SetAtomicInt(&silent, on); }

// Shared measured mixer and voice publication; only the device I/O is
// different between SDL3 streams and the native Xbox SDL2 callback.
static void mix_frames(float *buffer,int frames)
{
    SDL_memset(buffer,0,(size_t)frames*2*sizeof(float));
    for (port_voice_t *v=voices;v;v=v->next)
        if (v->playing) mix_voice(v,buffer,frames);
    for (int i=0;i<frames*2;i++)
        buffer[i]=SDL_clamp(buffer[i],-1.f,1.f);
    if (SDL_GetAtomicInt(&silent))
        SDL_memset(buffer,0,(size_t)frames*2*sizeof(float));
}

static void publish_positions()
{
    for (port_voice_t *v=voices;v;v=v->next)
        SDL_SetAtomicInt(&v->at,(int)(v->loop && v->sound->length ? v->position%v->sound->length : v->position));
    SDL_SignalSemaphore(wake);
}

#if defined(DUKEMP_XBOX)
static void SDLCALL mix(void *, Uint8 *native, int bytes)
{
    DUKE_MIX_TRACE(MIX_ENTER,bytes);
    // The SDK's real AC97 backend requests signed 16-bit stereo at 48kHz.
    // The original shared mixer runs at the actual callback rate, retaining
    // its voice/resampler state and gain ramps. No simulated consumption.
    static bool known;
    if (!known) port_speed_thread("mixer");
    known=true;
    if (port_trace_on) {
        port_trace_thread("mixer");
        port_trace_frame();
    }
    port_trace_t trace("mix",PT_WORK,bytes);
    if (bytes<=0) { DUKE_MIX_TRACE(MIX_EMPTY_RETURN,bytes);return; }
    SDL_memset(native,0,(size_t)bytes);
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
    int actual_frames=bytes/4,actual_nonzero=0;
#endif
    float buffer[1024];
    while (bytes>=4) {
        int frames=SDL_min(bytes/4,(int)(sizeof(buffer)/(2*sizeof(float))));
        DUKE_MIX_TRACE(MIX_BLOCK_BEGIN,frames);
        mix_frames(buffer,frames);
        DUKE_MIX_TRACE(MIX_FRAMES_RETURN,frames);
        Sint16 *dst=(Sint16 *)native;
        for (int i=0;i<frames*2;i++) {
            float scaled=buffer[i]*32768.f;
            dst[i]=(Sint16)(scaled>=32767.f?32767:scaled<=-32768.f?-32768:(int)scaled);
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
            actual_nonzero+=dst[i]!=0;
#endif
        }
        native+=frames*4;
        bytes-=frames*4;
        DUKE_MIX_TRACE(MIX_BLOCK_RETURN,frames);
    }
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
    SDL_AtomicAdd(&callback_count,1);
    SDL_AtomicAdd(&callback_frames,actual_frames);
    SDL_AtomicAdd(&callback_nonzero,actual_nonzero);
#endif
    DUKE_MIX_TRACE(MIX_POSITIONS_BEGIN,0);
    publish_positions();
    DUKE_MIX_TRACE(MIX_POSITIONS_RETURN,0);
    DUKE_MIX_TRACE(MIX_RETURN,0);
}
// The actual app-owned playback callback has been independently qualified on
// real 256 KiB SDL worker stacks. All other SDK callback/stream owners keep
// the pinned library's original stack sizing policy.
extern "C" size_t port_xbox_sdl_audio_stack_size(
    size_t original,int iscapture,int has_stream,
    const SDL_AudioSpec *callback_spec,const SDL_AudioSpec *device_spec)
{
    if(original!=0||iscapture||has_stream||!callback_spec||!device_spec||
       callback_spec->callback!=mix||callback_spec->userdata!=nullptr)
        return original;
    auto exact=[](const SDL_AudioSpec &s) {
        return s.freq==48000&&s.format==AUDIO_S16LSB&&s.channels==2&&
               s.samples==1024&&s.size==4096;
    };
    if(!exact(*callback_spec)||!exact(*device_spec))return original;
    return 256u<<10;
}
#else
static void SDLCALL mix(void *, SDL_AudioStream *stream, int more, int)
{
	static bool known;
	if (!known)
		port_speed_thread("mixer");
	known = true;
	if (port_trace_on) {
		port_trace_thread("mixer");
		port_trace_frame();
	}
	port_trace_t trace("mix", PT_WORK, more);
	float buffer[1024];
	while (more > 0) {
		int frames = SDL_min(more, (int)sizeof(buffer)) / (2 * (int)sizeof(float));
		if (!frames)
			break;
		mix_frames(buffer,frames);
		SDL_PutAudioStreamData(stream, buffer, frames * 2 * sizeof(float));
		more -= frames * 2 * sizeof(float);
	}
	publish_positions();
}
#endif

static int bytes_of(const port_sound_t *s) { return s->frames * s->channels * (int)sizeof(short); }

#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_AUDIO_THREAD_TRACE)
#include "xbox_audio_cache_split.h"
extern "C" {
alignas(16) volatile port_xbox_audio_cache_split_t duke_xbox_audio_cache_split_receipt={
    {0x454b5544,0x54445541,0x31504c53,0x54504352},1,sizeof(port_xbox_audio_cache_split_t),
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
}
static uint32_t split_checked(uint64_t n,uint32_t &overflow) {
    if(n>UINT32_MAX) {++overflow;return UINT32_MAX;}
    return (uint32_t)n;
}
static uint64_t split_bytes(int frames,int channels,uint32_t &invalid) {
    if(frames<0||channels<1||channels>2) {++invalid;return 0;}
    return (uint64_t)(unsigned)frames*(unsigned)channels*sizeof(short);
}
// Source worker is the sole writer; the actual mixer lock is already held.
// Operational counters describe current real metadata, not PCM contents.
static void observe_audio_cache_split(bool force)
{
    static int last_kept=-1;
    if(!force && kept==last_kept)return;
    last_kept=kept;
    uint64_t decoded_only=0,eligible=0,referenced=0,encoded=0,private_ring=0,under=0,largest_ref=0,largest_eligible=0;
    uint32_t shared_count=0,wav_count=0,eligible_count=0,ref_count=0,under_count=0;
    uint32_t voice_count=0,shared_voice=0,playing_shared=0,ring_voice=0,playing_ring=0,allocated_ring=0,invalid=0,overflow=0;
    for(port_sound_t *s=sounds;s;s=s->next) {
        if(s->file) {
            if(s->size>0)encoded+=(unsigned)s->size;else ++invalid;
        }
        if(!s->all.data)continue;
        ++shared_count;
        const uint64_t bytes=split_bytes(s->frames,s->channels,invalid);
        if(!s->file) {decoded_only+=bytes;++wav_count;}
        else if(!s->voices) {
            eligible+=bytes;++eligible_count;
            if(bytes>largest_eligible)largest_eligible=bytes;
        } else if(s->voices>0) {
            referenced+=bytes;++ref_count;
            if(bytes>largest_ref)largest_ref=bytes;
            if(bytes<=(unsigned)LONG_STREAM) {under+=bytes;++under_count;}
        } else ++invalid;
    }
    for(port_voice_t *v=voices;v;v=v->next) {
        ++voice_count;
        if(v->from==&v->own) {
            ++ring_voice;if(v->playing)++playing_ring;
            if(v->own.data) {
                ++allocated_ring;
                if(v->sound)private_ring+=split_bytes(v->own.room,v->sound->channels,invalid);
                else ++invalid;
            }
        } else if(v->sound && v->from==&v->sound->all) {
            ++shared_voice;if(v->playing)++playing_shared;
        } else ++invalid;
    }
    volatile port_xbox_audio_cache_split_t &r=duke_xbox_audio_cache_split_receipt;
    const uint32_t seq=__atomic_load_n(&r.sequence,__ATOMIC_RELAXED);
    __atomic_store_n(&r.sequence,seq+1,__ATOMIC_SEQ_CST);
    ++r.snapshots;
    r.accounted=split_checked(decoded_only+eligible+referenced,overflow);
    r.kept=kept>=0?(uint32_t)kept:0;
    r.decoded_only=split_checked(decoded_only,overflow);r.eligible=split_checked(eligible,overflow);
    r.referenced=split_checked(referenced,overflow);r.encoded_copy_bytes=split_checked(encoded,overflow);
    r.private_ring_bytes=split_checked(private_ring,overflow);
    r.shared_sound_count=shared_count;r.decoded_only_count=wav_count;r.eligible_count=eligible_count;r.referenced_count=ref_count;
    r.voice_count=voice_count;r.shared_voice_count=shared_voice;r.playing_shared=playing_shared;
    r.ring_voice_count=ring_voice;r.playing_ring=playing_ring;r.allocated_ring_count=allocated_ring;
    r.ref_under_stream_bytes=split_checked(under,overflow);r.ref_under_count=under_count;
    r.largest_ref=split_checked(largest_ref,overflow);r.largest_eligible=split_checked(largest_eligible,overflow);
    r.invalid=invalid;r.overflow=overflow;
    r.valid=kept>=0 && !invalid && !overflow && r.accounted==r.kept;
    __atomic_store_n(&r.sequence,seq+2,__ATOMIC_RELEASE);
}
#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)
#include "xbox_audio_stream_sources.inc"
#define DUKE_STREAM_MEASURE(force) observe_audio_stream_sources(force)
#else
#define DUKE_STREAM_MEASURE(force) ((void)0)
#endif
#if defined(DUKEMP_XBOX_AUDIO_DECODE_DEPTH)
#include "xbox_audio_decode_depth.inc"
#define DUKE_DECODE_DEPTH(force) observe_audio_decode_depth(force)
#else
#define DUKE_DECODE_DEPTH(force) ((void)0)
#endif
#define DUKE_CACHE_SPLIT(force) do { observe_audio_cache_split(force); DUKE_STREAM_MEASURE(force); DUKE_DECODE_DEPTH(force); } while(0)
#else
#define DUKE_CACHE_SPLIT(force) ((void)0)
#endif

static void forget_data(port_sound_t *s)
{
	if (s->all.ogg)
		ogg_close(s->all.ogg);
	if (s->all.data)
		kept -= bytes_of(s);
	SDL_free(s->all.data);
	SDL_zero(s->all);
}

static void drop(port_sound_t *s)
{
	for (port_sound_t **p = &sounds; *p; p = &(*p)->next)
		if (*p == s) {
			*p = s->next;
			break;
		}
	forget_data(s);
	SDL_free((void *)s->file);
	SDL_free(s);
}

static void drop(port_voice_t *v)
{
#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)
    stream_source_retire();
#endif
	for (port_voice_t **p = &voices; *p; p = &(*p)->next)
		if (*p == v) {
			*p = v->next;
			break;
		}
	if (v->own.ogg)
		ogg_close(v->own.ogg);
	SDL_free(v->own.data);
	if (!--v->sound->voices && v->sound->given_back)
		drop(v->sound);
	SDL_free(v);
}

static void set_loop(port_voice_t *v, bool loop)
{
	if (v->loop == loop)
		return;
	v->loop = loop;
	if (v->sound->length)
		v->position %= v->sound->length;
	v->own.count = 0;  // what comes behind the end is another now
}

// Carries out what the engine has asked for; with the lock of the stream
static void take()
{
	int n = SDL_GetAtomicInt(&taken), end = SDL_GetAtomicInt(&written);
	for (; n != end; n++) {
		const order_t &o = orders[(unsigned)n % ORDERS];
		port_voice_t *v = o.voice;
		switch (o.kind) {
		case ORDER_SOUND:
			o.sound->next = sounds;
			sounds = o.sound;
			if (o.sound->all.data)
				kept += bytes_of(o.sound);
			break;
		case ORDER_FORGET:
			o.sound->given_back = true;
			if (!o.sound->voices)
				drop(o.sound);
			break;
		case ORDER_ADD:
			v->next = voices;
			voices = v;
			v->sound->voices++;
			v->sound->used = ++started;
#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)
            stream_source_accept(v);
#endif
			break;
		case ORDER_DELETE:
			drop(v);
			break;
		case ORDER_PLAY:
			if (!v->playing) {
				v->now[0] = v->gain[0];
				v->now[1] = v->gain[1];
				if (v->ended)
					rewind(v, 0);
			}
			v->playing = true;
			set_loop(v, o.value != 0);
			v->turn = o.number;
			break;
		case ORDER_STOP:
			v->playing = false;
			set_loop(v, o.value != 0);
			break;
		case ORDER_GAIN:
			v->gain[0] = o.gain[0];
			v->gain[1] = o.gain[1];
			break;
		case ORDER_STEP:
			v->step = o.gain[0];
			break;
		case ORDER_SEEK:
			rewind(v, o.value);
			SDL_SetAtomicInt(&v->at, o.value);
			SDL_SetAtomicInt(&v->sought, o.number);  // after the position, for port_voice_info
			break;
		}
	}
	SDL_SetAtomicInt(&taken, n);
}

// Room for what is going to be decoded, and the decoder
static bool begin(port_voice_t *v)
{
	port_trace_t trace("open a sound");
	port_sound_t *s = v->sound;
	decoded_t *d = v->from;
	int room = d == &v->own ? AHEAD * 2 : s->frames, size = room * s->channels * (int)sizeof(short);

	while (d == &s->all && kept + size > MOST_KEPT) {
		port_sound_t *oldest = 0;
		for (port_sound_t *o = sounds; o; o = o->next)
			if (o->file && o->all.data && !o->voices && (!oldest || o->used < oldest->used))
				oldest = o;
		if (!oldest)
			break;
		forget_data(oldest);
	}
	ogg_t *ogg = s->file ? ogg_open(s->file, s->size) : 0;
	short *data = ogg ? (short *)SDL_malloc(size) : 0;
	if (!data) {
		if (ogg)
			ogg_close(ogg);
		return false;
	}
	if (d == &s->all)
		kept += size;
	d->ogg = ogg;
	d->room = room;
	d->data = data;  // mix() looks at it only when something is counted
	return true;
}

// The voice that would run dry first; 0: all have enough
static port_voice_t *hungry()
{
	port_voice_t *v = 0;
	int least = AHEAD;

	for (port_voice_t *k = voices; k; k = k->next) {
		int has = decoded(k);
		bool all = k->from != &k->own ? k->from->count >= k->sound->length : !k->loop && k->position + has >= k->sound->length;
		if (all || at_end(k) || k->from == &k->own && k->playing && unheard(k))
			continue;
		if (has < least) {
			least = has;
			v = k;
		}
	}
	return v;
}

// Orders, then the next piece for one voice; false: there is nothing to do
static bool go_on()
{
	DUKE_WORK_TRACE(WORK_GO_BEGIN,0);
	DUKE_WORK_TRACE(WORK_LOCK_BEGIN,1);
	SDL_LockAudioStream(output);
	DUKE_WORK_TRACE(WORK_LOCK_RETURN,1);
	take();
	port_voice_t *v = hungry();
	DUKE_CACHE_SPLIT(v==0);
	if (!v) {
		SDL_UnlockAudioStream(output);
		DUKE_WORK_TRACE(WORK_GO_FALSE,0);
		return false;
	}
	port_sound_t *s = v->sound;
	decoded_t *d = v->from;
	bool ring = d == &v->own, seek = ring && (!d->count || v->position < d->start || v->position > d->start + d->count);
	if (seek) {
		d->start = v->position;
		d->count = 0;
	}
	SDL_UnlockAudioStream(output);

	Sint64 next = d->start + d->count;
	int length = s->length, from = (int)(next % length), done = 0;
	if (d->ogg || begin(v)) {
		port_trace_t trace("decode");
		int at = (int)(next % d->room);
		if (ov_pcm_tell(&d->ogg->vf) != from)
			ov_pcm_seek(&d->ogg->vf, from);
		DUKE_WORK_TRACE(WORK_DECODE_BEGIN,0);
		done = ogg_decode(d->ogg, d->data + at * s->channels, SDL_min(SDL_min(PIECE, length - from), d->room - at));
		DUKE_WORK_TRACE(WORK_DECODE_RETURN,done);
	}

	DUKE_WORK_TRACE(WORK_LOCK_BEGIN,2);
	SDL_LockAudioStream(output);
	DUKE_WORK_TRACE(WORK_LOCK_RETURN,2);
	d->count += done;
	if (!done)
		s->length = from;  // a damaged file ends here
	if (ring && d->count > AHEAD + PIECE) {  // the place of what was played is free
		d->start += d->count - (AHEAD + PIECE);
		d->count = AHEAD + PIECE;
	}
	DUKE_CACHE_SPLIT(false);
	SDL_UnlockAudioStream(output);
	if (!ring && d->count >= s->length && d->ogg) {
		ogg_close(d->ogg);
		d->ogg = 0;
	}
	DUKE_WORK_TRACE(WORK_GO_TRUE,done);
	return true;
}

static int SDLCALL work(void *)
{
	DUKE_WORK_TRACE(WORK_ENTER,0);
	port_trace_thread("sound");
	port_speed_thread("sound");
	for (;;) {
		{
			port_trace_t trace("nothing to decode", PT_IDLE);
			DUKE_WORK_TRACE(WORK_WAIT_BEGIN,0);
			SDL_WaitSemaphore(wake);
			DUKE_WORK_TRACE(WORK_WAIT_RETURN,0);
		}
		while (SDL_TryWaitSemaphore(wake))
			DUKE_WORK_TRACE(WORK_DRAIN_ONE,0);
		port_trace_frame();
		do
			if (SDL_GetAtomicInt(&stop)) {
				DUKE_WORK_TRACE(WORK_EXIT,0);
				return 0;
			}
		while (go_on());
	}
}

#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_AUDIO_QUEUE_TRACE)
// Numeric producer-side phase only. No sound data, voice/pointer, filename,
// arbitrary guest memory, new queue operations, or decoder behavior.
#include <windows.h>
struct port_xbox_queue_receipt_t {
 uint32_t magic[4],version,size,sequence,phase,kind,thread_id,written,taken,pending,waits,wait_iterations,enqueued,max_pending,valid;
};
static_assert(sizeof(port_xbox_queue_receipt_t)==72,"audio queue receipt ABI");
extern "C" {alignas(16) volatile port_xbox_queue_receipt_t duke_xbox_audio_queue_receipt={{0x454b5544,0x55455141,0x31534656,0x54504352},1,sizeof(port_xbox_queue_receipt_t)};}
static uint32_t queue_seq,queue_waits,queue_loops,queue_enqueued,queue_peak;
static void queue_trace(unsigned phase,order_kind_t k,int n,int t,unsigned valid){
 auto&r=duke_xbox_audio_queue_receipt;
 __atomic_store_n(&r.sequence,++queue_seq,__ATOMIC_SEQ_CST);
 unsigned pending=valid==3u?((uint32_t)n-(uint32_t)t):0u;if(valid==3u&&pending<=ORDERS&&pending>queue_peak)queue_peak=pending;
 r.phase=phase;r.kind=(uint32_t)k;r.thread_id=GetCurrentThreadId();r.written=(uint32_t)n;r.taken=(uint32_t)t;r.pending=pending;r.waits=queue_waits;r.wait_iterations=queue_loops;r.enqueued=queue_enqueued;r.max_pending=queue_peak;r.valid=valid;
 __atomic_store_n(&r.sequence,++queue_seq,__ATOMIC_RELEASE);
}
#endif
static void order(order_kind_t kind, port_sound_t *s, port_voice_t *v, int number = 0, int value = 0, float left = 0.0f, float right = 0.0f)
{
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_AUDIO_QUEUE_TRACE)
    // Exactly the same SDL gets/sets, wait and signal calls as the original
    // below. The phase record brackets those actual operations; it does not
    // call any extra SDL atomic function (including the suspected fallback).
    queue_trace(1,kind,0,0,0);int n=SDL_GetAtomicInt(&written);
    queue_trace(2,kind,n,0,1);int last_taken=SDL_GetAtomicInt(&taken);
    queue_trace(3,kind,n,last_taken,3);
    if(n-last_taken==ORDERS){
        ++queue_waits;port_trace_t trace("orders for the sound",PT_WAIT);
        do {
            ++queue_loops;queue_trace(4,kind,n,last_taken,3);
            SDL_SignalSemaphore(wake);queue_trace(5,kind,n,last_taken,3);
            SDL_Delay(1);queue_trace(6,kind,n,last_taken,3);
            last_taken=SDL_GetAtomicInt(&taken);queue_trace(7,kind,n,last_taken,3);
        }while(n-last_taken==ORDERS);
    }
    order_t &o=orders[(unsigned)n%ORDERS];
    o.kind=kind;o.sound=s;o.voice=v;o.number=number;o.value=value;o.gain[0]=left;o.gain[1]=right;
    queue_trace(8,kind,n,last_taken,3);SDL_SetAtomicInt(&written,n+1);++queue_enqueued;
    queue_trace(9,kind,n+1,last_taken,1);
    if(kind==ORDER_PLAY)SDL_SignalSemaphore(wake);
    queue_trace(10,kind,n+1,last_taken,1);
#else
	int n = SDL_GetAtomicInt(&written);
	if (n - SDL_GetAtomicInt(&taken) == ORDERS) {
		port_trace_t trace("orders for the sound", PT_WAIT);
		do {
			SDL_SignalSemaphore(wake);
			SDL_Delay(1);
		} while (n - SDL_GetAtomicInt(&taken) == ORDERS);
	}
	order_t &o = orders[(unsigned)n % ORDERS];
	o.kind = kind;
	o.sound = s;
	o.voice = v;
	o.number = number;
	o.value = value;
	o.gain[0] = left;
	o.gain[1] = right;
	SDL_SetAtomicInt(&written, n + 1);
	if (kind == ORDER_PLAY)  // the others have time until mix() wakes the thread
		SDL_SignalSemaphore(wake);
#endif
}

// What port_sound_open has begun, also if that was not all
static void let_go()
{
#if defined(DUKEMP_XBOX)
	if (output) SDL_CloseAudioDevice(output);
	SDL_zero(native_spec);
#else
	SDL_DestroyAudioStream(output);
#endif
	take();
	output = 0;
	while (voices)
		drop(voices);
	while (sounds)
		drop(sounds);
	if (wake)  // SDL for Windows does not bear a 0
		SDL_DestroySemaphore(wake);
	wake = 0;
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

// The last error of SDL, which letting go may replace
static const char *failed()
{
	static char why[200];
	SDL_strlcpy(why, SDL_GetError(), sizeof(why));
	let_go();
	return why;
}

void port_sound_close()
{
	if (!output)
		return;
	SDL_SetAtomicInt(&stop, 1);
	SDL_SignalSemaphore(wake);
	SDL_WaitThread(thread, 0);
	thread = 0;
	let_go();
}

#if defined(DUKEMP_XBOX)
const char *port_sound_open(int rate)
{
    if (output) return 0;
    if (rate<=0) return "invalid mixer rate";
    SDL_SetAtomicInt(&stop,0);
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
    SDL_AtomicSet(&callback_count,0);
    SDL_AtomicSet(&callback_frames,0);
    SDL_AtomicSet(&callback_nonzero,0);
#endif
    // Actual SDK backend is 48000Hz/S16LE/stereo. Request that contract
    // directly; retain original voice rates via the shared mixer step.
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq=48000;
    want.format=AUDIO_S16LSB;
    want.channels=2;
    want.samples=1024;
    want.callback=mix;
    if (!(wake=SDL_CreateSemaphore(0)) || SDL_InitSubSystem(SDL_INIT_AUDIO)!=0)
        return failed();
    output=SDL_OpenAudioDevice(0,0,&want,&native_spec,0);
    if (!output) return failed();
    if (native_spec.freq!=48000 || native_spec.format!=AUDIO_S16LSB ||
        native_spec.channels!=2 || !native_spec.samples ||
        !SDL_GetCurrentAudioDriver() || SDL_strcmp(SDL_GetCurrentAudioDriver(),"xbox")) {
        SDL_SetError("native Xbox AC97 format/driver unavailable");
        return failed();
    }
    output_rate=native_spec.freq;
    thread=SDL_CreateThreadWithStackSize(work,"sound",1<<18,0);
    if (!thread) return failed();
    SDL_PauseAudioDevice(output,0);
    if (SDL_GetAudioDeviceStatus(output)!=SDL_AUDIO_PLAYING) {
        SDL_SetError("native Xbox audio device did not start");
        // Stop the actual worker before calling cleanup on failed open.
        SDL_SetAtomicInt(&stop,1);
        SDL_SignalSemaphore(wake);
        SDL_WaitThread(thread,0);
        thread=0;
        return failed();
    }
    return 0;
}
#else
const char *port_sound_open(int rate)
{
	if (!output) {
		SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, rate };
		output_rate = rate;
		SDL_SetAtomicInt(&stop, 0);
		if (!(wake = SDL_CreateSemaphore(0)) || !SDL_InitSubSystem(SDL_INIT_AUDIO) || !(output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, 0)))
			return failed();
		SDL_PropertiesID p = SDL_CreateProperties();
		SDL_SetPointerProperty(p, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)work);
		SDL_SetStringProperty(p, SDL_PROP_THREAD_CREATE_NAME_STRING, "sound");
		SDL_SetNumberProperty(p, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 1 << 18);  // the decoder has its tables there; the Vita gives only 64 KB
		thread = SDL_CreateThreadWithProperties(p);
		SDL_DestroyProperties(p);
		if (!thread)
			return failed();
		SDL_ResumeAudioStreamDevice(output);
	}
	return 0;
}
#endif

const char *port_sound_driver() { return output ? SDL_GetCurrentAudioDriver() : "none"; }

// Looks at the pages of an Ogg file without decoding: one stream of Vorbis from its beginning, as every encoder writes it. Else the decoder has to be asked.
static bool ogg_look(port_sound_t *s)
{
	const unsigned char *p = (const unsigned char *)s->file, *end = p + s->size, *first = p;
	Sint64 frames = 0;

	if (s->size < 58 || SDL_memcmp(p + 28, "\1vorbis", 7))
		return false;
	s->channels = p[39];
	s->rate = p[40] | p[41] << 8 | p[42] << 16 | p[43] << 24;
	while (p < end) {
		if (end - p < 27 || SDL_memcmp(p, "OggS", 4) || SDL_memcmp(p + 14, first + 14, 4) || (p[5] >> 1 & 1) != (p == first) || end - p < 27 + p[26])
			return false;
		Sint64 at;  // the frames up to the end of this page
		SDL_memcpy(&at, p + 6, sizeof(at));  // not at an even address
		at = SDL_Swap64LE(at);
		if (at > 0)
			frames = at;
		int size = 27 + p[26];
		for (int k = 0; k < p[26]; k++)
			size += p[27 + k];
		if (end - p < size)
			return false;
		p += size;
	}
	s->frames = (int)frames;
	return s->channels > 0 && s->channels <= 2 && s->rate > 0 && frames > 0 && frames < 0x7fffffff / 4;
}

#if defined(DUKEMP_XBOX)
static bool wav_read(port_sound_t *s,const void *file,int size)
{
    if (!file || size<=0) return false;
    SDL_AudioSpec has;
    Uint8 *data=0;
    Uint32 length=0;
    SDL_RWops *rw=SDL_RWFromConstMem(file,size);
    if (!rw || !SDL_LoadWAV_RW(rw,1,&has,&data,&length)) return false;
    if (!has.channels || has.freq<=0 || !length || length>(Uint32)INT_MAX) {
        SDL_FreeWAV(data); return false;
    }
    SDL_AudioCVT cvt;
    int channels=SDL_min(has.channels,2);
    int result=SDL_BuildAudioCVT(&cvt,has.format,has.channels,has.freq,AUDIO_S16LSB,
                                 (Uint8)channels,has.freq);
    if (result<0 || cvt.len_mult<=0 || length>(Uint32)(INT_MAX/cvt.len_mult)) {
        SDL_FreeWAV(data); return false;
    }
    cvt.len=(int)length;
    cvt.buf=(Uint8 *)SDL_malloc((size_t)cvt.len*cvt.len_mult);
    if (!cvt.buf) { SDL_FreeWAV(data); return false; }
    SDL_memcpy(cvt.buf,data,length);
    SDL_FreeWAV(data);
    if (SDL_ConvertAudio(&cvt)<0 || cvt.len_cvt<=0 ||
        cvt.len_cvt%(channels*(int)sizeof(short))) {
        SDL_free(cvt.buf); return false;
    }
    s->channels=channels;
    s->rate=has.freq;
    s->all.data=(short *)cvt.buf;
    s->all.count=s->all.room=s->frames=cvt.len_cvt/(channels*(int)sizeof(short));
    return s->frames>0;
}
#else
static bool wav_read(port_sound_t *s, const void *file, int size)
{
	SDL_AudioSpec has, wanted;
	Uint8 *data, *samples = 0;
	Uint32 length;
	int bytes = 0;

	if (!SDL_LoadWAV_IO(SDL_IOFromConstMem(file, size), true, &has, &data, &length))
		return false;
	wanted.format = SDL_AUDIO_S16;
	wanted.channels = SDL_min(has.channels, 2);
	wanted.freq = has.freq;
	bool ok = SDL_ConvertAudioSamples(&has, data, (int)length, &wanted, &samples, &bytes);
	SDL_free(data);
	s->channels = wanted.channels;
	s->rate = has.freq;
	s->all.data = (short *)samples;
	s->all.count = s->all.room = s->frames = bytes / (int)(s->channels * sizeof(short));
	return ok && s->frames > 0;
}
#endif

port_sound_t *port_sound_new(const void *file, int size)
{
#if defined(DUKEMP_XBOX)
	if (!file || size<=0 || size==INT_MAX) return 0;
#endif
	port_sound_t *s = output ? (port_sound_t *)SDL_calloc(1, sizeof(port_sound_t)) : 0;
	if (!s)
		return 0;
	bool ok;
	if (size > 12 && !SDL_memcmp(file, "RIFF", 4))
		ok = wav_read(s, file, size);
	else {
		void *copy = SDL_malloc(size + 1);
		if (copy)
			SDL_memcpy(copy, file, size);
		s->file = copy;
		s->size = size;
		ok = copy && ogg_look(s);
		if (copy && !ok) {
			ogg_t *ogg = ogg_open(copy, size);
			if (ogg) {
				s->channels = ov_info(&ogg->vf, -1)->channels;
				s->rate = ov_info(&ogg->vf, -1)->rate;
				s->frames = (int)ov_pcm_total(&ogg->vf, -1);
				ok = s->channels <= 2 && s->rate > 0 && s->frames > 0;
				ogg_close(ogg);
			}
		}
	}
	if (!ok) {
		SDL_free((void *)s->file);
		SDL_free(s->all.data);
		SDL_free(s);
		return 0;
	}
	s->length = s->frames;
	order(ORDER_SOUND, s, 0);
	return s;
}

void port_sound_delete(port_sound_t *s)
{
	if (output)
		order(ORDER_FORGET, s, 0);  // else port_sound_close has done it
}

static port_voice_t *add(port_sound_t *s, bool ring
#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)
    , unsigned char source_request_kind
#endif
)
{
	port_voice_t *v = output ? (port_voice_t *)SDL_calloc(1, sizeof(port_voice_t)) : 0;
	if (!v)
		return 0;
	v->sound = s;
#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)
    v->source_request_kind=source_request_kind;
#endif
	v->from = ring && s->file ? &v->own : &s->all;
	v->step = v->asked_step = (float)s->rate / output_rate;
	rewind(v, 0);
	order(ORDER_ADD, 0, v);
	return v;
}

#if defined(DUKEMP_XBOX_AUDIO_STREAM_MEASURE)
port_voice_t *port_voice_new(port_sound_t *s) { return add(s, false, 1); }
port_voice_t *port_voice_stream(port_sound_t *s, bool loop) { return add(s, !loop || bytes_of(s) > LONG_STREAM, loop?3:2); }
#else
port_voice_t *port_voice_new(port_sound_t *s) { return add(s, false); }

port_voice_t *port_voice_stream(port_sound_t *s, bool loop) { return add(s, !loop || bytes_of(s) > LONG_STREAM); }
#endif

void port_voice_delete(port_voice_t *v)
{
	if (output)
		order(ORDER_DELETE, 0, v);  // else port_sound_close has done it
}

void port_voice_play(port_voice_t *v, bool on, bool loop)
{
	v->on = on;
	if (on)
		order(ORDER_PLAY, 0, v, ++v->asked_turn, loop);
	else
		order(ORDER_STOP, 0, v, 0, loop);
}

bool port_sounds_short;

bool port_voice_playing(port_voice_t *v)
{
	return v->on && SDL_GetAtomicInt(&v->finished) != v->asked_turn;
}

void port_voice_gain(port_voice_t *v, float left, float right)
{
	if (v->asked_gain[0] == left && v->asked_gain[1] == right)
		return;
	v->asked_gain[0] = left;
	v->asked_gain[1] = right;
	order(ORDER_GAIN, 0, v, 0, 0, left, right);
}

void port_voice_rate(port_voice_t *v, float rate)
{
	float step = rate / output_rate;
	if (v->asked_step == step)
		return;
	v->asked_step = step;
	order(ORDER_STEP, 0, v, 0, 0, step);
}

void port_voice_seek(port_voice_t *v, int position)
{
	v->asked_position = SDL_clamp(position, 0, v->sound->frames);
	order(ORDER_SEEK, 0, v, ++v->asked_seek, v->asked_position);
}

void port_voice_info(port_voice_t *v, int *rate, int *frames, int *position)
{
	*rate = v->sound->rate;
	*frames = v->sound->frames;
	*position = SDL_GetAtomicInt(&v->sought) == v->asked_seek ? SDL_GetAtomicInt(&v->at) : v->asked_position;
}
