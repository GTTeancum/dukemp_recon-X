# Original hardware LRU head removal A/B

This is a detached Xbox fixture, not a game progression or production
change. It builds from the original `c_item_t::hwlru_remove` body in
`src/prism3d/memory.cpp`, with a pinned source hash. The candidate adds
only the missing clearing of a surviving new head's backward link. The
fixture uses the original source types and 152-byte i386 `c_item_t`.

Run `sh port/tests/build_xbox_hwlru_head_smoke.sh NXDK LLVM_BIN NEW_OUT`
with the pinned SDK and LLVM20.1.8; the two generated source hashes are
checked before the build. Boot each generated XISO separately in Xemu.
Read the named `duke_hwlru_fixture` symbol at the corresponding link
map address (0x28000 in the actual builds), nine little-endian words.
No game assets are needed. The fixture exercises all 136 independent
removal positions in lists of 1–16 entries, compares whole item/source
metadata, exact surviving forward/backward links, and a second unrelated
hardware type. For the baseline's known stale link, it does not traverse
the invalid reverse chain.

Actual Xemu, 10:08 ET, two matching terminal reads per variant:

- Baseline `[1213353028,1,36,1,3402,0,136,15,0]`: all fixture checks
  passed; 15 original stale-head backlinks isolated, zero other failures.
- Candidate `[1213353028,1,36,1,3537,0,136,0,1]`: all checks passed,
  zero stale-head backlinks and zero failures.

The exact detached receipt file SHA256s were
`c3d76a160ca68f3f3b9c1d291c34de95819636c812435d22939f4edfbbfdc458`
and `3efe91723f4fd1d3bbad49b83e15a640d0b0a6ab94f262e2f2105fef8d4244ff`.
The original source is unchanged. The full normal game still needs an
actual matching failed predicate and native rerun; this fixture alone
is not proof of a first playable map or a production renderer fix.
