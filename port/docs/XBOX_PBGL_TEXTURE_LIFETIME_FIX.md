# Correct pinned PBGL texture lifetime after actual sparse-name proof

The pinned MIT PBGL revision is `017ab17c4530bf3e2ad446a50de9b18ea6011548`.
Its existing texture manager increments/decrements `tex_count` for live
names but uses `tex_cap` for slot indices. Mode teardown and the
used-texture-memory query incorrectly stopped at `tex_count`. Existing
actual `glDeleteTextures` itself correctly frees the named native texture.
Another existing source issue: default slot0 really allocates a small
texture but is not marked as a user-generated/used name, so the teardown
`used` condition omitted its allocation. These are ordinary public
backend resource-lifetime defects, not yet shown to be the cause of the
current game's allocation failure or evidence of skipped source behavior.

## Actual pinned baseline native result

An isolated synthetic Xemu test used actual mode open, three real 256x256
RGBA8 textures (262,144 bytes each), normal GL deletion of the lowest
name, and actual PBGL mode close. The separately controlled normal cycle
explicitly deleted all live names. The sparse cycle left two live names
for actual documented mode teardown. A subsequent empty real reopen and
close established the warmed baseline. This uses no original assets/audio.

Two stable native terminal 168-byte receipts matched exactly. Actual
19/19 observation checks completed:

| Real pages free | Control | Sparse |
|---|---:|---:|
| Before actual mode open | 15769 | 15737 |
| Opened | 14404 | 14403 |
| Three genuine uploaded | 14212 | 14211 |
| Lowest name deleted | 14276 | 14275 |
| All explicitly deleted | 14404 | not requested |
| Closed | 15737 | 15672 |

Both generated names 1,2,3, had actual count4 including default and
count3 after deletion, and initial actual query786,432 bytes. The original
query after low-name deletion reported only262,144 bytes even though two
real 262,144-byte textures remained. The warmed subsequent empty reopen
had 14,338 free; closing it recovered to 15,671, versus 15,672 before it.
The sparse cycle's actual -65 page delta versus warmed empty cycle's -1
page delta isolates 64 extra physical pages (262,144 bytes) corresponding
to the omitted live high name. The initial control's -32 pages include
first-use warm-up and must not be used as the only comparison. The ordinary
empty mode loss is consistent with the allocated default texture omission.

Baseline native XBE SHA256
`aa02dd2917c0aa1cc0edc71f1647315281cba69ddb146eacbb17fc30467b0536`;
XISO SHA256 `5948d0bacd7163f45a2e5b7ff5a2628f63e804164ea99654b90b999d51d83d56`.

## Narrow source-only correction

`tools/prepare_xbox_pbgl_texture_lifetime.py` verifies the exact separately
provided dependency Git revision and actual `texture.c` SHA256
`4ab9380123d94495a5f6b34e8346f34c131e63ccaab9c8b2508e3078352d4bde`.
It emits an explicitly modified private source copy outside that checkout,
not vendoring dependency bytes. It scans full capacity on actual mode
teardown and releases each nonnull actual allocation (including default
slot), then clears pointer/count/cap. It preserves ordinary glDelete,
texture upload and user-defined allocated-byte query predicate while
iterating complete capacity rather than sparse live count. Empty/failed
open maintains null/zero state, including existing default allocation
failure, preventing the new capacity scan from reading a freed table.
The cleared ownership state permits ordinary repeated teardown. No game
source change, alternate media, extra caller-side deletion, or synthetic
allocation result is introduced.

Actual unchanged pinned C recompile matches existing `texture.obj` byte
for byte when only its standard COFF timestamp is normalized:
`7d3e0ef6e6397b2b008596a6bfa0abea81745973eafa244fb306dff83f83cbed`.
Corrected private object normalized SHA256
`01e64d113fc52d7a965070d38409d4f4fe46f812942b276f5de336c772356d90`.
Global symbol census is unchanged: 39 entries, 23 public code definitions
and 16 original undefined dependencies. The actual link map verifies all
23 public functions resolve exclusively to the explicit corrected object;
original PBGL archive member `texture.obj` is not extracted. `tests` includes
a synthetic O0/O2 UBSan oracle compiled from exact generated lifecycle
function bodies; both passed sparse occupancy, default allocation,
palette, empty/unallocated slots, repeated close, table/default allocation
failure and genuine new table after teardown.

The identical native sparse fixture links with the correction via
`tests/build_xbox_pbgl_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT sparse-fixed`.
Corrected v2 XBE SHA256
`327ae0269a33b6aef4ba11bc0a296426e68b28f30ab1d31a85369b4ad35386be`;
XISO SHA256 `a0e354a1fa0b363c78322c41d1e97ea5267b858db50c34ff4b6a538a2b2de576`.
The native same-fixture correction run is separately required before
claiming the leak is fixed. Expected real user query is 524,288 bytes after
the low-name deletion and no extra warmed physical-page loss on sparse close
relative to empty close. No candidate game link or game milestone proof
follows merely from this source/fixture link.

## Actual corrected native same-fixture PASS

Two identical terminal receipts, 19/19 observation checks and both
independent no-leak criteria passed. After three actual textures
and low-name deletion, native query reports the true 524,288 bytes
remaining. Sparse cycle before/open/upload/delete/close pages:
15740/14406/14214/14278/15740. Subsequent empty reopen/close:
14406→15740, starting from15740. Thus sparse mode close and
warmed empty close both returned to their exact pre-open physical
page count (baseline losses65 and1 pages respectively). Three
uploads still consumed192 real pages; low delete returned64.
Initial first-use control cold warm-up loss31 pages remains distinct.
Stable receipt SHA256
22a02dd321a4abf942a0f9155ae11977c09d85b6af03facb14a738a4a123f1f1.
Corrected independent native XBE SHA256
327ae0269a33b6aef4ba11bc0a296426e68b28f30ab1d31a85369b4ad35386be.
No source game integration or map/gameplay acceptance yet.
