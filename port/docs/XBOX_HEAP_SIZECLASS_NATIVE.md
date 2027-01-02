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

## Existing startup 128 KiB mmap threshold, matched 720p trial

`port/tools/build_xbox_mmap_sizeclass_trial.py NXDK LLVM PBGL BASELINE HAL_TRIAL HEAP_TRIAL NEW_OUT`
reuses the exact first measured heap trial above and adds only the
existing source-defined startup DUKEMP_XBOX_ALLOC_MMAP_128K=1 in the
ordinary native main owner. No new allocator implementation, granularity,
pool, renderer, asset or audio policy. Original main COFF replay
matched; existing public mallopt, footprint and physical-statistics
imports plus its typed receipt are the exact new owner scope. Original
link inputs/constructors and public and unaffected static owners matched;
only the known additional error string COMDAT literal and receipt.
Actual XBE c71f2de21bf1db04035f494e0365b7e24c27562c34d2990724991616be58cc87,
private ISO d7187c4100d05b110eaaa32e0c63ddbb62125e457e9d9001143104e33f723f67.

Ordinary startup selector actual seq2/status1 result1 threshold131072,
CRT footprint65536 and physical14431 unchanged across the call. Existing
HAL transfer +900 pages. Original 720p saved Play ACK745, actual visible
first-level ledge/avatar, Left movement, normal F5 source746–751, F9
prompt and second F9 ACK888 restored real saved ledge f536 with
HP52/pistol107/Nuke1. The earlier R43 pre-HAL run failed before selecting
a save; this new entry actually played and reloaded.

| Ordinary matched route | Default 256 KiB | Optional 128 KiB |
|---|---:|---:|
| Before Play wrapper live blocks / usable B | 49,121 / 4,773,932 | 49,121 / 4,783,928 |
| First-level nearby CRT footprint B | 21,749,760 | 21,889,024 |
| First-level nearby free pages | 1,885 | 1,851 |
| Same-map F9 wrapper live block increase | 110 | 110 |
| Same-map F9 wrapper usable increase | 278,664 | 278,664 |
| 150 completed post-reload frames (151 samples) | f365–515 | f536–686 |
| Lowest sampled free physical pages | 365 | 946 |
| Nearby physical low CRT footprint B | 28,073,984 | 25,559,040 |
| Nearby physical low CRT used B | 22,371,496 | 21,028,936 |
| Nearby physical low CRT free B | 5,702,488 | 4,530,104 |
| Descriptive host wall time over 150 real presents | 117.148 s | 179.981 s |

Candidate observed +581 pages (2,379,776 B / 2.27 MiB) at the
respective low samples, and nearby CRT footprint 2,514,944 B smaller.
It did not improve first-load peak headroom; same-map source wrapper
retention is equal. Independent, non-atomic aggregate measurements
must not be used as exact exclusive owner accounting. Both windows
have every completed frame sampled and no actual movement after the
visible restored state, but menu dwell, input timing, allocator histories
and emulator host speed differ. The candidate took longer over that
host window; no physical Xbox FPS claim. One paired run only, not proof
of a universal saving or default promotion.

Actual Escape thumbnail callback and both Quit world saves, display close
f727 status5 GL2/free3139, HAL adopted 7,372,800 B/borrow0/close1.
Source log last sampled907; expected fresh entry followed, fresh 720p
first present again +900. Full final source log not sampled, but this
is not the earlier bounded loaded-world shutdown hold. Explicit host
stop after fresh startup; no second full shutdown assertion. Continue
controlled repeat A/B and source owners; 50 MiB and sustained 30 FPS
remain unmet.

### Repeat default threshold on identical saved start

Same exact default XBE98c0... and ISO4367... with the byte-identical
durable starting HDD. Actual original 720p menu/Play, ACK745, visible
ledge f278, left movement f290, original F5 source746–751, F9 prompt
and confirmation, ACK888 and restored wall/HUD f351. Before-to-after
reload ordinary wrapper again +110 blocks/+278,664 usable B, valid
owner/accounting. Neutral f351–501 was 150 completed intervals with
149 unique sampled completed frames (two missed); first and last
observed, elapsed226.301 host seconds. Lowest sampled free was 910
physical pages at f428, versus first default365 and 128 KiB946.
Nearby CRT at f409/free986 footprint25,399,296 B, used20,651,128,
free4,748,168. Thus repeat default's observed low is within 36 pages
of the optional threshold sample. The apparent 581-page advantage
over the first default run was **not repeatable**; no reliable overall
memory or speed advantage can be attributed to the threshold.
Source timer nearest samples over the three neutral windows: first
default 150 intervals, >400ms122, >=500ms96; candidate 150/135/123;
repeat default 150/134/120. Host present wall time varied substantially
even for the identical default executable; these are not physical Xbox
FPS measurements.

Escape actual callback, Quit original both worlds saved901–902,
display close f548/status5 cumulative GL2/free2549; HAL terminal
seq4/status3 adopted7,372,800 B/borrow0/close1. Last observed source907,
expected fresh stage1 and7 followed ~4.9 host seconds after HAL close,
fresh first 720p present recovered +900. Host stopped after fresh
startup. This is not the prior bounded hold, but final shutdown logs
were not all sampled. Retain default threshold: optional 128KiB
remains unpromoted. Next separate direct Granny heap/bin census in
combination with existing ordinary wrapper, not an allocator policy.

## Direct Granny allocation owner alongside ordinary source wrapper

`port/tools/build_xbox_dual_heap_trial.py NXDK LLVM PBGL BASELINE HAL_TRIAL HEAP_TRIAL CORE NEW_OUT`
builds the existing optional GRANNY_HEAP_MEASURE and GRANNY_HEAP_BINS
on the exact original Granny win32 translation-unit recipe, alongside
the existing ordinary wrapper observer. No allocator or original source
changes. Original raw and isolated COFF replay matched, constructor
records unchanged, only 085_win32.cpp.obj in the 86-member original
Granny archive replaced; all 85 other members byte-identical.
The two actual numeric receipts and defined imports are the only new
public owner scope. Unchanged static map ownership proved. Repository
wrapper replay also passed all exact checks before publication.

Native diagnostic XBE5439c8cfdae1f847a0ee85782a094176923c0e22d3f83607989ffee964986bf1,
private disc ISOb168b2bd5f069f4f679dc9b91b1ce299e211ad53b21626f6cdca196d7968e752.
Actual same durable checkpoint normal 720p title, original Play, ACK745,
actual visible ledge f572 with HP52/pistol107/Nuke1. Genuine Left f588,
original F5 source746–751 map/sky save and thumbnail, two F9 inputs
restored ACK888/f641 same ledge/HUD. Each measured parent/bin pair
has matching even sequence, status1/invalid0 and owner28, all live bin
counts/usable and alloc minus free exactly reconciled.

| Actual cohort | Granny live blocks / usable B | Ordinary mem_sys blocks / usable B |
|---|---:|---:|
| Visible first-level | 47,045 / 5,246,316 | 56,622 / 7,930,648 |
| Immediately before F9 | 47,045 / 5,246,316 | 56,630 / 7,934,872 |
| Visible after F9 | 47,359 / 5,267,124 | 56,740 / 8,213,536 |
| Later neutral | 47,359 / 5,267,268 | 56,739 / 8,213,444 |

The Granny module retains only 20,808 additional usable B and 314
additional live allocations in the actual save/reload; the ordinary
wrapper again +278,664 B and 110 blocks. Granny live bytes were
5,267,268 in the later stable sample, with 130,409 successful allocations,
83,050 releases, no failure. Its allocation classes after reload:

| Usable upper bound | Live count | Usable B |
|---:|---:|---:|
| 32 | 17,398 | 296,424 |
| 64 | 9,424 | 464,416 |
| 128 | 14,601 | 1,172,060 |
| 256 | 2,117 | 387,884 |
| 512 | 2,033 | 721,772 |
| 1024 | 1,288 | 920,576 |
| 4096 | 434 | 762,008 |
| 16384 | 61 | 429,628 |
| 65536 | 2 | 46,808 |
| >65536 | 1 | 65,548 |

Nearby physical/census sample f628 free2018 with CRT footprint23,293,952
and used21,073,688. These independent owner samples are not synchronized
exclusive physical accounting. Both measured owner groups retain far
less across one reload than the earlier aggregate heap-footprint jump.
No broad leak claim or new reclamation policy. Native postreload sampled
free low1183, no new campaign progression. The subsequent route attempt
was interrupted by a host key-name validation error (QEMU accepts
`spc`, not `space`); the runner released the real Right key and shut
down the host process. This was not a guest crash or actual clean Quit;
no source game shutdown claim for this run.

## Independent ID-array owner attribution, source qualification

All four actual ordinary 720p save/reload trials in this document had
exactly 23 ordinary wrapper blocks / 649,060 usable B in the 16,385–
65,536 B size class before F9 and 33 / 874,460 afterwards (+10 /
225,400 B, 92 in/82 out). These are repeated actual source-wrapper
events, not yet specific owner attribution.

Optional default-OFF `DUKEMP_XBOX_ID_CAPACITY_MEASURE` observes only the
original shared `id_sys_t` capacity at completed constructor, completed
successful grow and destructor. Original private node width20, grows
in 256-node/5,120B requested increments; original `get` and `reserve`
are sole grow callers. Entity-process UID allocator and net-process
port allocator retain normal identity, lookup, FIFO/LIFO, reuse and
release rules. Only live array *base* before ordinary realloc/free and
after successful original grow is passed to existing `port_block_size`
(same public usable-size query as original ordinary heap owner).
No ID values, node contents, pointers in the receipt, pointer walk,
new ownership or allocation/release rule. Reissued old/new byte totals
are logical allocation events, not physical memory recovered.
A numeric congruence between 225,400 and a multiple of5,120 plus
allocator rounding is not proof those ten blocks are ID tables; only
the actual measured scope can falsify it.

Typed 200-byte receipt, DUKE/IDCP/XGL1/RCPT, v1, even sequence2×events,
valid status1/invalid0 and stable owner thread. Six usable classes
<=16KiB, <=64KiB, <=256KiB, <=1MiB, <=4MiB, remainder. Live arrays,
requested/usable sums match six bins and 64-bit added less retired
counters; invalid ownership, extent or overflow latches observation.
Scope is inside ordinary CRT wrapper. Do not add its bytes again
as independent physical memory.

Actual helper and root host numeric positive/negative fixture
`port/tests/xbox_id_capacity_measure/smoke.cpp` O0/O2/Os UBSan PASS50
each root; test data synthetic, not real guest allocator distribution.
Exact current original generated owner d4e5a4bf...; guarded merged
source 3745B SHA00d98398cb1fdad651d36c7945ccf66d7f415e8facf3d3c15b5f4983b45c3745.
Root reproduced pinned i386 target absent/explicit0 raw1628 normalized
f54058da874612e8f6e7cbb9fb1cb16b35c6b3723c54d79c9226e0b703db6010,
exact original; ON5709 normalized
702be880b65d80b98a865496277938daf46f8f289b332d07f94cd5d3e4e24ffc.
Original namespace isolation absent/0 1629 normalized
a30277bd29007a07df6a6e19104ab3e8c79ed26627d018f7d8580c15433211b2,
ON5718 normalized
5a266afd7a25dfbcbf32a902f1bf8f2e29eb4dde8e2a44153b4dcaeb0646f4ab.
Only one original p3shared member043 is intended for a future
diagnostic link; no existing archive was changed. No native
measurement or savings yet. No source memory policy change.
Canonical fresh full-core CMake configurations OFF and ON each generated
599 compile commands; after normalizing only build directory, exactly
one ID-system command adds this macro. Generated OFF/ON source hashes
match the exact independently compiled pair above. No current default
flags changed.

Exact separate normal ID+ordinary heap owner link qualified using
`port/tools/build_xbox_id_capacity_trial.py` and current pinned
CMake ON core. Baseline actual XBE98c0a921... retains the previous
ordinary heap observer and opt-in HAL transfer. Replace only
p3shared original member043; all other95 members byte-identical;
other link inputs immutable, all original public/static owners,
198 ordered constructors, 89 import lines, 2MiB stack retained.
Map adds exactly one public ID receipt and three private helpers.
Actual independently linked XBE
`8894abe8700847e16f76982ed50006ceac070dd2ae553c47299b5d5ebd5345d4`,
private ISO
`e312b37a86704273e93201832035c9c3d7e4a63dd6bb6aeca4c48bee3db1a984`.
Shared builder separately replayed exact qualifying link, XBE
`e103566fdf8ed22242843880f048d1839bb443c30be36933c7974fc032e7ac10`.
No native ownership delta established by build verification alone.

### Actual normal 720p matched ID-capacity test

Exact linked ID + ordinary wrapper + HAL candidate above, fresh copy
of genuine A01 ledge HDD. Original 720p first present recovered
900 pages (6228→7128), actual original Load Game/Play ACK745,
completed f1055 HP52/pistol107/Nuke1. Genuine Left f1068 to wall;
F5 f1092 original source746–751 with both world files and 64-row
thumbnail. Original F9 prompt, second genuine F9, source ACK888,
completed f1189 shows same wall/HUD. No manual entry or state change.

Independent stable valid owner receipts before and after reload:

| Scope | Before F9 | After F9 |
|---|---:|---:|
| ID objects / live arrays | 4 / 3 | 4 / 3 |
| ID requested B | 92,160 | 92,160 |
| ID usable B | 92,196 | 92,196 |
| ID 16–64 KiB arrays | 0 | 0 |
| Ordinary live blocks / usable B | 56,629 / 7,934,780 | 56,739 / 8,213,444 |
| Ordinary 16–64 KiB blocks / usable B | 23 / 649,060 | 33 / 874,460 |

ID seq14/events7→seq26/events13, owner28, valid1/invalid0.
Two original small ID arrays (5,132 usable B each), one 81,932
usable B array, exact bin reconciliation and 64-bit added less
retired requested/usable conservation. Cumulative live peak
97,328 usable B after reload, 102,460 added−10,264 retired =
92,196. Thus the matched repeated +10/+225,400 B ordinary class
cohort is **not** this ID owner; growth and removal balanced.
Ordinary wrapper independently again +110/+278,664 B; no
physical sum or new retention/leak conclusion. ID observer
remains default OFF, no allocation change or memory recovered.

ID run after restore: genuine Escape source889–894, real Quit897,
world saves901–902, complete original module/sys unload903–911.
Display terminal1656/1656, GL0, free2840; HAL receipt status3 adopted
7,372,800 B, then expected new entry and exact fresh +900p gain.
No terminal zero-ID sample from the first epoch; the next valid
2/6 sequences belong to the fresh entry and are not proof of
prior terminal ownership. Explicit host stop0 after fresh startup.

### Source-backed anonymous metadata slab high-water attribution

The repeated ordinary 16–64KiB-class delta is now strongly explained
by the original shared memory manager anonymous metadata slab
owner. All five independent actual matched A01 F9 trials (two normal
sizeclass, optional threshold, Granny, ID) have nearby valid existing
source cache samples showing 14→24 slabs (3,584→6,144 slots), and the
same ordinary wrapper +10 blocks/+225,400 usable B. In the current
ID run, samples f1088/1120/1152 remain 14 slabs with approximately
3,065–3,070 used slots; after F9 f1184 shows 24 slabs/2,953 used,
and 24 persists through f1536. Equivalent observations across the
other four runs corroborate this deterministic change.

Original `memory_manager::get_new_anitem` allocates one 256-slot
metadata slab with actual 88B anonymous stride, request22,528 B.
Pinned aligned16 ordinary CRT yields 22,540 usable B, so ten such
slabs =225,400 B exactly. Named slab uses distinct 152B stride,
request38,912/usable38,924. Existing received snapshots are
non-atomic and do not directly classify every slab kind; nevertheless
the exact count and usable byte agreement in five independently
matched trials strongly identifies this owner. No claim that the
entire ordinary-wrapper delta or broad CRT footprint is this owner.

Original anonymous release recycles items onto free list; slab
base and index mapping deliberately retain capacity until manager
destruction. Lightmap and model source owners preserve references,
and slot index identity matters. This is a direct CRT metadata
capacity high-water, not a demonstrated monotonic leak, not the
16MiB payload pool, and not a reason to compact/free slabs or
alter free-list/index semantics. Next actual same-session repeated
F9 windows should compare stable count/live occupancy before and
after each genuine reload, without changing this owner. Slabs
could be reused after real teardown; no new physical reclaim claimed.

Original source teardown ordering makes simultaneous old/new capacity
plausible: load_game calls release_maps then synchronous spawn_map;
world_free signals termination and spawner deallocation does not
immediately destroy the old server. The priority10 server processing
phase already ran before priority98 game callback, so ordinary
replacement restore/client_init runs before the old server's next
ordinary system teardown. Map client_init intentionally uses a
different source lightmap hash; its child references persist to
original client_destroy and parent destruction, then ci_remove_child
and release_item return the anonymous metadata slots to f_anunused.
This is an original lifecycle with possible overlap; the exact
source-observed live slot count is not synonymous with physical
heap footprint. Compare second and third real reloads before
proposing any source/lifecycle change.

### Three actual restores: retained high-water reuse confirmed

Normal 720 A01 level-view diagnostic above (separate original startup,
same HAL/ordinary heap observer) performed genuine Left/F5 and three
original F9 restores, actual matching ACK888/1024/1160, visible same
wall/HUD f2006/2139/2435 and no movement/save between. Existing
source cache and ordinary heap observers were not changed.

| Matched phase | Slabs / slots | Settled used slots | Ordinary 16–64KiB blocks / usable B | Class cumulative in/out |
|---|---:|---:|---:|---:|
| Before first confirmation | 14 / 3584 | near3070 | 23 / 649,060 | 122/99 |
| After first | 24 / 6144 | 2953 | 33 / 874,460 | 214/181 |
| After second | 24 / 6144 | 3063 | 33 / 874,460 | 296/263 |
| After third | 24 / 6144 | 2953 | 33 / 874,460 | 378/345 |

First +10 slabs/+225,400 B; second and third each +82 class
in/+82 out, zero net blocks/bytes and zero additional slabs.
Actual pre-confirm t279.933 heap class unchanged from earlier
F5/saved-wall phase; adjacent source cache f1952 near prompt.
First post-neutral source cache f2016 t361.459 and f2048
t398.108 both same count/used; 23 bracketed heap publications
same class, chosen t394.646, 33.187s after first source sample
and3.462s before second. Second bracket f2144 t496.973/f2176
t530.077 same24/used3063; 21 bracketed heap publications,
chosen t530.023 offsets33.050/.054s. Third post-neutral
19 valid cache samples f2436/t706.792 through f2471/t745.083,
same24/used2953; 25 actual heap publications, chosen t743.917
between f2470/t742.776 and f2471/t745.083 (offsets1.141/1.166s).
These are explicitly separate non-atomic observations, not
simultaneous exclusive memory accounting. Overall ordinary totals
56,739/8,213,444 after first→56,744/8,307,200 second→
56,747/8,213,732 third. Other owners vary; not a universal
no-leak proof.

The recurring 220 KiB ordinary class increase exhibits actual
stable high-water reuse for all three observed restores.
Do not free/index-remap the slab, force premature world release or
otherwise change original lifecycle on this evidence. No new
reclaim or physical memory saving established. The separate
level-view owner actually reached terminal zero at genuine full
normal Quit source1175–1183, display close2684/2684 GL0/free2959,
expected new original entry, host stop0.
