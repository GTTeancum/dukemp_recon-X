# Normal campaign: input, story and save evidence

The required route is the canonical observational 80-row campaign plan. A
normal launch uses the original entry, no launch map or no-sound diagnostic,
and a fresh private test HDD. A diagnostic is not campaign acceptance.
The generic collector retains raw standard source-log, HID, display, pool
and frame artifacts; a loaded map or a keyboard event alone is not playable.

## New Game and first world

* Use the actual visible menu and real keyboard/controller. Original
  `ui_hdl_mainmenu_e::handle_view_id_message` maps difficulty buttons
  11/12/13 to New Game 0/1/2. `game_base_proc_t::cmd_new` starts the
  original new episode; the first expected normal world is `e01_intro`.
* Wait until the story is actually visible. `ui_window_e::handle_ui_event`
  dispatches real key release as message 11; the visible original
  `ui_hdl_security_cam_e` hides its story window on that message. Press
  and release Enter once, then watch the actual film and source progress.
  The upstream test inventory describes a story, Enter, film and first
  level; its debug movement/arrival helpers are not acceptance controls.
* The original Space shortcut only asks an actually active skippable
  script to skip in non-demo game mode with a world. Prefer normal film
  completion; if an actual skippable scene is visible, a real Space
  keystroke is legitimate. Never issue game commands or force a map,
  source flag, camera, player state or time to advance the campaign.
* Observe actual `e01_intro` transition into `e01p01_a01`: standard source
  load/allocate messages, actual rendered world/HUD and real control
  response. Once the player is visibly controllable, one short left/right
  press with captured before/after frames and confirmed guest input is a
  useful first movement test. HUD script read or avatar spawn is not proof.
* The route inventory's first playable map has no mandatory named objective
  types, only its normal exit to `e01p01_a02`. Reach the visible exit using
  ordinary movement and use; do not use game test placement/teleport or
  console commands. Subsequent ordered objectives need actual evidence.

## Ordinary controls

Upstream `port/tests/play.py` has a literal keyboard reference, not a
native test result: arrows left/right/up/down are PC CB/CD/C8/D0; LCtrl
(jump) 1D, LAlt (attack) 38, Space (kick/film) 39, Z (pipe bomb) 2C,
RCtrl (look) 9D, X (zoom) 2D, Esc 01, Enter 1C, F1 (help) 3B,
F5 (save) 3F and F9 (quick load) 43. Actual configured bindings may differ;
confirm in visible Options/Controls and through genuine gameplay. The
original player interaction code uses a fresh Up action at an active,
overlapping interactable; follow visible use hints. Only confirmed guest
input events and actual visible game response constitute control evidence.

## Durable save and resume

1. Save only in an actual recordable playable world, with local player
   input and without an active letterbox scene. The original `cmd_save`
   rejects inappropriate times. Use a real F5 key (if configured).
2. The actual name dialog accepts normal keyboard input and has a default
   name. Select a fresh short test name and accept through its visible UI.
   Original `save_map_state` logs a saving message *before* writing;
   dialog close or that message is not a successful durable save by itself.
3. The original save owner writes `save/<name>.sav` through the original writable fallback VFS mount
   (`$GAME/base/`). For the verified test profile the actual native path
   is `E:\DukeMP-port\duke\base\save\my game.sav`; map-state files
   may also appear under `state/`. Independently verify the exact test save exists, nonzero,
   stable size and last-write time, and record its SHA-256 for the private
   evidence. Do not parse, alter or distribute save bytes. If read-only
   file evidence is unavailable, hold rather than invent a save receipt.
4. Cleanly quit through original UI, preserve the actual test HDD, and
   start the same binary/data again normally. Choose the same actual
   named LOAD GAME card, not Delete or Replay. The original
   `load_selected` invokes the actual saved-game path. A source log
   of restoring the expected saved map, plus actual resumed world,
   visible state and controls, is stronger than fresh map loading.
   F9 alone is not sufficient: without a prior quicksave the source
   may restart instead. Compare genuine before/after state and frames.
5. Link same build/difficulty, actual save artifact SHA and prior save ID,
   actual input and source observations in the validator. Do not accept
   a new segment that was a reset or a different save. Repeat a fresh,
   cold-resume test in Episode 8, comparing actual map/checkpoint, health,
   ammo and objective state, then its next genuine transition. The final
   route additionally requires actual credits and natural return to the menu.

## Metadata feasibility and scope

The pinned SDK implements `GetFileAttributesExA` as a genuine read-only
file metadata query and `GetFileSizeEx`/`GetFileTime` on a real handle.
An isolated metadata diagnostic may use the exact named test file on a
quiescent copy of the test HDD; no formatting, writes or unrelated file
scan. Reading its bytes solely to hash, if needed, is separate from
parsing or exposing them. A host QCOW size/hash is not proof of a file's
existence or contents. Current campaign evidence requires the genuine
private save artifact and linked normal resume; no unverified storage
claim can satisfy it. The first actual campaign run remains incomplete.

### Cold-resume evidence gate (host-only)

A save is eligible only in the current active playable route, not
the completed intro. Record separate playable and post-save frames,
source/native receipts and a state receipt with complete observed
checkpoint, positive health, named ammo counters and all known
objective progress. Unknown values hold the checkpoint.

Save and reopen each require independently captured nonempty opaque
named save artifacts, matching exact size/SHA and a hash-verified
metadata receipt bound to the run, test HDD, path and last-write
metadata. The run header binds actual HDD identity and verified
attachment. After save, record a distinct actual original UI quit
input and independent clean-quit lifecycle receipt with the
run/HDD/quit ID; the quiescent private HDD digest receipt must match
a separately verified prelaunch HDD digest on the next cold normal
boot, tied to the same quit ID. Reset, force termination or changed
disk cannot qualify as an original clean quit or cold restore.

The actual resumed state before gameplay input must match prior
checkpoint, health, ammo and objectives. An additional distinct
genuine post-load input with observable response, new frame and
valid source/native state is required; storage or old-segment inputs
cannot count for a transition. Both an early campaign and Episode 8
cold resume are required. These are conservative evidence fields;
no guessed state, unrelated inspection or save-byte modification.
The expanded 31 synthetic validator and 13 generic collector tests
passed; no synthetic fixture can satisfy real campaign acceptance.

### R40 actual original named-save restore and resumed control

2026-12-31 at approximately 00:32 ET, the exact same R40 game XBE
(`cb01a395344388a36a0bd785f537f69b3a90c45e5b5ad150a9f86bcdd88b196f`)
booted normally with a disposable copy of the original test save HDD.
The independent earlier native file metadata probe measured 3,397,062
bytes, exact EOF and SHA-256
`914032973df0cbe942ad57b0d791a31ecac455eeb8ad92e1746821c67e3b3617`.
The copied profile had only the original Game Options Demos Off setting
(`g_demo=-1`) applied by a separate test utility to avoid the old menu
attract demo's memory pressure. The original stock option defaults and
game XBE were unchanged. The utility verified the actual config append
and reopen; the original saved HDD was preserved. A second independent
native read-only metadata run on a separate copy of the configured
profile confirmed the same exact 3,397,062-byte save, file timestamp,
SHA-256 and EOF (266 checks, two identical terminal receipts). This is a configured
profile restore test, not an unmodified same-disk clean-quit proof.

Actual normal frontend: Main menu → Load Game → named My Game card
(Episode 1 Part 1, no completed parts) → original episode selector
→ PLAY (not REPLAY). The original source logs explicitly recorded:

- 625: `load My Game 0 0 1` (Normal, no restart flag).
- 634–635: allocation of `e01p01_a01`, `restoring from saved file`.
- 708–709: `restored from saved file`, actual world allocated.
- 731–733: local socket connected, attaching to existing avatar,
  spawning camera and attaching client view.
- 741–742: original HUD loaded; 747–750: actual sky allocated and
  connection acknowledged.

The actual submitted 640×480 frame at present 6676 (completed buffer
receipt, not debug illustration) showed Duke at the saved rooftop pipe
by the same wall, health 20 and pistol ammunition 36, matching the
prior named save/post-save frame. The subsequent true USB HID Left hold
450 ms produced a down/up pair (native keyboard counts 9/9→10/10, set-1
release byte 203), and actual frame present 6741 showed Duke moving
left on the same pipe with the same HUD counts. No scripted checkpoint,
teleport, save-byte edit or manual later routine was used.

**Qualified:** actual original named-slot restore, visible matching
rooftop/HUD state, subsequent actual player control. **Held:** strict
clean-quit/cold-HDD validator receipt, independent checkpoint/objective
identity, and full campaign progress. The later attempted menu quit
selected the New Game difficulty control instead; that later segment
is not a clean quit or evidence of continuation. The prior saved
HDD remains preserved. No screenshots, raw save contents or assets
are part of the repository.

Clean quit route (source audit, not yet a successful native quit):
`ui_hdl_mainmenu_e` ID5 opens `scr_quit.sc`. The New Game and Help
button groups can redirect actual keyboard focus to a nested child
after the display highlight has updated, so wait for a settled frame
following each released key. Once the original quit confirmation
window has genuinely appeared, source `ui_hdl_quit_e` recognizes
ordinary Y to invoke `quit` (N cancels). Observe the source teardown
and final entry receipt stage 9/status 1 (file-descriptor shutdown
and owned E: unmount); a reboot or emulator stop alone is not proof.
