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
