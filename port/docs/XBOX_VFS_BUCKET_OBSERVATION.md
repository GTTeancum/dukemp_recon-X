# Actual VFS bucket ownership observation

The original shared source vfs_add_dirent uses null-terminated
vfs_dirent pointer lists and grows a hash bucket in units of 16
pointers. The diagnostic observes only existing source add/prune/
remove/release operations and directory hash construction/release,
using actual allocator usable sizes of known live allocation bases and
the existing list/terminator indices. No extra traversal of directory
contents, file names or data, allocation size changes or capacity
policy changes. The pure guard test passes 100,250 modeled events and
16 invalid untouched-output controls with all totals returning to zero
under host O0/O2 UBSan; this is a metadata guard model, not native
allocator proof.

`port/tools/prepare_xbox_vfs_bucket_observation.py` accepts the exact
generated compact vfs.cpp, already port-overlaid vfs_os.cpp, original
vfs_dir.cpp and pinned header/observer include, emitting only fresh
private source. The actual generator and target compiler produced all
three exact guarded normal Os objects; macro OFF was independently
verified byte-identical after timestamp normalization in all O0/O2/Os
modes. V49 includes the ordinary strict texture LRU, compact ZIP,
app128, staging and metadata64 candidates. Only three intended archive
members changed from V48, preserving all 63 members/order.

Actual ordinary launch V49 before/at first real display:
- 26,752 complete source bucket/hash mutation events, active=bad=0.
- 23,459 adds; 0 prunes/removes/releases.
- 15,561 live buckets with 39,020 slots including the null terminators.
- 1,192,684 actual usable allocation bytes in these buckets.
- 3,293 actual directory hash owners, 250,268 actual usable bytes.

Because there were no removals/prunes/releases yet, original monotonic
growth yields the exact current requested pointer capacities:
1,005,952 bytes at quantum16 versus a hypothetical 513,344 at quantum8.
The difference (492,608 requested bytes; 15,394 sparse-half buckets)
is a meaningful candidate, NOT a claim of physical page savings.
A separate native A/B must verify sorted insertion, duplicate order,
existing shift/prune semantics, real allocator footprint and full
release before a smaller source growth unit is considered. All original
capacity behavior remains intact in V49. Receipts are aggregate numeric
metadata only and are not included in source.

Reproduce generator using exact paths:
`--vfs COMPACT_VFS_CPP --vfs-os GENERATED_VFS_OS_CPP --vfs-dir ORIGINAL_VFS_DIR_CPP --header port/include/xbox_vfs_bucket_measure.h --observer port/include/xbox_vfs_bucket_observer.inc --out NEW_PRIVATE_DIR`.
Compile three ordinary target units with the original flags, preserve
normal module ownership and constructor relocation, and enable only
`DUKEMP_XBOX_VFS_BUCKET_MEASURE` (and compact option for vfs.cpp).
Named receipt is 92 bytes, two identical stable reads with equal
begin/end event totals, no active writer or invalid event.

## Actual native representative A/B (09:49 ET)

Both standalone variants use the same independently qualified 16-byte
allocator owner and exactly 15,561 synthetic ordinary list buckets,
39,020 used pointer slots including terminators, 23,459 initial
entries. Cohort occupancy [157×17, 167×9, 4,374×3, 10,863×2] matches
the actual aggregate, not actual filenames or assets. Real allocator
list reallocations are interleaved with ordinary independent entry
allocation. Source-shaped sorted name order, duplicate mount-order
tie behavior, prune/reuse, shift and empty release were exercised.

| Actual fixture | q16 | q8 |
|---|---:|---:|
| Passed checks | 473,444 | 473,768 |
| Order and identity verifications | 85,703 | 85,703 |
| Bucket usable B | 1,192,684 | 700,076 |
| Requested pointer B | 1,005,952 | 513,344 |
| Full independent entry usable B | 656,852 | 656,852 |
| Real full footprint B | 2,031,616 | 1,572,864 |
| Free pages before / full | 15,829 / 15,349 | 15,830 / 15,462 |
| Occupied physical page difference | 480 | 368 |
| Final trim footprint / free | 65,536 / 15,829 | 65,536 / 15,830 |

Both variants allocated and released 39,020 entries and 15,561 list
owners exactly; actual reallocations 157 vs481, as expected from
smaller growth. Actual 492,608-byte bucket usable reduction, 112 fewer
occupied physical pages, same source-order checks and exact final
release. Source fixture `port/tests/build_xbox_vfs_bucket_growth_smoke.sh
NXDK LLVM_BIN NEW_OUT` builds the two standalone variants; native run
separate.

V50 normal source candidate enables explicit Xbox core
`DUKEMP_XBOX_VFS_SMALL_BUCKETS=ON`. Only existing ordinary list
growth mask and allocation count change to quantum8 in the private
source overlay; default original quantum16, directory hash16, actual
sorted insertion, reference and release unchanged. Incompatible q16
observer macro rejected; no q8 physical savings inferred from q16
aggregate. Actual project overlay generator produced exact normalized
target object identical to the real V50 test object, conditional off
exact to prior baseline. Normal launch qualification in progress.

## V50 actual original first map allocation (09:54 ET)

Normal q8 source run at the matching early display boundary measured
8,779/7,509 free pages before/after mode versus V48 8,668/7,398:
111 more actual free pages at both observed stages, consistent with
the independently qualified 112-page representative fixture. At
the ordinary main-menu boundary, surrounding original mem_sys_allocated
samples also differed by about 492,636 bytes (timing/accounting may
differ; measured actual total). Source compact ZIP cohort unchanged.
The exact source archive retains all 63 members/order, changes only
one original VFS unit; normalized machine object has only the two
growth immediates changed (mask 15 to7, byte increment64 to32),
plus COFF section checksum. PE mapped size unchanged.

The original TV transition progressed beyond all prior runs:
former texture storage allocations actually completed, source upload
count reached 438 and actual display 260 presents. The TV overlay
naturally hid (serial569). The ordinary original world transition
then read the named e01p01_a01 map, actual original scripts and
volumes, with real source `server_load('e01p01_a01') : loaded`
and `world_alloc('e01p01_a01') : allocated` at serial646/647.
An original prior GrannyInvalidHandle warning did not stop map allocation.

First playable is NOT established: during original intro disconnect,
serial650 reported the port's optional shared source texture reclaim
postcondition failure. Actual named owner receipt status4/reason6:
attempt19 of its frame, completed18, 18 postchecks and 18 verified
absence checks, last texture69/65,536 physical bytes; total real
callbacks91/completions90. Source map is allocated, but genuine
avatar/controlled first-level motion is not verified. This is a
different blocker from memory allocation failure. Preserve the actual
owner invariant and diagnose the specific failing postcondition;
do not mask it, infer a successful release or skip the normal transition.
No first-level screenshot, save or campaign completion claimed.

## V51 fatal postcondition detail (10:00 ET)

`DUKEMP_XBOX_SOURCE_RECLAIM_DETAIL=ON` is an optional core-only
observation with the source-owned texture cache enabled. It adds a
104-byte version-1 `duke_source_reclaim_failure` receipt to the exact
existing fatal postcondition branch. It does not skip or change the
actual hardware-free callback, postcondition, error or abort. The
receipt records the original root, surviving links and item-member
predicate failure masks, plus before/after numeric counters. No asset
content or names are included. The absence test remains short-circuited
when the item predicate fails; its false status alone does not prove
physical storage remains allocated. Disabled is the default. Both
conditional source variants compiled with the Xbox COFF toolchain.

The first V51 native diagnostic run again finished the TV naturally and
began the original first-map load. It reached the actual `pigoid1.sc`
read log, 225 presents, 462 completed texture uploads, 95/95 completed
source reclaim callbacks and last sampled 966 free pages. The bounded
monitor stopped after 35 seconds without new source progress. It did
not establish map allocation, a terminal postcondition receipt, a cause
for the stall, or player control. This does not supersede the V50 map
allocation evidence. A second ordinary launch of the same diagnostic
binary uses a longer observation window. No source correction is
activated based on the V51 run alone.

V51 second original-entry run reached `pig.sc` in first-map creation
then restarted. The existing ordinary abort owner independently retained
actual return address 0x20d70c; the exact linked symbol and call at
0x20d707 identify the source-reclaim status4/reason6 error followed by
the original abort. The live detailed masks were not sampled before
restart. This confirms the actual renderer guard fired again, not which
individual predicate failed. No source alteration is justified by an
uncaptured mask alone.

V52 adds optional `DUKEMP_XBOX_SOURCE_RECLAIM_PERSIST=ON`, requiring
DETAIL and an explicitly linked existing diagnostic `port_xbox_abort_reason`
owner. It encodes exactly the six numeric fields and slot-safe bit in a
fixed 87-character reason before the identical error/abort, with no
allocation, new file access, or changed source callback. Normal core
builds leave both detail/persistence disabled. The same original private
V51 translation-unit compiler flags reproduced its raw object modulo the
COFF timestamp; V52 replaced only `042_rend_if.cpp.obj` in the 63-member
archive and link succeeded. V52 ordinary native testing is pending.

## Actual native q8/q4 A/B and opt-in source candidate

The same detached fixture now accepts an explicit fourth `q4` argument
in build_xbox_vfs_bucket_growth_smoke.sh, building q8 and q4 with the
same qualified allocator. The original three-argument invocation still
builds q16 and q8. Both test images used real native Xbox allocation,
source-shaped order and identity tests, the same synthetic occupancy
histogram, and a sole explicit 21-function allocator owner. Two separate
terminal receipt reads per image were byte-identical, status1, failed0.

| Actual native fixture | q8 | q4 |
|---|---:|---:|
| Checks | 473,769 | 474,250 |
| Verified order/identity operations | 85,703 | 85,703 |
| Requested bucket bytes | 513,344 | 264,368 |
| Actual bucket usable bytes | 700,076 | 451,100 |
| Actual entry usable bytes at full | 656,852 | 656,852 |
| Before/full allocator footprint | 65,536 / 1,572,864 | 65,536 / 1,310,720 |
| Before/full physical free pages | 16,188 / 15,820 | 16,188 / 15,884 |
| Actual occupied physical pages | 368 | 304 |
| Actual additional list reallocations | 481 | 962 |

The q4 fixture saves 248,976 actual bucket usable bytes and 262,144 bytes
of physical allocator footprint (64 pages) at this exact representative
cohort. Each variant allocated and freed 39,020 entries and 15,561 lists;
all source-shaped identity and order checks passed, and actual trim
restored both to the exact starting footprint and page count. More list
reallocations are a real tradeoff; runtime cost is not yet measured.

`DUKEMP_XBOX_VFS_BUCKET_QUANTUM=4` is a new explicit Xbox-only candidate
under the existing `DUKEMP_XBOX_VFS_SMALL_BUCKETS=ON`. Default quantum8
and the original default-OFF quantum16 path remain unchanged. The only
new source definition is applied to the original VFS translation unit;
original ordering, null terminators, pruning, referencing, and all hash
masks are unchanged. The q16-only observer remains incompatible with
smaller growth. The existing overlay checks the selected constant. The
fresh q8 compiled object matched the prior q8 raw COFF byte-for-byte
except timestamp. Actual q4 raw and isolated objects changed precisely
the same two growth immediates (mask7→3, byte increment32→16), plus the
four-byte section checksum; archive retained all63 ordered members with
only member004 changed. The original generated module table remained
byte-identical. Fresh normal link passed exclusive platform owner checks.
This is an opt-in qualification, not a claim that the full game actually
recovers 64 pages or that it completes its campaign.
