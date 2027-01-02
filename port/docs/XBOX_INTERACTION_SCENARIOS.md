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

## Representative interaction matrix (updated Jan 2, 12:31 ET)

Use ordinary native HID/UI only. A source owner or authored map is
identification, not proof. Record build hash, boot path, map,
precondition, actual input, source log/real state evidence and result.
Private framebuffer observations are permitted; no additional
user-facing visual proofs are needed.

| ID | Behavior | Representative scenario | Native pass criteria | Status |
|---|---|---|---|---|
| MOV-01 | Walk, turn, jump, gap, climb, mantle | e01p01_a01 | Distinct original control and physical traversal, settled pose | Observed, including actual later two roof mantles |
| MOV-02 | Crouch, look, kick/slide, ladder/rope/monkey bar, moving platform | authored examples to enumerate | Actual control, traversal/animation and collision outcomes for each individual behavior | Partial: ordinary crouch, kick, jump/landing and E08 mantle/horizontal carry, E05 vertical lift roundtrip and E03 perpendicular ladder grip/up/down/dismount and E03 combined upper-lane ladder ascent/dismount observed; other variants pending |
| COM-01 | Weapon attack, enemy damage/defeat, drops | e01p01_a01 and e01p02_a02 | Real shots, attack responses, enemy defeat and actual drop/contact; weapons and enemy variants separate | Partial: pistol/kick combat, ordinary enemy defeats/drops, barrel destruction, Anti-Glopp Ray emission/ammo and empty fallback and assault rifle real discharge observed; weapon target hits/other variants pending |
| PICK-01 | Health, ammunition, Nuke, key, weapons, other powerups | A01/A02 and authored examples | Actual item contact, removal and expected original HUD/state change | Partial: health/ammo/Nuke/pipebomb/Anti-Glopp Ray, assault rifle, temporary shield forcefield, Berserk/Double Damage and secret pickups observed; actual keys and other variants pending |
| SAVE-01 | F5, F9, automatic death recovery, cold restore | normal named save | Actual file/thumbnail, verified stable metadata, real restore, distinct input afterward | Observed normal and isolated restore; E04 rescue persistence PASS and E07 same-map manual/automatic recovery; repeated 720p failure and 640p audio/teardown issues remain |
| UI-01 | Menu, pause, Play/Replay, availability, quit | normal boot/menu | Original source/UI actions and authentic unlocked part state | Partial: normal Play/pause/quit and graphics mode changes observed; repeat-restore teardown and Replay pending |
| SW-01 | Green-arrow/use switch and map room | e01p01_a02 to r01 | Fresh ordinary Up at valid overlap, visible response, normal source map connection, genuine playable arrival | Partial: E02 green-arrow switch/forcefield deactivation, room arrival, and E05 blue deck switch/vertical carry observed; specific A01/A02 route pending |
| KEY-01 | Key pickup and lock denial/unlock | A02_r01 then A02 | Actual yellow key contact, visible inventory/object removal, ordinary room return; denied before prerequisites if naturally reachable, then genuine unlock/passability | Pending: E07 blue key visibly identified but upper route/contact not achieved |
| RES-01 | Captive rescue/defuse | e04p02_a02; e01p01_a02 | Ordinary Up at eligible grounded captive, opened container, bomb credit +1 and health +20 unless capped, no duplicate rescue | E04 isolated original rescue, repeated interaction and same-session restored objective observed PASS in stock and combined 640; other rescues pending |
| DOOR-01 | Hinged/sliding/powered door, use/touch, lock | E02 paired doors/elevator; other authored examples | Prior blocked, actual input/touch, expected original animation, traversable collision, close/reopen where authored | Partial: E02 upper pair actual passage/elevator descent and return and A03→A02→A03 ordinary doorway traversal and E03 destructible gate passage and E01 rifle secret breakable-wall passage; lower pair, key locks and other variants pending |
| DROP-01 | Key-of enemy | e01p02_a02 | Defeat real enemy, original key drop, pickup, original lock/rescue and result | Pending |
| PRESS-01 | Step-in trigger/pressure | e02p02_a03_r01; e08p02_a06 | Natural eligible contact followed by authored response | Partial: E02 first guard death/upper automatic trigger/car/Pig/parapet opening PASS; lower pressure/key and safe passage pending |
| TIME-01 | Timed use switch | E02 upper chain; e06p02_a01; e08p01_a01 | Trigger through real input; wait original elapsed time; genuine exit | Partial: original E02 linked timed events observed; E06 gate passage and complete timed route pending |
| TRN-01 | Normal map transition, retained room revisit, part result | A01/A02 and authored later route | Actual original transition/ACK, new controllable view, retained relevant state; separate ordered campaign result | Partial: genuine A01→A02 and A02 play on prior build; latest isolated E02 A03↔A02 roundtrip preserves HUD/control. No ordered campaign credit. |
| BOSS-01 | Porkchopper | e01p03_a02 | Actual boss combat using ordinary attack, authentic damage/progress phases, defeat and original result/allowed exit | Partial: actual attack/damage/recovery; defeat/exit pending |
| BOSS-02 | Gatoroid | e02p03_a02 | Same; record distinct authored phase(s) | Partial: actual native damage/Nuke threshold, 720p cinematic and control; defeat/exit pending |
| BOSS-03 | Roachoid | e03p03_a03_r01 | Same; enter normally from predecessor if needed | Partial: actual pistol/kick damage, defeat/exit pending |
| BOSS-04 | Queenroach | e04p03_a02 | Same; chase/transition and actual final defeat where authored | Pending |
| BOSS-05 | Ratoid | e05p03_a02 | Same | Pending |
| BOSS-06 | Gloppoid | e06p03_a02 | Same | Partial: original boss activation, actual player/boss damage, cloak/decloak, lower arena health and Double Damage observed; defeat/exit pending |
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

## Authored interaction census and compact scenario suite

Independent read-only inspection of the original user-supplied
non-media level scripts establishes 85 authored world definitions, 136
direct class names and 17,436 direct spawn records (including support
and visuals). The canonical route remains 80 rows / 72 distinct
maps. A selected census of 151 actionable authored metadata groups
has 31 representative map starts/continuations; this is a greedy
coverage plan, not a mathematical minimum or native success. Do not
export the original map scripts or any retail payload.

In addition to A01, A02, A02_r01 and e01p02_a02, prioritize the
ordinary weapons room e08p01_a02_r01, all nine boss maps above,
credits e08p03_a03, timed e06p02_a01/e08p01_a01, pressure
e02p02_a03_r01/e08p02_a06, ice/cold e06p01_a04 and
slide/drowning e06p01_a01. Additional representative groups are
e03p02_a02_r01, e06p03_a01, e08p02_a01_r01, e02p02_a02,
e04p03_a01, e08p01_a02, e03p01_a01, e05p01_a01 and
e05p01_a02. Use normal predecessor/return where obtainable rather
than restarting unnecessarily. This compact set may be refined
when actual interactions reveal unmet prerequisites.

Distinct behavior gates (all pending except the explicitly observed
subsets in the initial ledger):

- **Movement:** forward/backward and neutral, crouch and aimed
  fire, standing kick versus running slide, fresh second jump,
  edge grab/mantle, ladder approach/climb/descend/stop or climb-up
  (authored perpendicular-stop, with-track stop, with-track climb,
  against-track climb), monkeybar swing/drop, jetpack thrust/hover/
  expiry/landing, original animal capture and release, Porkchopper
  rope climb and attack, look/zoom without avatar displacement,
  track turns, moving-platform carry, original cutscene/control
  lock and natural release. No debug free movement.
- **Weapons:** pistol, pipebomb throw and fresh detonation, shotgun,
  assault rifle, glopp ray, rocket launcher, pulse cannon; X3000
  only after actual original Hard all-Nuke completion reward.
  Actual weapon ownership, ammo consumption, shot/recoil, actor
  damage and actual enemy response are separately observable.
  Weapon selection, no-owned-weapon rejection, next/previous and
  original automatic fallback when naturally exhausted. The
  optional weapons room contains real pickups for five guns,
  three ammo types, original replenishment triggers and organic/
  mechanical opponents; preserve some live targets until distinct
  attacks are tested. Its authored altered gravity does not prove
  ordinary A01 jump parity.
- **Pickups:** each bullet/C5/glopp ammo amount, below-cap and
  full-ammo refusal, small/large health, Berserk and timed expiry,
  Nuke/threshold award, Force Field and Jetpack protection/fuel/
  expiry, blue/yellow/red keys, secret trigger and one-time credit,
  actual authored equipment take/give events and persistence.
  The source life pickup is Berserk, not an extra life. A Nuke
  is not a defused bomb.
- **Switches/doors:** authored switch types 1 manual toggle,
  2 manual once, 3 repeat trigger, 4 automatic buzzer, 6 automatic
  once, 7 automatic always; distinct manual punch versus lever.
  Types 0 and 5 are source-defined but no authored instances
  were found, so do not invent campaign scenarios. All 29 authored
  hinged doors and the single sliding door use connected pins
  (activation 0); test actual linked switches, moving transform,
  collision passage and close/reopen where authored. Source
  manual/touch variants have no authored instances in this census.
  A visual shed fade is not a door unlock.
- **Objectives:** all three key colors from contact; enemy key
  drop; missing-key and missing-defuse denial where naturally
  reachable; real captive activation, opened container, actual
  bomb credit and health, no repeat credit; force-field/keyhole
  unlock followed by traversable space. Actual room entry,
  retained return, pressure and timed switch, source timer/
  transport outcomes and natural map/part result. Normal-effect
  and automatic no-effect teleports and distinct authored fades
  are only qualified by real source map arrival and renewed control.
- **Environment:** normal, explosive and glopp breakables/barrels/
  crates, flaming barrel; explosive/melee-only versus any-damage
  breakable, boss-damage variant, moving obstacles, roach pods,
  mover obstruction kill/reverse/wait, collapsible and repairable
  platforms, seesaw/pendulum/rotor/trains, natural force versus
  direct force, player/monster target distinctions, ice/cold/water
  (drowning is not swimming), generic/melee/contact/glopp/glopp-ray/
  pit/drowning/electrical/fire/explosion damage and recovery,
  actual authored Snap/Artillery/Linear spawns (no authored Spray),
  security camera and original cutscene release.
- **Enemies:** each actual authored Pig, Gatoroid, Ratoid, Roachoid,
  Gloppoid, Hovermech, Femech and SecurityMech variant plus animals;
  actual alert/approach/attack, dodge/damage, defeat/drop. Glopp-ray
  organic morph followed by an ordinary kick is a distinct test;
  a single Pig defeat must not certify all AI. Unauthored source
  variants remain code-only, not a manufactured scene.
- **Bosses:** each real original activation/attack, evasion/damage,
  substantive phase and actual death/finish, independently of
  direct-entry consistency. Porkchopper child vulnerability and
  rope phase; Queenroach chase/train phase; MechNukem head/body
  phase limits; Wozma natural first-hit activation and source-owned
  temporary ammo behavior. Ratoid, Gloppoid, Femech and MechNukem
  have original auto-once trigger entry, not a forced Up. All boss
  maps are authored non-recordable; do not classify refusal to save
  mid-fight as a port defect. Preserve pre-fight genuine profile
  where needed. The optional Wozma battle direct map does not
  qualify its Hard all-Nuke natural unlock.
- **Lifecycle:** independent menu difficulty selection, options
  accept/cancel and persistence, real pause/resume, original
  waypoint and save, death restore, F5/F9 and cold Play,
  restart/replay actual authorized part/slot, part-result awards,
  finale, credits and natural title return. Direct map default
  starts no named save progress and pistol-only original
  inventory; no inflation or fabricated equipment.

## First separate native diagnostic

A02 original-supported startup candidate was independently linked
from the exact ordinary 2 MiB-stack native build, recompiling only
the existing entry object for the original `-map e01p01_a02`
argument. Normal baseline COFF reproduced exactly excluding
timestamp, candidate added one readonly diagnostic string; actual
linked identity count 32,248 to 32,249, all 29 constructor segments/
198 initializer pointers and 88 original kernel imports identical,
same ordinary original CRT entry and 2 MiB stack. All 27 private
disc files except diagnostic XBE are identical. Original data is
not checked in.

Actual native fresh-map start on disposable blank test HDD: source486
original map request, source600 spawn request, 603/604 connection/
spawn ACK, 606 actual avatar/camera attach, 614 original HUD, frame156
HP100/bullets25/Nuke0. Real right input produced displaced playable
pose (frame293), subsequent genuine jump fell into the rooftop gap
(frame950); original code reloaded the actual A02 map and source
736/737 connection/spawn ACK, frame1005 restored playable initial
pose and original HUD. These are direct-map diagnostic **movement
and automatic fall/recovery** observations, not rescue/key/door
completion, and not campaign continuity. Actual 174 sampled completed
presents up to pause showed minimum 1,205 available physical 4 KiB
pages (4.707 MiB) and zero observed GL errors. Normal Esc and Quit
were accepted (source760–768), then the guest stopped after ordinary
automatic diagnostic startup; this is not a campaign save.

First boss e01p03_a02, weapons room e08p01_a02_r01, and
A02 key room e01p01_a02_r01 are separately linked fresh
diagnostics, no native result implied at build time. The room
diagnostic can independently qualify key pickup and actual ordinary
room exit/return, but not the predecessor room-entry switch.

The reusable recovered-profile scenario builder is
`port/tests/build_recovered_scenario.py <authored-map> --workspace <workspace>`.
It requires the already restored exact private baseline and public
toolchain, reconstructs the original entry-only diagnostic object,
checks link identities/constructor segments/imports/stack and stages
a separate private disc with the one changed XBE. It does not
retrieve game data. Actual timed-switch e06p02_a01 static link
also passed all strict gates, including original CRT entry and
198 constructor pointers; no native timed-switch pass yet.

A02_r01 fresh native room entry used source486 original map request,
561/562 ACK and 565 avatar/camera. At frame99 real observed -10
damage and HP50; a subsequent original respawn (611/612) restored
HP100, and real Left/Alt showed visible pistol muzzle and HUD
ammo 24 at frame353. Further ordinary movement collected the
visible pickup (Nuke HUD 0 to 1 by frame527); the yellow key and
red barrel were visibly behind a metal divider, still present
after real shots at frame664 (ammo21). The authorized original
authored puzzle connects destruction of the left barrel to the
breakable wall; native destruction, genuine key pickup, normal
room return, rescue and unlock remain pending. Do not confuse
the Nuke with the yellow key or bomb credit.

Further room testing observed genuine rightward movement toward the
next Pig, pistol shots and visible periodic flame effects. A failed
approach incurred damage and the original respawn again, returning
to starting inventory. No key pickup, barrel explosion, divider
break, rescue, or doorway passage was established. The alternate
authored route is the far-right climb-up ladder, upper route and
monkeybar/automatic switch, then actual barrel approach from the
accessible side. The original fire timer runs at 3.6 source-second
intervals; visible flame timing and direct damage cause have not
been fully qualified. On this fresh unnamed diagnostic, the menu
thumbnail source logged inability to create state/game_cur.bmp
even though the row callback and menu completed. That is an
observed diagnostic issue, not evidence of a failed named
campaign save. Normal Quit was accepted before switching to the
first boss diagnostic.

The public ordinary QMP helper allowlist now includes the two
genuine original keypad controls (kp_0/kp_1); the existing 5–8,
X, right Ctrl and F10 are ordinary original inputs as well.
A host-only command-construction check passed all nine mappings
and refused invalid/duplicate/empty combinations. Independent
source-derived host USB keyboard tests passed 120 checks each
at O0/O2 and exact retained Xbox keyboard COFF reproduced.
Actual individual native key responses remain separate. The
original keypad bindings overlap command and weapon-cycle impulses;
do not label them pure cycling until observed. Boss/direct-map
restart can legitimately deny F10 where original named progress
is unavailable. No canonical validator or original gameplay
keyboard code was changed.

The scenario builder rejects optimized Python invocation because
its exact build checks use assertions. Additional separately
linked Normal diagnostic builds for Gatoroid and Roachoid passed
the same original-entry/link/constructor/import/stack gates;
no encounter pass yet. First Porkchopper test booted from genuine
original -map on a new disposable blank HDD and rendered its
real letterboxed helicopter/roof-destruction intro (frame98);
no combat pass or defeat is implied by that intro.

First native Porkchopper Normal diagnostic progressed from the actual
intro into ordinary wing-phase gameplay (frame202: full wing bar,
HP79, pistol25). Real movement acquired original dropped large
bullet ammo (frame232 pistol75); actual Up aim and repeated distinct
Alt presses reduced ammo, and the boss's real attacks reduced HP.
Actual Right Ctrl+Up input produced a visibly raised camera view
(frame432); player HP53 and ammunition117 after a second genuine
pickup. Ordinary Right traversed to green health pickup: frame507
HP142/pistol167 concurrent with combat, and frame599 pistol200.
This demonstrates actual boss activation/attacks, genuine aim/fire,
original ammo/health pickups and camera control in the encounter.
The wing bar remains visibly full through frame767 despite shots
and an actual damage-sparks script load; there is no confirmed
vulnerable wing hit, phase advance or boss defeat. Keep testing
legitimate alignment and original weapon behavior. In 169 sampled
completed presents during early wing combat, the minimum was 576
available 4 KiB physical pages (2.25 MiB), with zero observed GL
errors; the latest sample was 621 pages. These are phase-local
samples, not worst-case or campaign-wide bounds.

Later Porkchopper evidence: genuine X zoom produced a close camera
view (frame1026), then release; actual attacks lowered Duke to
HP5 at frame1248. Original automatic encounter recovery accepted
connection ACK658 and fresh playable frame1307 HP92/pistol25,
wing bar full. Further ordinary aim and shots (frame1371 HP83/
pistol24) produced no confirmed wing bar decrement despite generic
sparks. Ordinary Escape/thumbnail (source666–671) and Quit
(source672–680) succeeded. Final pre-menu sample set of 391
completed presents since initial combat frame202 had minimum555
available pages (2.168 MiB), including phase/recovery pressure,
and zero sampled GL errors. Independent receipt review found
bounded free-memory fluctuation, staging and lightmap sizes
constant and normal source reclaim, not a demonstrated leak.

Original source distinguishes generic hull-hit sparks from the
separate flashing wing rocket-pod child, which alone reduces
wing health while vulnerable. A visible generic hit does not
establish real wing health damage. Legitimate next attempt should
align beneath the flashing pod during the slow parallel pass.
A source-only conditional Granny rendering/ray-cache concern
was noted but not demonstrated in this fight. No speculative
fix or invalid test is justified; an authentic valid synthetic
skinned-triangle model fixture was unavailable, so that detached
test remains unexecuted. The Normal trial is **partial** (boss
activation, attacks, pickups, firing, camera/zoom, death and
original recovery); wing damage, later phases and boss victory
remain pending. Test other actual scenarios rather than treating
this one encounter as a hard blocker.

Additional original direct-map static builds e01p03_a01 and
e01p02_a02 passed the strict entry-only build and disc isolation
gates. The former is a genuine predecessor useful for health,
weapons, jetpack, Force Field, red key and captive/lock before
Porkchopper; the latter is a separate real enemy-key-drop
scenario. Neither has native completion evidence yet.

### Gatoroid Normal diagnostic: positive boss damage/drop observation

The isolated original-supported e02p03_a02 build reached stage 7
naturally after 179.359 seconds of host startup latency, without
a restart or source workaround. Actual source map and avatar
connection proceeded, then the original boss activated and
rendered its full health bar (frame76). Repeated genuine player
damage and ordinary automatic recovery were observed. The boss
has original normal 450 HP and uses ordinary monster damage, not
Porkchopper's separate wing collider; authored upper ammo and
lower-left crates are potential legitimate resupply.

Actual fresh directional movement, crouch and distinct Alt
presses from the ramp showed muzzle fire, ammo consumption,
boss bar reduction and Nuke reward. Frame340 shows HP84/ammo14,
NUKE text, HUD Nuke1 and reduced green bar. A later genuine
encounter frame405 shows HP40/ammo22, a visible dropped Nuke
near the actor and a reduced boss bar. The actual 640x480
submitted framebuffer green segment at y17 spans x90–549
(460 pixels) in the earlier full-bar frame76, x90–544
(455) in frame340, and x90–539 (450) in frame405; these
are separate observed encounters, not a continuous sequence
through the intervening genuine respawn. Thus original boss
damage and original threshold drop are **positively observed**
in native normal-source play. Later automatic respawn ACK898
was observed; no defeat, exit or campaign credit yet.

Independent review of Gatoroid's first combat epoch: 214 valid
completed display samples through genuine source Quit, minimum
1,029 available 4 KiB pages (~4.02 MiB) at f344; actual one
24,576-byte/6-page reclaim completed without guard fault.
All 188 sampled resource records GL0, staging and lightmap
settled, original 2 MiB entry stack. Genuine source ACKs
676/732/787/842/898/953 were followed by actual completed frames.
No sampled allocation/GL failure explains the ordinary repeated
combat deaths. Actual quit source965–973 saved the three worlds
and unloaded source owners before automatic diagnostic restart.

### Optional weapon room: ordinary traversal and pickup subset

An isolated fresh original Normal e08p01_a02_r01 launched from
the actual original map request and real spawn ACK598/599.
Initial playable frame66 showed the blue room and ladder, HP100/
pistol25. Ordinary Left+Up reached the actual ladder (frame177);
Up and the genuine Ctrl jump led upward to the blue structure
(f386), with the next actual view in the cargo corridor (f449).
The source map includes original teleport and track owners;
this camera/route change alone is not sufficient to identify a
specific teleport activation.

Ordinary low-gravity double-jump and left traversal collected
a real large bullet pickup, visible 50 AMMO and pistol75 at
frame585; frame622 subsequently showed the settled crate stack
position. After real Right, Up and Right at the green-arrow ramp,
the player crossed the visible doorway into the illuminated
electric corridor (frame1135), with actual onward controls.
This is doorway traversal, not proof of the separate authored
door's automatic opening or closing. Subsequent genuine jumps
reached lower platform and health pickups: frame1240 HP85 with
two green health pickups visible, frame1266 actual +10/+10 and
-5 text with HP90, then frame1303 stable. The damage type isn't
established merely by nearby electrical visuals. The weapon row
and its refill switch were not reached. No weapon acquisition or
special weapon hit is marked passed, and low-gravity jump does
not certify standard gravity. Ordinary menu/quit accepted;
unnamed fresh-map thumbnail file creation again failed despite
successful source row capture as noted previously.

Static isolated candidates for e06p03_a01 (compact actual red
key/captive/lock, five hinge doors and lever/barrel triggers),
e06p01_a03 (close standalone captive), and e01p03_a01_r01
(assault pickup and loose red key) passed the same strict original
entry build checks. They are separate diagnostics, not synthetic
checkpoints or natural campaign entry. Prioritize actual rescue,
key/door interactions through these nearer authored scenarios
rather than spending every scenario slot navigating one long room.

### Standalone E06 rescue attempt and nearby alternatives

Direct original Normal e06p01_a03 load source486, ACK583/584,
avatar590 and HUD599. Actual fresh room catwalk (frame373) at
HP100/pistol25; genuine Right Ctrl + Down shifted the camera
to the lower floor (frame456), showing the authored captive
capsule and a nearby Ratoid. The captive is physically below
the starting catwalk, not readily reachable just because
authored geometric distance is small. Ordinary Right verified
the stacked container obstruction; real ladder approach and
ascents (frames624, 994, 1067, 1170) reached the upper catwalk
and actual combat with its guard (frame1228 HP68 and actual
pistol fire). Multiple authentic source connection/spawn
recoveries followed (686/687, 793/794, 896/897), and ordinary
return to gameplay and controls was observed. Capsule opening,
bomb indicator/popup, +20 rescue award, camera timeout, repeat
and lock retention were NOT observed. No rescue pass. Original
menu thumbnail succeeded source914–916 and genuine Quit
921–929, then standard external stop after auto diagnostic
startup.

Independent source shows the actual authored captive activation
triggers a .3 source-second timer and a four-second nonmanual
security-camera focus followed by original control return. A
valid rescue proof needs the real eligible capsule/Up input,
opened container, released actor, new bomb indicator/popup,
health award or +20 indication accounting for concurrent damage,
original control return, and then no repeat award. HUD bomb
icon is boolean, not an exact numeric count. Natural A03→A04
yellow key→A03→original lock is a separate retention test.
Do not use a fresh map to claim retained world.

319 sampled valid completed presents before the E06 menu had
minimum249 4 KiB available physical pages (0.973 MiB) at f1648,
zero observed GL errors. This is a notably narrow observed
scenario memory margin and merits further measurement; no
memory allocation fault was established in the observed
ordinary damage/death/restore sequences.

Closer alternative actual authored scenarios were narrowed
after seeing the vertical obstruction. e03p02_a02 uses a
nearby original ladder toward an upper captive with lock/
waypoint below; its isolated candidate has linked and is
the next native attempt. e02p03_a01 has a long mostly level
main-lane approach and authentic optional ammo branch, also
an isolated candidate. Both are real original map starts,
not injected checkpoints.

### E03 alternative rescue scene: severe physical headroom, reset cause unknown

Original supported e03p02_a02 fresh diagnostic loaded the genuine
world and avatar (source607/608 ACK, 611 camera, 619 HUD) with
visible settled player at frame68 (HP100/pistol25). During early
scene, actual complete present samples reached only 18 available
4 KiB physical pages (72 KiB; f78/95/106/134 and others).
Last first-epoch f166 had 52 free pages; all 25 sampled completed
GL resource records were GL0, actual 1027/1027 uploads complete,
reclaim133/133 and strict cold eligibility exhausted. Ordinary
Right QMP edge was requested and released upon bounded frame wait
failure; no separate paired guest Right receipt was observed
before a new stage7 entry epoch, so do not claim it caused the
reset. No normal Quit, confirmed death marker or persisted
abort in the current runner. The new entry at t107.307 had
different primary stack bounds and native keyboard identity;
ordinary source then requested the original map again. Reset
cause remains unknown, but the measured lack of headroom is
a concrete port resource concern.

Independent comparison of early E06 and E03 scene samples showed
E03 lower actual GPU backing (1,048,576 vs 1,634,304 B) and
lower CPU image cache (3,054,536 vs 4,188,936 B) despite the
more severe physical margin; audio kept increased by 715,240 B
and encoded bytes by 99,038, equal ring size. These existing
categories overlap; they do not establish exclusive physical
ownership or justify dropping referenced audio. No demonstrated
staging growth or texture upload error. Continue the second
actual epoch and measure the same pressure; favor a scoped
existing aggregate owner census and targeted port-side reduction
over any quality loss or guessed reset diagnosis. Earlier
1.5 MiB stack diagnostics were separately bounded tests, not
normal campaign safety proof.

## 2027-01-01 06:36 ET published-evidence reconciliation

This is not a new campaign acceptance result. Normal earlier
A01→A02 and actual A02 catwalk are functional evidence; the ordered
validator still reports 0/80 accepted checkpoints. The 52 validator,
13 collector and 13 pacing tests are host structural tests.

| Evidence scope | Actual verified | Still missing |
|---|---|---|
| Ordinary first-level campaign | Normal original startup/menu/Play, A01 control, jumps, mantle, ladder, AC traversal, actual pistol combat, health/ammo/Nuke pickup, pipebomb detonation and Pig removed, prior original A01→A02 transition and A02 catwalk | Current scalar candidate beyond A01; complete ordered chain |
| Save/UI | Actual F5/thumbnail, F9 confirmation/restore, cold restore, death recovery, pause/resume and quit | Formal linked whole campaign save/restore and final cold resume |
| Objectives | Actual locked-door denial in A02 | Actual prerequisite key/rescue/defuse, unlock and pass, timed/pressure switches, retained-room revisit |
| Separate original direct-map diagnostic | A02 room Nuke; E08 weapons-room traversal, pickups and damage; E06 rescue-area traversal and guard combat; E03 ladder and ordinary save/reload | No actual rescue, correct key, powered hinge, full weapon coverage or normal link between these diagnostics |
| Boss diagnostics | Porkchopper attack/damage/recovery; Gatoroid genuine visible damage and Nuke threshold reward/drop | No boss victory, no later boss results, no finale, credits or natural final menu |
| Output | Ordinary 480p control and truewide 720p graphics-menu/source startup | 720p controllable scene and minimum 30 FPS; physical controller/audio parity |

Next positive original route gates remain the actual ladder/pipebomb and
A01 exit, then A02 real use-hint/room entry, key, rescue/defuse and
unlock. No source shortcut, expected-data assertion, or single
diagnostic should be counted as campaign completion.

## January 2: recover current isolated scenario build profile

The shared `port/tests/build_recovered_scenario.py` now selects an
explicit `--profile recovered3` for the current exact stock480 normal
entry; the old recovered2 default and all its original pins remain.
The recovered3 makefile, PE, map and XBE are independently pinned;
replay of the exact existing main owner still matches normalized COFF
`dcfd588cbe2d87151ca6193c81ec420a276e304e398f4be6202166229f97a026`.
Only the existing supported `-map` startup argument is enabled, one
readonly diagnostic literal is added, owner identities 32,311→32,312;
29 constructor sections and 198 ordered pointers, 88 kernel imports,
original CRT entry, 2 MiB stack and all other input hashes unchanged.
All 27 private disc files except the diagnostic XBE match byte-for-byte
with the corresponding normal original-data staging.

Two independently verified linked map diagnostics from the recovered
ordinary 480p build:

- `e02p03_a01` (authored level route toward rescue): XBE
  `39c29efe2c91ea345ae8e170e9db6aaf922968d35b670289e165a88900c41fb7`;
  ISO `e2d6bd7f5737f575e0d57c782db2e50785b3ca318055e500626e6592df1cf60a`.
- `e01p02_a02` (authored enemy key drop): XBE
  `671de61565ea0642be0529217e14eb076b85f28f5d0e2f86a132ee9f6ba3f322`;
  ISO `4a7fce6b3a91854b6a22a17001a162e8c56abb1ac4229fed9da6dddcee047c7c`.

These are strictly separate original-entry compatibility/interaction
builds. No actual control, rescue, key drop, lock, or completion is
claimed by linking them. The ordinary campaign executable and saved
master are untouched. Do not credit direct map arrival as ordered
campaign progression.

### Actual E02P03_A01 ordinary-entry diagnostic, January 2 01:38 ET

Same verified recovered3 link as above, on a disposable copy of the
earlier genuine generated R62 HDD (contains an A01 profile; not a blank
disk; no saved-state modifications or campaign credit). Actual source
611 explicitly requests the original map, 718/719 connection and spawn
ACK, 722 original avatar/camera creation, 733 HUD. Actual submitted
frame172 HP100/pistol25/Nuke0 at the original club entrance. Genuine
Right/Alt moved the player, pistol25→24, then real enemy damage
HP100→60 and original automatic respawn (831). Later real Right/Ctrl
traversal into the dark club floor and pillars (f261 HP20); additional
fresh jump/kick and movement attempts encountered ordinary death and
respawn source916/996/1097/1182. On a later fresh spawn, genuine crouch
and repeated distinct Alt edges gave actual muzzle fire and ammo21
(f350), HP100. Actual transfer-arrow landmark on elevated ramp f423
HP40 was reached, but no positive transfer, ammo pickup, rescue, key
or lock was established before another original recovery. Do not
treat a visible arrow or loaded script as completion.

Original source route review: early background track transfer (fresh
Up at grounded actual arrow overlap) offers original +50 bullets;
held Alt is semiautomatic and consumes only one shot until release.
The actual captive is on a farther branch, near DJ-side Nuke landmark;
the Nuke is not bomb credit. The manual area transition and red-key
room require genuine arrival and separate rescue/key/lock tests.
Do not keep repeating blind traversal when the original encounter
kills the player. Distinct nearer native scenarios identified by
source review: door-pair auto-open on E02P01_A03 (automatic-once
`area_switch_doors` with both real hinge pins and enemy spawner);
E02P02_A03_R01 lower-lane step-in7→original 2-second timer→Gatoroid
spawner carrying two Nukes and blue-key drop; E04P02_A02 mid-to-upper
transfer then return toward captive beside authored ammo/health.
These authored route findings do not establish native pass.

Actual initial-epoch completed-display minimum 1279 available pages
(~4.996 MiB), zero sampled GL errors. Normal Escape source1192–1197
completed the original 64-row thumbnail, real Quit1200, original map
save1204, source last1211 followed by actual display close status5,
711/711 completed/free3128/GL0 and expected new stage7. Full trailing
source shutdown ring was not captured; host explicitly stopped exit0.
The ordinary campaign master remains intact.

E02P01_A03 recovered3 direct diagnostic separately linked from the same
exact normal baseline, same original entry/198 constructors/88 imports
and only one added map-literal owner; XBE
`e98cee77d19e6825ca53f229bb8e0d4e6e088a0e09477bc0880cf14cbc0fdf6d`,
ISO `75def7d16e37e824217188be48a25f33c5ee845ee4a8ca55fe0ae8b04cace77d`.
Link alone is not a hinge-door result.

### Actual E02P01_A03 track transfer and linked door-opening scenario

Recovered3 stock480 original map diagnostic above, exact disposable
earlier R62 HDD copy, ordinary spawn ACK704/705, avatar708 and HUD716/717.
Actual f85 HP100/pistol25/Nuke0, genuine Right f104 and later Left/Right
aligned original garage track-transfer markers. Fresh original Up,
actual f330 auto-walking up the depth ramp, f403 settled upright on
the raised rear lane, then distinct real Right f426 moved on that
lane: **track transfer positively witnessed**, not a direct routine.

Both red leaves visibly met in the middle, closed at f556/f607, no
Pig present at the doorway. Genuine Left back through rear track
toward start, f652, then source732–735 newly read Pig2, its bullet
drop, pig and shadow scripts. Actual subsequent Right f669 shows the
previously closed doorway with open black portion and newly present
attacking Pig; HP100→88. In f697 the two red leaves visibly sit on
opposite sides of a central black double-width opening, with that
new Pig standing in the opening firing, HP40. This is independent
visual and original source corroboration of **automatic trigger,
linked enemy spawn and visible opening of the paired doors**,
not merely a script read. Original type6 switch sends both ordinary
open pins; original opposing hinged rotations are 170/175 degrees
at500 degrees/sec and disable collision only on completed opened
state. Exact internal angle/end-state and actual player traversal
through the aperture remain unverified. Walking on the parallel
rear track in front of the aperture is not through-door passage.
No full door/collision acceptance or ordered campaign credit.

Subsequent original damage/death restored the same map, original
world/sky/stat loads845–853, HUD100. Actual Escape855–860 completed
the 64 source thumbnail rows, Quit863 original world/sky/stats
saves867–869; display terminal938/938, GL0/free4734, last source
874 then observed fresh stage1/7. Host stopped exit0; not a
full trailing shutdown source capture. Initial completed-display
minimum1614 free physical pages (~6.305MiB), zero sampled GL errors.
The original ordinary campaign master is untouched. No user-facing
additional visual proof was needed.

### January 2: actual E06P02_A01 isolated hinge-route approach

The recovered3 original-supported -map diagnostic linked the exact
ordinary entry with its one map-option literal, identical 88 original
kernel imports and 198 constructor pointers. Native normal source
loaded/allocated the selected map, connected and spawned at 598/599,
attached camera604 and HUD612. The first real visible lower lane f52
showed HP100, pistol25 and pipe ammunition0. Ordinary Right inputs
advanced through the lane to f135 with HP100 and two original
+1 PIPEBOMB messages. The later live HUD at f151 confirms pipe ammo2;
a real crouch/fire input by f159 consumed one pistol round (25→24),
HP20. The original opposing enemy remained present; no defeat or
hinge activation claimed. Actual f166 showed HP0, followed by original
same-map connection/spawn ACK718/719, avatar724/HUD732 and visible
f197 HP100 on the original lower-lane start. Real combat and recovery
are positive, not ordered-campaign evidence. The timed lever and
physical passage between both hinge leaves remain to be exercised.

The actual completed display samples were GL0, 640x480, one mode.
Entry f17–52 low1648 physical pages free, genuine approach f52–135
low1370, combat f136–158 low1356. The later original death/restore
f166 had1420 pages; the observed restore rebounded to2094 then
fell to933 before f197 settled at1019. These samples do not attribute
the death to memory exhaustion, nor prove a leak or fault-time bound.
The original F5 on the respawned diagnostic route reached source735
quicksave and the named thumbnail callback, but source737 explicitly
failed to create state/game_cur.bmp on this fresh isolated diagnostic
HDD. No durable save is claimed from this case; the separate original
normal New Game save creation and verified file are independent.

### January 2: initial pressure-room direct diagnostic

The independently linked recovered3 `e02p02_a03_r01` diagnostic used
the same verified one-literal entry change and original imports,
constructor identities and stack. Actual normal HUD f60 shows Duke
on the upper approach with 100 health/25 pistol rounds, facing the
original guard. Separate real Alt inputs produced actual ammo24 at
f83, then23 at f106 with HP68. The next crouch/fire attempt f123
showed HP36; f146 was the genuine black death screen with HP0 and
22 pistol rounds. No guard defeat, switch activation, bridge break,
lower pressure trigger, blue key or vent passage is established.

The original game then loaded/allocated the parent E02P02_A03 at
628/629, disconnected the room630–632 and received the parent
connection/spawn ACK639/640. Source644 immediately began restoring
that parent; the second connection/spawn ACK673/674 and HUD681
followed. This is an ordinary death/recovery lifecycle to the parent
from the isolated entry, **not** an observed vent exit or ordered
campaign transition. The host test stopped after that source progress.
No user/media files or guest state manipulation are part of this
source-only result.

### Optional host review hold (isolated scenarios only)

The previous ordinary frame capture already pauses a private emulator
while reading its published submitted-frame owner and then resumes.
The host-only `port/tests/xbox_review_hold.py` helper optionally
retains such a pause for review, only with no key held, after a real
running→stop→paused QMP lifecycle. A valid frame must be captured and
the guest must remain paused to admit operator review; a failed
capture returns through the ordinary checked resume if state is
known. The operator then explicitly continues and the fresh QMP
status must be running before any actual keyboard edge. Nested holds,
held keys, unexpected states and uncertain stop/continue fail closed.
An abandoned review is a host stop, never an original game Quit.

Every interval is separately recorded as host time excluded from
performance. This is a test-operator convenience to avoid losing
health while reading private evidence, not an alteration to original
simulation, a game-state edit, or a timing/campaign acceptance method.
Only isolated original-supported scenarios use this optional path.
No new guest memory or state observer is introduced. Eight synthetic
host-state unit tests pass; independent synthetic design checks also
covered stop/continue rejection and cleanup. Actual held native frame
and resumed control must still be verified before counting a result.

The isolated review driver originally used a 1,800-second wall deadline.
E02P03_A01_R01 reached the actual blocked-door approach but expired
during explicit operator review before the following input could run.
The shared host deadline now retains a 1,800-second active-time cap,
a 5,400-second cumulative verified-review cap and a 7,200-second
hard wall cap. Only time after confirmed QMP pause and before explicit
checked continue is deducted; QMP transition latency and unowned
pauses cannot extend it. Unknown/failed state and nonmonotonic clocks
fail closed. The owning driver checks at its outer loop and before
each input command, then records a host deadline and terminates
without implicit resume. Individual existing bounded QMP operations
remain bounded separately. Eighteen synthetic host tests pass, including
repeated holds, exact boundaries, latency deduction, unknown state,
bad clock and terminal abandonment. This budget is not a performance
clock or ordered campaign evidence and does not modify the game.

The first actual isolated review run independently observed QMP-held
f47, then an explicit verified resume after 41.295 host seconds
excluded, real Alt down/up through completed frames, and held f51
with actual pistol ammo25→24 and HP100. A second verified resume
excluded 29.102 seconds; real Alt produced held f55 with ammo23 and
HP100. A third real Alt sequence produced f61 ammo22 and HP100;
no guard defeat inferred from these three shots. This is the actual
host review lifecycle, not uninterrupted gameplay performance.

Independent source review identified audit-failure edge cases in the
initial helper. The hardened helper now latches unknown initial QMP
status, invalid/nonmonotonic host clock and audit write failure;
resume clears the hold only after a valid record. Terminal abandonment
latches and clears even if recording fails, with the owning runner's
actual process cleanup independently guaranteed. Eleven synthetic
host-state tests pass including all new edge cases. The existing
successful native run predates this hardening; no failure-path native
experiment is needed or claimed.

The isolated review run subsequently delivered further genuine
pistol inputs: f67 HP84/ammo21, f73 HP76/ammo20, f79 HP76/ammo19.
The original Gatoroid was still alive; the f79 airborne maneuver
was followed by an upright f82 guard at the opposite side of Duke.
The player genuinely turned, retreated and fired again. An actual
Up+Alt sequence showed an upward muzzle and ammo15 at f112 (HP8).
A later real Ctrl attempt was followed by f114 HP0; no independent
airborne player pose was captured. No guard defeat, pressure trigger
or blue key is claimed. The operator abandoned the verified host
review pause and stopped the isolated guest, never interpreting
that as original Quit. The user-visible game events are only those
captured during genuine original running intervals, and the review
time remains excluded from both timing and ordered campaign results.

### E02P01_A03 independent review: jump/landing and first thumbnail order

A separate fresh original-supported diagnostic with the hardened
host review helper independently loaded the original map. At f231
Duke stood on the safe lower lane by the lamp (HP100/pistol25).
After explicit genuine resume, Ctrl down through two completed
frames and release, f233 shows both feet visibly airborne above the
same floor; the fixed lamp and wall pixel regions were independently
identical across the two frames. After five neutral completed frames,
f238 shows the ordinary grounded landing in the same area. All
three submitted-frame receipts have matching completed attempts and
zero GL errors. This is a real jump and landing, not an inferred
keyboard action, timing result or ordered campaign credit.

At the same ground location a genuine ordinary F5 first requested
`state/game_cur.bmp` (source614–616), explicitly failed to create it,
then wrote map/sky/stats state (617–619) and completed all 64 original
thumbnail rows/callback620. After ordinary running time, a second
real F5 source621/622 succeeded (`screen shot: state/game_cur.bmp`,
623), then saved all three worlds and completed callback627. No
host mkdir, path pre-seeding, or game-state edit was used. This
reproduces and resolves the first-thumbnail distinction observed
in the separate fresh E06 scenario: original thumbnail owner runs
before the first `save_map_state` directory and map-file creation.
The successful second source message is not independent file
metadata or a named campaign save. The prior fresh normal New Game
named-save file remains a separate verified result. No production
path or filesystem policy change is justified by this diagnostic.

The same E02P01_A03 review run also repeated genuine automatic
rear-track transfer: lower approach f283–297, ramp traversal
f298/303/308, upright rear-shelf f311. Ordinary rightward movement
showed the closed opposing red hatch leaves at f318; returning left
then yielded actual linked Pig2 source628–631 and visible rear-shelf
Pig at f334. The player separately descended the ramp. This is
positive repeated transfer and linked spawn, not a confirmed opened
pair in this new run or player passage through its aperture. The
previous isolated run independently observed both open leaves.

The operator then invoked original F9 twice. Actual f367 displayed
"Load last saved point?", source632–634 original confirmation,
source635–643 confirmed `quickload 1` and the map's saved-file
restore; source736/737 and742/743 established actual sky and stats
restoration, followed by connection ACK746. Actual f385 returned
Duke to the original lamp checkpoint with full health and 25 pistol
rounds. A new, distinct Right input produced f388 beside the yellow
shutter, still HP100/pistol25. Thus this unnamed isolated internal
checkpoint restores genuine original controllable state. No named
campaign save or formal route completion is inferred. The operator
then stopped the held diagnostic and did not claim original Quit.

### E01P02_A02 isolated enemy drop diagnostic, January 2 04:15–04:24 ET

The separately linked original-entry E01P02_A02 diagnostic above
was exercised using a disposable clean profile and real native
USB keyboard edges. Actual source map load/ACK, avatar and HUD
produced f35 at HP100/pistol25. The player crossed the first rooftop,
reached the ladder-side edge (f43), jumped near the descending
ladder (f46) and reached its lower balcony (f52). A later attempted
crossing from the crate stack missed the far balcony (f63–69).
Original spawn ACK706/707 and actual f86 at the original spawn with
HP100/pistol25 establish ordinary recovery; no explicit HP0 was
captured in that fall. Actual ladder-contact animation and complete
climb were not proven by these nearby movements.

A second real traversal returned to the lower balcony. Fresh Up
produced the visible upward pistol pose (f104); real Up+Alt reduced
pistol25→24 (f106), and an actual small muzzle flash was visible
at f109. The player walked off the balcony to the mesh platform
(f111–114) and genuine horizontal attack reduced pistol24→23 with
visible muzzle flash at f116–117. Two pigs were then near Duke.
Real close combat and damage followed, including genuine Space,
Ctrl-direction, and Down+Alt edges. At f130 the HUD showed
HP70/pistol22; f136 showed HP60/pistol32 and the actual `10 AMMO`
popup with a downed pig. Frame f137 independently showed the
corpse beside Duke, the same ammo increase/popup and another
living pig. This is positive ordinary enemy defeat and ammunition
reward evidence. It does not isolate the killing attack to kick,
pistol or other individual damage, and does not identify the
particular authored enemy by name. The authored blue key carrier
is farther along the route; no key, rescue, lock, or part result
was reached.

Further authentic inputs reached the right crate top (f140),
then the attempted far balcony crossing failed again; the player
reached the lower lip but did not establish a route over the gap.
The f162→168 fall was followed by genuine original recovery,
source sky/stats restore844–852 and actual f206 original starting
pose with HP100/pistol25. No retained reward across death is
claimed. The operator stopped the isolated host review, not a
normal game Quit. Host review holds are excluded from any timing
or ordered campaign claim. No game state was injected or altered.
In this isolated run, 49 retained requested frame receipts had
minimum 1123 available physical pages; 74 passive completed-display
samples had minimum 1424 pages. All those display records were
GL0. These are scope-limited samples, not a memory peak guarantee.

### E04P02_A02: native transfer, upper captive arrival, ammo and checkpoint

The exact recovered3 original-supported `-map e04p02_a02` diagnostic
was separately linked with the strict shared build tool, unchanged
26 original private data files, 32311→32312 map identities, all
29 original constructor sections and 198 ordered constructors,
88 kernel imports and original 2 MiB entry guard. Exact private
XBE `393cd46fbb9ef0e39dadcda69370d548b993e31216cfb716e126427e13dd95a3`,
ISO `ef0970ef370454be9ea7a137964bfe82ebc111eba3f6966c8776517dfd76a201`.
Fresh disposable disk, ordinary original source map entry, ACK597/598,
avatar600/HUD609 and live f21 HP100/pistol25. No campaign continuity.

The first green staircase cue is the original middle→lower connector,
not the captive route. Actual ordinary Right moved along the middle
walkway, encountered the first real Roachoid and acid projectile
(f49). Genuine individual pistol edges consumed ammunition 25→16;
f53 showed actual horizontal fire and HP90, f55 showed the foe
reacting and red damage, f97 showed the foe gone and HP99. This
strongly corroborates an original kill reward, but no explicit
corpse/kill marker or exact entity identity is inferred.

Genuine movement farther right reached the original middle→upper
stairs (f103). After aligning with the actual f123 green footsteps,
fresh Up produced the approach (f124/f127), stairs f131/f139, and
upper landing f151. A second Up reversed that transfer; confirmed
ordinary descent f156/f168 and return to the original green cue
f177. Another genuine Up and neutral running reached upper landing
f204; Left f207 ascended the actual side staircase, then f210–213
entered the higher catwalk. This is a repeated authentic auto-track
transition and return, not a forced route or free-camera view.

The upper enemy was visible in f213/f219, ordinary projectile damage
and genuine shots consumed rounds16→12 (f237). Actual side movement,
Space and further combat yielded a green +20 popup and incoming
−12 damage (f253 HP83); the enemy was absent at f256, HP71 after
another acid hit. The positive health indication plus disappearance
strongly corroborates defeat; no corpse/death marker or specific
killing attack is claimed. Real Left crossed the upper walkway and
f259 showed the actual captive inside its intact green container;
source619 saved the original map at the nearby waypoint. Actual
f261 showed `50 AMMO`, ammunition12→62 and HP71. The visible
capsule remained intact through repeated fresh Up, settled endpoint,
and ordinary movement+Up attempts (f261–312); no bomb-defused popup,
health20 rescue award, released actor, or subsequent lock was
observed. This is genuine captive arrival/resupply and an unproven
rescue interaction, not evidence of a completed rescue or established
port-side defect. The authored route's grounded, <60-unit interaction
condition remains the next diagnostic question. Do not bypass it.

At the settled genuine capsule-side position f312, ordinary F5
produced f317 PROGRESS SAVED with HP71/ammo62 and intact capsule;
source620–624 confirms quicksave, successful original thumbnail,
map state save, and all 64 original thumbnail rows/callback.
The file has not undergone independent named-save or cold-reload
acceptance. Operator stopped the isolated guest after the ordinary
save; no normal Quit claim. The 81 retained genuine frame receipts
and 39 passive completed-display samples both reached minimum1356
available physical pages and all sampled GL0. Bounded host review
pauses are excluded from timing and ordered campaign acceptance.

Independent original source and authored-track review narrowed the
E04 captive issue. `player_state_3.cpp::check_interactions` uses a
strict full three-dimensional mass-position distance squared below
3600, grounded player, Up without Down/Look; it is not just screen
or horizontal overlap. The original upper track endpoint and
captive authored coordinates differ horizontally by approximately
53.7 units, allowing only about 26.8 units of vertical center
separation at that nominal endpoint. The original
`game_track_e.cpp::pre_init` removes route y before building its
curve: authored route y cannot establish actual player mass height.
The true runtime grounded position/radius predicate was not
observed, and the source's ordinary green triangular use hint
must be distinguished from a visible background medical cross.
Original Up aim alone is insufficient evidence of use eligibility;
if use state11 actually begins, allow its original hand animation
and neutral running before evaluating activation. Do not widen
the source distance, modify authored data, or infer a generic
rescue failure. The original f317 saved arrival remains preserved
for a separate cold/internal replay, not ordered campaign credit.

A separate original-supported `e07p01_a03` scenario was strictly
linked for the next alternate captive approach. Its authored
captive is adjacent to the interior of a long upper track rather
than a nominal track endpoint; a nearer track interior does not
prove actual vertical eligibility. Its original start is below
and to the left, connected by a genuine authored auto-track;
ordinary transfer and combat are required before approach. Exact
private XBE `183b3fd5c353694d240b17539181641744ef8a430a9cee47cdbac015f3f9dccb`,
ISO `bd47e07537960a94089acafeda1d041a7460863ff7f0d4ca5b9ceaff85d96333`.
The shared recovered3 scenario builder passed same strict
entry/constructor/import/data isolation checks. Link evidence only;
no native play or rescue claim yet.

### Actual E07P01_A03: repeated mantle, pipebomb deployment/use

Native original isolated entry on the separately linked E07 build
above reached connection ACK610/611 and avatar615. Actual f26
emerged from the original entry in motion, settled by f32 near the
doorway. Genuine Right f35→37 collected `10 PIPEBOMBS`, HP100,
pistol25, pipe10. The right wall blocked ordinary movement; returned
left to nearby stacked containers. Fresh Ctrl from grounded
f51 yielded actual supported hands/feet hanging from the small
container lip at f53; fresh Up and neutral original running yielded
mantle f59 and settled upright top f63. Genuine Right+Ctrl through
f66 briefly reached the higher catwalk beside a live Pig. Subsequent
ordinary pistol fire (ammo25→24) and fall back to lower lane f68/70
showed the upper footing had not been retained. Original enemy fire
reduced HP100→88. Repeated genuine mantle f77→87 and f162→172
proved the distinct container ascent again. Another actual jump
reached the upper rail edge but Up/neutral did not establish a
stable climb; the original foe remained alive and continued firing.
A taller container approach likewise did not establish further route
progress. The captive was not reached in this separate trial.

On genuinely settled lower floor f143 (HP76, pistol23, pipe10),
fresh ordinary Z through two completed frames, then neutral, caused
pipe count10→9. Actual f151 showed deployed small pipebomb on the
floor well to the right of Duke. Another genuine fresh Z from the
same stable location produced f153 with the visible bomb absent
and a bright transient light on Duke and the room; f154 returned
to ordinary pistol display with pipe9, HP76 and no visible bomb.
Original `actor_player_e` and `actor_weap_pbomb_e` distinguish
this ordinary deployed-bomb/detonation action from a second throw.
This is corroborated actual deploy and detonate action, not a
captured full explosion sprite or verified enemy/destructible impact.
No further ammo was consumed on the second Z. The test used the
existing pickup, no inventory injection or later routine entry.

Subsequent ordinary mantle and catwalk attempts did not establish
safe upper route, so the test was ended at lower floor f198 rather
than repeating indefinitely. No kick impact, captive, key, or
campaign result inferred. 54 retained actual completed frame
receipts had minimum820 pages free; 16 passive completed samples
minimum1379, all sampled GL0. The host-review diagnostic was
stopped while held, not original Quit; excluded from timing and
ordered campaign acceptance.

### Actual E02P03_A01_R01: combat, paired-door route and transfer

Original supported recovered3 direct-map diagnostic separately linked
strictly: private XBE
`859378c7dc3a11b3dcb4d28fd535279f45399d817a33ac66cf1dbaf2e453935a`,
ISO `75dfadf19c430b5b52e62d4bb2c70d832a4de6199da7d1b8ff0dafdb778b609b`,
one entry-only symbol delta, 29 original constructor sections,
198 ordered pointers and 88 original imports, private data unchanged.
Actual first room connection ACK593/594, avatar597; subsequent same
room reload and ACK703/704/avatar707/HUD715 preceded f122 original
controllable view HP100/pistol25. This is a separate diagnostic, not
normal campaign startup continuity.

Ordinary Left exposed the paired closed red sliding leaves at
f127/130, but another white-bar field at an intervening pillar
prevented a direct approach. Genuine horizontal fire and crouching
repeated attacks reduced pistol25→15; f166 HP28 with living Pig,
f179 HP34 and the foe absent with a newly visible orange pickup,
f182 subsequent movement and f186 actual `50 AMMO` (15→65). The
first defeat is corroborated by original reward and distinct pickup,
not merely shot consumption. Retried ordinary Left f189 showed
unchanged obstruction and still closed red pair after the enemy
was removed. Genuine F5 f193 showed PROGRESS SAVED. No door opening
or passage through that pair is claimed.

Ordinary alternative Right traversed the corridor and met a distinct
second Pig. Actual crouch/pistol combat f224 HP22/ammo61; f241
HP28/ammo57 and foe absent with a separate orange drop; f245 actual
`50 AMMO` (57→107) after genuine movement. Both +6 health changes
are consistent with original enemy rewards; this is distinct actual
combat/drop collection, not a key pickup. The nearby dark doorway
showed the original green use cue. After ordinary position alignment
and genuine Up followed by neutral input/braking, f289 was visibly
running into the dark doorway, f297 farther through the passage in
depth, f305 original `LOADING...` with retained HP28/ammo107. Delay
and host review capture are excluded from frame-rate measurement.
The passage is distinct from the original closed red sliding pair.
The destination genuinely arrived: source828/830 identifies parent
`e02p03_a01` entity/avatar, source834/835 saves the original room
and parent, and HUD842. Actual f374 was the distinct DJ-booth-side
brick doorway/rail in the parent map, same HP28/ammo107. Real Left
f376 showed distinct control on the higher booth track. This is an
actual authored room→parent transition reached through ordinary
play from the isolated diagnostic. The destination checkpoint name
was not independently observed in the source ring; the visible
DJ-booth scene is consistent with the authored return route, not
an inferred precise checkpoint ID.

Original authored prerequisite analysis clarifies why the room's
white barriers remained closed. The parent map's manual-once
`area_switch3` is linked to both cross-map signals
`e02p03_a01_r01.back_ffield1.active` and
`e02p03_a01_r01.back_ffield2.active`, and its switch prop is on the
DJ-booth track at x1520, near the upper left endpoint. The isolated
room cannot be assumed to have received these original signals
from its missing parent play history. This is a genuine authored
route prerequisite, not a reason to open fields manually or change
source. Actual f378 showed the switch vicinity and living Gatoroid;
a subsequent ordinary Up near the doorway instead initiated the
original return passage f383/f393 and loading f401. The switch
activation itself was not confirmed. The correct next attempt
requires actual approach and genuine visible switch/use response,
then natural return to the previously visited room, not an injected
unlock.

The return genuinely connected to the earlier room: source848–850
requested/connected `e02p03_a01_r01`, ACK854/spawn855/avatar857,
original room and parent saves858–860 and HUD867. Actual f445 showed
the same dark doorway in the room, blood from the earlier second
fight and no living Pig at that spot, with HP28/ammo107 retained.
No new ammo or artificial enemy deletion was introduced. This is
positive original room revisit and observed local enemy/reward
retention, not proof of every other room entity's persistence.

A second ordinary entry through the same actual room doorway f456
naturally returned to the parent: source958–963 requested/ACKed
`e02p03_a01`, original avatar964 and saves968/969, actual f488
same DJ-booth green marker, HP28/ammo107. Genuine crouched pistol
combat with the original upper Gatoroid f498–515 used ammunition
107→100. The foe disappeared and actual green +8 reward/HP36
was observed, strongly corroborating ordinary defeat; no exact
corpse/individual final hit assertion. With the booth clear, actual
Left f517–519 approached the visible originally red switch,
settled f522. Fresh ordinary Up, neutral original running and
subsequent Right movement revealed the same switch visibly GREEN
at f538 and f545 (no data/flag edit). The parent-authored manual
switch has genuine observed activation evidence; the room's two
cross-map barrier responses must be verified separately. Ordinary
movement also collected +10 PIPEBOMBS f551, retaining HP36/pistol100.
The operator returned toward the original dark doorway f563,
with actual green use cue visible, and invoked fresh Up. Subsequent
room barrier state, paired red opening and passage remain separate
pending observations.

The activated-switch return genuinely succeeded: source988–997
requested/connected original `e02p03_a01_r01`, ACK994/spawn995,
original room/parent saves998–999 and actual live f664. HP36,
pistol100 and pipe10 remained. The previous right-side white-bar
field visible f445 was now absent. Genuine Left f669/673 also
reached the original first corridor with the left white-bar field
now absent (compare its actual white bars in f124/186). Further
ordinary Left crossed the previously impassable region to the red
paired door f676, with green original use cue and the two leaves
still visibly closed. This proves the authentic parent switch's
cross-map barrier effects and genuine access to the previously
blocked red-door approach. Actual player reached its immediate
front f678. The ordinary host review runner's elapsed-time limit
ended this session while held before the next Up could execute
(no corresponding genuine input receipt). Host teardown was not
an original game Quit. The actual modified disposable HDD was
preserved; original room/parent saves had already completed. The
paired red leaves' movement and traversal remain pending, distinct
from the positively proven barrier removal and room↔parent passage.

#### Independent fresh route repeat: explicit original forcefield message

A second fresh original-supported room run (same stock480 isolated XBE
and disc) avoided relying on the unnamed prior diagnostic checkpoint.
At f121, health100 and pistol25, actual Up entered the first dark
doorway (f128), revealing a distinct parent platform with two flanking
enemies at f158/162. A fresh Up returned through the same doorway
(f168); f198 showed the original room and its automatic progress-save
message, with unchanged health and ammunition. The visible geometry
and authored platform connector corroborate this first round trip; the
host input batch did not preserve its transient source-ring ACKs.
The original direct-map startup clears unnamed scratch checkpoints on
cold entry, so neither old HDD mutation nor manual restoration was used.

Actual Right reached the second corridor at f209 with pistol75.
Following genuine crouched combat, f258 showed the enemy absent, its
ammo drop and health82/pistol67. Actual pickup by f264 gave the visible
50 AMMO message and pistol117. Ordinary Up at the aligned second
doorway f269 led to the original depth passage f275. Source ACK871,
avatar873 and the room/parent saves874–875 independently confirm the
parent connection; f323 showed the distinct DJ booth and hostile
Gatoroid. Actual crouched pistol cycles reduced ammo117→109; f357
showed the enemy absent and health58 (+8 from f344). The switch was
red at f362. Following fresh Up, f373 showed the same indicator green
and the game's explicit **FORCEFIELDS DEACTIVATED** message. This is a
repeatable native event, not an inference from an indicator alone.
Room return and paired red-door traversal remain separate acceptance
steps. All cited captures used actual completed GL0 display receipts;
review holds remain non-timing isolation, not campaign credit.

#### Upper sliding leaves and actual elevator travel accepted

Same fresh R2 run: f406 green use arrow at the parent doorway, real Up,
f412/f424 genuine depth passage. Source room connection886, ACK892–893,
avatar895, paired saves896–898 and HUD905 distinguish the actual retained
room return. f440/445 visible room/corridor with unchanged health58,
pistol109 and pipe10; actual Left f450/454 passes the cleared corridor.
Previously blocked left passage is now accessible, and the red upper
pair is closed at f454/f456 and f489.

Fresh Up with aligned cue at f489–490 and neutral through f494/495
produced actual depth entry. **Both upper red leaves visibly opened at
f496/497; Duke passed through the aperture into the mesh elevator cage.**
At f499 both leaves were closed behind him. With no additional input,
f513/523 showed the upper floor moving out of view as camera followed
the shaft down; f548/558 revealed the distinct lower floor, enemy and
lower red pair. The lower pair remained closed at f563/566/576; one
fresh Up and neutral at f580 did not establish exit. f605 shaft wall,
f630 upper door reappearing and f645 Duke standing in front of that
upper closed pair independently confirm automatic upward return, with
health58/pistol109/pipe10 retained.

A second actual Up from f645 repeated the upper opening and entrance
f652, descended through f682/697/707 to the lower floor f713. Separate
genuine Left, Right, Up, Down attempts and neutral intervals at
f716/719/725/732 left the lower pair closed. The visible fragments at
the central seam do not establish player coordinates, switch state,
or a collision failure. Actual host stop while held f732, not original
Quit, no new map arrival, no lower exit or red-key pickup.

Original source audit: lower leaves use a stop at both endpoints
(unlike upper 0.7s open pause), so no sustained lower opening was
observed. Original lift uses a timed lower pause and automatic return;
running-off and the separate pressure-switch signal both feed the
same NOT owner. Actual automatic exit requires active track and
geometry overlap; physical movement may separately be blocked.
No specific source defect established by the present observations.
Do not edit thresholds, collision, data, or manually open the door to
satisfy acceptance. The **paired upper doors, player aperture passage
and both directions of elevator motion are positive distinct native
interaction evidence**, not completed room/campaign progression.
All independently reviewed captures through f576 were status3,
completed=attempts and GL0. Sampled free physical minimum was 914p at
f433 (3.570 MiB headroom); resource counts and review-held timing do
not qualify FPS, prove leak, or establish the memory target.

### Roachoid boss encounter and real damage

A separate fresh original-supported `-map e03p03_a03_r01` stock480
diagnostic was generated against the pinned recovered3 link. XBE
079430b6629d57472c6fae2b343d5b47ed83b5224644b9d60956383c6eae1a09;
disc 72783c2bd1d56e2b42b2c6c333535b56cdca5fdb668ac2705673886830147805.
Independent static review matched all 68 original link inputs, 198
constructor pointers, 12 modules and 27 receipt owners. The only
added map identity is the original supported diagnostic literal.
No campaign prerequisite or game state was injected.

Actual map ACK554–555, avatar557, HUD565–566 and e02_sky allocation572
preceded f26 full green boss bar and original player on train roof
(health100/pistol25). Genuine Right led into the train car. f40
visible raised Roachoid on the adjacent roof, f43 airborne green
projectile, f48 and f54 bright green splash in the train interior;
player HUD unchanged in this initial exchange. This independently
establishes activation and an original boss attack, not a damaging
hit or victory.

Actual F9 f57 asked LOAD LAST SAVED POINT, original second F9
source583–588 initiated quickload, reloaded the same map594/609/610,
ACK642–643, avatar645, HUD653, and restored original sky657 and
stats663. f65 PROGRESS RESTORED and f73 returned Duke to the initial
roof with health100/pistol25. This is original same-session automatic
checkpoint restoration, not named campaign cold restore.

Fresh Ctrl+Right twice crossed the roof gap f76/f80. At f80 actual
airborne Duke was right of the boss with health85 and the red -15
indicator; f83 Duke settled on the roof. Actual Left+Alt then
independent fresh Alt cycles f86/f89/f93/f101/f113 used ammunition
25→20. Same encounter, no further restore or map change: green
boss-bar scan length (maximum continuous green span within the
known HUD region) measured 460 pixels f86, 455 f89, 451 f93,
446 f103 and 442 f113. Actual target remained visible, crouched then
raised; the original defensive duck can reject damage. This is
positive **native boss damage** evidence, not exact per-shot HP
reconstruction, no death/drop/result or destination reached.
Independent all 26 captures through f117 status3, presents=attempts,
GL0. Minimum sampled free physical pages3185 (12.441 MiB headroom,
51.559 MiB occupied); the earlier whole-memory census is not a
combat-phase owner attribution, and review-held time is not FPS.

At f119/120 Duke reached the same roof immediately adjacent to the
boss with health85/pistol20. A subsequent host command mistakenly
used an unsupported key label and the strict host runner terminated
before sending that key edge. This is an operator-side input error,
not game failure, and does not establish a kick, Quit, defeat or
cold save. The correct documented QMP USB keyboard key is `spc`.
A fresh isolated test can exercise the genuine kick route; the
original normal encounter has 500 HP and the pistol projectile
causes five damage; the 25 fresh rounds can remove at most 125 HP.
The only authored map pickup is a large health item inside the
carriage. Genuine accumulated campaign equipment or ordinary kicks
are needed for defeat; standing kick has base 15 damage and limited
reach, with original defensive immunity retained. No artificial
ammunition or progression is permitted.

#### Fresh repeat: actual no-ammo boss kick damage

A fresh second native encounter from identical original diagnostic
build again showed the full 460-pixel boss bar at f26 and roof start
health100/pistol25. Genuine Ctrl+Right traversed the roof gap at
f29/f33, player health85 and full boss bar, then landed f36.
Original Ctrl+Left/Left and correctly encoded ordinary `spc` HID
edges were delivered in subsequent close-range trials. Not every
kick or attempt hit; full bar retained through f67. At f67 Duke
stood in close proximity facing the boss. An independent fresh
Space press/release followed by neutral produced f72: green boss
bar **446 pixels vs 460**, consistent with original 15-point
kick damage, while pistol ammunition remained25 and health85.
No Alt/fire edge occurred in this fresh run. This proves native
no-ammo boss melee damage at this observation, not a full victory.
The run ended by deliberate host stop while held, not normal Quit.
For a separate eventual defeat test, the original E02P03_A02 Gatoroid
has authored ammo crates near the lower left wall and more ammo
on the upper route; legitimate crate release and pickup must precede
any claim of sufficient starting inventory.

### Gatoroid boss supply route, damage and ordinary recovery

A separate original-supported normal-difficulty E02P03_A02 isolated
scenario used XBE e88e9e9b2437dea212c3b719fa71b693284104fc4fa41a05c6cbea216594b37b,
disc f5ebbda056b3f027599b818db8961752f2c90565785c4c2ad6ce1e5db4d08c73.
Native original world load531/alloc532, ACK561–562/avatar565/HUD573.
f26/41 real letterboxed boss introduction; ordinary Space skip f50
revealed the full boss bar and health100/pistol25. The normal 450-HP
boss requires 90 five-point pistol hits; the starting inventory is
insufficient without legitimate supplies.

After genuine right ramp movement f66 and a series of original jump
inputs across the boss f72/76/80, actual Left reached the three
stacked lower-left crates f84. They were intact at f91. During
ordinary close combat, four crouched pistol shots f108, all three
crates were destroyed and three distinct ammunition items appeared.
Original boss contact can also destroy crates; this is observed
destruction during authentic combat, not sole causal attribution
to the four bullets. Actual Left f112 gave **three visible 50 AMMO
notifications, pistol21→171** and health78. f115 original Nuke
pickup increased Nuke0→1. Original boss bar 460→450 pixels across
this episode; no defeat. Original F5 at f137 explicitly refused
CANNOT QUICK SAVE NOW. This map's authored recordable:false setting
intends the refusal; do not modify it to preserve diagnostic ammo.

The subsequent battle interval reached black f158 with HUD restored
to health100/pistol25/Nuke0. Original source same-map reattachment,
sky647/stats653 restored, ACK656 and saves657–659 confirmed actual
in-game recovery; entry/frame sequence remained continuous. No
machine reset or definite death pose was observed. Whole-memory
sample f144: free1929p, 56.465 MiB occupied; no owner-level leak
claim. f181 showed the same boss active again.

Repeat in that restored encounter: ordinary jump across the boss
f191/195 and Left f199 reached the same three intact crates. Genuine
short crouch firing f208 two broken and f217 all broken, with three
separate visible drops. Actual pickup f221 again gave three visible
50 AMMO notifications and pistol21→171. Subsequent genuine firing
from alternating sides used pistol171→160, left boss bar 429 pixels
from original full460 at f199/f221. Actual original Nuke reward
collected f253 (HUD1), HP24; f263 health8. These are positive
repeated crate breaking, substantial ammunition acquisition and
real boss damage/threshold reward in the original flow. Deliberate
host stop while held f263, not game Quit, no defeat, exit or
campaign credit. The original map permits neither manual midboss
quicksave nor artificial inventory. Continue independent original
control/health route tests rather than changing authored difficulty
or damage behavior. All cited display captures were status3,
presents=attempts, GL0. Review-held timing is not hardware FPS.

### E08P02_A01 captive route, initial native attempt

Original-supported isolated fresh map build (stock480) independently
matched all 68 original link inputs, 198 constructor pointers and
all original identities other than the expected readonly entry
literal. XBE 6624ac07e93974006820f98f1c7cf17cf34bcb5ae8ae7883a5a89b9608ef2f75,
ISO 989fbfc772110d2ffdbdf96caedca0525e0d69ccc7462b3062bfef9ca5d61029.
Actual source loaded538/alloc539, ACK569–570, avatar572, HUD580–581,
sky587. Original supplied SecurityMech3 rocket shader has a
misspelled ColorMod keyword. Independent read-only comparison of
the authorized installed and staged exact named shader confirmed
identical 361 ASCII bytes, CRC818b9382, SHA256
7cf04264907df207a6db15e02b71ee660e1cd0f21f73557cb1d38fc4b776e68e.
Original case-insensitive parser grammar and its line-accounting
explain token warnings531–532; it continues as observed in
source533 onward. Selected effective parser and text tokenization
owners retain the original grammar/error path. No asset correction
or parser change was made; these warnings were not shown to prevent
actual normal map creation or control.

f26 actual health100/pistol25 on a cyan-edged starting platform,
hovering enemy to the left, PROGRESS SAVED. Two genuine Alt shots
f32 ammo23 and HP40; Ctrl+Left f35 visible airborne movement,
then actual Left f37 HP10. Initial hover enemy is dangerous; don't
replay stationary firing while exposed. Actual F9 invoked original
quickload597 and loaded original modal script598–599, but the last
completed display f38 retained gameplay without the dialog visible.
The active host waited the ordinary bounded frame deadline and
received no new completed display; a second genuine F9 edge was
delivered without a subsequent source receipt or actual restored
frame before deliberate host stop. This is a real incomplete
diagnostic recovery attempt, not proof of a particular game-side
hang owner, successful restore, or a machine reset. Source
shader warnings are separate and not established causal. Continue
a fresh original entry with a different legitimate movement route.
At f35 sampled free2446 pages, no settled whole census attribution;
GL0 completed, review-held non-timing evidence. No lift boarding,
upper arrival, captive opening or bomb credit claimed yet.

#### E08 fresh second approach: lower-floor arrival and save

Same exact original-supported E08 build, separate fresh profile.
At f25 full health100/pistol25 on the initial cyan platform;
immediate genuine Ctrl+Left f28 visibly airborne past the hovering
enemy, health70. Additional ordinary movement and one shot f31
landed near the left platform edge, HP70/pistol24. A further actual
jump while the lift was not aligned f35–42 missed the moving decks
and fell between them. **f48 genuine distinct lower-floor arrival**
with health70 and pistol24; real Right f50 and stable footing f54.
Actual F5 and neutral f59 visibly PROGRESS SAVED. This is internal
isolated original save evidence; transient source-ring save
receipt was not independently retained due batched capture.
No cold named save or successful F9 claimed for this new epoch.

Original lower geometry has a separate central vertical platform
and horizontal moving decks; the currently visible overhead deck
appeared above the lower floor and is not established as the
ascending lift. Genuine Left f63 encountered a lower enemy.
Actual short crouch shots f73/f83 reduced pistol24→19; health40
after a real −30 indicator, opposing actors remain present.
No positive lift boarding/ascending support, upper floor,
captive opening or bomb-defuse reward yet. The initial miss was
not a demonstrated geometry defect. Next use actual visibly
aligned platform timing, not a blind jump, or try the source
supported alternative lower platform route. Preserve the original
authored gravity, collision and interaction checks.

#### E08 fresh third approach: moving-platform mantle, ride and restore frontier

Same exact original fresh E08 diagnostic. Actual f25 spawn, real
Ctrl+Left f28 passed over hover enemy, HP70/pistol25. Subsequent
genuine Space and Ctrl+Left+Alt f32 moved to airborne left approach,
HP70/ammo24; Left f34 missed the high deck and player fell below it.
At f42 an actual dangling pose appeared under a green moving deck.
Fresh ordinary Up make/break, then f46 showed the player climbing
above that same deck, f49 standing upright on its top. Neutral
f57/f65 and f71 retained Duke upright on the same green deck as it
moved left and back right relative to fixed wall/window landmarks,
with HP70/ammo24 unchanged. Independent review corroborated
**authentic platform boarding, mantle and horizontal transport**.
The route is not an established vertical lift or upper-floor landing.

Ordinary F5 produced f74 PROGRESS SAVED; source600 quicksave,
601 screenshot request, explicit 602 could not create
state/game_cur.bmp, actual map and sky saves603–604 and original
64-row callback605. This is a genuine internal checkpoint request
and execution through original source, with a named-thumbnail
file creation error; no named durable save claim. Fresh Left f75
stepped off the moving deck, Ctrl+Right f76 fell below it. Ordinary
F9 f78 displayed the actual original confirmation modal; a second
real F9 source613–615 accepted the dialog and 617–620 entered
same-map restoration from the actual saved file. Original volumes
621–642 loaded and projectile scripts through649. The last
completed frame f80 was GL0 and 1326p available. No subsequent
restored-world allocation receipt, connection ACK or completed
frame was observed during a bounded active wait; deliberate host
stop, no normal Quit, no successful reload. This is a later
restore frontier than the earlier unrendered F9 modal, not proof
of a particular allocator, shader or other source defect. Last
whole/cache observations are stale for the restore; no allocation
failure proved. All 18 retained actual captures completed with GL0,
and all 17 review pauses were resumed before the host stop.
The original capsule interaction remains unverified; keep
unrelated work progressing and do not bypass original predicates.

### E04P02_A02 second fresh approach: actual captive rescue, repeat and restore PASS

Same exact original-supported isolated map XBE
393cd46fbb9ef0e39dadcda69370d548b993e31216cfb716e126427e13dd95a3,
ISO ef0970ef370454be9ea7a137964bfe82ebc111eba3f6966c8776517dfd76a201,
separate fresh profile. Actual initial source ACK597–598, avatar600,
HUD608–609, f21 normal control. Original middle Roachoid is absent
after genuine crouched/standing shots, f64 HP100/ammo18; f71
approaches second central stairs. After ordinary alignment and Up,
f115 automatic approach, f125 actual climb, f135 landed; real
Left f140 reached upper catwalk/upward side stairs. Original upper
Roachoid advanced near pillar f143, real shots f153/163/173; f183
enemy absent, green +10 popup, HP103/ammo9. Left along actual track
f188–192, f193 original +50 ammo to59, health100.

Earlier f192–208 approached the closed capsule but only produced
upward gun aim: 2D apparent overlap does not establish eligibility.
Read-only original track review accounts for the cubic control
segments, not a straight endpoint. The closest authored horizontal
locus is about48.17 units away, on the curved approach slightly
before its end; strict original 3D distance squared <3600 and
grounded avatar still govern activation. Actual source item
interaction (player_state_3.cpp:365–374) intentionally accepts held
Up without an old-input edge gate, unlike manual switches and
teleports; no Look or Down. That behavior was used with genuine
ordinary input, not an injected destination or state.

Actual Up+Right f211 took Duke just to the right of the captive;
Up+Left f214 approached, f216 **bright original green triangular
hint**, separate from medical cross. Released lateral input and
held only Up through f219; triangle remained, gun lowered,
upright pose. Five neutral completed frames later f224 original
close camera, woman physically released from her capsule, explicit
**BOMB DEFUSED, green +20**, yellow bomb indicator active, actual
HUD119 after original over-max health decay, pistol59/Nuke0
unchanged. f234 camera back to ordinary view, independent standing
released woman beside Duke, health112. Fresh Up f240 caused
another genuine close-camera interaction f248; no second defuse or
+20 displayed, HP108→103→100 at f260, same active bomb indicator.
Original babe_e rescue_state==0 guard controls reward, while
subsequent interaction can still re-emit authored camera pin.
This is independent observed no duplicate reward on that repeat;
the HUD indicator is Boolean, not a numeric count assertion.

Post-rescue F5 f264 original PROGRESS SAVED at settled pose.
Actual Right f268 moved to adjacent catwalk; two-step F9 f272
visible confirmation and f274 dismissed. f280 actual PROGRESS
RESTORED black transitional frame; f288 actual original restored
catwalk, woman remains free beside Duke, active bomb indication,
HP100/pistol59. Genuine further Right f292–298 traversed around
pillar with unchanged HUD. Actual original source after restore:
connecting718, existing-avatar attachment720, camera721, HUD729,
accept730 and ACK732. Earlier save/restore transient serials were
not retained by the bounded source ring; actual UI and new
connection independently establish same-session persistence.
No named cold-resume or ordered campaign claim. Deliberate host
stop at held f307, not ordinary Quit.

All79 actual recorded frame sidecars valid status3/GL0 with
completed=attempted; review waits not timing eligible. Actual
completed free pages f224–268 1299, f272/274 1169, f280 536,
f288 371 (62.551 MiB occupied of64 MiB), f298 411/f307 413.
This is real serious post-restore RAM pressure in this isolated
480p case, not an established allocation owner, leak or general
minimum. Further independent census attribution needed, no
lower-quality change or speculative memory release. Rescue,
original authored camera, defuse, repeat and ordinary same-session
restore/control are positively verified; other rescues, red-key
locks and full campaign remain independent pending tests.

Independent post-restore census adds a more severe transient:
valid whole seq10/sample5 f275, before=after64 available pages,
**63.750 MiB occupied / 256 KiB free**, during actual original
same-map restore. CRT footprint31,072,256 B (arena29,097,848,
mapped1,974,408), used30,987,864, free84,392 (top17,792),
126 free chunks, VM committed53,305,344; stack611/image1314.
This valid sampled heap is predominantly allocator-used, not
multi-MiB interior free fragmentation. There is no matched
pre-restore census (only f0, f275), so exact live old/new owner
overlap versus retained capacity remains unproved. Completed
f288 and f307 subsequently recovered to371/413 pages free.

Valid late cache (f297/299/304) shows37 slabs, 9472 slots,
4631 used, named GPU physical2,686,976→2,678,784 B; strict
eligible0 and tiny cold/releasable sets only. Audio late valid
worker split logical shared referenced1,918,364→2,154,908 B,
encoded2,498,105→2,539,407 B, ring196,608 unchanged, eligible0;
these overlap allocator accounting, not separate physical deltas.
The late pool page counter is live but logical owner receipt
invalid/stale; no attribution or held receipt change. None of
these establish a new safely disposable >=0.5 MiB owner. Review
held intervals exclude672.524 host seconds; neither render
capture progress nor the census establishes physical 30 FPS.

### E06P03_A01 initial independent access/interaction attempt

Original-supported fresh isolated map candidate,
XBE 19d4da81708134915a97df5b03104e626e10653731e8baf11ae7d83432e070e8,
ISO 59af968ab5686fc1b86c0396c7901f63bff85d332548abe348ef5f4d9326e0b3.
Exact original readonly map argument added; ordinary link
inputs retained, original 88 kernel imports and 198 constructors.
Source loaded553/alloc554, HUD599–600 and f21 actual gameplay
HP100/ammo25 in lower lobby. Real Right f23 under elevated red
key, Ctrl f25 and Ctrl+Left f27 genuine jump but key remains,
f29 grounded near original lobby. No positive key or claim it is
unreachable by the original jump.

Real lower-lane movement f34/f38 visible ladder; f40 actual Pig2
approach. Genuine crouch/standing weapons f50/60 reduced
ammo25→20, HP88, f62 enemy down, green +6 HP94 and dropped ammo.
Actual f89 explicit +50 AMMO and HUD70. Genuine f97/103/113
shots ammo70→65, two normal barrels intact before, both absent at
f113 with visible Nuke pickup and active Gloppoid projectiles.
Actual Right f115/118 and Ctrl+Right f121 did not progress past
pillar toward Nuke. Nuke remains uncollected. This isn't proof
of a collision or authored door defect; source route remains
to be independently checked. Genuine Left f125/128 returned
toward ladder. Multiple actual Up approaches f62–82 did not
show grip or rising feet; f67 close to right rail, then excess
movement overshot. Original ladder predicate requires actual
head overlap and accepts held Up. No ladder ascent yet.

At f128 operator attempted review hold while a Right+Up key
was still held. Host review helper explicitly rejected this
unsafe review state (original guard requires unheld known
running guest), released both keys and ended host run. This
was an operator harness error, not a game-side failure or
normal game Quit; no guard change. Last valid actual gameplay
HP94/pistol65/Nuke0. No red key, lock, captive, forcefield
crossing or ordered campaign claim. Next source-route and
genuine controlled access tests remain independent.

### E02P02_A03_R01 source route clarification before fresh retry

Read-only authored metadata and original shared class review:
the initial upper-track normal Gatoroid2 has 25HP and original
pistol damage5/hit, so five actual effective hits required
(not five attempted trigger pulls). Start red doors at right,
ordinary Left toward guard is the advancing direction. Original
grounded crouch can prevent one enemy jump-kick eligibility
path but not all ranged damage. If the enemy changes sides,
turn after visually confirmed landing. Prior R2 f79 airborne
actor was the guard, not established airborne Duke; f114
player death. Do not relabel that prior run.

The initially inactive switch1 is original type6 automatic-once,
activated by the guard's actual dead output. It then accepts
ordinary eligible contact on upper lane, not a mandatory manual
Up. Original timers 1.3,1.8,2.2 source seconds drive car/obstacle,
upper Pig/hazard activation, bridge breaking respectively.
Authored area_damage1 has damage_type1, damage1000 and pulse0.05
when active, so stay out until actual safe passage, not an
assumed harmless obstacle. Lower switch7 is also type6 auto once,
timer4 2.0 seconds requests Gatoroid3 with two Nuke drops and
blue key. Actual guard death, switch response, bridge, lower
contact/timed spawn, enemy defeat, key collection and vent
exit each require separate evidence. Authored exit destination
e02p02_a03:vent; not an observed parent transition yet.

#### Third original pressure-room attempt: guard and timed chain PASS

Exact same original stock480 E02P02_A03_R01 diagnostic,
XBE 791b35a72f6eadecaeeb2c7114d57abc7839c66f4f3cd04095037e58f9609d09,
ISO 862c0952fc2ce93a6cf0ff68625298ae79768fc457b904cc323fa5d238a5c88b,
fresh legitimate profile. f21 upper original start HP100/25.
Early genuine crouch/Alt f29 pistol22, f37 pistol20, actual
guard leap over Duke; f40 HP80. Genuine Right/Space/Alt,
f46 pistol19; f50–58 guard repeatedly airborne but Duke
HP80. Waited for actual same-floor guard f61, standing
real repeated Alt f69 actual ammo16. f71 guard down on
ground, its original bullet item airborne, actual HP72
after separate damage and green reward. f74 guard corpse
and blue linked flash on left, genuine Right toward drop;
f76 original car/new linked Pig appeared left. f80 actual
explosive aftermath, Pig no longer standing and front
raised edge/parapet broken; actual **+50 AMMO** pistol16→66,
HP72 throughout f76–94. This is genuine first guard
defeat, auto-trigger and linked car/Pig/destructible-edge
chain via original behavior. The exact timer state values
were source-reviewed, not sampled in actual execution.
The actual source script lbullet609 corroborates drop.
The visible broken edge is not proof the entire floor fell.

The original active upper damage volume has no authored
deactivation signal (timer2 emits 1, timer's own auto stop
does not send 0), so waiting cannot be assumed to disable
the hazard. Attempted real Left f89–94 along upper route
toward the aftermath, HP72 through f94; f95 Duke no longer
visible, f99 vivid HP0 and debris. No independently visible
lower support. This is actual death, consistent with the
authored lethal danger but exact responsible source damage
owner not measured. Same-map original reload655/656,
disconnect657/658, spawn/connection ACK674/675, avatar677,
HUD682 and restored sky686/687. f135 actual original spawn
again with HP100/ammo25 and living original guard, not
a successful room exit. Deliberate host stop held f135;
all26 actual captures complete GL0, observed completed
minimum1435 free pages. Lower pressure spawn, blue key and
vent passage remain open; don't replay blind advance through
the active hazard or infer completion from script preload.

### E07P03_A01 ordinary Nuke/ammo pickup and red-key route

Fresh original-supported stock480 scenario, exact XBE
3b68f0c50f51f400589abb80f9c7ed3f8f244714c1924d2ef91902677690dd94,
ISO 4c55d350a1b0b99e6721fcc4671c65772cba13070a15c216aaaac31df5a97697.
Source load611/612, ACK642–644, avatar/camera645–648,
HUD653/654 and sky660. Actual f21 upper walkway HP100/25.
Genuine Right f24/27/29, actual NUKE popup f29 and HUD1.
Crouch pistol f39/49/59/69, standing pistol f79; first
Pig disappears, f81 +7 health from80 to87, f83 actual
+50 AMMO pistol14→64. Independent receipt review confirms
live original popup and completed native frames. Later pistol61,
HP87, Nuke1. Genuine later motion descends to lower rear
walkway; red card physically visible beyond diagonal stairs
(f101/104/108/140), distinct from round foreground lever.
Repeated Left and Left+Space slide did not reach it.
Visible green footprints and arrow f93/95 and f166
did not establish automatic depth transfer: f166 Duke
already right of ramp center, f183 with fresh Up and
neutral remains behind foreground pipe. Source ordinary
auto-type0 requires actual eligibility/grounded overlap and
fresh Up (fresh Down only for camera-facing route), not
merely a still-fading hint. State4 auto travel must complete
before lateral inputs. Source-supported alternate
track_cranetrans rear→foreground, lever switch6, stop-at-
waypoint lift and adjacent auto_track2 remain unverified.
Neither transfer, lever/mover activation nor red card contact
is claimed. Deliberate host stop from held f183, not normal
Quit. This diagnostic is not ordered campaign acceptance.

### E02P02_A03 parent blue-keyhole denial test (entry only)

Independent original-supported stock480 direct map build:
XBE 59bb28379c54c64ae868743074536767f06b824f1ba1db4887a4545ce7873347,
ISO 61ea27cdcc8ac45217fbe09dd933e1c74c9797b5e662856439ad5d125fb1d147.
Same exact baseline links and original map selection only.
Fresh profile actual map source506–526, all seven volume
paths report data present. Request/connection548–553,
ACK556–558, avatar/camera561, HUD569/570. f24 genuine
start door HP100 pistol25 Nuke0/keys empty. Right f27–30
descends into crate shelving, one living armed Gatoroid
visible to right. Alt f37 actual pistol25→24, HP100;
no proven effective hit or crate pickup. Host diagnostic
operator provided invalid multi-key delimiter and runner
correctly rejected it before input, terminating R1.
Not a game crash or gameplay failure. No lock denial yet.
Original authored track1 advances Right, first guard
and crates ahead; actual lock near far end requires
matching blue key and defused-bomb threshold. Genuine
keyhole hint/explicit denial and unchanged active field
required; no inference from mere source preload.

### E02P03_A02 Gatoroid boss: next genuine defeat attempt

Original source review: normal GatoroidB is subtype3,
450 health, inherited ranged4/melee16, reward100,
attack interval0.3. Dormant until original cinematic
cmp3 activates it. `monst_gatoroid.cpp:856–865` passes
positive ordinary damage to `monst_base_e:1320–1367`,
and a hit interrupts airborne kick anim42–44 velocities.
No independently authored invulnerable stage found.
Original horizontal two-gun bursts and height-mismatch
jump-kick behavior demand actual same-height aim, evade
descending body rather than repeatedly tank its contact.
Pistol base damage5 means up to 90 effective hits absent
other weapons, not 90 attempted presses. Prior real bar
decrease and threshold Nuke drop prove damage, not victory.
Three original breakable crates supply +50 ammo apiece;
two authored lower balcony health items +10 and upper
landing +100, with five upper large-bullet pickups.
Actual upper ladder traversal remains unverified. Source
legitimate stationary Space kick15, swept airborne
contact may double; incoming damage resets combo history.
Any actual melee damage needs visible hit and bar delta.
Prior player death reset arena/ACK; refused F5 while not
recordable. Do not infer checkpoint or victory from death.
Original defeat output runs script_entity2→cmp5, breaks
previously nonbreakable right panel with gibs/explosion.
After actual defeat and open panel, ordinary Right through
ramp then lower area_switch_end triggers end_part1. Actual
result screen, genuine Continue and original e03p01_a01
load/ACK/avatar/control required for scoped part transition;
bar removal alone is not sufficient. This is source guidance,
not an additional actual victory or campaign receipt.

#### Fresh R2 ordinary reverse door traversal

Same exact XBE and original blank profile. f24 native start
HP100/pistol25, Right f30 under shelf; genuine right+Alt
f34 ammo24/HP85, Ctrl+Right+Alt f38 HP70, no additional
shot observed; Left retreat f42 HP55 and original doorway;
f45 behind open red door. f50 actual LOADING with HUD55/24,
f58/62/66 visible outdoor brick building and truck at same
open red leaves, preserved HUD55/24/Nuke0. Source697–700
actual saves e02_stats/e02p02_a02/e02p02_a03, HUD705,
e02_sky alloc706–711 checking current e02p02_a02.
Independently reviewed, genuine reverse ordinary door/
world traversal. Intermediate ring serial577–696 was not
retained; no exact destination ACK claim. f68 actual
fresh Right movement and f76 camera pans beside building;
actual return to A03 not established. Captured available
pages f24 3294, f50 2088, f58 364, f62/66 300 (1.17MiB
free), f68 332; so even this transition has serious dynamic
headroom cost, owner/cause not established. No keyhole/
crate pickup or guard defeat in this attempt; no campaign
receipt or performance claim.

#### R2 genuine return completes ordinary two-way traversal

After f76 fade, ordinary neutral release (no additional
movement/inputs) produced source713–738 original A03
restored from saved file,739–741 A02 disconnect,
761–766 original A03 connection(existing avatar) and ACK,
767–770 camera,771–775 original save,780 HUD,781–785
e02_stats restored. f84 black PROGRESS SAVED/HUD, f111
actual original indoor doorway with preserved HP55/pistol24/
Nuke0. Fresh paired Right f113 visibly moves onto stairs.
Thus original A03→A02→A03 actual door roundtrip and
returned player control passed. Isolated scenario scoped
only, not formal ordered campaign credit. Guard defeat,
keyhole denial, crate pickup not achieved. Held host stop
f113, no normal Quit; all16 completed captures GL0,
minimum300 available pages, f111/113 1028p free.

Actual whole-memory f59 on A02: 364/16384 free,
CRT32,555,008 = used30,551,336 + internal free2,003,672
(arena25,952,120/mapped6,602,888). No matched whole
sample before/after the roundtrip. Display available
f62/66 300→f111/113 1028 (+728 pages returned), still
59.98MiB occupied, above 50MiB target. Source cache f65
29 slabs/7424 cap, 5456 used,153 textures/2,248,704 GPU.
During actual return f78/80 used6706/6817 with same cap;
f96 2476 used (4341 slots retired from observed peak),
same retained capacity; 221 live textures/2,002,944 GPU,
9 presently eligible cold textures106,496 bytes. Evidence
of substantial retirement, not monotonic leak proof or
permission to discard live source. No new default memory
policy from these sparse receipts.

### E05P01_A02 manual switch and vertical platform roundtrip PASS

Fresh original-supported stock480 diagnostic:
XBE 84c8939fce4e1dc83c02256bc8a98ac32e79e28af757e9aa885c8c3c2a57bb17,
ISO 8b52c8369788ddceadb217fc6ea70f97362de1af98cf17a8734e9dfe6fe892db.
Exact source604/605 load/allocate,627–637 connection,
ACK/avatar,640 camera,648/649 HUD,650–655 stats.
f23 original high OBEY walkway HP100/pistol25/Nuke0.
Genuine Right f25–28, blue button near deck; actual
fresh Up f35 green eligibility, Duke centered on deck;
second genuine Up f36 then neutral f38 lift moves
down relative fixed OBEY wall/player carried; f44/48
actual lower deck and original "FOLLOW THE LITTLE BLUE
LIGHTS." HP100. Genuine Right f49–51 off lower deck,
Left f53/57 back at blue deck with green hint. Fresh
Up f57–67 and neutral f72 actual ascent and return to
high OBEY walkway. −12 observed during ascent HP88,
not attributed to exact damage owner. Genuine Right
f74–77 advances off returned lift. Independent visual
and source review confirms original manual switch,
moving platform carry, lowered arrival, returned high
arrival, and post-return control. No forced movement.

Second adjacent upper red lever is distinct from blue
platform switch. Fresh Up f77–83 produced explicit
original help "THIS PLATFORM TAKES YOU TO THE YELLOW
EXIT DOOR" with Duke on angled deck before huge slatted
wall. Source mover_adv3 child area_switch3 (manual)
activates its original mover/voice output; separate
red area_switch18 not independently activated. Actual
change from earlier high blue deck to angled deck is
observed. f108 similar slatted wall/deck, guard left,
HP64; genuine Alt f111 ammo25→24 and HP52, no proven
guard hit. No confirmed final horizontal endpoint,
yellow door contact, or key pickup. Deliberate host
stop f111; all24 complete native captures GL0, min1429
free pages. Independent interaction acceptance only,
not formal ordered campaign or performance evidence.

### E06P01_A04 loose yellow key: entry and upper walkway only

Fresh stock480 original-supported scenario:
XBE 93d697a7b8e6605a56ad142a702dac9d9a236d9607e6dadff3776cdee53d61fb,
ISO dc322bcbde28a06a4744b376cc5f3d2f2d7995df6201b62348948bf6810a5ae2.
Original source604/605 ACK,607 avatar,615/616 HUD.
f31 original upper grating/return red door, HP100/25.
Right f33–35 moves camera to tall gray container stack;
Duke occluded f35–42. Actual lower guard is distinct.
Left f44–49 returns visible Duke to upper deck, not
lower arrival. Right+Ctrl f52 and Right f55 again
occluded; fresh Down f60 did not establish any lower
arrival, popup or HUD key change. Source original loose
yellow key x736/y1252/z−600 is just forward and below
initial x622/y1489/z−600; no authored nearby breakable
or switch requirement. Actual safe geometry/clearance
still unverified; stationary camera is not collision proof.
No blind firing at metal stack. Deliberate host stop
f60, all15 completed GL0, min2174 pages. HP100/25/Nuke0
and no keys throughout. No key acceptance or game fault.

### E03P01_A03_R01 gap jump, ammunition and perpendicular ladder PASS

Fresh original stock480 direct-map scenario:
XBE 8d3cfc6afb56ecc7b006fe1ab6a4d11432479886e23b4dba5b988b2b93ca813c,
ISO aa89846c3524038411394fbe20d4bb2b80aba3fd167c683c3d345fec5ff977fc.
f24 original lower brick corridor beside green return
door, HP100/pistol25/Nuke0; Femech overhead. Genuine
Left f26/29 reaches near ladder shaft rim, then Ctrl+Left
f31 actual airborne crossing to opposite ledge.
f33 real 50 AMMO popup pistol25→75, HP100 unchanged.
f34/36/38 upright behind arch post with +100 health ahead;
sustained Left f42 running but no confirmed clearance,
Space+Left f44/47 low slide-like pose no passage.
No health collection or key proof.
f53 genuine movement across ledge to top shaft;
held Up f55 falling/aim pose, subsequent Up f58 actual
hands and feet aligned to perpendicular ladder. Up
f62 higher rung, Down f65/67 controlled lower rung
followed by stable neutral grip, Up f75 upward return
near top. Exact original ladder12 type0 perpendicular,
top_type0 Stop; source state5 alignment→state6 held
Up/Down original movement, no forced state. Genuine
Ctrl+Left f79 leaves ladder to left upper landing,
f82 upright grounded at same shelf HP100/pistol75.
Independent review confirms actual gap jump, ammo
pickup, grip, climb, short descend/ascend and dismount.
Not a complete ladder variant suite. Lower authored
moving hazard at y−448 and area hazard y−528 not
entered; yellow key is farther along opposite upper
corridor. No lower passage, key or return credit.
Deliberate host stop f82; all22 completed native captures
GL0, minimum1458 free pages.

### E04P01_A03 yellow lock denial: water-step and fence approach

Fresh original-supported stock480 direct map:
XBE ef3675f318ced995b1b0d68149a6993850e15abab24ca10f4f8f590242c0e5bd,
ISO 15bcc4f9d2d1d6f02cebc1520307980b7b383fedef2c535197706c3b56bba8ef.
Actual source599/600 loaded/allocated, ACK629/630,
avatar632, HUD640, stats649. f24 actual flooded tunnel
HP100/pistol25/Nuke0. Left f28–35 at rim; Ctrl+Left
f38 and neutral f41 visibly steps/crosses onto foreground
pavement. Yellow field/lock visible on separate rear
lane. Actual Left f47 brings green footprints and arrow
into view at fence opening, living Pig beside Duke.
Fresh Alt f52 actual muzzle and pistol25→24.
Subsequent repeated ordinary fire/crouch attempts no
further ammo decrement; actual −12 hits HP100→88→76→64→52.
No verified player hit or defeat. Ctrl+Left f83/85
airborne near green cue, f87 same foreground pavement.
Left f89 and fresh Up f95 still foreground, HP40,
ammo24, enemy alive. No depth transfer or actual keyhole
denial, no claim input or geometry defect. Deliberate
host stop f95; 19 actual completed frames GL0, minimum
1581 available pages. Original rear-lane route and
keyhole denial conditions source-reviewed but not executed.

### E08P01_A02_R01 R1: actual electric corridor and health pickup

Fresh original-supported stock480 normal diagnostic:
XBE e236677f484f2ba4ca4c4b5174026939692eac9398cbf2b1f88fe39025f52631,
ISO 6d2825d8e873d20b6126d505df80ca8efb9194355243354c31d5dad7f9a766c4.
Source569 map allocation,598/599 ACK,601 avatar,609 HUD.
f36 original blue chamber HP100/pistol25/Nuke0. Ordinary
Right f38/41/43/46 nearer ramp, then genuine Ctrl+Right
f50 camera passes wall; f54–60 occluded actor. Fresh Up
f66 actually visible Duke on green-lit lower walkway;
Right f69/f72 normal onward control HP100. This proves
genuine passage into electric corridor, not independent
door leaf opening/closing or teleport activation. Genuine
Ctrl+Right f75 actual low-gravity jump below upper deck,
f79 below edge, f82 observed bright effect and −5 HP95;
no exact damage owner attribution. f85 upper enemy and
two green health items on lower shelf. f90 two actual +10
popups and HP113, pistol25/Nuke0 unchanged. Original health
reward and over-cap decay observed; no weapon acquisition
or upper-deck/teleport passage. Host deliberately stopped
f90, 18/18 complete native captures GL0, min1314 pages.
Original five-gun row is beyond high teleporter, separate
diagnostic pending. No full campaign or physical FPS.

### E03P01_A01 original secret gate and Anti-Glopp Ray PASS

Fresh original stock480 direct-map XBE
cf37f1bb627680e4d2553d99ef0c62843cb28e3d2ddcccdbefae5f41deacbf09,
ISO fdde7e7fa738741ee0eb003caa4875c11f14b34372b8093c1cbe655276900f4f.
Original ACK634/635/avatar637/HUD645/646. f24 original
tiled station HP100/pistol25/Nuke0. Genuine top-row key5
before acquisition f29: HUD ROI byte-identical, pistol
selected, unavailable slot remains gray. Source actual
missing-owned weapon rejects request; no popup expected.
Left f32/34 actual +1 PIPEBOMB, now slot2/pipe1; accordion
gate TRANSIT WORKERS ONLY blocks approach. Real Alt f39
pistol25→24, Space f44 then Alt f52 pistol24→23;
gate absent and visible debris after attack. Original
breakable_adv12 active, health24, damage_type1 Any.
Exact final causal hit not separately established.
Actual Left f55/57 traverses prior gate, original
ANTI-GLOPP RAY and YOU FOUND A SECRET AREA! popups,
+5 health text, HP104; slot5 gained, pistol23/pipe1.
Original separate area_secret3. Genuine key5 f63 actual
selected green-canister weapon/model/icon and 50 GLOPP
popup/ammo50. Key1 f69 actual pistol then key5 f75
actual selected Anti-Glopp Ray, ammo50 retained.
Real held Alt f79 non-held shot shows green environmental
illumination/particles, ammo50→5, f83 following release
green effect gone, ammo0. No enemy hit or actual beam
geometry claim; this proves ordinary emission effect,
ammunition consumption and cease. Fresh Alt with empty
Glopp ammo f89 automatically returns to pistol and
pistol23→22, Glopp0; no fake weapon grant. HP100.
Real Right f92/95 exits secret via original destroyed
gate; Left f101 actual same secret room, no repeated
pickup or reward/banner observed, HP100/22/pipe1/Glopp0.
Deliberate host stop f101, all19 actual completed frames
GL0 minimum1357 free pages. Actual new weapon/secret/
destructible gate and selection behavior scope; no enemy
hit/weapon damage, lock/key or ordered campaign claim.


### E01P03_A01_R01 R2: original secret, rifle and temporary shield PASS

Fresh original-supported stock480 scenario, XBE
22ae91016f306fa8cafca84bdc3c84252e0c5f4aaf9373481e61a2b916336a78,
ISO dae17a958bd000ca901b0f0b6f3b4edc4a76d46e0c06ad5a81450b988403330b.
R1 original entry/automatic doorway walk f24→36, actual unavailable
key4 at f41 and Left f48. R1 ended because the host runner rejected a
mistyped key name before issuing the key; not a guest failure.
Fresh R2 same binary and profile: original source564–575 map
connection/ACK/avatar, 578 camera, 583/584 HUD. f31 actual green
front doorway, HP100/pistol25. Real key4 f36 leaves original pistol
selected and slot4 unavailable; f43 real Left approaches intact wall.
Genuine Space kick f49 shows wall fragments; Left f56 actually
enters the new opening, original YOU FOUND A SECRET AREA, ASSAULT
RIFLE, 25 AMMO, +5, FORCEFIELD popups, shared ammo25→50, HP103,
slot4 automatically selected, green shield effect and active bar.
Original breakable_adv1 default Explosive/Melee; actual original
forcefield pickup (not a locked barrier) and area_secret1. Key1 f61
selects pistol; key4 f66 selects rifle again, ammo50 retained.
Right f77 actually passes out of secret to original corridor.
Held Alt f83 visible purple/white muzzle flash and ammo50→26;
release f87 ammo8, muzzle gone, HP100. Upper living Pig remains;
no enemy hit or defeat claim, no exact burst timing claim. f99
actually revisits secret; no duplicate pickup/health/ammo/banner,
HP100/ammo8 and draining shield bar. f107–120 green shield and
low bar remain; f126 actual effect and bar gone while HP100.
Ordinary left/right/Up near return doorway did not prove parent
map return; original green cue observed, no destination ACK.
Red key, shield damage protection and upper route remain pending.
Deliberately stopped f131, 21 submitted native frames GL0 minimum
2618 available pages (53.77 MiB occupied); last2650. This is
isolated interaction evidence, not campaign or performance credit.


### E06P03_A02 Gloppoid boss R1: activation, damage and original supply route

Original-supported stock480 fresh-map diagnostic, XBE
ef18e794195f5c2b59b53bac553c7d1d75f32399e7c994401de91538f45cd462,
ISO cfc83ca530761cf8b9188c986fe48e2b5c51dd6f6653dcf4f6c212eb9266b2aa.
Original map request486/world allocated531/ACK560–561/avatar565/
camera568/HUD573–574/stats world575–580. f28 original elevator
HP100/pistol25; actual Right f34–63 proceeds through upper corridor.
f72–77 holds beneath the upper platform, fresh Up f83 visibly
mantles up, Right f88 settles near three intact crates. Actual
Space kick f95 removes first crate, second f105 releases visible
ammo; Right f110 original 50 AMMO popup, ammo25→75. Third ordinary
kick f117 destroys remaining crate and releases green health item;
Right f122 +100, HP198. Actual Left/descend f129 HP194, then upright
lower arena f133 with previously absent full boss bar. This is the
original activated boss's health bar, not an assumed damage event.
f133/f138 fully settled bar width460 green pixels (x90–549,
rows15–22). f138 green projectiles/pool on arena floor. Actual Alt
f144 ammo75→74 and bar456px; f148 stable456px after release.
Fresh Alt f154 ammo74→73 and bar453px, actual incoming red -20,
HP156. f161 continued Right across upper arena. f167–176 active
boss visibly translucent/then visible, green attacks; fresh Up+Alt
f174 actual upward muzzle and ammo73→72, bar453 unchanged. f183
two red -20 popups HP96, f190 HP76. Genuine Left drops from deck
to lower supply lane f197 HP255; f203 original two +100 popups,
DOUBLE DAMAGE and 250 EGO HIGH, HP251, red pistol icon and power
bar: original Berserk threshold, not proven modified attack damage
or damage immunity. f212 HP224 after incoming damage, f221 HP178,
actual Right+Alt f222 ammo72→71 HP177, boss bar453 unchanged.
Host bounded frame wait released both keys when requested count
did not arrive; a subsequent actual valid f222 was captured, no
native crash claimed. No observed boss defeat or result/exit,
no lower ammunition pickup or rising-water event verified. Source
650 Normal HP, cloak visual state independent of defeated state,
ordinary death triggers enable exit. No ordered campaign credit.

35/35 private native valid status3 display captures GL0. f28 3774
free physical pages (49.26 MiB occupied), f133 2751p, f190 2305p,
f197 1079p, f203 1025p, f212 661p, f221 min630p (61.54 MiB
occupied) and f222 658p. During pre-arena f110–122 cumulative
draws increased 2303/12 completed frames (~192/frame), active
arena f133–161 increased14023/28 (~501/frame), indexed 12103/28.
These are observed workload counts and physical memory samples,
not causal phase timings or leak attribution. Review holds are not
FPS measurements. Host deliberately stopped f222. Original boss
victory, timed hazard, actual damage multiplier and sustained
performance remain open.

Final named non-atomic memory/caches (late publication t592): actual
whole f200, valid seq8/status1, free998 before/after, CRT footprint
25,100,288B = arena21,036,920 + mapped4,063,368; used24,920,728,
internal179,560 including top29,744; process committed47,472,640,
image1314p and stack611p. CRT startup baseline3,670,016B, so growth
includes original world and live activity; not isolated to the
later decline. Cache f221 seq48/status1: 13 slabs, 3328 slots
3156 used, 1229 matching textures, aggregate GPU6,496,256B,
72 strict referenced at1,093,632GPU/3,490,528 source bytes; four
cold total12,288GPU/2,272 source and actual releasable0. Existing
audio receipt separately shows decoded referenced/kept6,672,652B,
eligible0, encoded4,401,478B and rings196,608; earlier decoded
1,559,910B. The 5,112,742-byte logical decoded growth is referenced
and not proof of physical cause or safe retirement. These samples
and aggregates overlap the CRT and differ in time; do not sum them.


### E07P02_A01 R1: blue key seen; native recovery PASS

Original-supported stock480 fresh-map diagnostic XBE
f41234030daea556c6cb5192cd46d33ccd8a8973b5804fc6ddd6787df4385be1,
ISO ab85dfc3ff74f866f129c780ac5b82f1dfdde4cd086195f9ad226400c9303662.
Source map486/allocated576/ACK605–606/avatar608/camera611/HUD616–617.
f340 original steel walkway HP100/pistol25/Nuke0; f343–355 actual
Left toward left red feature, Up f349 aim only. Ctrl f363 visibly
airborne, f368 grounded. Ctrl+Left then fresh Up f376/f384
elevated wall-side pose, consistent with ladder contact but no
independently visible rung or ascent. f396–409 opaque foreground
tower occludes actor. Ordinary RCtrl+Right f414/416 genuine camera
look, neutral f421 returns, X zoom f426/429 remains occluded.
Ctrl+Right f433–436 and Right f445–453 do not prove dismount.
No key, track transfer or keyhole response. Original two-step F9
f458 confirmation, f464 PROGRESS RESTORED fade, f470 same original
walkway and HUD, followed by actual Right f477. Actual elevated
blue key visibly spinning on upper rear alcove, independently
confirmed f483–501, no inventory icon/pickup. Original source
only auto_track1 near left ladder leads to rear track4; foreground
jump f492/495 did not reach key. Actual hostile effect f495,
red -20 f501 HP80 and f509 HP60; Left retreat and Ctrl+Left/Up
f519 elevated wall-side pose, no confirmed ascent. f534 actual
HP0 and black fade; original same-map ACK869–870/avatar872/
camera875/HUD880/stats restored886. f552 actual old walkway and
HP100/pistol25/Nuke0/keys blank restored, genuine Right f557
post-death traversal. Separate manual and natural recovery scoped
PASS; no key/lock/parent route success or fault attribution.

37/37 actual completed native display captures GL0; f340 1946
free pages, f470 1317p, f495 1197p, f509 1194p, f552 min970p
(60.21 MiB occupied) and f557 1108p. Whole f535 named valid905p
(60.46 MiB occupied), CRT29,773,824 = used25,754,216 +
internal4,019,608, mapped2,576,520 and top51,712. Pre-recovery f258
CRT26,890,240 used25,862,936/internal1,027,304; retained footprint
increased while use decreased, different lifecycle/samples, not
a demonstrated leak. Cache f551 25 slabs/6400 slots/3775 used
vs f320 16 slabs/4096 slots/3793 used, retained high-water
capacity; 149 live textures aggregate GPU2,039,808B vs earlier
1,458,176B, four strict cold12,288GPU bytes, current actual
releasable0. No safe new owner retirement established. Deliberate
host stop f557. No campaign or timing credit.

### Gloppoid combined HAL R3 + guarded SDK23 at original 640: partial matched route

Separate original-supported fresh-map diagnostic from the exact combined
ordinary 720-capable profile, with the original config and disposable
4:3 HDD/EEPROM selecting actual 640×480×32. Existing HAL R3 and guarded
SDL23 owners unchanged; no runtime policy promotion. Exact original
HD Makefile7615844e... and all72 ordered link identity digest
9e3e1c27d150c1842d341ec7fe0e57e1d2b62b4b8618252c1e0ecef5d1ba47fe,
combined normal PE/map verified via timestamp-only normalized replay
against existing candidate. Original single supported -map literal only;
map identities32303→32304, same 29 segments/198 constructor pointers,
88 kernel imports, CRT entry, 2MiB stack, mapped image5,156,864B.
Original source a82c8fd6938f10ced16e41803e6f5908c7b1e27b7eebd46e51f3e3685a2207e6
unchanged. Build XBE02effe392af048c3cc06b3d69e7dfb9138ac9e590c638483cfec2f7a8b574870,
ISO aa3085a6921fdcc7667a834450573d87c7ebfd483e15b9b6980bae190ea556ec;
26 other private data files identical to previously qualified combined disc.
Replay existing build_recovered_scenario.py HD dry link with exact
previously qualified HAL R3 substitution as in
build_xbox_sdl_video_size_trial.py (PBKit/index5 and display/index43,
insert HAL at5; then SDL archive index72), compare baseline replay
against previously linked combined candidate, then only change original
entry object with supported map literal and output redirects. Never
weaken exact pins, ctor/import/identity or disc checks.

Actual initial native same mode source477, whole f0 free8270 vs original
stock8213 (+57), image1314→1258 (56 pages) plus kernel pool6→5
(one page); unchanged CRT3,670,016 and stack515. First completed
mode frame actual8570 versus8213 (+357 pages), consistent with
previously measured +300 HAL transfer, but no separate HAL ownership
receipt in this runner. f28 matched elevator HP100/pistol25/Nuke0
combined4085 vs stock3774 (+311p); private pixel comparison
305,060/307,200 exact pixels, mean per-channel difference0.1196,
fixed wall/shaft/HUD equal. Only scoped visual parity.

Actual Right through corridor f48–91, hangs under deck f98 and Up
mantles f104, real crate approach f109. Genuine Space f116/126/138
destroys three crates, 50 AMMO popup f131 HP100/pistol75 and +100
f144 HP198/pistol75. Matched phase headroom f109 3350 vs stock
f88 3114 (+236p); f131 3335 vs f1103098 (+237p); f144 3330
vs f1223094 (+236p). Different route timing and render history,
not universal or causal additive gain. Left f151–158 reached aperture
and held below edge; Down f165 released to right side of cargo arena,
HP189/pistol75, no boss bar. Real Left/Right traversal f171–223
and normal Up/crouch near chain, visibly dormant boss above,
no health bar or genuine boss hits. No activation trigger proven;
no forced activation or claim of regression from this route.
Previous stock encounter had full boss bar after different direct
descent; this arm therefore cannot qualify the heavy active scene
memory or throughput. 31 actual native completed GL0 captures,
minimum2594p (53.87MiB occupied) in this non-active encounter;
deliberate host stop f237. No physical or campaign credit.

### Combined original 640 Gloppoid R2: active boss scope passes

Fresh same exact combined diagnostic XBE/ISO and 640 mode; independent
f0 8270p, image1258/stack515/CRT3,670,016 and first complete f1
8570p replicate R1. Initial long neutral elevator at f693
HP100/pistol25/Nuke0 and 4114 free pages (vs stock f28 3774 and
combined R1 f28 4085, different elapsed history). Named whole
f360/480/600 stable4114p, CRT19,431,424, used18,256,296/internal
1,175,128, mapped1,867,880 and top40,288. Existing cache f640/672
stable 13 slabs3328 slots/3151 used, 166 live textures GPU1,507,328B,
actual eligible18/360,448B, not a general reclaimable guarantee.

Actual Right f715→796 upper corridor; one attempted capture was
rejected by the completed-frame oracle and immediately resumed,
no game-crash inference. f803 Up mantle, f810 three intact crates
3446p; actual kicks f817/827/844, +50 ammo f832 HP100/pistol75,
+100 f844 HP199/75. Actual phase headroom values are not fixed:
first crate break f817 3298p vs stock3110 (+188), +50 f832 3286p
vs stock3098 (+188), +100 f844 3281 vs stock3094 (+187).
R1 corresponding gains236/237p, showing within same binary
dynamic history variation. Actual ordinary Left overshoots
aperture f850/855. Right f858/860/862 crosses back, Left f863
then Down f865 visible drop into shaft, f871 on central chain.
Actual Ctrl+Left f873 detaches there; f877 left-side arena
landing, f882 full green boss bar460px (x90–549, rows15–22),
HP179/75. This validates original automatic activation with genuine
input on the combined profile. f886 real green attacks and -20,
HP156. First Alt f890 actual shot ammo74, f893 settled bar456,
HP130. Second Alt f898 ammo73 and later f905 bar453, HP66.
Original damage/activation parity with prior stock. f912 HP46,
f920 HP6, f927 HP0, boss bar still453, defeat not claimed;
lower health supplies not reached. f937 black fade with restored
HP100/pistol25, f943 actual initial elevator, f949 genuine
Right control through same corridor. Visual original automatic
recovery scope, separate new ACK not present in sampled log.

Actual active-boss full-bar headroom f882 2815p vs stock f133
2751p (+64p, different player health/position); first reduced bar
f893 2602p vs stock f144 2745p (−143p); second reduced bar f905
2559p vs stock f154 2569p (−10p). Not exact matched workload or
causal improvement, and no guaranteed dynamic margin despite
earlier mode/image and pre-arena gains. f905–927 all2559p,
lowest submitted sample (54.00 MiB occupied), prior stock active
lower supply route reached630p, never reached in combined R2.
No valid combined lower supply memory comparison. 34/34 actual
completed submitted frames GL0, post-restored f9433469p vs initial
4114p with changed lifecycle, not proven leak; final f9493463p.
Deliberate host stop. No performance, physical FPS, boss victory
or ordered campaign credit.


### E02P02_A03 R3: original hazard and manual restore; lock still pending

Same original stock480 direct-map image XBE59bb28379c54c64ae868743074536767f06b824f1ba1db4887a4545ce7873347,
ISO61ea27cdcc8ac45217fbe09dd933e1c74c9797b5e662856439ad5d125fb1d147.
Fresh f26 start doorway HP100/pistol25/Nuke0. Right f33 beneath
shelf near green hazard, HP85; Alt f39 ammo24/HP70, Ctrl+Right
f45 same obstacle HP40, Space f51 HP25, Ctrl+Left f56 actual
retreat to stairs HP10. F9 confirmation f61 HP0 coincides with
death, then actual second F9 f69 PROGRESS RESTORED, HP100/25
and actual original start f74. This is manual restore with
concurrent death, no separate automatic-response or ACK claim.
Right f76 approaches stairs; Ctrl+Right f79–81 under original
shelf, f85 Space+Right still blocked, actual Alt f91 and f101
muzzle and sparks near tan crate, ammo25→24→22. HP100 during
these observations; no protection or cause claim. Original
dark Gatoroid remains, crate intact, no damage/defeat/drop,
upper ladder or blue keyhole qualification. Left f107 actually
retreats to door, HP85/ammo22; f110 Loading, genuine A02
parent exterior at f129 with PROGRESS SAVED and retained HP85/22;
ordinary Left f136 proves post-transition control. Original
source776–785 saves/retains both worlds, sky787 checks A02,
791 allocated; the bounded log does not contain destination ACK.
No lock interaction or ordered campaign acceptance.

20/20 completed GL0 private captures; minimum submitted99 free
pages f136. Actual whole f118 separately reached94p (376KiB
free,63.63MiB occupied) after parent transition. f111 whole
1882p CRT26,353,664=used23,348,824+internal3,004,840, vs
f11894p CRT33,013,760=used30,079,256+internal2,934,504.
Different active world/transition phase, footprint +6,660,096B,
arena +2,883,584/mapped +3,776,512B; actual free decline1788p.
No direct cause or leak claim. f128 cache122p,29 slabs7424
slots5466 used,155 live textures aggregate GPU2,768,896B,
one cold4096B and actual releasable0. Existing audio metadata
kept/referenced4,931,298B, eligible0, encoded4,968,668 and
rings196,608, logical overlapping CRT. Do not sum. Deliberate
host stop f136 for severe physical memory pressure, not crash.
This is further evidence that the original 50MiB budget remains
unmet even in stock480. No user screenshot or performance credit.


### E03P02_A02 combined 640 R1: actual upper ladder and captive visible

Exact previously qualified combined HAL R3/guarded SDK23 profile,
original supported -map literal only, same independent 72-input
digest and baseline normalized PE/map replay as Gloppoid, unchanged
198 constructor pointers/29 segments/imports/2MiB stack. XBE
dae15950c27236b25152c14864578c25cc62020bf7e2abd96f546a5215cf1802,
ISO4fe17f72e2084162324a36f8a37a636abba9d90fe516a3d869e18f0f1a918bf1.
Actual 640×480/pitch2560, source578 allocated,607/608 ACK,
611 avatar,614 camera,619/620 HUD,621–626 stats. First free
8569p after mode8269, image1258/stack515. Whole f15 2033p,
CRT29,200,384 used29,143,016/internal57,368, mapped3,117,160,
stack611; f32 cache1724p,12 slabs3072/2719,108 live textures GPU
1,286,144B and actual eligible19/245,760B at that early sample.
Different build/history from older severely low stock E03, no
causal improvement or guaranteed safe retirement inference.

f60 actual subway brick corridor HP100/pistol25/Nuke0, free1724.
Rightf67 to opaque lower partition with original red switch
indicator and living red Femech on opposite room; f72 Right and
f78 fresh Up do not pass, aim only. No actual keyhole cue or
lock denial. Left f85 overshot lower ladder, Right f88 close,
Up f94 drifted back to partition; Left then Down f99 corrected
alignment. Genuine Up f105 grip with feet above floor, Upf115
visible ascent above intermediate striped platform, f127→135
higher actual rungs through upper tiled floor opening.
Ctrl+Right f140 authentic dismount, f142 upright on distinct
upper walkway near second ladder; original intact green captive
pod visibly beyond right wall/barrels, not rescued. Actual upper
Pig guard attacks f150/155 HP88→76, ordinary crouch and Alt
f163 ammo25→24, HP64; no proven enemy hit. Left+Up f166 back
at first upper ladder with guard, Space f172 actual return/fall
to lower lane HP52/24. No second ladder climb or upper-room
transfer/switch/lock/captive confirmation. 24/24 actual
completed GL0 private frames, min1121p (59.62MiB occupied),
f1721229p. Deliberate host stop, no unexpected reset. This
qualifies first ladder ascent, dismount and upper-control
scope but not full route, lock denial or campaign credit.

### Combined original 640 E02P02_A03 ↔ A02 R1: genuine roundtrip

Exact same independently replay-verified combined HAL R3/guarded
SDL23 profile as the preceding E03/Gloppoid diagnostics, with
only original supported map literal changed. All72 ordered inputs
digest9e3e1c27d150c1842d341ec7fe0e57e1d2b62b4b8618252c1e0ecef5d1ba47fe,
32303→32304 sole added identity, same 29 constructor segments/198
pointers/88 kernel imports/2MiB stack and 26 original non-XBE
files identical. XBE43c8a7e83ec3ecf4bb334f7466125dc57f20c2b212545c9e39642e427ab5b611,
ISO b0e76c0fb5928389b5aa7b502ca3d704e4acfc9d756748dfb33045dbeaf0d3a8.
Fresh original config/4:3 settings. Actual mode 640×480/pitch2560
before/after9208→8270, first complete8570 versus stock R2
9152→8214/8214 (+356p; image1314→1258, +56 and remaining +300
post-open). Exact start CRT3,670,016/used3,624,872, kernel pool5,
stack515 both. No separately polled HAL owner receipt here.

Prior stock R2 route reproduced with genuine controls, not
forced frame/state: actual f34 initial indoor HP100/pistol25/
Nuke0, free3602 vs stock f24 3294 (+308); Rightf40 under shelf
HP100/25 free3552 vs stock3246 (+306); Right+Alt f44 actual
ammo24, Right+Ctrl+Alt f48 still blocked; no enemy hit, HP100.
Left f52/55 retreats, one visible -15 HP85, f59 Loading HUD
85/24 free2421. Stock analogous f50 had 55/24,2088p, different
damage history. Actual parent A02 outdoor original brick/paired
red doorway f73 PROGRESS SAVED, retained HUD85/24/Nuke0/free676,
f77 same. Source697–712 save original worlds and A02 sky
allocated. Right f79 enters same door, dark fadef87, original
Loading/PROGRESS SAVED f93, f101 actual returned original
indoor A03 red-door and 85/24/Nuke0, free1573. Real Right f103
movement on steps same retained HUD; later f123/146 actual
shelf scene. Source stats restore785–787 real, but destination
ACK not in bounded log. No lock interaction or defeat.
17/17 actual submitted complete GL0 frames, minimum676p; 52
independent valid named completed rows minimum634p f65
(61.52MiB occupied) versus stock A03↔A02 R2 300p minimum
(62.83MiB occupied with different damage/history) and unrelated
stock R3 94p after F9 path. Postreturn f101/103 1573p versus
stock same phase1028p (+545p), later f146 1508p. Positive
scope, not an additive or guaranteed dynamic difference.

Valid whole f62 free1660 footprint29,323,264B used29,106,744
internal216,520; f70 free676 footprint32,731,136B used28,359,656
internal4,371,480 top30,240, arena+458,752/mapped+2,949,120.
Footprint rose3,407,872 while use fell747,088, overlapping
active transition lifecycle; not evidence of a leak or entitlement
to early free. Prior stock f59 364p CRT32,555,008 used30,551,336
internal2,003,672, distinct samples. Postreturn actual cache
f96 valid1575p, 29 slabs/7424 slots/2476 used/221 live textures
GPU1,880,064B, actual cold7/90,112; stock exact population
29/7424/2476/221 at1028p GPU2,002,944, cold9/106,496.
Real retirements in both original routes, no accumulating
slab capacity from this roundtrip. Combined f128 returned
29/7424/2477 used/361 live GPU2,154,496, cold10/237,568,
free1508p. No after-return whole CRT sample, no new safely
disposable large backing. Original overlap is synchronous world
load before deferred release (normal change_map path); source
owner behavior preserved. Deliberately stopped f146 after
genuine movement and valid framebuffer. Not a native crash,
physical FPS, or full campaign result.


### E04P02_A02 combined original 640 R1: rescue and same-session F9 PASS

Exact existing combined HAL R3/guarded SDK23 baseline replay (72
ordered pins, timestamp-normalized PE/map exact, sole supported map
literal32303→32304, 198 constructors/29 segments/88 kernel imports,
2MiB stack, 26 unchanged private data files). XBE
7d6f48e7ace86d28ba5041eee02f8be3be7047424997688336dd1f9b2ba4b697,
ISO e142a08f111b260666527e2351b598abdd452a03dad8bdfd1b12bfc161bcbc55.
Actual 640×480 pitch2560, source ACK597/598/avatar600/HUD608/609.
Initial whole f0 free8267 versus stock8212 (+55p, image56p
and kernel variation), first completed8567 vs stock8212 (+355p).
Original first player view f34 HP100/pistol25/Nuke0, free2278
vs prior stock f21 1902 (+376, descriptive). Right f43 middle
track, ignored first downward connector, f47 living first
Roachoid; ordinary repeated crouched/standing Alt through
f57/67/77 ammo22→20→18, HP100, enemy absent at previous rail,
genuine movement to second central stair f84 HP97. No exact
killing hit attribution. f77 free2188 vs stockf64 1831 (+357p).

Actual green staircase cue at f97 and106, ordinary approach
corrections (fresh Up and Left+Up) f117 then original automatic
rear-facing walk f122, neutral f132 actual stairs ascent and
f142 upper landing. Physical free1954/1943/1941 vs prior
stock f115/125/135 1498/1483/1473 (+456/460/468p). Actual
Left to higher catwalk f148/153 and second living Roachoid;
ordinary crouch/standing fire to ammo9, f201 enemy absent and
green +10 reward with simultaneous incoming −12 popups,
HP47. Real Left f207/210 to intact green capsule and original
PROGRESS SAVED, f216 50 AMMO ammo9→59. Several apparent
overlaps/Up aim did not qualify item; actual Up+Right/Left
adjustments and neutral until f243 genuine triangular green
hint. Fresh Up with lateral released, f251 physically released
woman, explicit BOMB DEFUSED and +20, HP47→67, yellow bomb
indicator, ammo59/Nuke0 unchanged. f271 normal camera and
separate standing woman. Repeat genuine Up f279 close-camera,
no additional reward or health increase, f299 same HP67/
ammo59/bomb icon. Because below max this is particularly
clear no duplicate health reward, not a numeric bomb count
assertion. Actual F5 f303 PROGRESS SAVED at normal standing
pose, Rightf307 away, first F9 f311 original confirmation,
second F9 f313 then f319 black PROGRESS RESTORED with same
HUD. f327 actual restored original woman still free and bomb
marker/HP67/59, Right f331/334 pillar obscures avatar, f338
actual Duke visibly beyond pillar after more Right, f368
settled original upper passage and exact retained HUD.
Original source723 existing avatar/724 camera, HUD732 and
genuine E04 ACK735. No cold-relaunch or campaign credit.

57/57 actual submitted native completed GL0 frames, min1637p
at f311/313 modal versus stock R2 captured371p f288; 58 valid
ordinary named samples min1677p, finalf3681677. Actual same
rescue phase f251 free1768 vs stock f2241299 (+469p), f303
F5 1767 vs1299 (+468p); f311 confirmation1637 vs1169 (+468p).
Black f319 free2446 vs stockf280536 (+1910 at nonidentical
load phase); restored f3271683 vs stockf288371 (+1312), f338
1677 vs stock f307413 (+1264), differing HP and frame/workload
history. No valid combined sampling of the same loading
whole-memory phase as stock named f275 min64p; cannot assert
the transient low was eliminated or causal uniform saving.
Actual combined pre-reload whole f284 at1767p CRT26,288,128
=arena24,313,720+mapped1,974,408 and used22,643,576+internal
3,644,552, top740,928. Actual cache f320 37 slabs,9472 slots,
4914 used/GPU3,715,072B/releasable925,696; later f352 4679
used/GPU3,739,648B/releasable294,912, capacity unchanged.
No newer whole after restore or independent large reclaimable
owner. Deliberate host stop f368, not native crash, timing,
physical FPS, or full campaign acceptance.

### E05P01_A02_R01 combined 640 R1: room roundtrip and lower combat

Exact existing combined HAL R3/guarded SDK23 replay, all72 pinned
inputs and baseline PE/map equality, sole supported map literal
32303→32304 and same 198 constructors/29 segments/88 imports/
2MiB stack. XBE268f38d4591ed85ae626ee11a0db07a26ce1b01b9269c2cfecc38ce18751ea73,
ISO88af9b9aaecf7e45b6fc7faf49b7c440184af5fe08205c47dfee01601090f728.
Original config 640, mode9208→8270, first complete8570. Source
initial ACK652/653, avatar655, HUD663/664. f31 automatic normal
depth walk towards central steel bridge, f43 settled on front pad
and rear green arrow. Actual fresh Up f49/61 walks rear tunnel
without visible teleport effect; f71 actual LOADING, f81 distinct
parent industrial tunnel PROGRESS SAVED, original saves808–810
and stats817–821; HP100/pistol25/Nuke0. f93 parent auto approach
and f103 genuine parent green doorway cue. Fresh Up f117 enters
the rear tunnel HP90 (incoming damage during parent visit), real
R01 ACK976/avatar977 and saves981–986/HUD991. f152 original
room tunnel, f162 front pad and exit cue, retained HP90/25.
Actual lateral Left f164 shows directional footprint by original
center pad, then Right f171 reaches right-hand catwalk/ladder.
Thus room→parent→room ordinary roundtrip and renewed lateral
control PASS, not reciprocal teleport. Original manual normal
teleporter and earlier auto-track share endpoint x832,z−448;
observed fresh Up selected normal room connector, no assertion
of broken portal or exact overlap search order.

Actual Up f176 near red-indicator control, f182 green indicator
and different catwalk gap by f190; only observed color/platform
change, not an exact causal switch owner claim. Ctrl+Left/neutral
f190→196/202/209 descends into dark lower alcove, original actor
visible silhouette HP90; Right f215 dark geometry, f221
PROGRESS SAVED; f229 actual visible lower steel walkway, chain,
green +5 popup, HP90→95 and living Ratoid to right. Original
authored drop portal and lower secret lane give plausible
automatic relocation hypothesis; no captured effect or exact
portal overlap, and both ordinary waypoint and portal save
checkpoint so save message alone is not proof. Real standing
Alt f237/247 ammo25→20, enemy still living. Left f253/258 reaches
lit square round-symbol pad. Actual movement around pad f260–265
shows top-down field/camera but not a confirmed point-only green
hint. At f265 living rat close, actual two fresh Space kick
presses; f275 same lamp/pad/lower floor, foe absent, blood,
visible green +16 and HP91 (net damage/reward), ammo20 unchanged.
This corroborates real defeat after ordinary combat, not
attributed to exact hit. Repeated lateral/Up f277–283 moves
around both sides of pad but does not establish actual
eligible overlap, optical transfer or destination. Manual
paired portal return remains unverified. No forced state.

42/42 actual completed GL0 private captures, minimum586 free
pages f275 (61.71MiB occupied), final665p. Named whole f70
1941p CRT27,947,008 (used25,685,352/internal2,261,656)→f86
1013p CRT31,498,240 used26,655,736/internal4,842,504 while
parent/room allocation histories differ (not causal leak).
Cache return overlap f128 39 slabs/9984 slots/9704 used,
GPU1,662,976B, actual eligible32,768 at that time; no new
settled owner conclusion. Host deliberate stop f283. Original
room roundtrip/health/combat passed, actual same-map teleporter
proof, lock, boss and campaign remain pending. Not FPS or
a native failure.

### E02P02_A03 1536 KiB stack diagnostic: actual room roundtrip, critical transient headroom

Exact combined HAL/guarded SDK video-size 640 replay with only
the primary stack reserved at 1536 KiB (rather than 2 MiB)
and the original supported diagnostic map selection. 72 pinned
input positions checked, only stack-owning entry object differed
from normal combined baseline; source map literal changed one
byte (32303 to 32304), 198 constructors/29 XBE segments/88
imports, mapped PE 5,156,864 bytes. XBE
a36d07cee846258bcfe758b2c3e5c8784db7d2496b72ec3051fb9238a57ee68f,
ISO e48917c7b596a6faf2ab90c8e0099acf9aed117b6848814819e34e57cb6b231a.
Normal source entry, blank independent profile. Stage7 reserved
1,572,864 bytes; physical stack pages 387 versus 515, exactly
128 pages (512 KiB) saved; image1258 and CRT3,670,016 both
identical, kernel pool7 versus5. Boot available8396 vs8270
and first completed frame8696 vs8570; HAL transfer +300 each.

Actual f43 A03 original room HP100/pistol25/Nuke0, free3776
vs combined 2MiB f34 3602. Cache f32 (same 10 slabs/2560 slots/
2430 used, 1970 items/225 live, GPU1,384,448) free differs
174p; initial lateral f49 3732 vs3552. Genuine combat f53
HP85/ammo24, f57 HP70, actual retreat f61 HP55 and entered
same red door, f65 LOADING with same HUD. Bounded wait
expired during source load; no further control until capture.
Source original parent saves698–700, sky711. Extended ordinary
parent idle then actual f184 outdoor doorway, HP55/pistol24/
Nuke0, free345. Genuine Right f186 entered same doorway,
f192 fade and f196 LOADING, actual return f208 original
indoor red door with PROGRESS SAVED, same HUD and source
ACK766/avatar767/stats785, free1608 vs previous combined
2MiB f1011573 (+35p, unlike dynamics). Right f209/212
ordinary renewed movement to stairs/shelf, HP55/24 and
free1544. 14 valid submitted GL0 private captures incl
menu; captured minimum345p. Deliberate host review stop f212.

**Critical independent whole-memory observation:** ordinary
parent idle f152 had exactly 14 free physical pages (56 KiB)
out of 16,384, independently corroborated by valid completed
display f152 GL0 as well as whole-memory sample. This is not
a screenshot or a measured causal effect of stack reduction.
Stacks remained483 vs previous combined611 (exact 128p)
after worker creation. Whole f70 free1682 / CRT footprint
29,782,016, used29,101,800/internal680,216; f78 free945 /
CRT32,161,792, used30,046,664/internal2,115,128; f152 free14 /
CRT36,102,144, used34,053,240/internal2,048,904. f78→152
live usage increases4,006,576, footprint+3,940,352, arena
+786,432, mapped+3,153,920. This does not establish a
specific leak. Parent idle duration and combat history differ
from previous 2MiB trial, and lower free pages are not evidence
smaller stack caused the difference. Later genuine roundtrip
completed, but critical peak disproves a universal headroom
guarantee. No campaign-wide stack safety or sustained FPS
claim. Default2MiB stack unchanged pending wider qualification.

### E03P03_A02_R01 combined 640 R1: hazard and recovery, lock denial unverified

Exact existing combined profile 2 MiB stack, 72 pinned inputs,
baseline PE/map replay, only original supported map literal
32303→32304, 198 constructor pointers and 88 kernel imports.
XBE b14ce5fe18b3106b375bce5d0e9ceeecb4c4f65c4f32cd944d270821e99b6796,
ISO fb1f2d40728e5d6672b26aa15e0aee8e8ee7686f70cbe379b8be7236288d64f2.
Blank profile, source ACK606/607 and avatar609. Initial native
f25 automatic forward/depth exit tunnel walk, f30 settled
side-on, HUD100/25/Nuke0. Genuine Right f34 to green pool
edge and Ctrl+Right f37 across green pool onto upper deck
near living Roachoid, HP83 and visible −17. Lower Gatoroid
remains on separate lower lane. Actual Alt f41 ammo24,
repeated knockback into pool and another −17 HP66, Ctrl+Right
f44 back close to upper foe. Space kicks f50; foe remains
alive, HP49 and projectile. Right/Alt/Ctrl f56 HP32 and
ammo23; attempt retreat left f63 HP15 but foreground-box
approach blocks retreat. Fresh Left+Ctrl f69, HP0, visible
damage/defeated pose. Original automatic recovery f77 black
with restored HUD100/25, actual f86/91 same exit tunnel
walk, f95 upright/side-on again. No manual state changes,
death and ordinary recovery witnessed. After recovery, short
Right followed by standing Alt from dry side f104 ammo24
and HP100, f116 unchanged. Genuine Ctrl+Right f118 airborne
above green hazard with fixed foreground reference, f121
landing near right edge and another −17 to HP83. Subsequent
ordinary Right and jump/Right f126/132 still contested by
living Roachoid, HP66/ammo24 at f132. No confirmed enemy
defeat, red keypad reach, red lock denial message or field
passage; not claimed. 25 named valid completed GL0
captures, min1526p f63, final1608p. 18 ordinary status3
sampled rows min2347p f25 (review holds excluded timing);
sparse whole-memory sample only boot. Host deliberately
stopped review f132. Not FPS or campaign acceptance.

### E06P01_A04 combined 640 R1: genuine camera look reveals yellow card

Exact combined 2 MiB 640 replay with all72 original link input
identities and only original supported diagnostic map literal
32303→32304. XBE
95a83af35c23087bd69fe779110fb343f1646bfb7087bfe785e84fe9146c9626,
ISO 1b69c12b5cd4537158bf29cdf919cb52684718a14df558cd4b910444663d31da.
Blank independent profile, original ACK604/605 and avatar607.
Initial f311 Duke upright upper grating beside red indicator,
HP100/pistol25/Nuke0. Actual Right Ctrl look + Down at f408
reveals floating yellow card just left of tall foreground
container stack, above visible broad lower floor. Actual
Right Ctrl + Right f431 reveals separate right lower grating,
with Duke still on upper left grating. Right f433/436 actual
upper actor at stack edge. Look Down f441 shows same card,
separate right grating and lower floor. f447/453/459 actor
occluded while changing camera view; not evidence of descent.
X f464 actual zoom enlarges foreground stack, not proof of
actor position. After release and Left f473/477 actual Duke
reappears on same upper grating. This verifies ordinary
camera look and zoom, but not access to lower deck. Right8
and neutral f488/496 again occludes player behind original
foreground container geometry, lower enemy on right visible,
HP100/25 unchanged. No unsafe blind drop, no legitimate
card contact, no yellow pickup popup or HUD icon, no key
acceptance. Whether foreground opacity is original behavior
requires independent source evidence.
18 named completed GL0 captures, min2295p and final2295p.
265 ordinary named display samples min2395p. Whole f120
and240 stable CRT26,308,608; f36026,374,144, used26,330,520
internal43,624. No substantial eligible owner demonstrated.
Host deliberately stopped review f496.

Authored alternate route exists: front track4 x518→3631,
z−599, parallel rear track5 x460→3592,z−1500. Far-right
auto_track2 x3532,y1488 and far-left auto_track1 x612,y1174
link depths with ordinary manual type0 cue/Up. The latter
exits near card x736,y1252,z−600. This suggests a longer
front→rear→front route via actual cues, not a proven safe
direct drop or completed journey. No near-start ladder or
automatic connector confirmed.

### E05P01_A01 combined 640 R1: actual ladder descent and recovery

Exact combined 640/2 MiB profile 72 ordered input pins and
normal baseline replay, only original supported map literal
32303→32304. XBE
a645cc5ec7751e078d9551638b9594e6f7196149e85b02233e4701e63467f912,
ISO 7787ab626fe46b64a1f31590374469f1b2706931b0642d855da3bef2cb4753ea.
Blank profile. Source ACK602/603 avatar606. f55 original
upper platform HP100/pistol25/Nuke0, Right f58/61 narrow
upper grate and actual vertical ladder. Left f63/67, f70
overshot; tiny fresh Right steps f71–74 and Left/Down f77.
Genuine Up+Left f78 moved closer, fresh Up f80 actual Duke
centered in rung grip, Down f83 lower relative same ladder.
Further Down f89 genuine 1 PIPEBOMB pickup and HUD pipe1,
visible blue debris and −40 HP100→60, exact damage source
and pickup owner not identified. Neutral f93/97 below upper
beam on same ladder; Down f101/107 progressively lower;
f115 actual upright dismount next to bottom rung on broad
lower deck, HP60/pistol25/pipe1. Genuine ordinary ladder
attachment, descent and dismount PASS, plus actual pickup.

Visible overhead thin bar enters from right of ladder. Right
f119 camera moves to sloping lower route, actor partly visible
low right; f122 black with same HUD. Original same map reload
ACK720/721 avatar724 HUD732, f135 genuine original upper
start HUD100/pistol25/pipe0. Original automatic recovery
witnessed, cause not established (authored lethal pit exists
but no exact contact/damage evidence at this instant). No
monkey-bar catch, hang, traversal or release verified. Next
legitimate approach would jump from safe left lower segment
before slope, enter actual bar projection while descending,
observe suspended neutral and real horizontal swing. Do not
assume safe geometry or force state.

24 valid named GL0 captures, min2119p f135, 60 valid
ordinary display rows min2119p f129. Whole f120 free2142p,
CRT26,304,512 used24,869,416/internal1,435,096. Deliberate
host stop f135; no forced progression or FPS claim.

### E04P03_A02 combined 640 R1: Queenroach intro and active attack response

Exact existing combined640 2 MiB stack with 72 ordered pins
and ordinary baseline replay, original supported diagnostic
map literal only (32303→32304). XBE
497a8745b8f8803e2f92e37a9528ee27a321dd7c638845a314f5ff37a28379e6,
ISO 9a9c29852c5bc577a257e6709727a7a76d9ee82a36f7c56f46a7981fbf597df6.
Blank profile. Original ACK556/557/avatar559, stats576.
Actual f27 and37 original letterboxed boss intro (no controls
sent), distinct Queenroach animation, then f49 naturally
nonletterboxed original active first boss bar, player
HP100/pistol25/Nuke0, Queenroach visible right. This verifies
original automatic intro→active boss encounter (not a kill).

Genuine Right/Up+Alt f55 muzzle flash, HP100, ammo24,
original PROGRESS SAVED. f63/69 boss arm attack poses, no
new shot accepted by ammo. Real Left f72 retreats, Right+Alt
f77 accepted second shot ammo23 with visible bright effect;
f81 neutral bar unchanged, green attack particles left.
Standing Alt f88 ammo22. Right+Space f92 HP100→97 with
visible −3 near boss leg. Up+Alt f99 ammo21, Space f104
no verified hit. Genuine Left f107 actual 25 GLOPP popup and
HUD25 for that ammo class; Ctrl f109 actual additional
25 GLOPP popups and HUD75, HP97→82; f111/115 normal
jump/movement and actual return near boss. Boss acid attack
can spawn this ammo, but exact drop owner/contact damage
cause not directly measured. No new weapon granted. Actual
standing Alt f123 ammo20 and visible horizontal weapon pose.
Boss arm/projectile response, player damage, real ammo use
and pickup PASS; outgoing boss damage remains unverified.

Independently inspect all 16 actual captured active bars
f49–123: exact 460 green pixels each in x90..549 at y22
using G>80,G>2R,G>2B. No visible bar reduction. Original
boss take_damage rejects own qr_ sources, dead or
nonvulnerable state but has no first-phase weapon filter or
explicit weak point; same authored depth. Observed test
does not establish why projectiles did not reduce bar:
aim/elevation/model collision or other source behavior
unresolved. Fresh 25 pistol shots at 5 damage max cannot
complete 500-health first phase even with all accepted.
No weapon state injection, boss phase change or victory.

20 completed GL0 named captures min2584p f99, final2748p.
18 ordinary status3 samples min3516p f17; sparse whole memory
boot only. Host deliberate review stop f123. Not full
campaign acceptance or sustained FPS.

### E05P03_A02 combined 640 R1: automatic light interaction; boss entrance unverified

Exact combined 640/2 MiB profile, existing 72 ordered link
pins and ordinary baseline PE/map replay, original supported
diagnostic map literal only (32303→32304). XBE
bf625952aa54c1127e9f31ce9dfc67ebd56d724e717ef215d88af2a518307389,
ISO 1c7f1d2a8a94e19dcf0920de7ff9311006fc8c258ba5b7ce704795165005f4b8.
Blank profile, actual ACK578/579/avatar581. f25 dark original
trapezoidal entrance and PROGRESS SAVED, HP100/pistol25/Nuke0.
Genuine Right f27/29 progresses away from entrance (initial
axial camera). f32 distinctly blue/violet light on previously
dark entrance arch and floor behind advancing Duke, consistent
with authored controlled-light pair activated by first auto
floor switch (no exact trigger identity or all-five claim).
Original camera swings side-on f35, actual Duke advances
toward yellow cross-braced support. Right three further
completed frames f38 shows airborne Duke over square shaft
with center column. Neutral f43/48/57/72 persist obstructed
rock-wall viewport, a small moving silhouette, same HUD100/25.
No captured letterbox, completed mover, fade, distinct cage
geometry, boss bar, or established normal arrival. Source
receipt still original initial connection. Not identified cause
or proved engine hang, premature overlap or exact pit death.
Actual Escape f75 ordinary original menu overlays rock view,
Return f78 original Load slots all empty (no named manual save
in this blank diagnostic). Thus normal UI still responds.
Host review deliberately stopped f78.

13 actual completed GL0 named captures, min3967p f78. 18
valid ordinary status3 rows min4361p f18; sparse whole
measurement boot only. No source-state shortcut, no FPS or
campaign acceptance.

Authored intended chain: five auto-once type6 switches with
dark→blue controlled-light pairs, center trigger x1016 starts
original cinematic and mover, raises center from y−376 to−56
at100 authored speed, point output starts timer1, +2 original
seconds enables previously inactive stage0 automatic area at
x1268,y−160,z292. Once actual opening and cinematic have
settled, fresh overlap invokes original effect and 3-second
transfer to distinct cage at x5436,y3840,z140, sets checkpoint;
timer3 separately activates dormant Ratoid boss. Original
area records users even inactive, so overlap too early can
require genuine physical exit/reentry. R1 does not establish
that overlap happened or that this is the cause of the
obstructed view. Independent repeat should stop at initial
yellow support/last arch, settle and approach center trigger
one completed Right frame at a time; do not steer in blind
shaft. Positive proof requires the actual original activation
and visible distinct same-map arena/control, not a camera
change or manually forced relocation.

#### R2 careful ordinary approach, unchanged exact XBE/ISO

Fresh blank independent profile, same exact R1 ISO and XBE;
source ACK578/579/avatar581. R2 f26 dark starting corridor,
ordinary Right sequences f29/31/33 again reveal first glowing
arch. f35 shows two separately luminous blue arches and
floor pools behind avatar, then neutral f38 actual upright
on tiled approach beside yellow support and distinctly lit
nearest arch. This corroborates multiple sequential original
light/pressure responses, not all five identity receipts.
Fresh Right one completed frame with release and neutral
f40 advances toward visible square aperture while still
upright/tiled left of edge. Fresh single-frame Right then
release and fresh Down one frame f42 already airborne in
opening near central column; no captured letterbox or raised
mover. Actual brief Left+Ctrl f43 attempts retreat while
shaft still visible, then neutral f47/54/64 persistent shaft
rim/obstructed view, avatar no longer clearly visible, HP100/
pistol25 unchanged. No boss bar, destination or checkpoint,
no claim of successful transfer. This distinct slower approach
also failed to establish activation; exact trigger/physical
cause remains unresolved, not proof of rendering hang.
13 actual GL0 captures min4105p and final4105p, 21 ordinary
named samples min4359p, sparse whole boot only. Host
deliberate review stop f64. Do not endlessly replay same route;
independent source/normal-PC behavior comparison needed.

### E01P02_A01_R01 combined 640 R1: upper gap and death/recovery, security camera unverified

Exact existing combined 640/2 MiB profile, 72 ordered link
input pins and ordinary baseline replay, original supported
diagnostic map literal only (32303→32304).
XBE 73dfcac169c143a99f9d4fecc73bf939632fcead51f389e4d5ea86d9c84d8095,
ISO 36d7e6f1cb1502d3e61ac8c9caa16a68db648ed72294f42be6b876baef225329.
Fresh blank profile. Original source ACK601/602/avatar604.
Original security camera overlay preload and hide are not
activation evidence. Initial f40 actual upright front balcony
with return cue, HP100/pistol25. Genuine Right f42 reaches
right side of pillar, still on tiled balcony, further Right
f44 already airborne in gap between two green edge markers.
Neutral f47 actual falling below upper circular rail and f52
visible red HUD0; actual death, exact contact not identified.
Original same-room source ACK691/692/avatar694, actual f58
black HUD restored100/25 and f64/69/74 genuine auto-depth walk
out of same door, f77 settled front balcony. Original
automatic recovery PASS.

Distinct retry from settled f77: fresh Right2 f79 reaches
tiled ledge before gap, fresh Ctrl+Right2 f81 genuine
airborne above first lip with visible destination ledge/control
panel. Release and fresh Ctrl+Right2 f83 actual character
falls below opposing lip, neutral f88 red HUD0 and visible
blood below. No actual landed upper destination, security
switch cue, alternate camera overlay, release or resumed
same-balcony control from camera. No proven source physics,
collision or exact input-rate defect from these cloud-reviewed
frames. Gap approach/jump not safely completed on either
route. Do not repeat blind inputs or change original physics.
Original switch is manual type3 x192,y333,z472 on upper
curved track, solely linked security_camera1.active; original
camera overlays, suppresses control and manual ordinary input
dismisses. Requires actual point cue and consequent camera
change before claiming switch acceptance.

15 completed named GL0 captures, min2774p f64 and final2786p
f88. 39 ordinary sampled display rows min2925p f54;
whole boot sample only. Host deliberately stopped after
second actual death. No frame timing or campaign acceptance.
