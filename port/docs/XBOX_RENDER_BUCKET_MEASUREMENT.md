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
