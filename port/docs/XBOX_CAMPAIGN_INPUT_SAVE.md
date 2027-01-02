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

### R40 actual repeat, traversal, pickup and quicksave file

A second ordinary R40 launch from the same verified copied profile
restored the existing original player. Repeated normal HID double-jump
and Up-only ladder/ledge climbing crossed to the next rooftop. Actual
submitted frames at presents 2280 and 2785 showed the successful pull-up;
present 3197 showed the next lower rooftop and the original nuke HUD
counter changed from 0 to 1 after visible pickup. Health 20 and pistol
ammo 36 were observed, with actual input events throughout. This is
real first-map progression, not the first-map exit or campaign completion.

Real F5 after settling on the roof logged `quicksave`, original
128×64 screenshot and saving `e01p01_a01` and `e01_sky` at serials
958–962, 963–967 and 1180–1184. Following an unsuccessful crossing, the
original source restored the existing avatar, actual checkpoint/pickup
state and live HUD (present 3565 health20/ammo36/nuke1; a later segment
showed actual health0 before restart). Subsequent actual control and
shooting advanced the gameplay; present 3889 showed health20/ammo35/nuke1
at the latest stable roof. This is ordinary in-session restoration,
not a complete route transition.

After the native host-run ended, an independent read-only SDK probe on
a disposable copy of the exact updated HDD verified the same named
save now has 3,399,227 bytes, real EOF, guest last-write FILETIME
134431697360000000 and SHA-256
`e3dcc5138254dbdeaadae5e5fa322bbfa78a7bc17b4387fe91f06e0f57c1f2f2`.
266 checks and two identical native terminal receipts passed. This
verifies actual updated named-file persistence, without interpreting
private save bytes or asserting slot2 cold restoration from size alone.

The correct original quit screen was reached (source1190–1191) by
separate genuine Tab presses and Return. Genuine Y was sent afterward,
but the native stage-9 receipt and a source `quit` were not observed.
The bounded host runner ended with host-QMP-quit, not proven original
clean shutdown. This remains a separate held campaign acceptance gate;
no strict cold-resume validator or full first-map completion is claimed.

A third ordinary cold launch from the byte-equivalent copied updated
R40 HDD (previous shutdown was host-side, not certified clean) selected
My Game → Play again. The actual returned existing avatar and submitted
frame present 2748 showed the later roof, HP20/pistol35/nuke1, consistent
with the saved r2 frame, rather than the first pipe checkpoint. Actual
Left moved Duke away in present 2823. Then a real F9 generated source
747–749 `quickload` and original modal; the actual displayed dialog said
`LOAD LAST SAVED POINT? (Y/N OR F9 AGAIN)`. A second genuine F9 accepted
it; 769/842 recorded `restoring from saved file` / `restored from saved
file`, 867 attached to the existing avatar and 876 original HUD loaded.
The actual completed frame present 3042 returned to the pre-movement
saved rooftop with matching HUD HP20/ammo35/nuke1. A fresh distinct USB
Right 180 ms moved Duke in actual frame 3099, keyboard receipt 9/9,
set-1 release 205, with no lost/malformed events. This separately verifies
normal original quickload confirmation, actual persisted saved-world
restoration and continued control. Do not confuse it with observation
of a clean original quit or a completed first map.

R40 r3 subsequently verified the actual original Quit confirmation
window (present 4095), then genuine Y. The original source logged 892
`quit`, 895 local disconnect, 896 saving the first map and 897 saving
the sky. A new normal executable entry/boot followed in the same VM
(the source receipt epoch reset, entry stage 7 was observed again).
This proves original UI quit initiation and source disconnect/save
before native restart. The brief stage-8/9 terminal receipt was not
captured by the polling runner, so the stricter final fd/unmount
receipt and fully verified clean-quit validator milestone remain held.

R40 r4 repeated the normal cold boot and original saved-card Play path
on a new copy of the independently verified r2 HDD. Original source
728 spawned the camera, 736 requested HUD, and 744/745 established
connection. Actual settled framebuffer present 915 matched the r2
saved state (HP20, pistol35, nuke1). Real short Right movements and
a distinct jump sequence landed on the intermediate lower rooftop
(presents 1297/1336). Genuine F5 produced source 1046 quicksave,
1047 screenshot request, 1048 actual screenshot success, and
1049/1050 original map/sky state saving. Actual original death recovery
later resumed the new intermediate rooftop (present 1642).
A genuine drop and crouched fire against the two original lower-roof
Pigoids showed actual combat, ammo reduction and two enemy ammo drops
(present 1444, HP20/pistol27/nuke1); subsequent attempts were defeated
and recovered normally. No first-map exit or durable post-combat
checkpoint yet. Do not confuse repeated original player deaths with
a renderer, source crash or forced transition.

Original Escape opened the main menu again (1381–1385), original
Quit confirmation visible at present 2625, then genuine Y. An
entry-only repeat-read watcher captured 533 stable same-epoch pairs
of the exact 96-byte receipt for 2.438 host seconds, all stage7
sequence14, and then the receipt reset to new epoch sequence0.
The ordinary reboot and source menu subsequently occurred; neither
stage8 nor stage9 was sampled. The strict terminal lifecycle
criterion therefore remains unverified. No source delay, pause,
reboot suppression or state mutation was used for this capture.

The independently executed read-only native metadata probe on a new
disposable copy of the R40 r4 quiescent HDD returned 266 actual checks,
duplicate byte-identical 132-byte terminal receipts, complete file read
and EOF (831 reads), 3,399,227 bytes, last-write FILETIME
134431716600000000, SHA256
058c2dc08bad045a3da9da51ac0fa5b2932a603c47dffce1054a7de7c103463f.
The separate R44 opt-in build normal cold named-card Play restored the
new intermediate rooftop at HP20/pistol31/nuke1 (actual present 2654).
Actual Escape menu and resume, distinct Right movement, and legacy F5
save/write verified. No first-map exit yet.

R44 subsequently completed genuine lower-rooftop combat after the
earlier checkpoint: short real movement and crouched fire, actual
present 3310 HP20/pistol30, then the defeated enemy's ammo drop in
present 3357 with HP15/pistol28. Real F5 source 888–892 wrote the
original screenshot and saved map/sky. USB 33 down/33 up, no dropped
or malformed event. A later ordinary death recovered the new
lower-roof checkpoint (actual present 3947, HP15/pistol25/nuke1).
Another real 10 AMMO pickup was observed (present 3493, pistol34);
that later attempt ended in ordinary defeat before a new save.

After host stop, a separate disposable copy of the latest R44 HDD
passed the same native read-only metadata probe: 266 checks, duplicate
132-byte receipts, actual EOF833, size 3,405,141 bytes, guest FILETIME
134431721060000000, SHA256
4481f98ff86f08dcb31561f824057cbd1725fff4cfaa5a2df49264bf8031dc2e.
The first map exit remains unverified. The original normal difficulty
route checkpoint is preserved. A separate genuine New Game on original
Easy difficulty can also test the ordinary full campaign, keeping
difficulty and save identities separate rather than modifying game
health or injecting progress.

## R44 separate original Easy campaign (native)

The original New Game difficulty selector was actually operated using
the ordinary keyboard on a separate copied profile. Easy was visibly
selected before Return, followed by the original intro, story prompt,
TV sequence and natural first-map startup. Actual normal first-level
gameplay defeated the first Pig and collected ammunition. Source
serials 958–962 show original quicksave, screenshot write, map and sky
save; 963–966 show original named save dialogue and acceptance. The
separate original My Game 2 slot avoids overwriting the Normal campaign.

After guest host stop the copied Easy test HDD independently passed the
read-only named save metadata fixture with only its exact literal changed
to `E:\DukeMP-port\duke\base\save\my game 2.sav`: actual
3,393,388 bytes, 830 read calls including EOF, 266 hash selfchecks, stable
metadata, complete read, actual handle close and owned-volume unmount;
two identical 132-byte terminal receipts. The original Easy test profile
and normal profile are retained independently. No game assets or hashes
of the actual game save are included here. Named Easy cold-load was then observed on a new copy: the original load
menu displayed both independent profiles; selecting the newest card and
original Play restored first-map HP17 and pistol18, original connection
and existing avatar/camera/HUD. Actual distinct left/jump/Up traversed
the starting building; rightward movement later collected ammunition
and genuine F5 source serials868–872 saved map and sky again. First-map
exit remains pending.


The Easy profile progressed farther through the original second-roof
combat, ammo pickup and tower climb (HP24/pistol64). Original F5 serials
879–883 saved the actual stable tower state. After stopping the guest,
a fresh separate metadata-only probe of the exact My Game 2 file
returned actual PASS266; 3,416,646 bytes read, 836 read calls including
EOF, two equal 132-byte terminal receipts, stable same-handle metadata
and proper handle/owned-volume close. The retained test HDD is preserved.
A genuine subsequent jump and climb reached the next roof and picked
up a Nuke, but during the observed combat attempt no durable new save was confirmed; original state/input gates can reject save, but no blanket combat ban is established;
death restored the earlier tower state. No durable post-Nuke state or
first-map exit is claimed.


A later independent cold boot from a byte-equal copy displayed the new
tower thumbnail and ordinary Play restored the earlier HP17/pistol18.
Original source explains the two save slots: game_state.h SAVE_SLOT1=2,
SAVE_SLOT2=4; save_progress(force) selects picture+slot2 for F5, and
ordinary Play selects picture+slot1, while quick load selects
picture+slot2. Real F9 prompted Load Last Saved Point; real second F9
confirmed, then original map/sky restore and actual ACK882. Intermediate source serials749–752 were not captured, so no direct q-command receipt is claimed. Native
submitted frame3663 showed the original tower and HP24/pistol64,
matching the independently preserved quicksave state. Distinct Up and
jump input afterward produced actual animation/movement; no exact
frame/velocity parity at a transient ladder pose is presumed. Strict
full-campaign clean-quit and source checkpoint receipt gates remain
separate.


After the cold F9 tower restore, genuine jump and climbing reached the
upper roof, source F5 serials885–889 saved the safe roof. Actual right
movement collected the Nuke while still standing on the upper rooftop,
HP24, pistol64, Nuke1 (present4123). Genuine F5 serials891–895 then
completed original screenshot and map/sky writes. After host stop a
separate disposable metadata probe of the exact named slot returned
actual PASS266, two identical 132-byte terminal records, 3,416,646
bytes read, 836 read calls including EOF, same handle metadata, actual
close and owned-volume unmount. File size matches the earlier tower
save, but bytes and last-write metadata changed. The newest test HDD
is preserved separately. Actual cold restoration of this new Nuke slot
and first-map exit remain pending.


Actual independent cold copy of the subsequent upper-roof Nuke save:
original slot1 Play restored HP17/pistol18 as expected; genuine F9
prompt and second F9 initiated actual quickload. Source map restore and
ACK883, the actual submitted upper-roof frame, correct HP24/pistol64/Nuke1. Subsequent natural right
movement, jumps and ladder attempts produced live gameplay and genuine
death/restore at the same saved upper-roof state. No additional durable
checkpoint, first-map exit, or full campaign completion is claimed.

### Actual R45 cold Nuke save and later ordinary input

R45 is the separate two-USB-owner link candidate, preserving all prior
game source inputs. Real named Play on copied original Easy profile
restored ordinary slot1; real original F9 dialog and second F9 caused
normal F9 restore, ACK883 and submitted frame5824 at the genuine upper
roof HP24/ammo64/Nuke1. Actual Graphics Options Accept twice caused
two real 640x480 same-settings renderer reopens; then ordinary Escape
returned to original HUD, distinct Right input moved player, and
genuine gameplay/death/recovery continued. Scoped USB owner validation
is recorded separately. Actual later dark roof frame7942 HP24,
pistol77,Nuke1; genuine F5 source1169–1173 and actual subsequent death
recovery to that dark roof, same HUD. This is later genuine save
progress, not a first-map exit. Exact named file durability independently passed after stopping guest: 3,418,561 bytes, 836 read calls including EOF, actual 266 selfchecks, equal 132-byte terminal records, stable metadata, actual close and owned-volume unmount. This new working R45 test HDD is preserved; cold F9 restoration of the newer dark-roof save still pending.

Original source input processing intentionally defers a key release
when down/up are delivered within the same input frame, guaranteeing
one source input frame of response. Original simulation allows
up to 0.5 seconds per tick; ground animation/deceleration and
particularly low airborne deceleration can extend displacement
after actual USB release. Host elapsed hold duration therefore
does not guarantee exact movement distance in slow emulation.
Actual USB transport delivered paired ordinary short Right inputs,
with no malformed/drop count and only two historical Return release
exceptions across graphics reopens. This is not proof of engine
consumption timing or of a new stuck-key defect. Use a safe settled
pose, one distinct input, and multiple actual neutral frames before
the next movement input. Pistol requires real release/repress cycles;
do not infer automatic fire or invulnerability from crouch. No
movement or game timing rules were changed.

### Independent cold restoration of the later dark-roof save

A fresh disposable copy of the previously validated R45 test HDD was
booted through the original title and named profile. Ordinary Play
restored slot1 (HP17/pistol18); the actual F9 prompt and second F9
restored the later slot2, source existing-avatar attachment and ACK882.
At actual completed submitted present3608 the source HUD was HP24,
pistol77, Nuke1 and the avatar stood on the expected dark rooftop.
This separately verifies durable cold restoration, not only same-run
death recovery. Genuine Right+Ctrl then moved to the lower ledge
(present3693), followed by further normal combat and multiple genuine
death/restores (including ACK1005). No first-map exit was observed.
The unchanged saved master remains separate from this disposable run.

The canonical ordinary route for `e01p01_a01` has no required named
objective and exits to `e01p01_a02` via the source map-change area.
Map loading alone is not arrival acceptance: require actual source
connection, avatar/camera, HUD and distinct normal input response;
exact destination checkpoint identity remains independently required
for the full campaign validator. Do not substitute a departure area
name for the destination checkpoint or force its activation.

### Optional host-only pacing advisory

`port/tests/xbox_campaign_pacing.py` consumes only existing paired
keyboard/display receipts and the existing standard log ring supplied
by the caller. After a separately matched real key release, it waits
for two distinct later stable completed-present samples. Repeated
snapshots, in-flight status6 and host elapsed time do not advance it.
Observed mode/keyboard lifetime changes, source ring gaps or transition
messages latch a reanchor requirement; a later quiet frame cannot
clear that hold. The only positive state is `ready_for_visual_review`.
This is not proof of alive, neutral, consumed input, physics timing,
objective/arrival, or campaign acceptance. The operator must actually
inspect the intended current UI or settled player before deciding on
any next real input. Silent death/loading may not immediately log;
a same-counter reboot cannot be ruled out solely by these receipts.
No guest observer, input emission, acceptance change or automation
of gameplay is included. Synthetic host tests cover 13 cases; existing
collector and validator remain unchanged (13 + 52 tests also passed).

### R46 genuine progression through antenna rooftop combat

Actual R46 combined staging candidate booted through the original
menu and restored the same dark-roof quicksave (ACK882, frame2352,
HP24/pistol77/Nuke1). Real ordinary Escape pauses and resumes let
us observe the game without leaving the avatar idle in combat.
Subsequent genuine crouch/attack and movement killed enemies and
increased HP to31 (frame3494), then38 (frame4296), with original
ammo pickup to135 (frame4515). Actual quicksaves source930–934,
987–991 and1042–1046 wrote ordinary map/sky data. Actual controlled
antenna climbing frames5577/5642/5730 and right jump, followed by
landing onto the small shed roof (frame6095 standing, HP38/ammo135,
Nuke1). Genuine F5 source1218–1222 saved this later roof; then normal
Escape and actual thumbnail callback. Stopped the guest externally
at6209 completed presents to preserve the test HDD; no clean-quit
claim. The old dark-roof master is unchanged. This is materially
further real first-map progress, but not a map exit. Independent
metadata and cold reload of the newest shed-roof checkpoint pending.

Independent exact named latest shed-roof save on a separate copy of
the stopped R46 test HDD returned actual metadata PASS266, duplicate
132-byte terminal receipts, 3,430,139 bytes read in839 calls including
EOF, stable metadata, actual close and owned-volume unmount. This
establishes the durable newer save file (not simply an in-game
screenshot); cold reload into the exact newer pose is a separate test.

### R46 cold shed-roof restore and crossing to the next building

A separate byte-identical copy of the verified shed-roof HDD booted
normally, Play restored ordinary slot1, and real F9 prompt/confirmation
restored slot2 ACK882, actual submitted3525 HP38/ammo135/Nuke1
at the shed-roof edge. Actual Right+Ctrl, pause/resume and fresh
Right+Ctrl crossed to the next building's narrow ledge (frame3714,
original climb prompt), followed by actual Up ladder/ledge mantle
frame3820 to the next roof. Settled frame3958 and subsequent actual
F5 frame4072, source935–939 saved further original map/sky state.
Later ordinary movement triggered original automatic state write
source960; green-arrow room reached frame4501 (no optional room
entry forced), then actual double jump across another gap to the
billboard/window-washer ledge (frames5070/5146). Current HP38,
pistol131,Nuke1 after ordinary firing and movement; genuine F5
source1104–1108 with completed submitted5845 before pause preserved
this later ledge. Stopped guest externally, original prior shed-roof
master intact. Independent saved-file probe and baseline cold replay
of the newest checkpoint still pending. First-map exit not proven.

Independent named newest window/billboard-ledge save on a separate
copy returned actual metadata PASS266, two identical132-byte terminal
records, 3,441,356 bytes read in842 calls including EOF, stable file
metadata, actual close and owned-volume unmount. Older shed-roof
master and prior dark-roof master remain unchanged. A fresh R45
normal baseline (without epoch opt-in) is being booted from a separate
copy of the latest verified R46-generated save, to preserve campaign
progress while evaluating R46 visual parity independently.

The exact earlier R45 normal executable (without the epoch candidate)
independently cold-loaded the latest R46-created save on a separate
copy: ordinary slot1 Play then original F9 prompt and F9 confirmation,
ACK882, actual submitted2390 HP38/pistol131/Nuke1 at the same
billboard/window-washer ledge. This proves cross-build durability
of the progress while R46 visual parity remains held. Subsequent
ordinary R45 input and pause/HUD transitions continue; no map exit.

A second independent R45 cold replay restored the latest ledge at
source ACK882 and completed submitted4880 (HP38/pistol131/Nuke1).
For ordinary USB input, separate genuine keyboard down/up events
allowed a directional key to remain held while a separate kick or
jump key was pressed and released. The first short Right trial had
one additional physical keyboard down/up pair (7/7 to 8/8, no
loss/error) and visibly moved Duke relative to the same overhang in
completed frames4880 and4891. A bounded wait for completed frames
was used only as input pacing, not as a guest-time or game-state
assertion; no game memory was changed or later entry invoked.

Actual native R45 movement crossed under the window-washer overhang
using the original running slide: after backing to the left edge
(frame5750), keep Right held, then issue a fresh Space kick without
releasing Right. Submitted5808 and5811 show the original sliding
animation beyond the overhang, with two barrels and a second enemy
on the lower ledge. This resolves the navigation technique at this
obstacle, but is not a new durable checkpoint. Ordinary pistol play
created the original health pickup (source891); frame5870 showed
HP28/pistol129 while engaging the enemy. The source subsequently
restored the earlier map/sky state and connected again at ACK1008.
No later save was made; the independent verified ledge master remains
unchanged. The first map exit, encounter completion and the full
campaign remain unverified. At original Escape source1011–1016 the
normal menu thumbnail completed all64 source row reads and callback.

Independent next R45 ordinary cold replay (source ACK882,
submitted1893) reached the same master ledge again. From left of the
overhang, real crouch and discrete pistol inputs cleared the two
barrels and lower enemy without crossing into its direct fire.
Submitted2900 had HP38/pistol123, health pickup visible; submitted2983
had HP45/pistol115, lower enemy cleared and health pickup still present,
upper enemy still present. Actual original F5 source944–948 saved
both map and sky state; submitted3068 confirms PROGRESS SAVED, HP45,
pistol115 and Nuke1. No synthetic outcome or map transition.

Ordinary menu Quit/Yes subsequently caused a fresh boot epoch.
The entry-only observer did not capture the intermediate terminal
shutdown state, so this is not proof of the clean-shutdown gate.
The previous master was left unchanged; the stopped new save was
tested on a separate copy by the existing read-only named metadata
probe: PASS266, two equal132-byte receipts, exact3,447,758 bytes
read in843 calls including EOF, original file metadata and clean
owned-volume unmount. A fresh native cold F9 replay of this newest
checkpoint is underway; don't count the earlier slot1 or metadata
alone as the late checkpoint restored.

Several actual camera pans briefly lost the player from view before
settling back onto the ledge. Original camera spring integration
has a mathematical large-timestep sensitivity and the ordinary
pause/resume path restarts tracking; existing source receipts do not
measure the real camera timestep or target. Cause not established.
Do not change the global clock, camera, or physics on this evidence.

Actual fresh normal R45 startup independently cold-loaded the new
combat-cleared checkpoint using ordinary Load, Play, original F9
prompt and second F9 confirmation. Source ACK882 and settled
submitted2922 match HP45/pistol115/Nuke1, lower enemy and barrels
absent, health pickup still on the lower ledge, upper enemy retained.
This proves durability of the cleared encounter; the first map exit
remains unverified.

An independent alternate route started from a separate copy of the
earlier verified shed-roof save, leaving the combat-cleared master
untouched. Slow guest presentation made the first ordinary jump
fall; the original game restored its own checkpoint (ACK1002).
On a fresh real keyboard sequence, jumping first, then holding
Right and releasing/repressing jump, crossed the gap and grabbed
the next roof's edge (submitted1127 and1135), then ordinary Up
climbed to the antenna roof (1165). Subsequent original movement
reached the graffiti-roof wall; real Right+Jump pulses and Up
climbed onto the roof (2101).

Original F5 source1004–1008 created a separate alternate checkpoint,
standing safely on the top of the graffiti roof, HP38/pistol135/
Nuke1, PROGRESS SAVED confirmed submitted2173. Original Escape
source1009–1014 completed the normal thumbnail; guest stopped
externally. Existing named metadata probe on a different copy
passed266, two equal terminal132-byte records, 3,430,140 bytes
read in839 calls including EOF and actual clean file/volume closure.
Both prior immutable masters were verified unchanged. This is an
alternate route test, not a new map exit or loss of the later
combat-cleared checkpoint. Fresh independent cold F9 replay underway.

Actual independent R45 normal cold start and original two-step F9
restored the separate graffiti-roof checkpoint (source ACK882,
submitted1456, HP38/pistol135/Nuke1, same safe rooftop).
Ordinary right movement to its edge and the first alternate high
jump attempt landed on the lower billboard ledge again; no new
map exit or save. The separate graffiti-roof and later cleared
lower-ledge immutable masters are both retained for actual retry.

## R47 first ordinary map transition and return

The normal campaign reached the second area from the combat-cleared
A01 saved position, using only real HID gameplay. See the detailed
ordered checkpoint evidence in [XBOX_RGB_STREAM_MMX.md](XBOX_RGB_STREAM_MMX.md).
This is the first verified internal map transition:
`e01p01_a01` to `e01p01_a02`. The actual destination source
loaded and saved both worlds, then the new scene accepted distinct
ordinary movement. Independent cold boot/Load/Play+F9 restored
`e01p01_a02` from saved file (source835), original A02 connection
source926–927, actual accepted connection and ACK952–953, settled
submitted1045 with HP47/pistol124/pipebombs9/Nuke1. Separate native
file metadata verified the original save. Subsequent real normal
jump input in the second area and original automatic restore
reconfirmed actual A02 ACK1080/1209/1336. Neither full first
episode part clear nor an exact canonical destination checkpoint
identifier for the whole-campaign validator is claimed. That
validator, rescue/card requirements, remaining areas and final
completion remain pending. No artificial map entry or bypass.

### A02 jump cadence: source-derived constraint, not a physics fix

Completed same-mode display receipts at 1045/1065/1068 and
1209/1213/1215/1219 showed actual cumulative vblank counters
10673/11290/11366 and 16784/16873/16913/16987. Observed intervals
averaged 18.5–30.85 vblanks per completed present (roughly
0.31–0.51 seconds at 60Hz). These are guest video intervals,
not measured game source tick deltas. Original source double-jump
gate requires elapsed >0.2 seconds, height not more than 50 below
start, and no blocking touch or prior consumed attempt. With
ordinary default force/gravity and no collisions, the illustrative
host-only model passes 29 assertions; two 0.37-second ticks still
permit the height boundary but two 0.38-second ticks do not.
Four or five such slow presents before applying the second edge
may miss the window even if the keys are transmitted properly.
No proof of a wrong clock unit or modified physics, no exact
per-source delta or map collision measurement. Preserve the
original timing and collision code; use genuine shorter observed
input edges when the next source state permits them. The model
does not read game objects or automate input. Run
`python3 -I port/tests/xbox_jump_timing_model.py`.

### Controller source audit (Jan 1, source-only)

Current published controller mapping has original-source routes for
every essential campaign action: menus, movement, Up/interact/ladder,
jump, combat, kick, bomb, look/zoom, weapon cycling, pause, quicksave
and quickload. Original and Modern layouts are distinct. Actual
physical connected Xbox controller qualification remains outstanding;
existing keyboard HID evidence must not be presented as controller
proof. Default save names support pad navigation/acceptance, but
custom typed save names still require USB keyboard. Engine controller
count is initialized at original input open; Options may not reflect
later hotplug. Verify real connected pad at boot first, then genuine
hotplug count and release lifecycle separately; no unverified remap.
User-facing visual proofs remain limited as requested.

## January 2, 01:16 ET: cold A01 lower-ledge stock 480p route repeat

Ordinary stock 640x480x32 build, same previously verified XBE and ISO,
fresh disposable copy of the genuine lower-ledge save. Original Load
Game/Play, source ACK745, actual completed f436 shows the original
lower billboard ledge, HP52/pistol107/Nuke1. The durable checkpoint
remained untouched. Genuine keyboard attempts, not direct game state
or forced entry: Left retreat followed by Right4/Space2/Right4, a
shorter Right2/Space2/Right6, and two earlier Space edges all remained
on the near side of the AC. Two crouched shots hit metal, pistol107→105,
HP52 unchanged. Actual later Right/Ctrl repeated jump, stationary
Ctrl followed by fresh Ctrl/Right, and Up also did not establish a
crossing. This is failed current navigation, not a located source
collision defect; the earlier normal stock480 run crossed here.

The existing numeric frame timer receipt, sampled during the same
ordinary play epoch, had valid status1, zero backward samples and
source interval counts 436→679, >400 ms count29→227 (+198/243),
>=500 ms count26→192 (+166/243). The timer samples are nearby source
clock observations, not proof of input-to-simulation ordering for any
one key, or of physical-console performance. Original `player_state_3`
checks the **fresh** kick input before it updates the wanted movement
animation; slide state15 needs existing main animation3 and squared
movement speed >100. The same original movement branch has a 0.11 s
step-start window and needs forward clearance. A running pose must be
established before the kick edge; current source timing and narrow
geometry make repeated frame-count inputs a poor proxy. Keep original
physics, animation, and key semantics unchanged. Further attempts must
use genuine inputs with actual pose/timer evidence, not repeated blind
sequences or source changes to bypass the obstacle.

Original Escape source753–758 produced all 64 source thumbnail rows
and ordinary menu. Real Down/Return selected Quit source759–760; real
Y accepted source761, both world saves765–766, normal complete source
module teardown767–775 including GL, DS8, input and sys shutdown.
Actual display terminal status5 at f1039/1039, free4629 pages, GL0;
expected fresh source stage7 then completed one new frame. Host
explicitly stopped with exit0. This is ordinary clean teardown, not
campaign advancement, sustained 30 FPS, or a newly validated interaction.

### Prospective first-row evidence workflow (January 2)

Formal ordered acceptance is still 0/80: the existing collector
intentionally emits a held first fresh USB segment and does not
promote later transitions. Prior actual normal A01→A02 ACK892,
HUD and completed f3451/f3507 prove functional movement to the next
map but not a reviewed complete ordered manifest. Do not
retrospectively invent artifact provenance. Standard source logs
expose actual New Game menu command (prior observed `new 0` Easy),
world load/alloc, connection, avatar/camera, HUD, but successful
map-change's exact destination checkpoint name is not exposed by
these standard logs or generic PROGRESS SAVED popup. Hold any
later formal row whose exact required identity is unverified.

For next genuine fresh normal start use a new private journal and
actual normal entry/difficulty/logical HDD identity; never call a
copied named save "fresh". Resolve only existing known public named
keyboard80B, source log4136B, pool72B, display120B, entry96B from
selected actual map (no new guest observer). Acquire independently
twice, require byte-equal width/full magic/stable even sequence,
retain both actual results and source ring without interpolating
missing serials. Use existing CaptureLog append-only raw journal.
Preserve exact full actual QMP reply with matching request identity;
do not synthesize it from unwrapped return. Confirm genuine USB
down+up exactly one each, same owner, last release PC code, zero
drops/malformed/USB errors before next independent ordinary single
tap. Timeout or ambiguous input holds collection; do not infer
source consumption from host acknowledgement. For submitted display
capture preserve exact existing owning buffer, before/after equal
actual display pairs, raw BGRA and lossless PNG digests (private
only), real separate source/pool receipt boundaries and actual
settled visible control. Never count a screenshot or host tap as
checkpoint by itself.

Host-only helper `port/tests/xbox_campaign_capture_preflight.py`
accepts two separately acquired caller-supplied receipt byte arrays
and actual QMP reply; it does not acquire data, issue input or create
accepted journal records. Independent helper and root
`test_xbox_campaign_capture_preflight.py` synthetic positive/negative
PASS569, all five existing ABIs and all 34 existing accepted key
codes, stale/odd/unstable receipt, wrong owner/response/release or
error rejection. The synthetic records are not native evidence.
No validator or guest instrumentation change.

Reviewed first-row acceptance should bind actual new_game menu
selection/source event, real intro load/alloc, actual natural
intro→A01 exit/arrival ACK/avatar/HUD, then distinct later genuine
movement and stable positive display/pool. Keep unique input
ranges; the arrival-control tap cannot be reused as later row
action. Preserve raw journal and held collector output separately.
Only the existing validator may accept a genuinely reviewed record.
