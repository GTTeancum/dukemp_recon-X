# Xbox memory and processing efficiency

Owner direction 2027-01-01 00:02 ET: prioritize genuine leaks,
avoidable retained memory, safe reclamation/collection and processing
speed over production scenario traversal until resource headroom is
healthy. Target approximately 50 MiB footprint on the original
64 MiB machine (roughly 14 MiB physical headroom for the total
console profile), not just barely surviving each load. This target
is not yet measured as achieved. Maintain source behavior, asset
quality, original analog audio and gameplay parity. The source
campaign and scenario tests remain required for regression and
completion. No synthetic results or reduction in visual quality.

## Measured frontier

- Original normal current profile: 16 MiB fixed source pool,
  ordinary 2 MiB primary stack, paired native color buffers,
  source-faithful DXT where applicable, existing source-owned
  cache/staging reclamation. Analog output only, digital
  intentionally stubbed. Retain this baseline in comparisons.
- Normal recovered A01 traversal earlier sampled about 3.62 MiB
  minimum free and about 5.02 MiB at the user's live query.
- Separate original-map diagnostic sampled A02 ~4.71 MiB floor;
  Gatoroid ~4.02 MiB; Porkchopper ~2.17 MiB through combat and
  recovery; weapon room ~2.16 MiB at its menu sample; E06P01_A03
  ~0.973 MiB. Distinct scenes, not an exact A/B allocation delta.
- E03P02_A02 first epoch reached only 18 free 4 KiB physical
  pages (72 KiB), with 1,027/1,027 completed resource uploads,
  GL0, and an unexplained restart. The second unmodified
  diagnostic epoch also restarted unexpectedly; an early
  loading sample had two available physical pages, and its
  final completed gameplay sample had 129 pages. The second
  epoch had actual native Right input pairing; no confirmed
  causal input, ordinary death marker, GL failure or persisted
  abort was recorded for the restart. This is a repeat of the
  resource pressure and restart, not a proved reset mechanism.
- Later scene-specific proof must report peak and floor, not
  idle memory alone. Successful reclaim counts alone do not
  establish adequate memory; low free pages are not themselves
  proof of a leak.

## Measurement and improvement sequence

1. Instrument an isolated E03 diagnostic with the existing
   aggregate public memory census: actual kernel statistics and
   the exact pinned allocator's aggregate mallinfo/footprint
   interface. It is default-off in ordinary builds. Compare
   startup, first completed playable frames, same-scene steady
   periods, genuine transitions/recovery and identical repeats.
   This captures categories, not private game objects, and
   must not change allocation policy.
2. Treat physical, VM, pool, image, CRT arena/mmap and other
   aggregate categories as potentially overlapping. Do not sum
   them as independent physical owners. Accept receipt only with
   correct magic/version/size, even stable sequence and exact
   valid ownership/conservation invariants. Keep before/after
   endpoints; independently sampled counters can race. Separate
   invalid/racing samples, prelaunch/second-epoch observations,
   and actual complete normal presents.
3. Investigate source owners: allocation/deallocation and lifetime
   pairs, source-cache reusable versus still referenced bytes,
   whole physical release eligibility, actual retained transient
   staging and original allocator free usable versus fragmented
   memory, and fixed port overhead. Fix demonstrated leaked
   owners with ordinary destructor/cleanup ordering and a narrow
   reproducible valid-input test. Do not use indiscriminate
   frees, forced world eviction, source-state edits, or quality
   changes as a substitute.
4. For processing speed, use separately isolated exact-owner
   source candidates with numerical/render parity and matched
   workload controls. Distinguish completed presents, game
   source time, and host wall time. A faster detached host
   operation is not proof of whole-game or original-console gain.
5. Re-run E03, E06 and representative boss/room scenes from
   original startup, using immutable separate test HDD copies.
   Validate ordinary gameplay, memory floor, clean source
   lifecycle, and source object identity before promoting a
   candidate. Keep the full natural campaign verification
   independent from direct-map diagnostics.

## First aggregate E03 census (2027-01-01)

Actual isolated original-map diagnostic, same 16 MiB source pool,
2 MiB main stack, and render quality; one display observer only.
All listed receipts passed version, stable sequence and aggregate
allocator invariants. Free pages are actual 4 KiB physical pages;
CRT and VM totals overlap physical accounting.

| Completed presents | Free pages | VM committed bytes | CRT footprint bytes | CRT used bytes | CRT free bytes |
|---:|---:|---:|---:|---:|---:|
| 0 | 8227 | 25780224 | 3670016 | 3624872 | 45144 |
| 15 | 490 | 56229888 | 34115584 | 34100184 | 15400 |
| 23 | 117 | 56967168 | 34836480 | 33335864 | 1500616 |
| 143 | 348 | 56160256 | 34021376 | 32904232 | 1117144 |
| 263 | 255 | 56094720 | 33955840 | 32705832 | 1250008 |
| 310 | 56 | 56233984 | 34086912 | 32887256 | 1199656 |
| 430 | 57 | 56233984 | 34086912 | 32093720 | 1993192 |

The latter pair has about 0.76 MiB more allocator-internal free
bytes but almost unchanged physical availability; retention or
fragmentation is distinct from a true leak. At frame 430 the top
free region was only 54,960 bytes; a broad allocator trim is not
established as the solution. Genuine Escape later displayed the
original menu; clean original Quit was not verified.

Independent source audit found a real interrupted-script payload
leak: original `script_entity_e` destructor removes list nodes
without deleting the individually allocated `script_command_t`
payload. Optional `DUKEMP_XBOX_SCRIPT_COMMAND_CLEANUP` is default
OFF. Corrected destruction deletes payloads in the same shared
list order as ordinary completion. Current pinned compiler OFF
matches the baseline normalized COFF exactly; ON only changes the
expected shared list import, preserving constructor identity.
The corrected-only positive-input synthetic host test at O0/O2/Os
and separately linked actual native fixture each passed 1,507,353 checks, 8,191 cohorts and 90,114 returned payloads
and nodes. This is not a measured E03 heap saving: E03's tested
map has no demonstrated script-entity ownership responsible for
its specific pressure. See the separate fixture for native status.

Another concrete port-side accounting mismatch: the original
source manager charges the Xbox sound wrapper only four bytes,
while the worker may retain megabytes of independently allocated
encoded backing. Near E03 frame 310 the worker's aggregate
zero-voice encoded owner count represented about 4.75 MB; by
Escape it had dropped to roughly 63 KB, demonstrating existing
release activity. Source reference eligibility is **not** equivalent
to zero voices. The new optional metadata-only source sound cache
observer is default OFF; actual core and app OFF normalized
COFF exactly reproduce prior owners, and ON compiles both with
only the intended receipt/metadata query and private counters.
The core's module isolation OFF member matches the current member;
its ON app counterpart adds exactly one metadata-only export. No
policy or media data is altered; a normal-source native observation
must qualify the conservative source flags/ref/dependency/current
use test before considering release. An independent synthetic
host proof passed 99 checks at O0 and O2. No live reclaim amount,
quality or speed claim follows from these tests.

The two-owner observer diagnostic independently links with 198
constructor entries, unchanged kernel imports and stack, and all
existing map identities preserved (32,253 to 32,262; only two
new public metadata symbols and seven private counters).
No native eligibility result is claimed until valid receipts are
observed.
