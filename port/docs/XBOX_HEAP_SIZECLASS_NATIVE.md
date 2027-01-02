# Jan 2: ordinary heap classes measured in 720p A01 save/reload

Reproduced the exact existing default-off MEM_SYS_SIZECLASS_MEASURE source
observer in the independent normal-entry HAL trial. Optional private
`port/tools/build_xbox_heap_sizeclass_trial.py NXDK LLVM PBGL BASELINE HAL_TRIAL CORE NEW_OUT`
replays the actual normal raw and namespaced COFF, verifies OFF byte-equal
(normalized timestamp only), enables the existing source observer in one
original module member, preserves the other 62 members and constructor
records byte-for-byte, verifies exact additive receipt/import plus original
public and unrelated static link owners. No new allocator policy or fixed
pool change. XBE 98c0a92116f27b13c580009519bcdb8ac4cc564ee4cd25e1371c592fb1b8cd69,
private disc ISO 4367df90a2a27a86683c6961be66d135f4b31a1dfb843595db1c6a66ead3f7c5.

Actual normal 720p menu, original saved A01 Play and ACK745/f298, actual
Left movement, F5 source746–751 map+sky save and thumbnail callback,
original two F9 inputs restored ACK888/f365 same ledge/HP52/pistol107/Nuke1.
Stable numeric receipt continuously status1/invalid0/one owner thread28;
all 13 class live counts and usable-byte sums match source accounting.

| Actual boundary | Live ordinary wrapper blocks | Usable/source B |
|---|---:|---:|
| Menu before Play | 49,121 | 4,773,932 |
| Visible first level | 56,621 | 7,929,404 |
| After real F5 before F9 | 56,630 | 7,935,208 |
| Visible after F9 | 56,740 | 8,213,872 |
| Later neutral after F9 | 56,739 | 8,213,780 |
| Actual display close, before complete library unload | 54,361 | 6,117,804 |

First level grew 3,155,472 usable B from menu (7,500 blocks), mainly
1025–4096 B class +1,012,040, 16385–65536 +533,604, 257–512 +452,072,
65537–262144 +409,808. Reload increased the ordinary wrapper by only
278,664 usable B/110 blocks, mainly 16385–65536 +225,400 (10 blocks)
and 4097–16384 +26,184. Continued neutral sample was essentially unchanged
(−92 B). No leak or per-object attribution established.

Actual completed frame451 lower-water sample free365 physical pages,
CRT footprint28,073,984 B including 5,136,520 mapped/residual, live
used22,371,496 and free5,702,488, top36,752. Nearby pre-reload
frame295 footprint21,749,760/used20,126,328/free1,623,432. These separate
sampled phases imply +6,324,224 footprint and +2,245,168 live used,
+4,079,056 free bytes retained; the ordinary wrapper's ~279 KB increase
does not explain this broader cost. Free chunks are not all physically
reclaimable; direct Granny/audio/other CRT owners outside the wrapper
remain to be separated. No subtraction of overlapping owner receipts.

Actual Escape original menu callback, Quit source897 and map saves901–902,
source908–911 normal complete GL/DS8/input/system shutdown, display close
f554/status5/cumulative GL2/free2444. HAL seq4/status3/adopted7,372,800 B
and no borrow, then expected stage7 fresh entry and actual new 720p first
present again recovered +900 physical pages. Host stopped after fresh
entry. This is a full Quit observed at much lower live headroom than
earlier successful shutdown observer, but a different diagnostic linked
layout; the two prior uninstrumented loaded-world shutdown holds remain
unresolved. No default promotion, 50 MiB target, sustained FPS or
campaign completion claimed.

The checked source wrapper was subsequently replayed from its repository path; all exact compiler, namespace, archive and link checks passed again. Native evidence above corresponds to the first cited XBE.
