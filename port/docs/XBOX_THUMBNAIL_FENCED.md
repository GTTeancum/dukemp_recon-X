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
