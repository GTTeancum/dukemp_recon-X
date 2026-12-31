# Native source-request stream measurement

The existing decoder/mixer cache split identified live referenced decoded
shared buffers, but could not tell whether an allocation came from an ordinary
effect request or the game's explicit stream request. Existing
`sound_device_t::open_voice` calls `port_voice_stream` only for the original
SEF_STREAM path and creates a fresh owner; ordinary effects call
`port_voice_new`. The new optional measurement tags each newly allocated
voice before ORDER_ADD. The source worker observes existing owner metadata
under its existing lock, counting unique sounds by live request cohort.
No encoded or PCM bytes, asset names or new decoder calls. No changes to
source request, selection, decoder, voice, loop or playback behavior.

Opt-in `DUKEMP_XBOX_AUDIO_STREAM_MEASURE=1` requires
`DUKEMP_XBOX_AUDIO_THREAD_TRACE=1`, and is not enabled by default.
Receipt 224 bytes: accepted/live/shared/rings/playing/ring-byte counts in
effect / nonloop stream / loop stream; unique sound/decoded/encoded counts
in no-ref / effect-only / nonloop / loop / mixed; candidate sole encoded
currently shared looping stream only; threshold counts/logical savings
at 256 KiB / 512 KiB / 1 MiB. Excludes shared effect, mixed or decoded-only
owners and requires consistent actual live refs/kept. Estimates are logical
bytes, not observed physical page savings. Invalid/overflow records are not
evidence.

Synthetic numeric-only fixture (no media or SDL/Xiph calls) passed host
O0 and O2 UBSan with strict warnings, shared owner aggregation, threshold
savings, epoch stability, drop and invalid tag. Compile:
`c++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fsanitize=undefined -Iport/platform port/tests/xbox_audio_stream_sources_smoke.cpp -o /tmp/audio-stream-sources && /tmp/audio-stream-sources`.

R37 ordinary bridge: sole change in actual platform object sdl_sound.obj;
20 existing named receipt identities retained and exactly one new ordinary
writable receipt in that object; 12 modules/198 ordered constructors and
API identities matched; mapped image1286 pages unchanged. XBE SHA256
`d18ccb5093d8e474baea35b4c96c26a9b490a84a6d0007494f0aae4169ae14c9`.
Actual original intro source normal run: valid metadata, 2 sole encoded
loop-stream shared owners with 3665918 decoded bytes, estimated genuine
existing ring131072 aggregate, largest1927164. Both pass 1MiB threshold,
potential logical savings3534846; all original ordinary effects remain
outside this class. This is actual observation, not a physical savings or
audible output claim; first-map repeated recovery and native ring operation
remain separately measured.

R37 normal first-map player control was repeated. Actual submitted
frame561 showed Duke with full HUD, health100, ammo25; real ordinary
Right/Alt/Ctrl and later frame630 showed Duke aiming a live muzzle flash
at the original enemy, ammo24 and health60, with genuine source actor and
particle scripts. Subsequent original existing-avatar reattach showed
one actual sole encoded loop-stream shared owner at 1927164 decoded bytes,
ring65536, possible saving1861628 bytes at 1MiB. Other decoded effect owners
remain distinct (2417366 bytes latest). Then real direct RGB8 64x128
texture290 at zero free physical pages failed GL1285. Last pre-reset
700 completed presents, 1685 uploads, 283 free at last display, no stage
retirement in this run. The candidate is relevant to the measured
reattach pressure, not just the intro.

## Optional 1 MiB original stream loop policy

R38 candidate changes only the existing LONG_STREAM threshold for explicit
native opt-in `DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M=1`, default stays 4 MiB.
Existing `port_voice_stream` and `port_voice_new` behavior and encoded-owner
gate are unchanged. No migration of live voices, no data/decoder changes,
no ordinary effects or decoded-only WAV routing affected. Existing private
ring keeps requested absolute stream position and original loop/seek,
decode, order, voice, and retirement semantics. Increased streaming may
raise decoder workload: actual callbacks/worker progress and allocation
must be verified; these counts do not independently prove audible parity.

`python3 port/tests/xbox_audio_loop_stream_policy_smoke.py` extracts
the actual source admission constant, original policy, and original logical
owner selection into numeric synthetic harness. Actual 25 checks each
at O0/O2, normal 4 MiB and candidate 1 MiB, all UBSan and strict warnings.
Includes both measured owner sizes, exact mono/stereo threshold boundaries,
nonloop streams, nonencoded and ordinary effect exclusions. Linked R38
XBE SHA256 `9fccb4344e6cc3c4bd7914b1dd04a039f3347c08ea0135e2165f1a3a963758ff`;
sole actual platform object sdl_sound.obj changed; strict 12 modules,
198 constructors and all21 named receipt owners passed, mapped image1286
pages unchanged. Normal native comparison separately in progress.

R38 real normal intro+story Return, source669 original TV UI. Valid 1MiB
receipt: original live cohorts effect1/nonloop1/loop2; shared1/0/0,
rings0/1/2, actual ring bytes0/65536/131072; only effect899636
decoded shared. Prior same-phase R37 had two loop-stream shared owners
3665918 decoded bytes and no loop rings. The actual new loop ring bytes
are 131072, difference3534846 logical bytes; original encoded owners
retained. Last matching TV-stage samples observed about 2008 physical
free pages in R38 versus1051 in R37, with differing exact render timings
and allocation history, so not attributable entirely to this change.
Actual worker/mixer progress continued (1606 mix callbacks,
1491 decode returns, queue655/654 no full waits). Further first-map and
reattach verification pending; no audio audibility claim.

R38-r1 later reached original first campaign map and sky805, but a distinct
64×64 RGB8 compressed texture297 allocation failed GL1285 at zero physical
pages before first-map control. Last actual display574/540 successful uploads,
48 free physical pages; valid source metadata had nine shared effect voices,
two original loop streams as private rings with196608 actual ring bytes,
3264488 logical shared decoded bytes (ordinary effects), zero other shared
decoded classes. The intro optimization worked but did not make every run
stable; actual allocation-time pressure remained. The earlier R36/R37
first-level control and firing proofs stand independently.

## Separate optional decode-depth observation (no allocation change)

Existing shared audio buffers allocate the complete declared capacity before
incrementally decoding prefixes of up to PIECE frames. The actual count under
the existing worker/mixer lock is a meaningful measure of how many bytes
have been published; a future sparse stable virtual reservation could only
be evaluated if actual unused prefix pages are significant. This observer
reads metadata only, no samples, allocation, decoder operation or playback
policy change. It validates shared start0, count within original room/frames,
source kept accounting and encoded-vs-decoded-only membership. It counts a
potential arithmetic page difference for eligible encoded buffers at least64KiB,
rounding capacity and published prefix to pages plus one metadata page; this
is NOT current physical memory accounting or an implementation of sparse
audio. Opt-in `DUKEMP_XBOX_AUDIO_DECODE_DEPTH=1` requires original audio
thread trace. Actual 104-byte independent receipt and existing 21 receipt
roots, 12 source module/198 constructors and API identities preserved.
Only actual platform sdl_sound.obj changed, mapped image1286→1288.
Host numeric no-media smoke fixture O0/O2 with strict warnings and UBSan
passed full/prefix/zero-prefix/partial/reference accounting, exact candidate
pages, progressing completion and invalid bounds. R39 candidate XBE SHA256
`e141cfb059b8731283c0755a67d51b30eca73791b53404196f18f56fbbf741ad`;
actual ordinary run separately pending.

R38-r2 repeated the intro qualification with actual loop ring131072 and
same observed TV-stage 2008 free pages. The ordinary first campaign ACK780,
HUD798, sky804 again advanced, but early actual BC3 texture300 128×128
allocation failed GL1285 with 3 free pages (full chain6p, short3p),
605 completed presentations. Latest pre-reset source metadata:
ordinary effects2961896 shared decoded bytes, original loop rings196608,
encoded loop owner bytes2556801, 10 real live voices, 5 shared playing
and 2 ring playing, actual mixer4100 callbacks and decoder10546 returns,
queue1262/1259 without full waits. Both R38 runs failed at initial
first-map texture pressure, whereas earlier R36/37 achieved control.
Differences include actual residency and audio owner class/timing;
the 1MiB option remains a diagnostic (not a default or universal memory
improvement). Keep the 4MiB baseline readily reproducible. The next
depth observation measures potential allocation changes rather than
assuming decoded capacity equals touched data.

R39 actual metadata observation: intro startup briefly showed up to185
arithmetically potential pages, but by original TV source669 the encoded
899636 bytes were entirely decoded; later intro 2063554 full/prefix exactly,
potential0. Actual first map reached source sky and early submitted
frame540, then distinct BC3 RGBA8 texture352 128×128 failed at0 pages.
Last actual valid prefix receipt: encoded shared2451284 logical,
2422464 published prefix, six referenced sounds, one partial owner,
potential6 pages (199 full /193 prefix+metadata). This is too small at
the measured pressure frontier to warrant a new virtual audio allocation
owner. No such allocation change was made. The 1MiB diagnostic again
failed before control; R40 restores original 4MiB admission while retaining
optional observation and adding separate texture opacity observation.
