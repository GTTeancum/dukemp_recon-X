# Optional native USB keyboard

This adds support for standard USB HID boot-protocol keyboards, separate
from the existing NXDK/SDL2 XID controller path. It does not manufacture
controller or keyboard events. The official SDK USB core is initialized
before the first SDL2 controller enumeration. Its HID driver selects a real
boot-keyboard interface, switches to boot protocol, and starts its own
interrupt endpoint. Only actual valid eight-byte reports enter the bounded
queue; the game's ordinary input polling translates changed usages to
its existing PC set-1 down/up events and basic US-layout text. Disconnect
releases held keys. There is no fake mouse, controller, or menu selection.

Enable the optional Xbox target flag `DUKEMP_XBOX_USB_KEYBOARD=1` for the
keyboard, window and gamepad sources. Include `port/platform/xbox_keyboard.cpp`
in the native link and build the pinned NXDK with `NXDK_USB_ENABLE_HID=y`
and `NXDK_SDL=y`. The conventional Xbox controller remains supported.
The optional flag does not change the host build.

The native diagnostic is game-free. Build it with

```sh
port/tests/build_xbox_usb_keyboard_smoke.sh NXDK LLVM_BIN NEW_OUT
```

using the pinned NXDK and LLVM. Xemu's documented USB keyboard peripheral
(<https://xemu.app/docs/keyboard/>) can be attached through its ordinary
device interface, and standard key input is sent to that actual device.
The standalone probe continues polling to report genuine key transitions.
An attached keyboard alone does not count as an input test.

## Actual diagnostic, v1

The native Xemu test attached a genuine emulated USB keyboard
(UID 1182, vendor 1575, product 1). One standard Return press/release
produced two actual boot reports, one engine key-down event and one key-up
event, source PC set-1 code 28. The final 80-byte keyboard receipt had
sequence 8, status 2 (attached), zero queue drops, malformed reports or
USB error. This validates the ordinary attachment and Return path, not
every key, physical controller or keyboard, full game menu navigation,
or level entry.

Diagnostic XBE SHA256:
`e04a85cda3e04f533c790c0854586aa51dbb36ad834a3f49bcbbc499a15a9055`.

Diagnostic XISO SHA256:
`9f70c43b556a19b0839d08d98fa04938ac1bcc80a728b2a8dba8455c89253d68`.

The bounded queue has an explicit drop count. This initial verified build
does not prove overflow recovery, repeat behavior, keyboard LED output,
non-US keyboard layouts or disconnect/reconnect edge cases. Those are
separate follow-up qualification, not part of the Return receipt.

## Genuine ordinary menu input

V10 actual complete game boot with optional DUKEMP_XBOX_USB_KEYBOARD=1,
normal source arguments (no -map/-nosound), original owner retail data:
XBE SHA256 d686675aedc773ce365edf66b59b84d59fb461a26bf3991830042dedcb92fe8f,
private XISO d493e2e621efdaa5663f345a68167c4ae62001c421f2fea8048753cdb7e15ed8.
After genuine main menu, actual documented Xemu USB HID keyboard
hotplug enumerated UID1138, VID1575, PID1. Real QMP guest USB key Up
(PC set1 200) delivered down/up. Visible source menu moved from LOAD
GAME to original EASY/NORMAL/HARD menu, Normal focused. Actual
standard Enter down/up (PC set1 28) ran original source command
new 1; real game world_alloc(e01_intro), normal server_load and
original world.scr read. Receipt 6 actual reports/2 down/2 up,
zero drops or malformed or errors. This is real ordinary menu
navigation and New Game via standard USB keyboard, not source state
forcing. Physical Xbox gamepad still not tested. Current campaign
level visible/gameplay outcome under test.
