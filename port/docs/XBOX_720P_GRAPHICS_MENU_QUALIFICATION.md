# Original Graphics menu: native 720p diagnostic

The original menu filters every enumerated mode through a fixed 4:3
aspect test. The Xbox renderer already enumerates the real qualified
1280×720 mode; it was not selectable through the original UI. Add a
separate default-OFF `DUKEMP_XBOX_GRAPHICS_720P_MENU` option requiring
Xbox core, dual-color 720p, D16, and true widescreen. Its sole edit admits
an already enumerated 1280×720×32, D16, zero stencil/alpha, 60 Hz mode.
It does not add a mode, force a mode, alter a setting, alter the original
4:3 test, or change the original mode-list/selection/accept owners.

## Exact source and host checks

- Root generated overlay source SHA-256
  `3d7ff33998ba0601c4914c6852e8d9e058e4e30f0c1b78ec41ccf444de5c5b33`.
- Actual target disabled object and all other 316 Duke archive members
  reproduced exactly; actual candidate changed only the Graphics TU.
- Original add-mode, mode filtering, string matching and ID 9 cycle
  exercised with 27 checks per O0/O2 × OFF/ON arm, all 108 passed.
  `port/tests/xbox_graphics_720p_menu/run.py` reproduces the source checks.
- Native link preserved 198 constructor triples and 89 imports.
  Private test build SHA-256
  `cc99c1858aeed6f7f8db249f694b665316c13af4516d61d37efd9e2aaa63be4c`.
- 32-bit color is unchanged. D16 depth is the separately qualified
  depth-only option; original 4:3 remains available.

This is not release qualification. The independent native display
fixtures do not establish full-campaign memory or sustained 30 FPS.
A previously ordinary UI-configured Demos Off test profile is used to
isolate the genuine mode selection; blank-profile attract behavior is
still a distinct unresolved memory-pressure case.

## Actual ordinary guest UI

On the retained, genuine Demos Off preferences profile, the original
entry loaded the original 640×480 main menu. Physical HID Down/Left/Return
entered Graphics options. The original resolution displayed 640×480×32
at frame 4498, then one genuine Return on resolution ID 9 selected
1280×720×32 at completed native frame 5290. All quality controls remained
unchanged. These are real menu results, not a mode-setting simulation.
The first genuine Accept reopened 640×480 (source 621–625), exactly the
original `accept()` early device-name normalization and `read_settings()`
path; frame 5778 showed the old choice again. This is not yet 720p mode
activation. The ordinary second selection is required to exercise the
mode-setting branch after normalization.
Second genuine resolution selection and Accept (frame 6043) completed
ordinary shutdown at source serial 626 (checked display close status 5,
6109/6109 completed presents), exact `1280x720x32` init at 627, native
PBGL init at 628–630, and return to original main menu at 631–633.
Actual 1280×720 pitch 5120, third real context, GL error zero, 6128
completed presents and 3390 free physical pages were observed immediately
after reopening. Thus ordinary UI mode activation is demonstrated, not
just listing. No fresh 720p campaign-control or sustained FPS claim yet.

## Ordinary 720p New Game frontier

The same guest accepted real Normal selection (`new 1`, source 634),
loaded original E01 intro (658), attached avatar/camera (690), showed
original story (private completed native frame 8519), accepted ordinary
Return (705–706), and naturally hid TV at 707. The original normal
transition allocated E01P01_A01, connected and acknowledged player spawn
(818–822), loaded camera (825), then reported original city-loop admission
error (826), saved genuine intro and A01 state (827–829), and loaded HUD
(838) and original sky (839–844). The sky allocation listed A01 only,
not intro, after normal registry removal. This is farther than the blank
profile attract demo, not completed controllable first-level gameplay.

Last completed native display 8743/8743 at 1280×720 (GL error 0) had 120
physical pages free. Valid census f8738 free719, CRT footprint
21,622,784 bytes; f8742 free319, CRT footprint 24,526,848 (arena + mapped
regions), used 20,437,752. Later resource 571 attempted/570 completed,
texture 109 mip 1, 64×64, free279, no returned resource result. A genuine
unexpected source entry restarted the guest; runner stopped with no
persisted explicit abort, so the cause is not established. No first-map
completed image/control or sustained 30 FPS is claimed. Source ownership
and measured memory budget remain the next priorities.

The CRT footprint increased 2,904,064 bytes while used fell 798,944
and free increased 3,703,008; top was only 32,368 bytes. This suggests
retained interior free chunks rather than active allocation growth. It
does not establish a safe trim policy. Independent transition owner
receipts show game/asset factory live storage falling 309,240 bytes and
Granny live storage falling 485,608 bytes; normal old-world retirement is
real. The GPU mode restart also reconciles old display 938 pages + 133
named texture pages + one residual against 1072 reclaimed pages; the
new 720p display uses the expected 2922 pages. No material old-display
leak is demonstrated.

## Measured performance scopes, not a gameplay FPS result

The existing sparse frame-process QPC receipt gives inclusive elapsed
calls, not isolated CPU/GPU costs. The offline companion
`port/tests/xbox_display_performance/phase_summary.py` accepts exact
returned-frame endpoints, validates source counter/tick reconciliation,
checks owner/frequency/counter continuity, and refuses reset/quit or
ambiguous scopes. Fourteen synthetic checks passed. Actual prior normal
720p run yielded the following exact returned-frame scopes:

| Scope | Sampled frames | Inclusive sampled mean | Largest measured inclusive phases |
|---|---:|---:|---|
| Main menu, 6208→8320 | 132 | 53.38 ms | end/present 30.96 ms, UI 18.06 ms, game 3.51 ms |
| E01 intro/story/TV, 8512→8704 | 12 | 374.03 ms | other handler 200.00 ms, game 63.12 ms, UI 60.92 ms, end/present 36.43 ms |

The original priority-99 client registration (view update/draw) falls
under the numeric other-handler group. This does not prove exclusive
render time or identify a single bad function. The normal menu and
intro are different scopes, not a sustained controllable level test;
physical console rates are unmeasured. Use these counters with the
existing completed-submission checker for a real settled gameplay
window, not as a substitute for actual genuine input and source state.

Independent owner audit: the additional 600 pages of the 720p mode are
an exact HAL framebuffer replacement, not old 640 memory retained.
The actual six-cycle qualified lifecycle shows 300 or 900 pages for
that allocation, with 600 regained on ordinary HD→SD replacement.
The public SDK framebuffer setter does not transfer/release its owned
allocation; the mode needs the original debug/close restoration owner.
No supported independent release or reduced-depth/quality shortcut is
established. The ordinary automatic map-state store has one sequential
64 KiB port buffer and direct source field writers, not three simultaneous
whole-map temporary copies. No material duplicate serialization owner
has been established; preserve all original checkpoint/retirement saves.

## Cold preference persistence (ordinary UI only)

The first unexpected restart did not persist the 720p choice: a copy
of that private test HDD cold-booted the original menu in 640×480.
Repeat ordinary Graphics selection, first original 640 device
normalization, then actual 720p init (source 622–625), with unchanged
quality controls. Ordinary Quit screen and genuine `Y` (source 631)
closed the actual display with 4458/4458 presents and 6444 free pages.
A fresh copy of the orderly-quit test HDD then cold-booted the same
binary directly into the original 1280×720 menu (private frame 200,
context 1, pitch 5120, GL error zero) with no in-session mode restart.
Thus normal settings persist through an actual original Quit. The
subsequent actual menu at frame334 had 3240 free pages versus 3390 in
the earlier restart history; this is not a demonstrated memory saving.
Real Normal selection and original E01 intro followed, not old-save
restore or external configuration editing. Demos Off remains an
ordinary prior test preference; the blank-profile attract case is still
separate and unresolved.

The direct cold 720p Normal retry reached original avatar 802, camera
805, city-loop admission error 806, original HUD 818 and sky allocated
824. First actual story frame 593 (paired genuine Return, natural TV
hide at 687), no forced map. Last completed display 819/819, free122
pages, GL error zero. Valid census f814 free746, CRT footprint
21,520,384; f818 free321, CRT footprint24,461,312, used19,870,808 and
free4,590,504 (top62,912). Later resource 702/701, texture161 128×64
RGB8 base upload, available193 during work; a later independently sampled
DXT owner ID161 mip7 succeeded with free193. Asynchronous samples cannot
identify the last failed upload; no explicit returned GL/OOM or persisted
abort. Unexpected fresh entry then bounded stop. No first-map completed
controllable frame or sustained 30 FPS. This independently reproduces the
similar A01 low-memory frontier even without in-session mode restarts.

An additional host-only 128 MiB measurement attempt with the supplied
BIOS and the identical cold 720p menu profile still exposed exactly
16,384 guest physical pages (64 MiB) in the actual stage-7 entry and
source sound receipt. No expanded-memory result or working-set saving
can be claimed. The original menu booted, genuine Quit source616
closed display status5, 1489/1489 presents, 6444 free pages, and the
runner stopped after the expected new entry. No alternate BIOS or
configuration inside the original data was attempted. Stock 64 MiB
remains the only accepted target.

## January 1 evening reconstructed profile: actual preference prerequisite

The freshly linked combined D16/compact-mip profile returned to actual
normal 640x480 main menu and Graphics options. The original widescreen
control EEPROM copy initially still offered 640x480 after genuine
resolution selection. Ordinary Escape and Quit source621, real display
close status5 2997/2997 with 7,226 free pages, expected new entry and
normal runner exit0. No 720p mode was activated by this attempt.

The detached ordinary public `XC_VIDEO` test (now reproducible at
`port/tests/xbox_video_preference`) independently identified the missing
console flag, not a game-menu assertion or source change. The initial
video setting was 0x10000 (widescreen only); the explicit private-test
write and readback succeeded at 0x30000, and rebooting the same copy
verified actual encoder0x430104 with three real SDK modes including
1280x720x32@60. Original EEPROM unchanged. No hidden game config or
raw EEPROM editing. The fresh ordinary combined-game test with that
verified private console setting is separate; native 720p player
control and sustained 30 FPS remain pending.

## January 1 evening: genuine 720p saved-game control

With the independently verified private HDTV preferences, the fresh
combined D16/compact build entered the original Graphics menu. The
first genuine 1280x720x32 selection and Accept normalized the old
renderer name and reopened 640x480 (source616–620), as previously
observed. One host runner attempt aborted on a transient invalid
sample before the second Accept. That was a host harness exception,
not a title failure. The next fresh working copy used bounded stable
receipt polling and completed both ordinary UI selections. Actual
source621–628 closed the 640 mode, initialized 1280x720x32 and returned
to the original main menu. The third context had actual 1280x720,
pitch5120 and successful GL0 completed submissions, with 3,590 free
pages at f1189. No alternate game settings, script or manual entry.

Genuine Load Game and My Game card (f1360), original Part 1 Play
(f1476), and the ordinary saved-file load completed A01 avatar, camera,
HUD, sky and connection ACK760. Actual native displayed frame1604
was the known GraffitiRoof and matching HP52/pistol107/Nuke1 in the
1280x720 mode. The scene shows the wider original world horizontally
and centered authored HUD, not expanded 4:3 pixels. Distinct actual
USB Right edge moved Duke off the saved roof at f1621 and he settled
on the lower billboard ledge f1638, unchanged HUD. This is genuine
first-level 720p input/control and visible scenery. It does not prove
all campaign content or a sustained frame rate.

No-input/later capture interval t443.407–593.793, actual completed
f1650→1741, advanced 91 frames over 150.386 host seconds, min completed
free pages579 (61.738 MiB occupied). Existing scope oracle HOLD due
changed-receipt coverage gap6.996s. The descriptive mean0.605 completed
per emulator-host second is not an accepted sustained FPS result or
physical Xbox benchmark. No new texture uploads/subimages in that
interval, but dynamic original enemy animation continued. Final
f1743 was the same actual settled lower ledge and HUD. Memory headroom
remains far below the desired approximately 50 MiB occupied, and 30
FPS is not verified.

Genuine F5 on this stable new location reached source763 quicksave
and764 screenshot128x64. Actual last completed 720p screen1759/1759
had 579 free physical pages. A genuine unexpected new source entry
then returned to 640x480, before an observed completed thumbnail or
map-state write. No new durable save, clean original Quit or causal
fault receipt is claimed. The working guest was stopped normally at
the host after the unexpected reboot; original earlier private master
remains byte-identical. The root must diagnose this port-side save /
thumbnail frontier before claiming usable 720p parity.

Specific source candidate for the failure: the existing qualified
named menu/checkpoint row capture is explicitly restricted to
640x480/pitch2560. At 1280x720 that guard sends the request through the
original full-frame `rend_do_screen_capture`, which requests
`x*y*3` bytes = 2,764,800 bytes (675 whole physical pages before
allocator overhead), exceeding the last completed observed 579 pages
if it needed fresh physical commitment. This is a plausible concrete
risk, not proof of the exact failing allocation or the fault-time
available memory. Existing row sampler is dimension-parametric;
qualify a separate explicit 1280x720/pitch5120 named thumbnail scope
against exact full-image sampling and original callback lifecycle.
Preserve the original callback and full capture for ineligible users;
no fence/synchronization change, forced capture success, lower
quality, artificial state or held diagnostic lane. Actual 720p save
and independent cold replay must be established separately.

## January 1, 22:19 ET: persisted resolution through normal Quit

Separate ordinary run of the verified non-HD-thumbnail D16 title
(same XBE `e1785ce06f3c844f065a10a2c7fde65496cf7f1e009a4e480c8d4b1047e48487`)
started from a fresh exact GraffitiRoof save copy and the independently
verified private HDTV settings. Original Graphics menu selected 1280x720x32
(f720, Accept f809), first ordinary normalization reopened 640x480
(source616–620, context2); actual second selection f1016 and Accept f1105
changed to 1280x720x32 (621–628, context3). Main menu completed f1282
with pitch5120, and actual keyboard Down navigation selected Quit at f1480.
The original Quit dialog appeared (629–630/f1592); a real Y input invoked
source631 `quit` and module unload through source642 `shutting down`.
Completed display close status5 at f1705/1705 with 7,104 free physical
pages, no GL errors. The expected new entry stage7 followed with a different
stack base, and the first completed frame on that reboot was again
1280x720/pitch5120 (t386.153, context1/f1), rather than the initial legacy
640x480. The host then stopped the guest normally. This is actual persistence
of the original resolution setting without touching the game configuration
file manually, not a new gameplay checkpoint. The independently retained
original GraffitiRoof master remains byte-identical; a private stopped copy
of the new settings-bearing HDD is available for the candidate's normal
cold-start test. No game content or private artifacts are included here.

## January 2: nested preview and conditional cinema geometry

The exact optional geometry host fixture now exercises six authored
nested viewports, including off-center/asymmetric rectangles and repeated
push/pop restoration, at 640x480, 800x600 and 1280x720. It checks the
unchanged stored rectangle and independently expected centered viewport,
workspace, and redundant-update status. It also checks both bar positions
at five original authored animation heights against the original vertical
fraction, with the explicit named black material and ordinary art.
All six builds (feature absent/zero/one, O0/O2, ASan/UBSan) independently
pass 672 checks each. No production geometry or allocation policy changes.

Original model preview code uses the fixed 45-degree projection and
one nested viewport. The optional nested workspace is 960x720 at
1280x720, preserving the original projection aspect while mapping the
authored rectangle into the central image. Root world remains 16:9.
The source audit finds no duplicate aspect transform. Actual nested preview
rendering has not yet been independently compared in native mode.

The original animated cinema bars retain their authored 0–60 height
out of 480 (0–90 at 720); a full-width black or repeating bitmap meets
the existing conditional expansion rule. The particular authored cinema
material is not established by tracked source; it would be incorrect
to claim the bars reach both screen edges simply from the mathematical
test. Native appearance remains pending; no asset/material change is
justified by this host-only test.

### Minimum physical 30 FPS acceptance (not yet measured)

After the third ordinary 720p restore, the settled A01 wall window
f2436–2509 measured 73 returned presents over 62.071 host seconds
(1.176/s), with no upload/subimage change or GL error. The covered
10-second minimum was 0.679/s. This is a descriptive Xemu host
observation, not a prediction of stock physical Xbox speed. Neither
the nominal guest refresh count nor the original smoothed process FPS
value is an independent calibrated physical elapsed-time measurement.

For stock 64 MiB hardware, select the real 1280x720 mode in the
original menu, verify persistence after ordinary cold start, and
confirm 16:9 geometry without stretching. Repeat with unchanged
quality and the same exact build. After normal Load Game/Play and
at least 60 completed warmup frames, take separate measured active
movement and active rooftop-combat windows of at least 60 physical
seconds, excluding menus, loading, death, saves and pauses. Repeat
independently with a heavier map and a boss before campaign-wide
acceptance. A calibrated physical elapsed clock and legitimate actual
completed-presentation acquisition are required; use the existing
stable display receipt's exact mode, distinct submitted/next buffers,
consistent lifecycle, zero GL errors, and completed attempts only if
such a reader is actually available. A real display measurement must
also distinguish submitted frames from distinct scanouts. Require
at least 30.0 completed presents per physical second overall and in
each covered interval of at least ten seconds, with a maximum sample
gap of 3.5 seconds (prefer a noninterfering shorter acquisition).
Do not infer per-frame 33.33 ms pacing from sparse records, count
in-flight presents as completed, or use Xemu host throughput as a
physical rate. This physical test remains outstanding; there is no
current physical-console timing acquisition in the cloud environment.

### Pinned HD isolated original-map test build

The existing original-supported diagnostic builder now has a separate
explicit `--profile recovered3-hd` option (the existing defaults and
480 profile stay unchanged). The retained ordinary HD baseline has
dual color, D16 depth, true widescreen and original 720p menu enabled;
its canonical entry source and normalized entry object are identical
to the already-qualified 480 builder. The HD executable/map/XBE and
Makefile have independent exact hashes, original pinned PBGL head,
and an independently rechecked ordered 71-input hash manifest.
The link recipe's separate exact 78-argument shape is checked;
only map output, PE output and the original entry object carrying
the existing read-only `-map` literal may differ. No original
function, gameplay state, data file, device settings or import
substitution. Baseline default remains recovered2.

Actual private builds of E02P03_A02 and E03P03_A03_R01 produced
32318→32319 exact symbol identities (sole pre-existing diagnostic
readonly literal identity), unchanged 29 constructor segments/
198 pointers, identical 88 original kernel imports, original CRT
entry owner and 2 MiB stack reserve. All linked inputs remained
identical and all 26 original data files remained byte-identical.
A fresh stock480 E06P03_A02 regression also passed original
32311→32312 identity rule and the same import/constructor guards.
Link/build only; no native geometry or FPS claim at this stage.
An actual HD scenario must use previously persisted legitimate
original 720p preference disk and HDTV EEPROM, and show actual
1280×720 completed-mode evidence. An isolated original map never
counts as ordered campaign progress.

### Actual matched Gatoroid cinematic, widescreen and control

The new pinned E02P03_A02 HD isolated original-map build,
XBE fa96fbb2fff7bc9fae57c2bf716c207db3989680f419bc60680d089798abd681,
ISO 8c38ee0f09ec839de40560b7d4428ccc8bb1a98053b85c7f861eba67958ddc5f.
A copied original persisted 720p preference disk and legitimate
HDTV EEPROM; no altered game setting or saved state. Original
map allocated650, connection ACK679–681, camera683/686, HUD691–692,
sky698. Actual display1280×720 pitch5120, distinct submissions,
completed=attempted and GL0. Existing stock480 E02P03_A02
original diagnostic f26/41 reference is the same authored intro.

Both actual HD f26 and f41: every RGB pixel is black in y0–89
and y630–719 across all1280 columns; first/last nonblack rows
90 and629. Both 480 reference frames: exact black y0–59 and
420–479 and active y60–419. There are no exposed side patches
within bars. HD active side columns x0–159 and x1120–1279
outside the centered960-wide world crop are actual new scene:
f26 85,939/86,400 and 86,400/86,400 nonblack pixels, f41
85,937/86,400 and 86,400/86,400. Independent numeric resize
comparison, HD centered960×540→640×360 uniform versus entire
1280×540→640×360 anisotropic, measured RGB mean absolute error
to original active480 scene f26 4.6387 versus12.4062 (on255),
Pearson0.926103 versus0.559300; f41 2.4226 versus12.3856,
Pearson0.967892 versus0.557834. This is genuine wider world
framing rather than horizontal stretch, not a bit-identical
camera/animation claim.

Real Space input f41→50 removed bars and restored ordinary
centered HUD/boss bar. Actual Alt f54 consumes one pistol
round (25→24), visible muzzle; real Right f58 reaches the
right ramp, player health100→76 with incoming red damage
indicators. Actual green boss bar f50/54 spans690 pixels then
f58 spans682, consistent with one original 5HP hit of450.
No boss defeat or natural exit. Seven valid actual completed
frame receipts GL0. Scene free1039 pages in cinematic f26/41,
876 f50, 871 f54, 820 f58 (60.797 MiB occupied); this is an
actual sampled heavy 720 scene, not full-game worst case,
physical FPS or campaign acceptance. Host stopped deliberately
at held f58 after control/damage proof, not normal Quit.
Nested model previews remain normal-source unused; no
scripted activation or further scope claim.
