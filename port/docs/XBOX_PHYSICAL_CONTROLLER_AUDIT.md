# Physical original Xbox controller: source audit

Scope: standard original Xbox XID controller, existing pinned NXDK SDL2
and existing shared game control system. This is a source/link audit,
not a connected-pad test. The independent native window/controller test
opened the actual SDL controller subsystem and found zero connected pads.
Normal native menu/New Game has separately been demonstrated with actual
USB keyboard reports. Neither proves physical controller input or rumble.
No new driver or gameplay-input injection is proposed.

## Physical and engine mapping

The pinned SDL2 revision `6e358f7ae77c2df55541cf63a6b1c878764ee1f5`
`src/joystick/xbox/SDL_xboxjoystick.c` parses standard XID reports into the
real SDL joystick; `src/joystick/SDL_gamecontroller.c` contains its
`Original Xbox Controller` default mapping. `port/platform/xbox_gamepad.cpp`
opens actual game controllers, polls their states, and exposes the existing
shared `port_pad_t` interface. On OG Xbox the physical white/black buttons
are the abstract SDL left/right shoulder controls, not missing buttons.

| Physical control | SDL mapping | Shared game trigger |
|---|---|---|
| A / B / X / Y | b0 / b1 / b2 / b3 | js_b1 / js_b2 / js_b3 / js_b4 |
| White / Black | b4 / b5 (left/right shoulder) | js_b5 / js_b6 |
| Back / Start | b6 / b7 | js_b7 / js_b8 |
| Left / right stick click | b8 / b9 | js_b9 / js_b10 |
| Left stick | a0 / a1 | js_left/right/up/down |
| Left / right trigger | a2 / a5 | js_lt / js_rt |
| D-pad | h0, four bits | js_dleft/dright/dup/ddown |
| Right stick | a3 / a4 | js_rleft/rright/rup/rdown |

The actual controller report has separate 8-bit physical triggers and six
analog face/white/black buttons; pinned SDL2 thresholds the latter at its
`BUTTON_DEADZONE` into digital buttons, appropriate for the existing game's
button actions. There is no original Xbox Guide button. Other accessories
(e.g. non-gamepad controllers) are outside this audit.

The same production shared input module (`port/platform/input.cpp`) generates
actual button edges and only changed analog/POV states. Its `axis()` removes
an 8% central threshold and scales the remaining range to signed units of
65535; diagonals retain the original POV angle values. Both stick axes and
both individual trigger sliders are retained separately. The SDL normalized
stick endpoint division is asymmetric signed16 (`32768` negative, `32767`
positive), so both full directions reach magnitude 1. The original engine
input path stores all eight axes/sliders and POV. The existing ordinary port
control extension routes the first gamepad's events through `port_pad_moved`
and `port_pad_button`, rather than the original PC-only two-axis virtual
button reduction. Actual V16 map includes shared `061_controls.cpp.obj`:
`port_pad_moved` 0x2aeec0, `port_pad_button` 0x2af5c0,
`port_controls_frame` 0x2af8b0, as well as `gamepad_device_t::process_input`
from the actual input module. These are actual linked source owners, not
unlinked host planning code.

The shared controls system has `joy_deadzone` and `joy_deadzone2` (default
50%, clamp 10-90%) after the 8% physical central pad transform; direction
release uses hysteresis 85% of the press threshold. Each individual trigger
has a 40% press threshold and the same hysteresis rule. The shared control
extension holds separate right-stick and D-pad directions, and combines
left-stick/D-pad normal menu direction. The original input configuration
defaults and saved configuration determine actual binds, rather than a
platform-specific table that activates game actions directly. See existing
`CONTROLS.md` for the original and modern layouts. The source's modern
layout supplies A jump, B kick, X attack, Y pipebomb, White/Black previous/
next weapon, LT look, RT attack, Back quicksave, Start escape, L3 zoom,
R3 quickload, both left stick and D-pad movement; right-stick directions
are individually bindable, initially unused in that layout. The existing
original layout inherits retail `input.cfg`, with the published shared
adaptation adding separate trigger bindings and moving menu to Start.
A skips film where appropriate; B backs out of menus. Actual selected
layout/save configuration remains a runtime fact, not proven by source.

## Remaining physical checks

- Verify one real physical controller attached and selected in Options / Controls;
  verify all 10 digital controls, D-pad diagonals, all four stick axes, each
  trigger independently, and original/modern layouts through normal UI.
- Pinned SDL Xbox driver's Y comparison compares raw `sThumbLY`/`sThumbRY`
  to the previously published **inverted** SDL axis, then publishes `~axis`.
  Source-level edge case: raw `+10000` publishes `-10001`; if next raw is
  exactly `-10001`, the unequal check is false, so the previously published
  value may be retained rather than expected `+10000`. This is a potential
  stick-reversal staleness issue in the pinned SDK, not a demonstrated
  gamepad bug in native play. Reproduce with real controller reports before
  changing the existing driver. Generic source also compares trigger raw
  bytes with scaled values (redundant update risk); that does not show the
  same wrong-value equality example.
- `port_pad_can_rumble` currently uses an accepted zero-strength request as
  provisional capability. The driver's identical-value early return does
  not require a USB motor request. First actual nonzero request can reveal
  failure and disables that device's force path; zero response is not
  motor validation. Do not claim rumble until actual physical evidence.
- For full-campaign acceptance, real gamepad/keyboard gameplay remains
  necessary; source coverage of the whole standard pad means no additional
  input driver is presently justified. Multiple-pad/hotplug reorder and
  actual gamepad controller selection need separate normal-device testing.

Audit source hashes: xbox_gamepad.cpp
`40c664f363c0219633e706ec1e98f20cf88a81c9cd9a00336a8c088a52ac7a5f`,
input.cpp `0829e897ce5a9f9b3924204e39187d629c57c8dd56b16f9fe61e7ed5beeb2b4c`,
controls.cpp `f16a67e9efe52cd48f013a41cd3372fefb0b698477670ab9aa67fb7763d241aa`.
