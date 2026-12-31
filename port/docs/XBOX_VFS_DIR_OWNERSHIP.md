# Optional same-lifetime directory inode/hash owner

`DUKEMP_XBOX_COMPACT_DIR_INODE` is Xbox-core-only and OFF by default.
The candidate coallocates an ordinary 36-byte i386 directory inode and
64-byte fixed 16-entry hash pointer table. The original source initializes
the same 16 buckets, inserts "." and ".." with unchanged reference/link
handling, uses the existing ordered per-bucket lists, and prunes identically.
A separate allocation remains supported by original `vfs_make_dir` callers.
One exact aligned base owner is freed after all directory lists; the combined
hash tail is never passed to allocator queries or frees. The ZIP inode owner
and q4 bucket growth remain independent. Original source files are untouched.

Reproduction: with the pinned nxdk and LLVM 20.1.8 built and the aligned
allocator available:

```sh
port/tests/xbox_vfs_dir_owner/build.sh /path/nxdk /path/llvm/bin /new/private/out
```

The standalone tests extract actual selected VFS source routines and apply the
same overlay anchors as the core. Both use q4 and explicit identical aligned
allocator. The named fixed 156-byte receipt `duke_directory_owner_fixture`
requires sequence 2, status 1, hold 0. Separate and compact are serial independent
console runs. Source order, duplicate mount order, snapshot lifetime after
pruning, ordinary independent directory and root-style direct release all
have to pass. No game assets or game-state shortcuts are used.

## Native A/B qualification

Actual 64 MiB Xemu runs, duplicate stable 156-byte terminal receipts:

- Separate: c3038cffd96a6c1f38c0c4c649023391c1a26b1c75008c6f85be8d4816453fd2,
  539125 checks.
- Compact: 8386ae14f833cf8d8df902162def2060f0d093dfcb85e7ca34b3d13e25d83020,
  522660 checks (one fewer allocation/free per directory).

Both created/released 3293 directory owners, retained 1098 snapshots, verified
3294 source entry orders and 4392 snapshot readbacks including independent
control, freed 19764 leaf inodes including control, and made 19764 realloc
calls. All fixture owner allocations and frees balanced, no interior
allocator ownership, final usable/owners zero. Actual measured full sample:

| | Separate | Compact | Difference |
|---|---:|---:|---:|
| Allocator footprint | 2883584 | 2818048 | -65536 bytes |
| Free physical pages | 15009 | 15025 | +16 |
| Live usable bytes | 2577340 | 2537824 | -39516 |
| Live owner count | 71349 | 68056 | -3293 |

Retained sample also had +16 free physical pages, with 364536 vs 351360
usable bytes. Both closed at footprint65536/free15698, with no additional trim
required. These are actual detached source lifecycle measurements, not
guaranteed game-wide savings. Both native link maps proved all 21 exclusive
aligned allocator definitions. Actual full core build changed the two intended
VFS source units; ordinary dual-color optional game link subsequently verified
its allocator, PBKit/PBGL, texture, SDL and HAL ownership. Normal campaign
testing with this candidate remains pending; first-level control is not proven.
