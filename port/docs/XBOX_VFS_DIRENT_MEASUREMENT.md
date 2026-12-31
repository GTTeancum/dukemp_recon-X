# Optional original VFS dirent allocation measurement

Only the existing normal `vfs_new_dirent`/`vfs_free_dirent` source
ownership seams are observed. All direct source calls are from the
original VFS and host-filesystem VFS implementation, including prune
and failed-add release. Directory snapshots and bucket arrays, ZIP
and network inode lifetimes are not altered; no entry is relocated,
repacked, freed or reallocated by the observer. Checked 16-byte prefix,
actual existing 16-aligned `mem_sys_size` usable byte counts and
requested length-class aggregates only; no filename/path/content bytes.
Any unexpected concurrent measurement or invalid arithmetic invalidates
results without changing original allocation behavior. Default OFF.

Exact materialized helper header and observer independently recompiled.
Pinned LLVM O0/O2 metadata fixture both PASS106452 checks /50864
synthetic transitions. Ideal model overhead 128 bytes per hypothetical
4096-byte block, minimum pinned ordinary chunk4112. Synthetic 23459
tiny names have zero eligible entries; dense 4096/5000 synthetic
cohorts model 56800/71408 bytes positive delta, explicitly not actual
physical pages. Reproduce with C++98 `-Wall -Wextra -Werror` and
`-Iport/include port/tests/xbox_vfs_dirent_measure_smoke.cpp`.

Actual target exact normalized OFF archived `004_vfs.cpp.obj` reproduced;
ON adds only the named diagnostic receipt definition and preserves
all original external definitions. Same original archive member order,
only one changed object and all30 existing platform objects identical.
All 12 module records, 198 ordered constructor identities, 3111 dynamic
API identities and 14 original receipt roots passed; the only new
ordinary writable/nonexecutable receipt has original VFS object owner.
Static mapped image size unchanged. Opt-in `DUKEMP_XBOX_VFS_DIRENT_MEASURE=ON`.

Actual normal startup R30 stable repeated sequence46954, invalid0:
23477 allocations/0 frees/23477 live; 579799 requested/749132 actual
usable bytes. Eligible2978, actual usable132104; aggregate exact
slot counts 2911×32 and 67×48, none elsewhere. Actual minimum regular
chunks total144016, ideal 25 class blocks×4112=102800, best gross
41216 bytes (~10.06 pages), before real fragmentation, registry or
additional implementation costs. Below the predetermined 16-page
threshold; **no alternative storage implementation pursued**. No
memory savings or campaign proof claimed from this observation.
