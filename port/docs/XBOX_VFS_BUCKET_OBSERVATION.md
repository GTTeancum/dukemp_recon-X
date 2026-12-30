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
