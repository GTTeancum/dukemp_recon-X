# Same-lifetime ZIP inode and private metadata candidate

Original ordinary ZIP inode creation allocates the 36-byte VFS inode
and its 20-byte private entry separately. In the original source the
private entry is only accessed through the live inode, and its release
callback frees it before freeing the inode. The original references
from mount/dirent/open file keep the inode and its private data alive
until the ordinary final source release. Other inode types, directories,
mounts, file streams and source entry fields remain unchanged.

Native standalone synthetic A/B: both actual PASS 62,815 checks, 19,115
metadata readbacks, 8,192 independent nodes created and released, peak
8,192, zero live at close. Source lifetime transitions in this fixture
are modeled, not an actual remount or game file-open acceptance.
Both link the same normalized 16-byte allocator. The baseline has
16,384 allocation/free owners, the compact candidate 8,192. Actual
usable bytes at full workload 589,824 vs 491,520 (72 vs 60 per node).
Actual arena footprint at full workload 720,896 vs 589,824 and free
physical pages 15,689 vs 15,721: genuine 32-page improvement. After
final trim both returned to footprint 65,536/free pages 15,849.
Reproduce with
`port/tests/build_xbox_zip_inode_owner_smoke.sh NXDK LLVM_BIN NEW_OUT`.

Normal V44 actual separate-owner aggregate measured 13,571 live
entries and 977,112 usable bytes (44 inode + 28 private each).
The V46 ordinary launch's actual same-source mount cohort again created
13,571 live entries with verified aggregate 814,260 actual usable
bytes (60 each), 271,420 logical private tail bytes, zero bad/active
and no releases at this first mount boundary. Exact measured usable
reduction 162,852 bytes; the physical game savings must be measured,
not inferred from detached A/B alone. The private tail is never passed
to allocator usable-size or free, and the ordinary final release
frees only the combined owner via original vfs_free_inode.

Optional Xbox core `DUKEMP_XBOX_COMPACT_ZIP_INODE=ON` is mutually
exclusive with separate-owner ZIP live observation. Private source
overlay preserves original src; only ordinary VFS inode initializer
and ZIP create/release lifetime are selected. The original
project overlay generator reproduced both actual target COFF objects
exactly after timestamp normalization. Actual link preserves module
and constructor ordering; no change to original mount, directory,
or gameplay logic. No complete game or native real unmount acceptance
is claimed from the first mount aggregate.

V46 actual ordinary launch and texture boundary follow-up (09:27 ET):
the source mount aggregate remained valid through the observed TV
transition. The matching early display before/after mode opening had
8,665/7,363 available pages, versus V45's 8,617/7,315 (+48 pages at
both observed early boundaries). Other timing and residency are not
identical, so this is measured game headroom, not a universal allocator
saving. Existing static source audit preserves 12 module tables,
198 ordered constructor identities and 3,111 export roots. The
63-member prism3d archive changes only the two intended VFS units;
mapped PE size estimate unchanged. V46 held on a real 256x256 RGB8
64-page storage request, resource before/converted 47/62 available
pages, GL0x505 before any chunks; minimum deficit two pages. The
last genuine source log is the TV UI command. The actual 334 completed
uploads and 96 presents do not establish first playable or campaign
acceptance.
