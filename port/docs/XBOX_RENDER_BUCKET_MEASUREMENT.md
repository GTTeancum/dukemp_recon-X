# Existing sparse source render-bucket observer

This optional existing observer remains default OFF, and is not a
performance optimization. It measures inclusive original source
phases inside the existing renderer bucket call. It does not change
draw order, shaders, geometry, resource lifetime or synchronization.
Its own GetCurrentThreadId call at every scope and sampled QPC reads
add overhead. Only relative source phase attribution within the
observer-enabled arm is valid; no FPS or physical-console claim.

The exact previously qualified native p3shared archive was independently
compared to the ordinary stock baseline: 96 ordered members, exactly
one changed (`066_r_device.cpp.obj`), no removed symbols. The source
opt-in `DUKEMP_XBOX_RENDER_BUCKET_MEASURE` changes that owner only.
The ordinary private diagnostic link has 32,455→32,465 map identities,
all ten additions in that named owner, no removals, same 198
constructors and 89 imports, all 26 non-XBE files preserved.
This is a linked private diagnostic, not a native gameplay measurement.

The new offline `tests/xbox_render_bucket_measure/receipt.py`
checks the named 280-byte observer record interpreted as 70 little
endian uint32 words. It validates header/status, exact publication
cadence, outer/nested/sample count conservation, phase pairing,
64-bit tick and residual conservation, cumulative maxima bounds,
monotonic deltas, strictly increasing host observation timestamps,
and explicit separately verified same entry epoch. Independent
runner requirements are exact named-address ownership and equal
raw repeated reads; the parser cannot infer either from a JSONL
file. The parser does not turn cumulative maxima into interval peaks.
Identical repeated rows do not broaden timing coverage.

Run host synthetic-only counterexamples:
```
python -B port/tests/xbox_render_bucket_measure/test_receipt.py
```
Actual host result: positive and duplicate checks, 36 held
counterexamples, plus first-publication/sparse observations and
64-bit high-word arithmetic passed. Synthetic fixtures cannot
establish native timings.

For a native interval first establish ordinary valid baseline and
observer-enabled builds from fresh copies of the same genuine save.
Check source ACK, visible controllable HUD/pose, all keys released,
same mode, no upload/transition/death/reload/pause during the interval,
and at least 60 completed warmup presents where appropriate. Record
>=75 host seconds of stationary real play. Use the published
display_perf.py separately to require >=60s valid covered completed
present scope, record host rates and free memory, and reject any
unexplained resets or gaps. Use `assess(rows,start,stop,True)` only
when actual same entry epoch is independently verified, with strict
in-window observation timestamps and >=3 distinct valid publications.
Source phase shares are inclusive and nested; never sum them against
the separately sampled broader frame or backend durations. Do not
attribute physical-console speed or change synchronization from this
observer. Native measurement is pending.

## Actual original Load Game menu, stock 480p observer

The independently linked named owner is at 0x439dd0 in the actual
observer image; runner takes two equal 280-byte reads. All 72
noninitial observations through host t147.023 (seq212, completed26880,
sampled420) passed snapshot and adjacent-delta integrity in the
observed single entry epoch; zero invalid or nested, TID28,
QPF733333333. First original Return paired accepted keyboard,
original Load Game script; no further keys within selected interval.
Existing display assessor f646–1865 t79.538–146.792: 1219 completed
presents/67.254 host seconds, 18.1253 per host second, smallest
sampled10s 11.4867, maximum observed gap1.474s, draw24380
(20 per frame), zero new uploads, free5190 pages. BELOW_SAMPLED_30,
menu only. Source observer inside t79.605–145.581 (seq58–210)
49 distinct publications, 19,456 completed buckets and 304
sampled, QPC sum207,737,626 ticks (283.279ms), mean931.84us per sampled
bucket. Each observed phase 0–6 has 304 calls; no nested or wireframe.

| Source phase | Sampled inclusive share |
|---|---:|
| Transform | 0.498% |
| Shader pin | 0.079% |
| Decode | 0.504% |
| Update/prune/recache vertex | 4.782% |
| Recache index | 0.069% |
| Pass context and state | 2.352% |
| Existing hw_flush | 84.213% |
| Residual | 7.503% |

The existing sparse frame phase scope f640–1792 (72 samples) separately
shows mean54.136ms inclusive, UI24.301, end/present25.310,
game3.497. Do not add or subtract these non-aligned observations.
The deterministic stride64 can repeatedly sample particular bucket
ordinals in a menu with approximately 16 ordinary buckets per frame.
No scaling of sampled timing by 64; no all-draw or exclusive CPU claim.
The observed existing flush owner dominates this menu sample, not a
new authorization to change that owner/synchronization. No menu
performance optimization promoted; actual A02 scene remains separate.

## Actual matched cold A02-entry observation, stock 480p

Fresh copied verified A02 master, original Load Game/Play ACK746,
actual settled frame2915 HP27/pistol123/pipe8/Nuke1. Actual F9
confirmation2963 then second F9 original A02/sky/stats restoration
ACK887, actual settled frame3014 same visible roof/HUD. Warm-up
to frame3065, then ordinary stationary region: no keys, no QMP
stop/capture, keyboard receipt endpoints identical, no new uploads,
same roof/HUD verified at frame3282 after interval.

Display oracle t288.943–364.612, frames3065–3232:
167 completed/75.669 host seconds (2.20698/s); min sampled10s
1.03083; maxgap1.446s; draws38274; minimum completed free pages
2279. BELOW_SAMPLED_30. Baseline from identical A02 master had
a whole-window coverage HOLD and explicit separate 68.134s
contiguous scope 2.65653/s, minimum sampled10s .98118, no new
uploads, 2281 min free. The observer incurs real overhead and
separate host environments/time; no causal perf or console FPS
inference.

Named source observer inside selected interval t289.057–363.396
seq540–660, 41 distinct publications; actual delta15360 completed
outer buckets/240 sampled, nested0, TID28, QPF733333333. Exact
619,269,534 ticks =844.458ms sampled total, mean3518.58us per
sampled bucket. Phase0/1 calls240 each; decode439; V/I470 each;
ordinary context/flush572 each; wireframe0.

| Phase | Calls | Sampled inclusive share |
|---|---:|---:|
| Transform | 240 | 0.499% |
| Shader pin | 240 | 0.027% |
| Decode | 439 | 0.286% |
| Update/prune/recache vertex | 470 | 6.387% |
| Recache index | 470 | 0.034% |
| Pass context and state | 572 | 1.530% |
| Existing hw_flush | 572 | 80.631% |
| Residual | 240 | 10.607% |

Separate broad frame phase f3072–3200 has eight timed samples
559.97ms mean inclusive: client/other 308.32ms, UI101.76,
server72.20, game46.15, end/present29.10. As in menu, deterministic
sparse phase timing is not all-draw or exclusive CPU attribution,
cannot multiply by sample stride, and phase/frame/backend intervals
are nested/non-aligned. Current observed dominant existing flush
work is not a new synchronization change authorization. No large
arithmetic win established. The observer remains OFF in normal
campaign baseline; keep original ordering and unchanged visual
behavior.

All 224 noninitial native observations from single entry through
ordinary exit passed independent snapshot and adjacent-delta
integrity, final seq862 completed110080/sampled1720. Ordinary
Escape thumbnail891, Quit896, A02/sky/stats saves900–902,
actual close status5 3543/3543, 4,444 free pages then expected
new source entry; runner normal exit0. Exact private A02 master
unchanged. Source review confirms original last_v already limits
recaching to changed actual packets, update already gates
shader/lightmap/dirty conditions, prune_v is empty, remaining
recache invokes required original stream work. No high-yield
independent source skip justified by this sampled phase breakdown.
