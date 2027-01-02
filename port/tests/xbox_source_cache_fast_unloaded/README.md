# Exact unloaded texture cache numeric fast path

Default OFF `DUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED` separately guarded
on original source cache owner. After existing real source slot/owner,
flags and id validation, id0 has exact zero backing and storage. The
original numeric branch only verifies used/no HW flags and increments
items/unloaded. Inline that identical branch without changing loaded
items, callback, draw, eviction or allocator behavior. At actual E03
measurement 1,859 of 2,099 matching items were unloaded; the existing
frame scan is frequent. Not a claimed speedup until native comparison.

`./build_host.sh LLVM_BIN NEW_OUT` actual O0/O2 × both storage ABIs
ASan+UBSan trap PASS65,741 each, complete totals exact and input
unchanged. LeakSanitizer disabled only because unavailable under ptrace.
Pinned target absent/0 reproduces exact current object; ON retains
all symbols and constructor, one of 63 module members changes.
Native link only, actual speed and regression pending.

## January 1/2: actual 720p comparison, hold default promotion

Current actual HD-thumbnail same-save workload confirms 95.6% of
matching source cache items were unloaded: 2,530–2,531 of 2,647–2,648,
117 live and zero strict eligible. There were 75 aggregate scans in
75 source frames. Independent current host O0/O2 × base/small-storage
ASan/UBSan trap all passed65,741 checks. Actual comparison of both
full core archive sets verified all595 ordered archive members against
direct member bytes: only `prism3d:042_rend_if.cpp.obj` differs after
normalizing COFF timestamp (61,468→61,596 bytes). Exact external
symbol identities, no constructor relocations in the changed owner,
all594 remaining member normalized bytes and generated module table
identical. Actual link owner guards all passed, including selected
compact-mip ABI10+5, PBKit49/PBGL10, CRT21, HID18, SDL audio30, HAL6.
All55 compared generated platform C/C++/headers identical. This single
flag only changes how already validated zero-id items are counted.
Actual private candidate XBE SHA256
`135ef0c01d2217bfd4e1df7740309e41298f799f2dce920d96d55df4f7721ecd`.

Original 720p OFF baseline and explicitly ON candidate both used
fresh exact copies of the same genuine A01 lower ledge save, same
1280×720×32 mode and private host numeric census runner with exact
published receipts. The candidate actual original menu f86/My Game
f363/Play f553, A01/sky ACK745, real player/HUD HP52 pistol107 Nuke1
at f673 and subsequent f955. No keys or captures during selected scopes:

| Same settled ledge, host elapsed only | OFF | ON |
|---|---:|---:|
| scope | f674–750 | f674–792 |
| elapsed s | 84.137 | 84.035 |
| completed presents | 76 | 118 |
| descriptive completed / host s | 0.9033 | 1.4042 |
| scope oracle | HOLD | HOLD |
| largest receipt gap s | 6.004 | 4.286 |
| min completed sampled free pages | 549 | 107 |

Both scope oracles HOLD; separate dynamic render workloads and host
conditions cannot establish a causal speed gain or physical Xbox FPS.
ON source frame timer calls676→792, >400ms +56, >=500ms +45 of116
intervals; valid source cache samples29→145 likewise +116 scans across
116 frames and same logical unloaded/live cohort. Original scene is
visibly same settled ledge, not equivalent dynamic frame workloads.
The ON sample has significantly different memory allocation history:
actual valid CRT f665 available1627/footprint19,136,512, f673 free694/
footprint23,035,904, f760 free107/footprint25,559,040, unchanged
footprint/free107 f880. Near late neutral endpoints decoded shared
logical audio2,064,904 B OFF vs3,801,082 B ON, encoded both3,388,465 B
and rings196,608 B. These non-atomic logical allocations are within
CRT, not extra physical charges, and no actual changed audio policy or
allocation-time diagnosis. Do not ascribe memory difference to the
unloaded ledger conversion or promote it from this result.

At the actual native pre-F5 completed sample107 free pages, real F5
746–751 completed both original world saves and named 64-row callback.
Valid independent whole-memory sample f1000 had75 free pages, source
save callback logged and further real completed gameplay frames; no
allocation-time receipt or visual progress-saved-message claim. Real
Escape752–755 performed the original menu thumbnail callback, then
source menu startup756/757; **unexpected new original stage7 entry**
after f1067/107 free pages. No actual menu display, ordinary Quit,
or completed display-close status5 observed. Host then stopped
normally. Exact failed transition cause unproven. Retain OFF profile
and the previously verified durable master. Do not reduce quality,
cache safeguards or resource lifetime on basis of this comparison.

Independent detached saved-file metadata probe on a disposable copy of
the stopped reset-epoch HDD returned two stable 132-byte terminal
PASS records (seq2/status1, 266 checks), 3,408,359 actual bytes,
834 reads including EOF, stable same-handle metadata, successful
close/unmount, normal host exit0. Exact save digest differs from
prior verified ledge master; source F5 therefore produced a durable
file despite subsequent menu reset. No independent normal reload of
this candidate save or clean Quit is implied; no new campaign
position was earned. Prior known-good master remains unchanged.
