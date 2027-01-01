# Compatibility texture metadata lookup

Default off. App builder `DUKEMP_XBOX_GL1_TEXTURE_META=1` uses a
16-entry metadata-only cache in shadow mode: original list result
always authoritative. `=2` is the separate direct-cache trial, never
changes source texture/storage/GPU owners or quality. Exact key and
pointer invalidation precedes the original free; original record and
list order retained. Both modes track sparse aggregate numeric counts.

`./build_host.sh LLVM_BIN NEW_OUT`: synthetic actual metadata functions,
no GPU or media. Actual O0/O2 ASan and UBSan all six mode/opt combinations
pass: OFF405,629, each active405,637 checks, 34,150 lookups, 10,507 hits,
23,643 misses, 5,469 true metadata creates/frees, 223 invalidations; list
8,005,996 vs direct7,286,535 nodes, no mismatch. LeakSanitizer disabled
only in this host test because unavailable under ptrace; ASan remains
active and owner counts equal. Not a native hit rate or speed claim.
Pinned target absent/0 exactly reproduce prior owner, shadow/direct
compile successfully; isolated shadow-only E03 link preserves all
original map identities and kernel imports. Actual native shadow
qualification must precede direct trial. No new GPU lifetime policy.
