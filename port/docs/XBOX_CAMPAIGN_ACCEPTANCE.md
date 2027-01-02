# Native campaign completion acceptance

The user requires a fully completable campaign, not merely boot,
menu, first-map load, or a screenshot. Generate the pinned
observational route plan from the existing upstream tests:
python3 -I port/tests/xbox_campaign_plan.py --output private-plan.json
The generator uses AST only, does not import/execute upstream tests,
and intentionally omits upstream shortcuts/teleport commands.

Actual inventory: 80 ordered route rows, 72 distinct maps, eight
episodes/three parts. First original campaign map e01_intro, first
playable e01p01_a01, final credits row e08p03_a03. All transitions and
objective categories are observation targets, not instructions to
manipulate game state.

Acceptance:
- Normal native New Game via real guest HID/XID input from visible
  menu, original difficulty and save flow.
- Verify each ordered route row on real native source; actual level
  loaded, player/camera/HUD and controls present, legitimate
  objectives/interactions completed, actual source transition to
  expected next destination. Record input action history, source
  log/owner receipts, native frames, real pool/physical memory.
- Checkpoint real save/load and restore through original menu, across
  episodes, genuine file metadata/hash. No synthetic save or direct
  source state editing. Segments may only resume from a real recorded
  prior save with exact linked checkpoint identity.
- Confirm original final boss result, finale/credits and natural
  main-menu return; final campaign 80/80 linked ordered rows. Report
  other controls/hardware (e.g. controller/audio) independently.
- Record source errors/crashes/stops/unknown progress as held or fail,
  never skip or mark pass due only to expected data or input sent.

Only ordinary actual guest input events through supported emulator
or actual controller are allowed for acceptance. Existing source
-map or -nosound diagnostics may independently isolate compatibility
issues, never count as normal campaign completion. Keep owner data,
screens, physical memory receipts and actual save files private;
source-only harness and documentation belong in Git. Do not use
teleport/give/debug helpers or source-event injection to pass.

The canonical plan SHA256 is
fa34598216c71e6513c9703789bad3f3f30bdcc1400682ee83ca2b26a130e316.
The evidence validator checks JSONL ordering, build identity, actual
input transport and hashed receipt artifacts, event/observation order,
objective counts, every playable map including the final map,
genuine linked save/reload and credits/menu return. It is a validator
of recorded evidence integrity, not a source of gameplay evidence.
52 structural synthetic tests pass; the explicit fixture mode can
never register a completed campaign. The bounded ordinary save name
predicate accepts internal ASCII spaces, including the original
My Game slot, but rejects path separators, control characters, leading/
trailing spaces, invalid suffixes and path mismatches on reload. No actual route checkpoint has
yet passed. Run:

    python3 port/tests/test_xbox_campaign_validate.py
    python3 port/tests/xbox_campaign_validate.py --plan private-plan.json \
      --events private-evidence.jsonl --evidence-root private-run/

Source event metadata alone does not establish an actual playable
frame, rendered HUD or completed objective. Collect those observations
independently and keep the original raw receipt artifacts private.

The generic host-only capture/reducer in tests/xbox_campaign_collect.py
preserves immutable hashed standard source-log, keyboard, pool/display,
frame and QMP response evidence. It refuses ambiguous key correlation,
records receipt lifecycle resets as held, and deliberately does not
infer game completion or New Game difficulty from a log and Enter key.
13 synthetic collector tests pass; fixture shape is never accepted.
The source-log parser also decoded actual stable native V13 standard
receipt pairs. Full collector capture must still be integrated into a
new genuine normal native run; no retrospective manufactured inputs.

Actual V16 ordinary source run used the generic append-only capture:
two real independently correlated USB key releases (Up, Return),
exact first original world load/allocation and avatar source log,
hashed frame/source/pool/display evidence. Actual reducer emitted
a genuine held checkpoint for e01_intro; separate validator returned
accepted=false, passed=0/80, without inventing a complete route
transition. This validates real evidence capture, not campaign
completion. Further genuine playable, objective and storage
observations remain necessary.

Each nonfinal checkpoint now requires its own subsequent, genuine
`arrival_observation` in the exact expected destination with source
connection, actual playable player/HUD/control state and valid submitted
frame and pool receipt. A fresh allocation is not itself proof, and
legitimate retained-world reuse does not require a new loading log.
For a map change the original destination checkpoint must be confirmed.
The preceding arrival ID is the exact next row entry; earlier visits to
the same map cannot substitute. Arrival input cannot be reused to
complete the next route row. Final credits require the original menu
return, not another destination. Both synthetic cold-resume segments and
all 80 route rows retain fixture shape, never campaign acceptance.

Original quicksave can create a new checkpoint in its deferred screenshot
callback; the exact pre/post settled state must still match health,
ammunition, objectives and route identity. If only checkpoint identity
changes, require a separate hashed source-checkpoint-transition receipt
bound to the same run, HDD, save ID, ordinal/map, actual input sequence,
exact pre/post observations, and both state and source receipt hashes,
plus actual source creation confirmation. The unchanged case must not
claim any such transition. Cold resume must match the exact post-save
checkpoint, not the earlier checkpoint. These additional eight
structural tests do not supply an actual source observation.

The original game maintains two separate state slots in the same named
save: menu Play reads normal progress (slot 1); ordinary quicksave of an
existing name records slot 2. The card image is shared. After a cold
normal Play, use the real F9 confirmation to restore the saved slot 2
checkpoint, and verify actual source route, the expected state, and
distinct control. A same-file digest, updated screenshot, or successful
ordinary Play is not proof of restoring the intended quicksave.

### Fresh normal New Game, first rooftop (2027-01-02)

A clean test HDD, genuine normal-entry stock-480 build, and original
menu reached Easy New Game with independently correlated real USB HID
input. The standard source log records `new 0` (626), intro successful
load/allocation (651/652), story dismissal (699), first-area successful
load/allocation (779/780), intro disconnect (781–783), first-area
connection and spawn ACK (803–812), avatar/camera attachment (815),
HUD activation (830) and sky allocation (836). The source ring lost
46 messages (710–755) during the load; those missing messages are not
reconstructed. The successful transition records themselves are present.

Private verified completed frames 540 and 565 show the living first-area
player and HUD (100 health, 25 pistol ammo). The intervening Right press
and release are independently matched to the real QMP reply and USB HID
receipt. The camera/player moved from the shed to the crate/graffiti
area. Both frames have genuine display status 3, zero accumulated GL
errors and 1,224/1,024 available physical pages respectively. This is
normal first-level play, not a diagnostic map entry.

Formal acceptance remains **0/80**: stable gameplay pool publications
had current source-pool validity zero despite a valid independent
physical-page query. Previously valid intro pool counts are stale for
this area and must not be promoted. No validator rule is weakened,
no raw private artifacts are published, and the original game continues
through genuine controls while this missing proof is investigated.

The shared host capture key map now explicitly includes the original
left Ctrl (jump, QMP `ctrl`), left Alt (attack, `alt`), right Ctrl
(look, `ctrl_r`), F1, F5, F9, F10 and Backspace. Their PC set-1 codes
come from the existing USB HID translator and their QMP spellings
from the existing QMP allowlist. No new guest instrumentation or
validator rule is introduced. Existing immutable captures remain
unchanged. The host preflight now passes 697 synthetic payload checks;
the collector's 14 and the campaign validator's 52 tests also pass.
Each added key has a held synthetic positive and wrong-key negative
collector case. A simultaneously held combination is not supported
by this single-key make/break evidence contract. Actual new controls
must still be demonstrated in a subsequently launched normal run.

The first fresh run completed 26 actual independently matched USB key
releases with zero input issues and 25 pixel-exact retained submitted
frame pairs. The original Control Setup displayed the PC defaults
(left Ctrl jump, left Alt attack, Space kick, Z pipe, X zoom, right Ctrl
look, numeric-pad weapon selection); there was no observed rebind.
Ordinary Quit prompted for the current game's name, displayed My Game
and Save, and a matched Return confirmed the dialog. Source 864–866
records disconnect and both world saves; source 867–875 records all
module unloads and system shutdown. The independently reviewed final
source-owned display receipt reports close status 5, 1672 completed of
1672 attempts, zero GL errors, no retained display backing and 3,374
free physical pages. The next observed source-log sequence reset stops
the capture segment as designed; it is after the genuine shutdown and
is not a captured independent new-entry proof.

The previously qualified detached read-only save metadata fixture
ran on a separate exact copy of this stopped test disk, verified
3,350,398 bytes from the actual named file in 819 reads, 266 hash
checks, EOF and unchanged metadata, close and unmount, host exit 0.
This proves the file exists and was read completely, not that it
contains an exact route checkpoint or can be cold-restored. Original
private capture, disk and file contents remain outside the repository.
The latest valid pool snapshot remains in the intro; normal play and
normal storage/shutdown are positive functional evidence, but formal
campaign acceptance remains held at 0/80.

The two visible original numeric-pad weapon-selection defaults are also
covered by the shared host map (`kp_1`/`kp_0`, set-1 0x4F/0x52). The same
positive and wrong-key fixture cases pass; the preflight total is now
729 checks. This is host-only, not observed weapon selection in a live
run.

### Second independent fresh start and actual input actions

The second separate fresh normal HDD selected Easy in the original
menu (source601 `new 0`); intro626/627, natural TV dismissal675,
A01 loaded/allocated752/753, spawn ACK785, avatar788, HUD803 and
sky809. The original nonletterboxed f405 shows HP100 and pistol
ammunition25. Actual Ctrl (set-1 29) and Alt (56) single-key releases
were independently matched but the short presses did not demonstrate
an airborne pose or shot: observed HP60 then30, ammunition still25.
The original same-map restore at source818–821 preceded the later
Escape request; source control flow is consistent with automatic
death recovery, but an actual death frame was not sampled. The
subsequent connection ACK939 and live f514 HP100/ammunition25
establish recovered play. The second fresh run also reproduced the
source-pool validity failure during the TV introduction, before
A01 loading, so the formal proof remains held.

The real F5 release reached original source944 `quicksave`, source945
`cannot quick-save at this time`. This is an original refusal, not
a completed save. A real left input followed by a longer, individually
matched Alt input produced f570: the player faced left, HP40, pistol
ammunition24 after 25 in the previous frame. Thus firing and actual
ammunition consumption are now independently positive. Later source
loads bullet-hole/concrete/dust scripts (948–950) are supporting
context, not evidence of an enemy hit. A real Right input then
produced f586 with the character at the crate/vent relative to the
prior shed position, facing right; health10. No enemy defeat, durable
quicksave, or jump action is claimed from this sequence. All raw
receipts, frames and data remain private.
