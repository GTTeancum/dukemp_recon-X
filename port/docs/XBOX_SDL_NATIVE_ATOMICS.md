# Optional native x86 SDL atomics and original source order diagnostics

Exact pinned SDK SDL_atomic.c SHA256
`6f54a70806f6b565d726a048d4e247b7e21e8c5b841d65b9cd1a749e4cf52ac1`.
The ordinary SDK config selected its hashed emulated CAS fallback. An
optional explicit owner recompiles only that public upstream translation
unit with HAVE_GCC_ATOMICS=1. This uses the existing upstream branch,
not a changed atomic algorithm, header, ABI, queue behavior, thread
priority or audio-output substitution. Actual target object has the
same nine external SDL definitions, no undefined symbols, no hashed
lock array, and real x86 lock cmpxchg (int/pointer CAS), memory xchg
(int/pointer Set), lock xadd (Add) and aligned loads (Get/GetPtr).
The existing public memory barrier definitions are retained. Explicit
`DUKEMP_XBOX_SDL_NATIVE_ATOMICS=1`; without opt-in prior SDK owner remains.

Actual detached A/B `port/tests/xbox_sdl_atomic_native/build.sh NXDK
LLVM_BIN NEW_OUT`: baseline and candidate both native PASS57 checks,
two distinct real SDK threads, 2048 iterations each, four independently
verified exact permutations of 4096 returned old values, 32 forced
int and 32 forced pointer CAS first-attempt failures, 64 executed barrier
rounds, three genuine handle closes. Zero worker errors. Baseline 73ms,
candidate 67ms actual elapsed in this tiny fixture (not performance
ranking). Duplicate native receipt SHA256 baseline
`b3872ea9307d8699a60e1affd3603d1409f865a22d43b230865b49446bf091bf`,
candidate `dc5dfa556f091f13b08f19ecddd5a3b5f1626fc5eb84e6b3f9dcebccf6d6f8e8`.
Both exact linked owner maps all nine exported functions exclusive.

The optional independent original producer-order phase receipt brackets
exact existing written/taken reads, real full-queue waits, semaphore
signals, actual writes and returns. No new SDL atomic call or queue
operation is introduced; no media/file/voice data or pointers logged.
`DUKEMP_XBOX_AUDIO_QUEUE_TRACE=1` enables it; existing numeric worker
trace is independent. Real R32 paused at TV669, with sampled own PCs
in SDK Sleep/SleepEx and two samples on the real hashed bucket19. The
prior sample's ESP also falls inside the later independently observed
R33 SDK mixer stack bounds, although this does not establish identical
thread/operand or deadlock causation. Native direct atomics remove the
hashed lock dependency without changing source order semantics.

Actual R33 diagnostic with original SDK atomics continued through TV,
natural first map e01p01_a01, real requesting connection773,
spawn request778, HUD801, sky807, presented first-map frames and actual
later actor/particle scripts. Actual standard HID right/space/right/esc
were sent; subsequent source e01p01_a01 avatar/camera924, restored
sky935 and connection ACK937 reached. Actual later direct RGB8 texture271
64x32 required8192 bytes with0 free, GL1285; no observed audio queue
wait or decoder/mix stall in R33. No first-map movement acceptance based
solely on those log entries. The atomic candidate is independently
qualified then normal-source native R34, same31 existing platform
objects and original archives, one explicit SDL object; all12 modules,
198 ordered original constructors,3111 API identities and19 named
receipt owners strict link audit pass. Real R34 result remains separate.

R34 actual same original DXT policy normal source with native atomic
owner: cinematic progressed naturally to first map again and rendered
1235 completed frames /1700 texture uploads before a later second
source reattach (avatar camera920, sky restore929, connection ACK932).
No observed audio queue full stall; original source through first map
and real native DXT operation. The subsequent direct RGB8 8×4
texture126 needed a new small backing page when physical memory had
reached zero, GL1285, no first-level control proof from this run.
Screenshot attempts used incorrect display receipt field offsets and
were rejected, not visual results. R33/34 progress does not prove
R32's earlier exact lock owner or an exclusive causation claim.
