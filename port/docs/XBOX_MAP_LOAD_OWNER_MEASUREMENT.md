# Optional source map loader request ownership census

Latest actual stock 720p start reached E01 A01 avatar/camera/HUD and sky,
but restarted under low physical memory. This is a passive source-only
observer to quantify whole-input scratch versus simultaneously requested
final geometry/lightmap/visibility/box storage, not a reclamation policy.
The original map loaders already perform actual source allocation and
release; the original input must remain live through existing parsing and
output construction. Final owners retain their existing lifetimes.

The single shared observer runs after real nonnull input allocation and
successful final allocation, and after original input free returns on
all eight original release branches across the four cohorts. It publishes
only numeric requested sizes/counts/cumulative traffic and observed
scratch overlap; no data, names, pointers, new allocation, freeing,
format changes, memory-pool changes, or source-order changes. Requested
size is not resident physical bytes; cumulative output is not live output.
An original void free returning does not prove actual physical reclaim.

## Qualification

- Canonical baseline 21687 bytes SHA
  `00f93577ca5e85ef79156cf75d892d463d0347da1f6c8fc2de21a876c2a4d69d`;
  candidate 31806 SHA
  `6b86324cf0bfec35ff01dcd417d5db50e8b34ef0c9c3658922f3a1417b7bc22a`.
- Reproduced independently in root: pinned host O0/O2/Os each
  3,517,023 checks, 50,006 scoped events, 33,302 real alloc=free,
  zero active at end, cumulative traffic >32 bits; synthetic allocations
  respect scope, not original game material.
- Actual pinned original path OFF/0 normalized 15155 bytes
  `de67bf8973cfb16beb8c1a30adfea93098d603c3e507ec2c1dc32d0b05e410c3`;
  ON18900 `df072d2580cad8614dc9b7ff8b708e2b8871644f93c6a44a261158d0d352bd65`.
  Existing archive member247 isolated OFF/0 exact, ON19732
  `43ce7cb44341563f5561a13eee6e6278b07a5b1a62fbb934c567939674da1cfb`;
  other316 Duke members byte-identical. Fresh config uses only original
  map_resources.cpp and original Os flags. Default OFF.
- Actual composed ordinary game link map32455→32459, new identities only
  member247, original198 ctor/89 imports preserved. Private diagnostic
  XBE `63d7f9177a963e7028d893ffc7bf9e58f692e907e5dec3c71421958efc96e93d`.
  Actual stock native measurement pending. No new memory saving claimed.

Authorized private archive *directory metadata only* indicated largest
individual initial intro lightmap input 887,254 B, first-area geometry
462,014 B, first-area lightmap290,005 B. These are possible raw source
requests, not runtime allocations or simultaneous physical bytes. The
largest individual A01 input is under 0.5 MiB even if it were independently
releasable; no safe elimination is established. The runtime numeric
receipt is the next evidence, not a reason to alter the input format or
original fixed pool.

## Actual stock 720p normal entry measurement

The exact private observer build cold-loaded the prior genuine 720p
preferences (no old save restore). Actual Normal selection, intro story
(frame1326) and paired Return, then natural TV hide687. Original A01
spawn/camera, music admission error805, HUD817, sky loaded and allocated
822–823. Last completed 1571/1571 at actual 1280×720, GL0, free135 pages;
then unexpected new stage7 before real player control. Last resource
sample456/455 at 128×128 fresh image, free355 during work, no returned
fault. Source restart cause remains unestablished.

Stable, valid named receipt sequence288/event144, owner28, status1,
invalid0, before reset: **48 original loader scopes, all 48 exact input
requests, final requests and scratch releases reconciled; zero active
scratch**. Peak one input, global requested scratch peak887,254 bytes,
max simultaneous input + new final request2,078,902. Stage deltas:

| Stage | Original scopes | Raw input requested and released | Final requested (cumulative) |
|---|---:|---:|---:|
| Intro | 10 | 1,186,074 B | 1,569,104 B |
| First area | 34 | 949,864 B | 1,490,404 B |
| Sky | 4 | 3,136 B | 5,448 B |
| Total | 48 | 2,139,074 B | 3,064,956 B |

Largest intro actual parent-lightmap pair887,254 input +1,191,648 final;
A01 largest actual pair mesh462,014 input +778,304 typed final. All
stage raw totals match the private directory metadata without extracting
content. Original whole-file ZIP read already decodes directly into
caller scratch and closes its file before typed output allocation; no
third full input backing. Mesh sizing and subsequent typed expansion
need the existing raw pointer; parent lightmap similarly sizes then
materializes original source layers, before actual free. Changing the
last free cannot remove the already-incurred original pair, and all
input scratch is retired at the observed pressure frontier. No safe
new material transient or leak was identified; do not change parser,
fixed pool, original releases, or infer physical saving from these
requests. Native normal gameplay control remains unverified at 720p.
