# Native Xbox window and controller ownership

The original GL renderer has one real fullscreen display. The engine's
opaque window token is only returned after native PBGL has a real
framebuffer allocation. Its dimensions are read from the real display;
desktop resizing, pointer capture and touch devices are not claimed. The
original render mode owner releases its texture resources before closing
PBGL and then drops the window token. No virtual controller, keyboard
acceptance or menu input is produced.

NXDK's pinned SDL2 Xbox XID controller backend genuinely initializes the
controller subsystem, enumerates connected devices, polls their axes and
buttons, checks attachment, closes devices and exposes actual rumble support.
The existing game input module receives the same control ordering as
the PC port. The original Xbox white/black buttons correspond to the
left/right shoulder slots of its SDL mapping; the labels reflect the
physical controller. A controller subsystem error is returned to the game
instead of claiming the device initialized.

Actual Xemu window/controller smoke, final v2: **13/13 passed**. Verified
real 640x480 framebuffer, two available native mode entries, one actual
fullscreen focus event, SDL controller initialization and clean shutdown.
The genuine physical connected count was **zero**; button and axis response
with a controller is not yet tested. No game or owner media was loaded.
Final v2 XBE SHA256
`68f79c51f262642fdcb8a9228df54f6d9107fc71983d137b718080467d795beb`;
XISO SHA256
`a181eb06ceaf83055019299feb7163c0d030a5939c2200cbca97894952f0806a`.

Rebuild via `port/tests/build_xbox_window_controller_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT`
with the pinned local SDK and PBGL checkouts. It builds real Xbox linked
code; the coordinator executes the native diagnostic in Xemu.

## Original keyboard-to-engine edge semantics, January 2

New host-only source-extraction fixture
`port/tests/xbox_keyboard_engine_edges.py LLVM_BIN` recognizes exact
source anchors and existing published two-case port_key_tells overlay.
It composes the actual original boot-report transition-to-PC-set1
functions, original window-key conversion, source key event cases,
original delayed-page swap, trigger impulse and release logic.
Synthetic legal reports only; no real USB, source avatar/network,
bind side effects, invalid reports or game state manipulation.
Exact assembled 14,381 bytes SHA256
`e41eb5d32c8a392201e2ac0dd3fe4245c89d9acb5a03e62284789c65804fe287`.
Independent helper and root pinned LLVM20 stdin compile/lli at
O0/O2/Os actual PASS52,523 checks each, 5,315 frames and 4,357
synthetic edge events each. Held input persists across pumps, a
same-pump press/release guarantees one original source press frame,
two complete taps in the same pump do NOT make two independent
frames; overlapping direction, fresh kick/fire/Up and release,
opposite directions and Ctrl/Alt modifiers all verified. No native
controller or campaign proof. No production input change.

Actual door scenario f85→460 valid source clock calls88→462,
273/374 intervals >400ms and 222/374 >=500ms, zero backward clock.
At such observed slow source timing, one update can span original
0.5-second game cap; host key wait/present counts cannot guarantee
exact avatar timing or displacement. Current scenario runner logs
genuine QMP events but does not include independent transport
keyboard receipt, so don't equate accepted QMP edge with source
consumption timing. Existing prior actual USB keyboard qualification
is separate. No demonstrated keyboard defect.

Current native controller differs: actual XID/SDL state poll, diff
from prior sampled state, menus-only repeat, not the USB queued
boot-report path. A full press/release between polls can be missed
by that original port design; no actual native connected-controller
loss observed, no physical controller acceptance or redesign claim.
