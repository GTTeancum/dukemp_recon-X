# Optional idle decoded sound-cache retirement

Separate app-only option `DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE=1`,
initial isolated comparison against the qualified source-pressure
profile (core source pressure must be explicitly ON). Default OFF.
Uses the existing worker idle branch only, after normal order processing
and no hungry voice. Same original oldest/no-voice/encoded-backed
predicate and original `forget_data` as the existing cap path. No
source encoded owner, live voice, decoded-only WAV, decoder behavior,
read sizes, media content, signal timing or new worker is changed.
Fresh actual physical pages start below 512, stop at 768, one attempt
per eight real idle returns. Original worker releases after original
unlock; exact logical `kept` delta and owner postconditions measured.

`./build_host.sh LLVM_BIN NEW_OUT`: positive typed synthetic owners,
actual allocation/free counts and exact original `forget_data`, no
decoder or audio data. O0/O2 actual ASan+UBSan trap PASS19 each, 4
retirements / 2,146,600 logical synthetic bytes, six real host
allocations/frees, exact active voice and decoded-only exclusions,
original oldest tie/order and modeled re-decode. LeakSanitizer cannot
operate in this host environment and was disabled; ASan remains active.
No synthetic physical-page claim. Pinned app OFF independently equals
existing encoded source-pressure ON; ON compiles, no removed symbols,
new receipt and private helper functions only. Native real decoded
cache retirement and actual physical headroom still pending.

The tighter separate `DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE_TIGHT=1`
requires explicit idle pressure candidate. Only pressure thresholds
change to 128/256 pages; absent/0 exactly reproduces the original
512/768 object. The expanded source-derived fixture enumerates all
16,385 valid numerical free-page values with both starting active
states and verifies one real check per eight ordinary idle returns.
Actual broad O0/O2 each PASS115,235; tight each PASS114,851; both
preserve the same four original retirements and modeled logical
bytes. Same pinned app size and symbols, OFF/0 exact. Actual tight
A/B native memory and workload comparison pending.
