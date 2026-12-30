# Optional pinned SDL2 playback-thread trace

The existing application callback trace may remain zero even after the
actual SDK playback thread starts. Pinned SDL2 can prepare a real paused
buffer and wait on the actual Xbox backend before calling the app. This
diagnostic observes that SDK thread's own identity, stack bounds and
actual source phase instead of guessing that a missing app callback
means the SDK thread never ran.

The exact pinned SDL2 source is not vendored or edited. The local generator
verifies SDK submodule revision 6e358f7ae77c2df55541cf63a6b1c878764ee1f5
and the exact SDL_audio.c SHA256
25f13ceeeffc5cd6f7db033084762d3bdb62285c9cbc41d2e3260a557a9cdaa7,
then writes a clearly marked private diagnostic copy, retaining the
original license. It inserts metadata-only calls inside the actual
SDL_RunAudio playback thread, not the capture function. It leaves audio
sample operations, callback/scheduler, device, mutex, actual PlayDevice/
WaitDevice, priorities and stack allocation unchanged. No audio sample,
stream/media file, or unknown stack memory is inspected.

Native compilation must preserve the SDK's actual original C flags.
Independent recompile of the unchanged original source with the pinned
SDK flags (no optimization or explicit C standard override) produced
exactly the existing 40,497-byte COFF object apart from its standard
timestamp. Compile the generated diagnostic object with the same SDK
flags plus -I<SDL2>/src/audio for its private include paths. Do **not**
inherit the app's -O2: that would change SDL assertion level. The
instrumented SDK object retains all 30 actual external code/data symbols,
and the full global-symbol census differs solely in the generated source
pathname string. The no-media native link map assigns SDL_RunAudio to
the generated object, not the unmodified SDK object. This is link
verification, not an actual playback claim.

A distinct optional native game link may add this source generator and
owner only when requested. The actual output receipt symbol is
duke_xbox_sdl_audio_thread_receipt, 128 bytes, and committed sequence
word 6 is even/nonzero. Words 7–15: actual SDK device ID, phase,
own thread ID, stack lower/upper/local/size/in-range, identity epochs.
Words 16–29: entered/returned actual SDK thread, loops, actual paused
buffer branches, app callback starts/returns, actual PlayDevice starts/
returns, actual WaitDevice starts/returns, actual mixer lock starts/
returns, GetDeviceBuf starts/returns. Word 30 is the phase argument
(buffer byte count or observed device-buffer availability where relevant);
31 is omitted concurrent/unowned observations. First actual playback thread
owns the bounded record until it really exits; no simultaneous device
records are merged.

See xbox_sdl_audio_thread_trace.h for explicit phase codes. A PlayDevice
or WaitDevice return is an observation of the original function's return;
the receipt alone never claims actual DSP/APU completion or audio output.
Likewise a current stack range does not identify an unrelated halted
thread. Correlate exact same-run SDK/app/decoder receipts with the actual
guest fault and native page measurements. No synthetic callback is called.

Actual no-media link fixture with preserved SDK C flags:
XBE SHA256 752e890de5f0dcb84ecb3dbc4fd29a2c05be3b349c110c8337da1567722a246c,
XISO SHA256 0be6b42a7a872bf12a8654b49c30169630cc9f99661dd313f6bb78d6e0054276.
No native execution was performed by this source qualification.
