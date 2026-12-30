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

## Actual original-game confirmation (10:12 ET)

The ordinary V52 native run again reached actual original source
`server_load('e01p01_a01') : loaded` (646) and `world_alloc : allocated`
(647), 231 rendered presents and 455 completed source texture uploads.
After the unchanged fatal guard, the existing ordinary abort owner
retained an exact preopened-file record: version3, 380 bytes read,
matching token, checksum verified, real caller 0x20d885 and same thread.
The exact 87-byte reason was:

```
reclaim f=000000e7 id=00000045 root=00000000 link=00000002 item=00000000 p=00000000 s=1
```

Only the surviving older/new-head backlink predicate failed (frame231,
texture69). Root and item masks zero, source slot valid, physical owner
zero. The detached A/B isolated the exact original source defect. It is
now justified to enable the narrow correction in the Xbox core via
`DUKEMP_XBOX_HWLRU_HEAD_FIX=ON`, leaving the default and original `src/`
unchanged. The actual overlay OFF object matched the existing 19029-byte
raw and 19712-byte namespaced source object modulo COFF timestamp; ON
retains all 93 global/undefined symbols. V53 archive order unchanged,
only `023_memory.cpp.obj` replaced of 63 members. The existing strict
renderer postcondition is unchanged. Actual ordinary V53 gameplay test
is underway; first controllable level is not yet verified.

## V53 ordinary source fix progression (10:19 ET)

The narrow correction passed the previously failing normal renderer
transition. Original first campaign map connection and real avatar
spawn reached source serials 674–682: source spawn request, original
player script, connection/spawn ACK, actual entity found and avatar
spawned before camera attachment. All 96 sampled original reclaim
callbacks completed, 227 real presents and 445 completed texture
uploads. No prior fatal reclaim receipt appeared. Last sampled free
pages were170; that sample is not a current fault-time allocation.
The bounded monitor stopped with source serial682 unchanged for120s;
camera/WM/HUD attachment and actual controlled movement were not
verified. The cause is not established. A second unmodified binary
launch will observe the running guest instruction pointer at a stable
hold, without changing source flow or replaying a later routine.
