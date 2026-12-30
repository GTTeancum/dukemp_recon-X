# Optional native audio thread trace

Enable `DUKEMP_XBOX_AUDIO_THREAD_TRACE=1` only for a native diagnostic
game build. The original SDK SDL2 callback and shared decoder worker
continue to run their ordinary source. No extra callback, fake playback,
audio sample/file capture, mixer substitution, stack memory inspection,
allocation or blocking operation is added by the trace. The separate
game-free link fixture contains no sound data and is not a playback test.

Two independent 128-byte records, each with its own writer, are exported:

- `duke_xbox_mix_thread_receipt`: actual application callback, role 1.
- `duke_xbox_decoder_thread_receipt`: actual application decode worker,
  role 2.

An even nonzero sequence represents a committed event observation; an odd
sequence is incomplete. Read twice and compare the committed sequence
before interpreting it. A zero sequence means the instrumented source
owner has not actually entered. A source event is not a hardware audio
completion. The current actual thread ID, kernel-reported stack bounds,
and a genuine local address are captured from the thread itself. The
range flag records only a direct bounds comparison. It is not proof of
whole-stack integrity or the identity of any unrelated halted thread.

The 32 little-endian words are specified by
`port/platform/xbox_audio_threads.h`. Words 8–15 are phase, thread ID,
stack lower/upper/local/size/in-range and identity epochs. Words 16–27 are
ordinary actual source entry/return, work start/return, frame count,
semaphore wait start/return, successfully drained TryWait calls, audio
lock start/return, decode start/return. Word 28 is the existing signed
worker `kept` counter when nonnegative, 29 its observed peak, 30 the
phase argument, and 31 role-specific auxiliary count (actual Positions
function returns for mix; no-work returns for decoder). The mixer never
reads the worker cache. A semaphore wait or lock call returning is not a
claim of its underlying device outcome.

Phase codes are declared explicitly in the shared header. Mix phase 1
enters, 2 starts an actual block, 3 records its mix function return, 4
records the same block conversion returned, 5/6 enter/return position
publication, 7/8 return from the callback. Worker phase 16 enters, 17/18
begin/return wait, 19 actual nonblocking semaphore take, 20 starts real
go_on, 21/22 begin/return its actual lock calls (argument 1 or 2 denotes
source acquire location), 23/24 begin/return decoding, 25/26 return
go_on false/true, and 27 actual worker return.

The existing source `kept` count includes shared decoded data. Its 16 MiB
soft target is not a hard cap: the source evicts only unreferenced eligible
encoded sounds and may exceed the target for live voices. The count
excludes private streaming rings, stored compressed file copies, library
workspaces, physical audio buffers and thread stacks. Thus a measured
cache peak must be interpreted alongside separate native physical-page
receipts. No cache limit or existing behavior is changed here.

Strict pinned native link of real SDL2/Xiph audio owner and this optional
trace succeeded. The no-media fixture has independent fixed receipt
symbols. Both host O0/O2 objects without the flag were byte-identical to
the original shared mixer; the native trace-disabled O2 object matched
apart from the standard COFF timestamp. No new native execution or
hardware completion claim is made by this link qualification.

V12 actual normal New Game observed original decoder worker ID104,
owned 256 KiB stack and actual phase progression. Before the guest
restart, actual decoder calls315 started/315 returned, 327 worker
work cycles started/327 returned, actual shared decoded cache
7,192,714 bytes current/peak (menu prior sample 2,579,670 bytes).
No app callback-thread receipt was observed. These values measure
metadata and actual decode work, not audible playback. At the last
actual loading display only 493 native physical pages remained;
the 16 MiB original soft cache target is a next legitimate
budget candidate, retaining original active voice exclusions.
Actual cause of restart is not yet attributed.

V13 independent ordinary source build (no campaign observer) repeated
actual decoder metadata: ID104, 256 KiB valid stack, 315 decode
starts/315 returns, cache7,192,714, with 493 physical pages at held
HUD. The 2 MiB candidate did not reclaim RAM; no app callback receipt
or audible playback is proven. Both linked ordinary V11b and V13
PEs retained all 198 original native constructor identities and exact
order, and the preceding three SDK constructor identities.
