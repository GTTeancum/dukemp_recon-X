# Optional packed index-span reduction

The native compatibility path already performs an unsigned 16-bit
min/max scan to establish the exact index span and the corrected
array-range owner performs its own required validation. Both calls,
bounds, index order, range rebase and source reads must remain intact.
Long legal spans can reduce four indices at once on Pentium III
using SSE1/MMX signed min/max with an unsigned bias, exact scalar
tails and EMMS. The original small-span scalar loop and every
default-OFF path are retained. No extra bytes are read and no
output is written on rejection. This is independent of the held
renderer visual-parity and source-state lanes.

Root pinned host trap-UBSan O0/O2, OFF and ON separately, each
passed 8,001 spans, 47,982,112 exact words, 96,248,216 immutable
backing bytes, 8,001 x87 checks and 6 OFF/15 ON rejected input cases.
The exact existing valid layout, alignments, signed-boundary values,
overlap with output, tail widths and guard bytes were exercised.
Assembly access widths were inspected in addition to C++ tests.

Independent pinned full owner compile comparison confirmed unchanged
OFF generated array-range C and compatibility C++ objects. Optional
ON preserves API definitions/imports; existing explicit C owner
compiles without O2 and compat C++ O2. Actual game distribution of
eligible index counts has not been measured. Do not claim an overall
renderer speedup based on number of indexed draw calls alone.

Detached native source and builder compare both exact compile
settings (C O0 and C++ O2) with scalar/packed wrappers, same
synthetic input in alternating ABBA order, no renderer/game/media.
Actual pinned root link confirmed all four explicit owners and
named receipt; XBE SHA256
65b968f8f0315aba77d0cae5e42da999867977b80ed7a3055aea71f029806a5a.
Expected terminal receipt version1, 1844 bytes, seq2/status1,
1058 checks, 32 rows of two input profiles and 16 sizes,
kernel QPC frequency and four owner timings per row.
Native timing remains unrun. Normal build has no new opt-in
wiring; current header guard is OFF unless explicitly enabled.
Retain both independent validations in any future integration.

Actual detached native run completed: two identical1844-byte
terminal reads, seq2/status1, checks1058/hold0, all32 rows,
actual QPC3,375,000Hz. Both original language/optimization
owners preserved, each exact ordered/random synthetic scan checked.

Representative actual C O0 scalar→packed and C++ O2 scalar→packed
aggregate milliseconds: random n32,64.08→9.56 and4.82→5.36;
n64,38.05→4.24 and4.83→5.54; n1024,69.92→4.01 and4.19→3.87.
Ordered n32,61.24→12.25 and6.80→7.06; n1024,48.48→2.14
and4.19→3.63. Thus C O0 benefits substantially in these workloads,
but small eligible C++ O2 sizes can regress. Do not enable both
owners unconditionally: first measure actual legal workload ranges,
then qualify the relevant owner independently and retain both
validations. No overall renderer/game performance, real hardware,
or production activation claim.

## C owner only: detached legal GPU A/B prepared

The next independent test varies just the generated C owner,
never the C++ first span calculation or either original validation.
Both arms use the same exact corrected public client-state owner;
one vertex and one color pointer/enable, no texture coordinate/UV
state. Four actual legal rebased triangle lists (243 indices from
4096, 33 from65527 ending65535, 30 from17, 48 from0) compare
standard local-index drawing with the checked range API, including
two range metadata rejections, exact RGB and source immutability,
actual allocation/release and presentations.

Actual both pinned builds linked, exact common generated array
source SHA725421be5dae42db479a09ac505ac27fbc0da1973c84c0892907f6e8b07626d8
and corrected state SHA6b391fdd4a7c11ee7a1feae4e1b0f56b1a586202e330a2fc05afd01a801d4a7a.
Map verified10 original array exports plus checked range, exact
imports and single owner, plus corrected32 state owners. Private
XBE OFF SHA2abcf466b1e4717acb81966b1bd494e3b2e295d23e474590a4ac2e25874cb1af,
ON SHA29b7cf15d93641a015b8c9a5cbc6616c4d63cabe83ddd88795ec370f67423e00.
Native OFF must pass independent exact expected colors and all
guards before ON. Named receipt192B v1 seq2 status1 expected93
checks, 4 pairs/8 draws/24 exact RGB reads/2 rejects/6 immutable
checks/4 x87 checks, actual one-page vertex allocation restored,
4 presents and clean display close. No guest run yet. No new
ordinary production selector or source workflow change.

Both exact detached GPU arms now completed actual native PASS93 each,
with independent stable duplicate192-byte terminal receipts (seq2,
status1, hold0). OFF passed before ON was launched. Each performed
4 pairs/8 actual draws/24 exact RGB readbacks, 2 ordinary metadata
rejections, 6 immutable-input checks, 4 x87 checks, 4 presents and clean
close. Colors were eight exact RGB triples: red/green/black twice,
blue/green/black twice, repeated identically in the second pair group.
OFF physical pages14531→14530→14531, ON14530→14529→14530; each one-page
vertex owner was released. No actual game FPS or allocation gain claim.

The actual R59 normal index C owner is byte-exact to this OFF object
(normalized SHA0a90c3442646c2400d1c1a75562a3b791ed05c03ea01e904b42cbad13152655a).
Candidate SHA281c11c7901e2074951555073011f450bc4f6fb4d023dc7554fb9345aef2758f
adds only the private packed numeric span reducer; both checks, public
and imported symbols, C++ scalar first scan, draw emission, original
flushes and synchronization remain. The detached test uses a separate
corrected client-state owner and ordinary display, whereas R59 has
stock state plus qualified two-color and wrap owners. This is positive
legal GPU parity only for the tested configuration, not independent
qualification of the full normal combination. No production activation.

## Isolated R61 ordinary numeric-only trial

Exact current R60 argv20 baseline and C candidate recompiled against
existing compact mip VFS header, OFF7168 norm0a90c344… identical,
ON7573 norm281c11c7… identical detached GPU-qualified candidate. All
11 public definitions and 8 imports same, one private packed helper;
original range function body, relocations/indices/odd-tail emission,
state flushes, validation and synchronizations unchanged. R60 stock
client-state, exact C++ first scan, PBKit dual/wrap and other owner
bytes unchanged. Root independent link replay from all 68 original
input rows, baseline map exact excluding timestamp, equal globals and
constructors, sole expected private helper addition; all 30 named
receipt owners/ranges/initial bytes exact. XBE
cc915c264b63ef281e20479c4a9eceda5c39b743f4df3e80d1d5775f465f65f9;
ISO5bf6bfafffb51820ca45d9957eafe57423df150582a5a26c616e2a9e6d0a3271;
all 27 private disc identities except XBE unchanged. No runtime or FPS
claim from isolated link. Ordinary new-catwalk checkpoint trial pending.
This does not activate the previously held state/UV alternatives.

## January 2: exact current combined 720 HAL/SDL numeric-only trial

Replayed the delivered private ordinary 720 HAL R3 +
guarded SDL size link without source or asset changes.
Reference XBE45c5702531a742a48e7cfb48c6ae2e3cb8276aa342e0174f82acd240ccd2f536.
Current generated array_range.c and compact VFS match
prior validated C owner; OFF7168 norm0a90c3442646c2400d1c1a75562a3b791ed05c03ea01e904b42cbad13152655a,
ON7573 norm281c11c7901e2074951555073011f450bc4f6fb4d023dc7554fb9345aef2758f.
Exact same public definitions/imports; no C++ selector or
global flag. Replayed 79-argument link with 72 input
files, sole C object changed, exact ordinary baseline PE
timestamp-normalized and complete map symbol/ctor identity,
new sole static _duke_gl1_index_span_packed4. All other input
bytes unchanged; 29 constructor segments/198 pointers,
89 import lines, 2MiB stack, mapped image unchanged
5,156,864B. Existing owner verifier passed. Candidate XBE
7f9612eec54de96f2f880d9783f7c65bdd9d4dd9acdb700272b123b999afda69,
private ISO34eec459f03437d815dda81b209154ef37770c73995426c9fb93853c29118f2a,
26 data files byte-exact/sole XBE replaced. No new source
or default activation, no held state/UV/sync alternatives.
Native ordinary same-save trial now separate. Prior detached
numeric and GPU qualification does not prove game or FPS.

### Initial actual normal 720p candidate PASS at tested scope

Exact C-only candidate on fresh copy of original named
720 ledge master, unchanged HDTV profile, ordinary
Load Game→My Game→Play. HAL seq2 mode transfer
6285→7185 pages (+900, exact prior owner behavior).
Actual 720p menu, source745 A01 connection ACK, f676
lower ledge HP52/pistol107/Nuke1. Uninterrupted true
720p settled window f681 t136.419→f781 t209.405:
100 presents/72.986 host seconds = 1.37013/s,
729.86ms/completed; existing oracle BELOW_SAMPLED_30,
95 covered windows, min sampled10s .842933/s,
maximum gap2.203s; 24,727 draws, 18,500 indexed,
506 image/1 subimage constant, GL0, min1454 pages.
Actual f782 same ledge/HUD after window. These are cloud
VM wall-clock figures, not physical Xbox measurements.
Exact delivered OFF run lacks a comparable ≥60s no-input
no-capture same-scene window; no causal timing comparison.
Normal Left f807 actual same-map movement, HP52/107/1.
Genuine F5 source746–751 original thumbnail/64 rows,
f818 actual PROGRESS SAVED. No ordinary F9/Quit/return
qualification yet; not a default promotion. Baseline exact
private image and master copied for future matched replay.
The user's locally reported ~18FPS is separate host
feedback (resolution, scene and counter not yet confirmed).

### Single ordinary F9 and Quit scope

After the genuine f818 F5, original F9 modal source752–754
and f1040 visible confirmation; second F9 source757/758
named My Game q, original load847/848, existing avatar
872, sky884–886, actual ACK888. f1139 true saved wall
position/HUD HP52/pistol107/Nuke1. Real Right f1157
changes position with identical HUD, all complete GL0.
Whole f1078 available938p, CRT25,841,664B (used24,250,248,
internal1,591,416). Original Escape889→892 generated
64-row thumbnail, f1175 main menu, f1213 Quit dialog.
Actual Y source897 quit, world disconnect900/saves901/902,
ordinary unload903–907. Terminal f1257/status5 GL0 zero
dimensions/backing, HAL seq4/status3 close1/borrow0,
adopted7,372,800B, 1498p free. Whole f1212 low359p
(62.60MiB occupied) CRT28,098,560, used28,072,184,
internal26,376. Close same footprint used24,404,152/internal
3,694,408. No causal memory attribution or repeated F9.
No new entry or later source during bounded ~60 seconds
after actual display close, deliberately host stopped.
Thus normal one F9/returned movement and ordinary Quit
display/HAL close pass; complete restart not established.
Not a default promotion, do not attribute failure to C
numeric change without matched comparison. Exact delivered
OFF arm starts separately from same unmodified master.

### Exact matched ordinary OFF replay; no demonstrated speedup

Separately cold-launched exact delivered original C scalar
XBE45c57025... on same byte-identical named master/profile,
same normal menu path and additional numeric polling runner.
Actual HAL initial6283→7183 (+900p), same image1258/stack515
and CRT3,670,016B; boot kernel pool2p difference not a
candidate allocation effect. ACK745, actual f1037 and f1145
same lower ledge HP52/pistol107/Nuke1 as ON, normal enemy
animation differs. Exact 100 completed unpaused frames after
initial uploads, f1038 t200.713→1138 t266.926, 66.213 host sec
=662.13ms/completed, 1.51028/s. 88 covered windows,
min sampled10s .68749, maxgap2.536s, 24,704 draws/18,500
indexed, image506/sub1 unchanged, min1468p, GL0. Full
pre-capture106 frames/71.49s=674.43ms. Compare exact ON
100/72.986=729.86ms, 24,727 draws/18,500 indexed, same
mode/HUD and upload totals, min1454p. ON mean 67.73ms
higher (~10.23% slower), sampled minimum better; separate
cold runs and host load/timing variation rule out causal
speedup or regression claim. Do not activate packed C
candidate: native positive normal restore/close compatibility
did not demonstrate whole-scene performance improvement.

OFF actual ordinary Escape746–751, Quit754, disconnect757/
world saves758/759, unload760–764, terminal f1229 status5
GL0/free3317, HAL close exact7,372,800B and borrow0. Fresh
stage1/7 and real new 720p completed f93, HAL +900 returned.
No F9 in OFF timing arm, so cannot attribute ON post-F9
incomplete restart to numeric leaf. Deliberate host stop
after fresh entry. Original scalar/default remains active.
