# Detached one-fence thumbnail qualification

The original Xbox row thumbnail is captured synchronously from the
same active backbuffer, 64 sampled RGB888 rows per 128x64 image. Each
row currently invokes the existing GL completion wrapper. Public PBGL
readback flushes state and copies the requested row; no render,
presentation, or mode mutation is required within the source-owned
transaction. The original height-one vertical flip is a no-op.

The proposed detached transaction uses one explicit completion fence
before the same row calls and the original fixed-point sampling.
It validates the expected 640x480 backbuffer owner before the fence,
immediately after the fence and after the read sequence. It forbids
overlap and unsupported dimensions, and the caller must not publish
partial output or allow reentrancy. It does not introduce a global
fence bypass, use raw framebuffer memory, or change ordinary captures.

Independent host O0/O2 with trap-UBSan passed 46 cases, 1,130,496
exact bytes, 2,944 guards, 76 snapshots, 26 fences and 964 successful
of 970 attempted rows. Host tests use synthetic colors and explicit
owner/fence/read failure cases only.

The detached native builder compiled and linked actual pinned NXDK,
PBGL corrected client-state owner, and original hbmp numeric reference.
The map confirms all 21 allocator functions and the exact two fixture
readback symbols are owned by their explicit objects. Built XBE SHA256
44f32b8328df2d58852fdc9d46eba93180c6bb78287483ea0f8ea31c0b0aa690.
No game assets are included. Xemu qualification remains pending.

The fixture alternates old and candidate calls on a single real
backbuffer before each actual presentation, comparing every returned
RGB byte with the retained original full-frame reference.
Expected terminal receipt: version1, 304 bytes, sequence2, status1,
484 checks, 32 old/32 new transactions, 2048 old/32 new explicit
fences, 2048 rows in each arm, 96 candidate snapshots, 1,572,864
additional compared bytes. Capture actual kernel performance-counter
frequency and per-arm totals, without claiming any timing benefit
before native execution. Physical Xbox timing is separate.

This source is detached-only. Neither ordinary capture nor production
game configuration contains an opt-in or new adapter. Keep existing
production behavior unchanged until actual native RGB/owner parity
and timing are proven.

Actual detached native execution returned two identical304-byte
terminal receipts, seq2/status1, 548 checks, hold0, GL error0,
both close/present cycles complete. The initial predicted host
check count484 was a bookkeeping error: each of32 transactions
per cycle has five explicit checks plus one cycle check,
so the original226 + 2*(32*5+1) = 548 actual assertions.
Independent source-derived validation of the original terminal
receipt and all other required fields passed, without changing
the native fixture or relaxing RGB/owner/evidence requirements.

Each arm actually performed32 captures and2048 rows. Explicit
completion calls were2048 old versus32 new, with96 new owner
snapshots. Exact additional RGB bytes1,572,864 compared equal,
including original full-frame numeric oracle checks. Source
row path and fixed-point sampling unchanged. Actual kernel QPC
frequency3,375,000 Hz: cycle0 old564186 ticks (167.17ms),
new513894 (152.26ms); cycle1 old569612 (168.77ms),
new518732 (153.70ms). No extra physical allocation observed
from each row-only path; full backing baseline and close unchanged
in this tested shape. This is a detached emulator experiment,
not normal game startup or physical hardware timing. Production
wiring remains pending source-owned callback qualification.

## Optional genuine checkpoint-thumbnail eligibility (separate, default OFF)

R48's actual slope traversal reached the vent at HP7. A genuine
F5 was sent at low memory (resource free29 pages); guest display
address became unavailable. Independent cold copy of the affected
disk recovered the prior-abort receipt with reason `pixel readback`,
caller 0x29af1f inside the port's existing compatibility hold
function. That proves actual readback error, not the failed
argument or definite null allocation; all earlier texture resource
attempts completed with GL0. Source inspection establishes a
specific avoidable allocation: original quicksave requests the same
128x64 named picture but sets checkpoint_after_screenshot, and
menu-only eligibility explicitly rejects it. The original full
render capture allocates640×480×3 =921600 bytes (225 pages)
before the callback performs its 128x64 resample. At 29 free
physical pages this is a substantial avoidable risk. No claim that
the attempted F5 had saved the slope position.

New `DUKEMP_XBOX_CHECKPOINT_THUMBNAIL` defaults OFF and requires
the existing independently qualified native menu thumbnail owner
and core-only mode. Its separate exact eligibility checks the same
named original callback and all original extent/queue/backbuffer
preconditions, with checkpoint flag true and menu flag false.
The same kind-specific guard is checked again before invoking the
actual original callback. It reuses the existing 64-row RGB
capture and invokes the real original picture_taken callback,
which still performs the original second resample, writes the
original BMP, calls original save_checkpoint(0), saves actual live
maps and progress, and clears the checkpoint flag. Existing menu
behavior, full screenshot fallback, source save command and
original state/callback flow remain intact. No synthetic campaign
state, source override or new game-state observer. Unexpected
capture requeue still holds rather than substituting a result.

The exact original menu
test still PASS32; separate checkpoint bridge PASS44 including
both named owner coexistence (76 total). Independent detached
host image equivalence PASS36 each O0/O2 using the actual original
resample/flip reference plus original callback's second same-size
resample; no game/save state. Root linked detached native image
identity receipt XBE
13b377e13568cab29987fd67563888056a1da006908c280932f87a2555ad37ee,
ISO bdfc36c2cb6e26a64f041db11cf7a05f93064ee210f3c27c1e52be7ca5ec2c88,
three exact linked owners. Native expected64B receipt seq2/status1,
36 checks, four patterns,256 rows,98,304 exact original full/row
bytes and98,304 exact second-resample bytes,7,373,056 source bytes,
512 guards. Actual detached native receipt validated all these
fields exactly: seq2/status1, 36 checks, hold0. Native image identity
PASS; normal checkpoint save and cold restore still unverified.

R50 private A/B qualification against exact R48 only:
baseline original generated callback and capture raw compile
replayed and namespaced OFF objects equal the original archives
after timestamp normalization. Candidate VFS preserves virtual
source path and only changes duke_base member237_game_callbacks
(4394→4584B) and prism3d member043_rend_capture (2921→3791B);
all other archive member bytes/order retained. Baseline map exact
except timestamp, candidate only adds one exact cross-module
eligibility export, three readonly message literals and one
shared static eligibility helper. All prior symbol owners,
constructors, original dynamic module identities and23 roots
pass static audit. Normal private XBE
5dcc0325123cbeac26f68582d0f28cec1f687b7d1bfafe265b2c5f85896b1fdd,
ISO 5479216cc1009f710af809284b1acce81f9e121274218162e5e41a28cb1fc76c,
all27 private disc files identical except XBE. Actual source F5,
save metadata, independent cold restore and low-memory campaign
qualification remain necessary. No default activation.

## Actual R50 ordinary source checkpoint path (initial two saves)

Cold copied the previous immutable A02 master, booted original title,
selected original Load Game and Play, used real F9 twice at the
original confirmation, and reached original second-area ACK953. Actual
stable submitted807 showed HP47/pistol124/pipe9/Nuke1 on the left roof.
Real F5 produced original source954–961: quicksave, screenshot128×64,
original BMP, four actual live-world state writes, and exact new
checkpoint callback-completion marker; actual frame845 displayed
PROGRESS SAVED. Two genuine falls then restored via original source
ACK1090 and1219. From that actual roof, ordinary genuine Ctrl/Right
fresh press/release edges crossed the gap, actual submitted1120 Duke
on the sloping roof beside first vent at HP47. Real F5 followed: original
source1222–1229 quicksave, requested128×64 screenshot, original BMP,
A01/A02/sky/stats saves, and exact new checkpoint callback marker.
Frame1140 displayed PROGRESS SAVED at slope vent, HUD HP7/pistol124/
pipe9/Nuke1 (actual 40 damage). Native GL errors0, resource attempts
completed, 625 free physical pages observed shortly after save; this
proves normal source path, not reproduction of R48's29-page failure.
Original Escape source1231–1236 with existing menu thumbnail callback
also succeeded. Stopped guest and preserved a new immutable disk
SHA256 628fece579a3f275db83cd12f32ac682a007e90954ae2889989a1031d15cb43e.
Independent save metadata and cold restoration of this distinct slope
position are still required. No campaign part completion claimed.

Independent cold metadata-only Xemu fixture on a disposable copy of
that master returned the actual two equal132B terminal receipts,
PASS266, byte count3568171, 873 reads including EOF, new digest
8f264af9181658dc4e42e6eec1f6ffd39b7a5758c8ab270a4ca8d5ae3356da46,
FILETIME134431903920000000. The previous affected R48 digest was
different despite the same size. This proves actual persisted file
bytes, not saved state identification; normal cold replay is required.

Actual independent R50 cold replay from the verified master booted
normal title, showed the saved slope thumbnail in original Load Game,
selected the same profile/episode, reached ordinary A01 ACK745, then
actual F9 confirmation and second F9 reached original A02 ACK953.
Submitted2041 restored Duke beside the first slope vent at HP47,
pistol124/pipe9/Nuke1; the earlier −40 occurred after original save
callback, so the restored HP47 is consistent with pre-damage save.
Distinct ordinary Right200 produced the actual submitted2091 with
Duke at the vent face, different camera/pose and same HUD. This is
an actual persisted slope save and cold restoration with normal
control, not end-of-area or campaign completion. R50's earlier
29-page original readback failure is not exactly reproduced at this
higher free-page run.

## Actual further rooftop progression and separate texture-memory limit

R50's genuine cold-restored first vent control advanced past both
vents by ordinary fresh Ctrl/Right press/release edges, reaching the
flat crest at submitted2453 and settle2505 (HP47/pistol124/pipe9/Nuke1).
Original F5 source955–962 and963–970 each completed the new row owner
and four world-state writes; frames2258 and2511 showed PROGRESS SAVED
at the second vent and crest respectively. From the crest, real
Right300 moved toward the round roof. Genuine double-jump inputs
landed at submitted2547 on the round rooftop, with three actual
Pig actors visible on the next helipad roof. F5 source975–984 again
completed original BMP and four world-state writes plus row callback;
frame2560 displayed PROGRESS SAVED but camera showed distant skyline.
Do not accept this final save as a settled position or completed route.

A subsequent genuine persisted abort was recovered in the original
run: reason `DXT texture upload/release`, GL1285, resource370,
base-level128×128 RGBA8 input65,536B/16 pages, one free page before
operation. This is a different measured failure than original R48's
pixel-readback abort. Last completed display2563; texture pressure
later interleaved with source reclaim. No claim of exact failed GPU
allocation size or fixed memory footprint from just the input size.
Preserved affected disk SHA256
e185240ec1bb40d392378484483f4404f11eab1f69eae2c0f0d8732be3b6a7b6.
Separate readonly metadata fixture on disposable copy passed266;
actual persisted file3568171B/873 reads, SHA256
eb86bf0a3d049faccc65fabde5d2a0436a5069bdb8f04955890da86a9d4df7ea,
FILETIME134431907800000000. Save file bytes changed; location and
playability of last save are not verified. The earlier pristine slope
master628fece5… is intact; retry from that qualified normal save.

Pinned backend storage calculation for that expected full mip chain
is BC3 21,872B (six dedicated pages), not the 65,536-byte source
input. One free page means at least five pages short in this observed
shape. Last valid nearby source cache447 live/431 referenced, only
three strict cold candidates totaling16,384B physical, actual last
standalone reclaim8192B increased free327→329. Existing R50 does not
link the optional pre-existing heap pressure trim owner; its benefit
in the observed new scene remains unmeasured. No quality reduction.

A fresh R50 retry from intact first slope save reproduced actual A02
ACK953/pose2340 HP47, real movement through both vents and stable crest
2727. F5 source955–962 original BMP/four worlds and checkpoint marker,
submitted2861 PROGRESS SAVED, HP47/pistol124/pipe9/Nuke1; Escape963–968
original menu capture/transition. Stopped guest and isolated preserved
crest master SHA256 c2d3c08ca08bc7d9cb326969a3c19f523762cfc6035de9125d85757e84d62374.
Independent readonly cold metadata fixture on a disposable copy
PASS266,3568171B/873 actual reads, new SHA256
0f61494f275c2de94b88f7d98a9eb522910831cbc0debc39d6119c2dd43a810e,
FILETIME134431912040000000. Actual crest cold replay remains pending.
