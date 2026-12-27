// Mixer on an SDL3 audio stream, and Ogg Vorbis through Xiph's vorbisfile, the library of the original (not in this repository, docs/BUILD.md; the
// sounds of the game are from 2000 and 2001 and use floor 0, which small decoders like stb_vorbis do not have).
// See port.h. SDL calls mix() on a thread of its own and holds the lock of the stream; every function here takes the same lock.
#include <SDL3/SDL.h>
#include <stdio.h>
#include <vorbis/vorbisfile.h>
#include "port.h"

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

struct port_voice_t {
	port_voice_t *next;
	short *data;              // the frames from start on, count of them: all, the piece of a stream that plays now, or what is decoded of a kept one
	int start, count;
	int channels, rate;
	int frames, position;     // whole length; the next one to read
	bool playing, loop, ended;
	bool keep;                // a stream that is decoded once and stays
	float step, part;         // frames of the source for one of the output; way between a and b
	float a[2], b[2];
	float gain[2], now[2];    // now follows gain within one call, without a click
	ogg_t *ogg;               // streams
	void *file;
};

enum { PIECE = 4096 };         // frames
enum { MOST_KEPT = 4 << 20 };  // bytes

static SDL_AudioStream *output;
static int output_rate;
static port_voice_t *voices;

static void rewind(port_voice_t *v, int position)
{
	v->position = position;
	v->ended = false;
	v->part = 1.0f;
	SDL_zeroa(v->a);
	SDL_zeroa(v->b);
}

// Makes the frame at the position ready, at the end of a loop the first one; false: there is none.
static bool ready(port_voice_t *v)
{
	for (int round = 0; round < 2; round++) {
		while (v->ogg && (v->position < v->start || v->position >= v->start + v->count) && v->position < v->frames) {
			if (!v->keep) {
				if (v->position != v->start + v->count)
					ov_pcm_seek(&v->ogg->vf, v->position);
				v->start = v->position;
				v->count = 0;
			}
			int n = ogg_decode(v->ogg, v->data + v->count * v->channels, SDL_min(PIECE, v->frames - v->start - v->count));
			if (!n)
				break;
			v->count += n;
		}
		if (v->position < v->start + v->count && v->position >= v->start)
			return true;
		if (!v->loop || !v->position)
			return false;
		v->position = 0;
	}
	return false;
}

static void mix_voice(port_voice_t *v, float *out, int frames)
{
	const float scale = 1.0f / 32768.0f;
	float now[2] = { v->now[0], v->now[1] }, change[2] = { (v->gain[0] - now[0]) / frames, (v->gain[1] - now[1]) / frames };
	int second = v->channels > 1;
	v->now[0] = v->gain[0];
	v->now[1] = v->gain[1];

	// Nobody hears it: only its place moves on. The game plays the tune of the level at volume 0 below that of a fight.
	if (!now[0] && !now[1] && !v->gain[0] && !v->gain[1] && !v->ended && (!v->ogg || !v->keep || v->count == v->frames)) {
		float way = v->part + v->step * frames;
		int whole = (int)way;
		if (v->position + whole < v->frames) {
			v->part = way - whole;
			v->position += whole;
			SDL_zeroa(v->a);
			SDL_zeroa(v->b);
			return;
		}
	}
	while (frames) {
		if (v->part >= 1.0f && (v->ended || !ready(v))) {
			if (v->ended) {
				v->playing = false;
				return;
			}
			v->ended = true;  // the last frame fades to nothing
			v->a[0] = v->b[0];
			v->a[1] = v->b[1];
			v->b[0] = v->b[1] = 0.0f;
			v->part -= 1.0f;
			continue;
		}
		const short *s = v->data + (v->position - v->start) * v->channels;
		int left = v->ended ? 0 : v->start + v->count - v->position, done = 0, read = 0;
		if (v->step == 1.0f && v->part == 1.0f) {  // the frames as they are, one later
			done = SDL_min(frames, left);
			out[0] += v->b[0] * (now[0] + change[0]);
			out[1] += v->b[1] * (now[1] + change[1]);
			for (int i = 1; i < done; i++) {
				out[i * 2] += s[(i - 1) * v->channels] * scale * (now[0] + change[0] * (i + 1));
				out[i * 2 + 1] += s[(i - 1) * v->channels + second] * scale * (now[1] + change[1] * (i + 1));
			}
			read = done;
			for (int c = 0; c < 2; c++) {
				v->a[c] = read > 1 ? s[(read - 2) * v->channels + c * second] * scale : v->b[c];
				v->b[c] = s[(read - 1) * v->channels + c * second] * scale;
			}
		} else {
			float part = v->part, step = v->step, a0 = v->a[0], a1 = v->a[1], b0 = v->b[0], b1 = v->b[1];
			for (; done < frames; done++) {
				for (; part >= 1.0f && read < left; read++, part -= 1.0f) {
					a0 = b0;
					a1 = b1;
					b0 = s[read * v->channels] * scale;
					b1 = s[read * v->channels + second] * scale;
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

static void SDLCALL mix(void *, SDL_AudioStream *stream, int more, int)
{
	float buffer[1024];
	while (more > 0) {
		int frames = SDL_min(more, (int)sizeof(buffer)) / (2 * (int)sizeof(float));
		if (!frames)
			break;
		SDL_zeroa(buffer);
		for (port_voice_t *v = voices; v; v = v->next)
			if (v->playing)
				mix_voice(v, buffer, frames);
		for (int i = 0; i < frames * 2; i++)
			buffer[i] = SDL_clamp(buffer[i], -1.0f, 1.0f);
		if (SDL_GetAtomicInt(&silent))
			SDL_zeroa(buffer);
		SDL_PutAudioStreamData(stream, buffer, frames * 2 * sizeof(float));
		more -= frames * 2 * sizeof(float);
	}
}

const char *port_sound_open(int rate)
{
	if (!output) {
		SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, rate };
		output_rate = rate;
		if (!SDL_InitSubSystem(SDL_INIT_AUDIO) || !(output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, 0)))
			return SDL_GetError();
		SDL_ResumeAudioStreamDevice(output);
	}
	return 0;
}

void port_sound_close()
{
	if (!output)
		return;
	SDL_DestroyAudioStream(output);
	output = 0;
	while (voices)
		port_voice_delete(voices);
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

const char *port_sound_driver() { return output ? SDL_GetCurrentAudioDriver() : "none"; }

static port_voice_t *add(port_voice_t *v)
{
	v->step = (float)v->rate / output_rate;
	rewind(v, 0);
	SDL_LockAudioStream(output);
	v->next = voices;
	voices = v;
	SDL_UnlockAudioStream(output);
	return v;
}

static port_voice_t *drop(port_voice_t *v)
{
	if (v) {
		if (v->ogg)
			ogg_close(v->ogg);
		SDL_free(v->file);
		SDL_free(v->data);
		SDL_free(v);
	}
	return 0;
}

port_voice_t *port_voice_new(const short *samples, int frames, int channels, int rate)
{
	port_voice_t *v = (port_voice_t *)SDL_calloc(1, sizeof(port_voice_t));
	size_t size = frames * channels * sizeof(short);
	if (!v || !(v->data = (short *)SDL_malloc(size + 1)))
		return drop(v);
	SDL_memcpy(v->data, samples, size);
	v->count = v->frames = frames;
	v->channels = channels;
	v->rate = rate;
	return add(v);
}

port_voice_t *port_voice_stream(const void *file, int size, bool loop)
{
	port_voice_t *v = (port_voice_t *)SDL_calloc(1, sizeof(port_voice_t));
	if (!v || !(v->file = SDL_malloc(size + 1)))
		return drop(v);
	SDL_memcpy(v->file, file, size);
	if (!(v->ogg = ogg_open(v->file, size)))
		return drop(v);
	v->channels = ov_info(&v->ogg->vf, -1)->channels;
	v->rate = ov_info(&v->ogg->vf, -1)->rate;
	v->frames = (int)ov_pcm_total(&v->ogg->vf, -1);
	size_t frame = v->channels * sizeof(short);
	v->keep = loop && v->frames > 0 && v->frames <= MOST_KEPT / (int)frame && (v->data = (short *)SDL_malloc(v->frames * frame));
	if (!v->data && !(v->data = (short *)SDL_malloc(PIECE * frame)))
		return drop(v);
	return add(v);
}

void port_voice_delete(port_voice_t *v)
{
	if (output)
		SDL_LockAudioStream(output);
	for (port_voice_t **p = &voices; *p; p = &(*p)->next)
		if (*p == v) {
			*p = v->next;
			break;
		}
	if (output)
		SDL_UnlockAudioStream(output);
	drop(v);
}

void port_voice_play(port_voice_t *v, bool on, bool loop)
{
	SDL_LockAudioStream(output);
	if (on && !v->playing) {
		v->now[0] = v->gain[0];
		v->now[1] = v->gain[1];
		if (v->ended)
			rewind(v, 0);
	}
	v->playing = on;
	v->loop = loop;
	SDL_UnlockAudioStream(output);
}

bool port_voice_playing(port_voice_t *v)
{
	SDL_LockAudioStream(output);
	bool playing = v->playing;
	SDL_UnlockAudioStream(output);
	return playing;
}

void port_voice_gain(port_voice_t *v, float left, float right)
{
	SDL_LockAudioStream(output);
	v->gain[0] = left;
	v->gain[1] = right;
	SDL_UnlockAudioStream(output);
}

void port_voice_rate(port_voice_t *v, float rate)
{
	SDL_LockAudioStream(output);
	v->step = rate / output_rate;
	SDL_UnlockAudioStream(output);
}

void port_voice_seek(port_voice_t *v, int position)
{
	SDL_LockAudioStream(output);
	rewind(v, SDL_clamp(position, 0, v->frames));
	SDL_UnlockAudioStream(output);
}

void port_voice_info(port_voice_t *v, int *rate, int *frames, int *position)
{
	SDL_LockAudioStream(output);
	*rate = v->rate;
	*frames = v->frames;
	*position = v->position;
	SDL_UnlockAudioStream(output);
}

bool port_ogg_open(port_ogg_t *o, const void *file, int size)
{
	ogg_t *ogg = ogg_open(file, size);
	if (!ogg)
		return false;
	o->ogg = ogg;
	o->channels = ov_info(&ogg->vf, -1)->channels;
	o->rate = ov_info(&ogg->vf, -1)->rate;
	o->frames = (int)ov_pcm_total(&ogg->vf, -1);
	return true;
}

int port_ogg_read(port_ogg_t *o, short *samples)
{
	int n = ogg_decode((ogg_t *)o->ogg, samples, o->frames);
	ogg_close((ogg_t *)o->ogg);
	o->ogg = 0;
	return n;
}
