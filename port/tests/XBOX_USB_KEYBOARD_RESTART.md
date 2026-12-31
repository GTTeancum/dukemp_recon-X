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
runtime baseline now verified HOLD12, no shipping code change.

Actual standalone native Xemu with one standard USB keyboard, UID932,
VID1575 PID1 endpoint129. Two stable identical 368-byte terminal reads.
First cycle interval10 before,20 attached,20 after. Second cycle interval
20 before,40 attached,40 after. Both had start result0, stop result0,
one active transfer, zero after close, one genuine key down/up (a and b),
no other/stale event, pads zero, closed1. Independent native 80-byte
source keyboard record confirms 4 reports,2 downs,2 ups, no drops or
malformed reports; final attached0. Terminal status2/HOLD12 at cycle2,
checks10. Test stopped at first confirmed drift as intended.
This proves retained descriptor change across restart, not an observed
polling latency or failure of ordinary in-game controls. No wrap probe.
A candidate to retain the first-start intended schedule separately from
the descriptor is pending independent qualification.

## Optional detached interval ownership candidate

The candidate keeps the descriptor immutable. The existing zeroed UTR
interval carries the intended HID-read schedule, and the OHCI interrupt
transfer lookup and its copied ED interval use the effective value at
the original guarded lookup location. Repeated completion/resubmission
uses the same UTR. Other USB owners retain descriptor scheduling when
their UTR has no override. The existing stop/retire path is unchanged.
Saturation at the maximum stored ED interval preserves the ordinary
capped scheduling tree for large descriptor values rather than wrapping.
No physical polling interval or untested unusual-device compatibility
is claimed. No production SDK or game source file is modified.

The bounded pure scheduling policy tests: actual root O0/O2 UBSan
9,724 checks each for every descriptor byte, repeated read interval,
first-start parity for ordinary positive descriptors, independent
rounded/capped tree, and valid/invalid override controls. Exact generated
public SDK copies were compiled, all 18 mapped public definitions have
their expected single owners, imports and global constants match the
current pinned SDK. The corrected guarded lookup version is the only
one intended for runtime qualification; the earlier isolated compile
with the lookup calculation too early was never run.

    sh port/tests/build_xbox_usb_keyboard_stable_poll.sh NXDK LLVM_BIN NEW_OUT

Linked corrected fixture XBE:
ed698cd41dfedb864942c5421e6c9edbfe38439e5e924e95b4b3cac10938e568.
Actual native Xemu PASS24: two identical 528-byte terminal receipts, status1/hold0, cycle4/phase4. All four rows same UID926, VID1575 PID1, endpoint129, descriptor10 at every step; real UTR20/ED20 both before and after reports, slot and pipe lifecycle0/1/1/0, actual start/stop zero; distinct a/b/c/d down/up exactly1 each. Independent ordinary keyboard receipt reports8, down4/up4, zero drops/malformed, attached0. This proves the detached corrected scheduling-owner lifecycle, not physical cadence or normal game use. The 528-byte stable-poll receipt retains
the original 20 fields per row and adds ten known active owner
interval/pipe fields. Four same-keyboard cycles are required, distinct
real a/b/c/d down/up delivered only in phase2. Original descriptor
should stay10 before/attached/report/after, UTR/ED intended20 before and
after report; slot and pipe counts 0/1/1/0, start and stop return0 and
no duplicate or stale key edges. Native acceptance separate from
shipping production link.

Optional normal link wiring is now available only when BOTH
DUKEMP_XBOX_USB_KEYBOARD=1 and DUKEMP_XBOX_USB_STABLE_POLL=1 are explicitly
selected. Otherwise existing SDK link owners are unchanged; unsupported
option values fail closed. Shared exact owner verifier independently
passed the detached native candidate map. Actual normal game link and
input-context restart qualification remain pending; no shipping default
changed and no test hooks added to game input source.


### Isolated normal R45 link

The exact R44 link was replayed using the existing frozen 85-argument
recipe and 66 objects/archives (33 objects,21 libs,12 archives;
20,031,585 bytes, all individually unchanged). Baseline map reproduced
exactly except link timestamp. Candidate adds only the two qualified
USB scheduling owners, and actual verifier passes all 18 public USB
owner definitions/imports/constants; all 26,969 original public
symbol/owner pairs match after just the intended two owner aliases,
all 5,260 unrelated private/static pairs match, all 29 ctor spans
match. Actual R44 input and frozen binary remain unchanged. Actual
R45 XBE is
22a07b5aa87e74b68a1a1b16ced3778510a3b0f8d582d7e141acd00f16023072.
PE mapped image1288 pages versus R44 1289, same stack reservation.
No measured physical game saving claim. Private test disc's 26
non-executable files compared byte-for-byte to the authorized prior
disc; no media change or distribution. R45 normal native qualification
pending, production default stays original SDK until qualification.

### Actual R45 ordinary game qualification

The isolated candidate booted the original title and responded to real
keyboard navigation, normal named Play, and two genuine F9 inputs to the
original quickload dialog. Actual original map/sky restore and ACK883,
submitted frame5824 showed the saved upper roof (HP24/pistol64/Nuke1).
This used a disposable copy of the exact existing original save.

In the same live game, original Escape and Graphics Options were
operated with real keyboard input; no visual-quality setting was
changed. Two actual Accept operations led to source renderer shutdown
and 640x480x32 reopen (893–897 and 898–902). Actual named display
mode attempts/opens advanced 1→2→3; fresh texture census during close
showed live0/physical0 and alloc/free equality, then default texture
and valid rebuilt resources. Both restarts used 938 mode pages, same
as initial mode, no new GL failure. During second restart actual
keyboard seq154/162 phase1 attached0 then seq164 phase2 attached1 for
same UID1021 VID1575 PID1, thus actual detach/reopen, not assumed.
Both initiating Return releases were not delivered across the actual
closure window (down33/up31), so no claim of held-key edge parity.
After all released, distinct genuine Esc down/up and original menu
hide/HUD request906–909; subsequent actual Right down/up moved the
player in normal live gameplay. No error, drops or malformed reports.
Later genuine gameplay/death recovery continued, and a new genuine
F5 save was observed. This qualifies ordinary released-key normal
restart and subsequent game control; not every held-key/hotplug or
physical controller path, full campaign, or shipping-default change.
