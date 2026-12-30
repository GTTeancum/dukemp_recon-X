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
