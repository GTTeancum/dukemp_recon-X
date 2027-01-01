# Native Xbox interaction scenario qualification

Owner direction, 2026-12-31 22:42 ET: invoke each distinct original
interaction, including bosses, doors and rescues. This is a separate
coverage ledger from the full normal campaign acceptance test. An
interaction test may use the original supported `-map <name>` startup
in a separately identified XBE and disposable generated test HDD,
or the normal unlocked Play/Replay menu on an authentic save. Such a
fresh-map start exercises original startup, VFS, map spawn and input,
but does not preserve campaign continuity. Never credit a direct map
start as an ordered campaign transition, supply missing inventory or
keys from outside ordinary play, unlock a part artificially, execute
later routines manually, or manufacture source outcomes.

## Initial representative matrix

Use ordinary native HID/UI only. A source owner or authored map is
identification, not proof. Record build hash, boot path, map,
precondition, actual input, source log/real state evidence and result.
Private framebuffer observations are permitted; no additional
user-facing visual proofs are needed.

| ID | Behavior | Representative scenario | Native pass criteria | Status |
|---|---|---|---|---|
| MOV-01 | Walk, turn, jump, gap, climb, mantle | e01p01_a01 | Distinct original control and physical traversal, settled pose | Observed, including actual later two roof mantles |
| MOV-02 | Crouch, look, kick/slide, ladder/rope/monkey bar, moving platform | authored examples to enumerate | Actual control, traversal/animation and collision outcomes for each individual behavior | Partial; individual variants pending |
| COM-01 | Weapon attack, enemy damage/defeat, drops | e01p01_a01 and e01p02_a02 | Real shots, attack responses, enemy defeat and actual drop/contact; weapons and enemy variants separate | Partial: ordinary pistol combat and defeat observed |
| PICK-01 | Health, ammunition, Nuke, key, weapons, other powerups | A01/A02 and authored examples | Actual item contact, removal and expected original HUD/state change | Partial: health/ammo/Nuke observed; other variants pending |
| SAVE-01 | F5, F9, automatic death recovery, cold restore | normal named save | Actual file/thumbnail, verified stable metadata, real restore, distinct input afterward | Observed at multiple stable normal checkpoints; full campaign coverage pending |
| UI-01 | Menu, pause, Play/Replay, availability, quit | normal boot/menu | Original source/UI actions and authentic unlocked part state | Partial: normal Play/pause/quit observed; Replay pending |
| SW-01 | Green-arrow/use switch and map room | e01p01_a02 to r01 | Fresh ordinary Up at valid overlap, visible response, normal source map connection, genuine playable arrival | Pending current targeted run |
| KEY-01 | Key pickup and lock denial/unlock | A02_r01 then A02 | Actual yellow key contact, visible inventory/object removal, ordinary room return; denied before prerequisites if naturally reachable, then genuine unlock/passability | Pending |
| RES-01 | Captive rescue/defuse | e01p01_a02 | Ordinary fresh Up at eligible captive, opened container, bomb credit +1 and health +20 unless capped, no duplicate rescue | Pending |
| DOOR-01 | Hinged/sliding/powered door, use/touch, lock | authored examples to enumerate | Prior blocked, actual input/touch, expected original animation, traversable collision, close/reopen where authored | Pending |
| DROP-01 | Key-of enemy | e01p02_a02 | Defeat real enemy, original key drop, pickup, original lock/rescue and result | Pending |
| PRESS-01 | Step-in trigger/pressure | e02p02_a03_r01; e08p02_a06 | Natural eligible contact followed by authored response | Pending |
| TIME-01 | Timed use switch | e06p02_a01; e08p01_a01 | Trigger through real input; wait original elapsed time; genuine exit | Pending |
| TRN-01 | Normal map transition, retained room revisit, part result | A01/A02 and authored later route | Actual original transition/ACK, new controllable view, retained relevant state; separate ordered campaign result | Partial: genuine A01→A02 and A02 play documented on prior build; current latest still A01 |
| BOSS-01 | Porkchopper | e01p03_a02 | Actual boss combat using ordinary attack, authentic damage/progress phases, defeat and original result/allowed exit | Pending |
| BOSS-02 | Gatoroid | e02p03_a02 | Same; record distinct authored phase(s) | Pending |
| BOSS-03 | Roachoid | e03p03_a03_r01 | Same; enter normally from predecessor if needed | Pending |
| BOSS-04 | Queenroach | e04p03_a02 | Same; chase/transition and actual final defeat where authored | Pending |
| BOSS-05 | Ratoid | e05p03_a02 | Same | Pending |
| BOSS-06 | Gloppoid | e06p03_a02 | Same | Pending |
| BOSS-07 | Femech | e07p03_a02 | Same | Pending |
| BOSS-08 | MechNukem | e08p03_a02 | Same; original final result | Pending |
| BOSS-09 | Wozma | e08p03_a04 | Source includes separate boss; verify authored reachability/route and actual encounter independently | Pending |
| END-01 | Finale, credits, natural main-menu return | e08p03_a03 and authentic final route | Actual original finale and credits, no forced part result; campaign acceptance remains separate | Pending |

Canonical campaign inventory presently contains 80 ordered route rows,
72 distinct maps, 24 babe, 24 open_lock, 17 take_key, 7 key_of, 4
use_switch, 8 boss, 2 seconds and 2 step_in entries. These are authored
inventory counts, not test passes. Further distinct original interactions
will be enumerated independently; a bar disappearing or a script being
loaded is not a boss defeat. If a fresh map lacks normal prerequisite
equipment/keys, mark it held and discover the original route, pickup,
or legitimate predecessor save/replay. Do not conflate separate
fresh-map diagnostic success with full campaign completion.
