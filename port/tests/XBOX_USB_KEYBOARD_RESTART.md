# Detached same-device USB keyboard restart

The pinned ordinary SDK HID start function multiplies its retained
interrupt endpoint interval by two and stop retires its transfer but
does not restore that field. The graphical context suspend/revive path
uses the ordinary port pad close/open lifecycle. A repeated interval
change is a concrete source ownership issue, not proof of a particular
observed polling latency: the OHCI scheduler rounds and caps periods.

`sh port/tests/build_xbox_usb_keyboard_restart.sh NXDK LLVM_BIN NEW_OUT`
builds only the standalone fixture and actual port keyboard/gamepad plus
the pinned SDK, with four test-local counters for actual start/stop
call results. Original platform files and SDK are unchanged. The linked
fixture XBE SHA256 is
759afdacef3f8386f28a1e74d9e91749a6b190028dad8350b11c3298220bad70.
Actual map confirms each SDK start and stop symbol has the sole original
hid_core owner and the four counters belong only to main.

Run with one ordinary standard USB keyboard, same attached identity
throughout. Observe exact linked 368-byte typed receipt twice at stable
even sequence, and independent ordinary 80-byte keyboard receipt.
Only after phase 2 of each cycle, deliver one genuine key down/up:
a (PC 0x1e), b (0x30), c (0x2e), d (0x20). Require actual return zero,
one transfer while attached, one key pair and no other/stale events,
actual stop return zero, no retained transfer and zero pads after close.
Stop at terminal HOLD12 after first verified interval difference.
Do not continue to interval wrap or force state. Four stable closed
cycles mean PASS; unsupported or other HOLD means incomplete. This is a
normal detached lifecycle test, not live game control proof. Native
runtime pending, no shipping code change.
