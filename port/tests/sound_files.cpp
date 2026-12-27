// Compares what the mixer (platform/sdl_sound.cpp) gives with what libvorbis decodes, for every sound of a file: length, then each frame, for a sound that is kept,
// for a stream, and for both in a loop. Then a .wav. tests/run.py sounds puts the sounds of the game into the file: a size of four bytes before each.
#include "../platform/sdl_sound.cpp"

static bool compare(port_sound_t *s, const short *right, bool ring, bool loop, const char **what)
{
	const int COUNT = 512;
	float out[COUNT * 2];
	port_voice_t *v = add(s, ring);
	Sint64 frames = s->frames, end = loop ? frames * 2 + frames / 2 : frames, n = 0;
	bool ok = true;

	port_voice_rate(v, (float)output_rate);  // each frame as it is, whatever its rate
	port_voice_gain(v, 1.0f, 0.5f);
	port_voice_play(v, true, loop);
	for (; ok && n < end + COUNT; n += COUNT) {
		for (int wait = 0;; wait++) {  // here nobody plays it, so the mixer may wait for the thread
			SDL_LockAudioStream(output);
			bool there = v->playing && (at_end(v) || decoded(v) > COUNT || v->from == &s->all && s->all.count == s->length || !loop && v->position + decoded(v) >= frames);
			SDL_UnlockAudioStream(output);
			if (there || !port_voice_playing(v))
				break;
			SDL_SignalSemaphore(wake);
			if (wait > 20)
				SDL_Delay(1);
			if (wait > 5000) {
				*what = "nothing decoded";
				port_voice_delete(v);
				return false;
			}
		}
		SDL_zeroa(out);
		SDL_GetAudioStreamData(output, out, sizeof(out));
		for (int i = 0; i < COUNT; i++) {
			Sint64 at = n + i - 1;  // one later
			bool in = at >= 0 && at < end && (loop || at < frames - 1);  // the last one fades
			if (!in && (at < 0 || loop || at < frames + 1))
				continue;
			for (int c = 0; c < 2; c++) {
				float want = in ? right[(at % frames) * s->channels + (s->channels > 1 ? c : 0)] / 32768.0f * (c ? 0.5f : 1.0f) : 0.0f;
				if (ok && SDL_fabsf(out[i * 2 + c] - want) > 0.00001f) {
					SDL_Log("frame %d of %d: %g for %g", (int)at, (int)frames, out[i * 2 + c], want);
					ok = false;
				}
			}
		}
	}
	*what = "other samples";
	if (ok && !loop && port_voice_playing(v)) {
		*what = "does not end";
		ok = false;
	}
	port_voice_delete(v);
	return ok;
}

int main(int argc, char **argv)
{
	size_t size;
	char *file = (char *)SDL_LoadFile(argv[1], &size), *p = file;
	SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, 44100 };
	int count = 0, bad = 0;
	const char *what;

	output_rate = spec.freq;  // as port_sound_open, without a device
	output = SDL_CreateAudioStream(&spec, &spec);
	SDL_SetAudioStreamGetCallback(output, mix, 0);
	wake = SDL_CreateSemaphore(0);
	thread = SDL_CreateThread(work, "sound", 0);
	for (; p && p < file + size; count++) {
		int n = (int)SDL_Swap32LE(*(Uint32 *)p);
		port_sound_t *s = port_sound_new(p + 4, n);
		ogg_t *ogg = ogg_open(p + 4, n);
		int frames = (int)ov_pcm_total(&ogg->vf, -1), channels = ov_info(&ogg->vf, -1)->channels;
		short *right = (short *)SDL_malloc(frames * channels * sizeof(short));
		if (!s || s->frames != frames || s->channels != channels || s->rate != ov_info(&ogg->vf, -1)->rate || ogg_decode(ogg, right, frames) != frames) {
			SDL_Log("sound %d: other length or kind", count);
			bad++;
		} else {
			bool more = count % 10 == 0;  // all ways for some
			for (int way = 0; way < (more ? 4 : 1); way++)
				if (!compare(s, right, way & 1, way >> 1, &what)) {
					SDL_Log("sound %d, %s%s: %s", count, way & 1 ? "stream" : "kept", way >> 1 ? ", loop" : "", what);
					bad++;
				}
		}
		ogg_close(ogg);
		if (s)
			port_sound_delete(s);
		SDL_free(right);
		p += 4 + n;
	}
	// 8 bits, one channel, 22050 Hz
	unsigned char wav[44 + 3000] = "RIFF\xdc\x0b\0\0WAVEfmt \x10\0\0\0\1\0\1\0\x22\x56\0\0\x22\x56\0\0\1\0\x08\0data\xb8\x0b\0";
	short right[3000];
	for (int i = 0; i < 3000; i++) {
		wav[44 + i] = (unsigned char)(i * 7);
		right[i] = (short)((wav[44 + i] - 128) * 256);
	}
	port_sound_t *s = port_sound_new(wav, sizeof(wav));
	if (!s || s->rate != 22050 || s->frames != 3000 || !compare(s, right, false, false, &what) || !compare(s, right, true, true, &what)) {
		SDL_Log(".wav: %s", s ? what : SDL_GetError());
		bad++;
	}
	if (port_sound_new("nothing that is known, but long enough to look at it closely", 60))
		bad++;
	SDL_Log("%d sounds, %d wrong; %d MB kept", count, bad, kept >> 20);
	port_sound_close();
	return bad != 0;
}
