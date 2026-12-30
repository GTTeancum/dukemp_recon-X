# Actual source startup receipts

These fixed in-memory receipts belong to the Xbox port. Their symbols are
listed in the actual linked executable's map. Read a snapshot only when
its sequence word is even and stable. Do not infer game state from a
synthetic diagnostic or an incomplete present. Captures and logs remain
private.

`duke_xbox_log_receipt` is a 4136-byte bounded ring of actual formatted
source log lines, captured in the existing source log path before its
ordinary disk/console/hook output. The source file output is not replaced.
Header: magic4, version, size, sequence, total actual lines, latest slot,
capacity16. Each 256-byte slot contains serial, byte length, truncation
flag and 244 bytes of NUL-terminated text. A line longer than this bound
is truncated only in the private receipt, not in the original log file.

`duke_xbox_display_receipt` is 120 bytes (30 little-endian words):
magic4/version/size/sequence/status, native mode attempts and successful
opens, actual init and GL errors, width/height/pitch, submitted and next
backbuffer addresses, actual presents attempted/completed, adapter draw,
indexed draw, submitted index/vertex, texture and subimage counts, actual
vblank before/after, actual free pages before/after mode and at present,
reserved. Status 1 is attempted mode, 2 actual native mode live, 3 actual
successful completed present, 4 failure, 5 closed, 6 present in-flight.
Only status3 has a completed submitted buffer. PBKit queues its flip at
a real vblank, so this is the completed submitted backbuffer, not a claim
that it is always the current front scanout. A blank mode initialization
present is distinguishable from draws by the independent real draw
counters. No pixel, draw, render state, menu choice or input is generated
by this receipt.

Full target build must apply `port/xbox_runtime_overlay.json` after shared
overlay changes and include `port/platform/xbox_runtime_receipts.cpp` in
its native final link. The original source log TU and receipt-bearing
display/compat and logger TUs compile for actual Pentium III COFF. The
instrumented actual standalone GPU diagnostic also linked independently;
normal game source execution remains a separate test.

The v3 actual source-entry trace confirmed four natural returns:
cdl_init(argc=1), log_open(original bool return1, not proof of file
open), message_init, process_mm_init (13,778 real available pages).
First subsequent source call p3shared_init did not return; no actual
formatted source log and no GL mode attempt yet. Actual exception
status C0000005 at own linked SDK memcpy source read; exact caller
still under investigation. Target-only trace adds 101–114 naturally
returned original interface init calls, 115 after CPU trampoline pre,
116 after real source first CPU log, 117 actual CPU speed return.
These are observations, not simulated service successes.

Actual v4 source sequence advanced beyond the earlier log fault, including
all 14 interface stages, actual source timestamp log, native CPU speed733,
and stage30 hw_open true. Display receipt 5 real completed presents, 4
draws/16 vertices, 1 upload, actual 52 pages free at last frame; actual
black submitted frame. Original source intro script read OK.

V6 now reaches the actual original game main menu and rendered 3D
backdrop via native PBGL, after reducing the real stock native source
pool budget to 24MiB. Source-owned pool receipt checks metadata bounds
and exact used/free/header sum; observation only, no payload reads,
no game-state mutation. At menu cap25165824, used6063000,
free19101432, overhead1392, physical free429 pages at a later real
snapshot. See XBOX_GAME_LINK.md for exact actual screenshot hash.
