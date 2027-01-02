# Optional normal frame-clock observation

R54 actual combat and roof traversal sometimes produced repeated wide
camera sweeps. Original pipe-bomb ownership does not redirect tracking
to the projectile. The original source camera updates once per frame;
its spring K5 at a process dt clamped to .5s can overshoot beyond .4s.
This is a source-supported possibility, not proof of the real camera
delta. Actual submitted frames1186→1195 had 492 native vblanks over
9 completed presentations, 1195→1277 had 2799/82. These are observations
of presentation, not simulation time. Existing camera/game behavior
remains unchanged.

`port/tests/xbox_camera_spring/run.py` extracts the exact original
519-byte camera spring body (SHA256 369f1a26f6103e4c23f005293ccb6d9f68559d97432255503dc6e4ff94812d0e)
and independently checks stationary-target scalar recurrence across
168 cases/1344 steps per O0/O2. Both root and helper actual host runs
PASS. The source converges at normal 60Hz and alternates/expands at .5s.
This is a numerical characterization, not native game or camera proof.

`DUKEMP_XBOX_FRAME_TIMER_MEASURE=1` is explicit default-off and local
to `xbox_system.obj`. It records only the integer value already returned
by `port_frame_us` to the original frame owner. No clock queries,
changes to time or camera, source state injection, or pointers. Optional
100-byte source-owned receipt `duke_xbox_frame_timer_receipt` has magic
DUKE/FTMR/XGL1/RCPT, v1, size100, even sequence; count, valid interval
statistics, zero/backwards/over400000µs/atleast500000µs counts, full
64-bit last/max and current/previous 16-sample block maximum, current
and longest slow run. State2 indicates backwards timestamp. First
frame is excluded from interval counts. Only accept duplicate even
stable complete reads. The helper's independent ordinary synthetic
clock-input test passed O0/O2 including threshold, block rollover, 64-bit
and invalid backwards behavior. No actual native timing measured yet.

Exact source SHA256 56334b6650dfda2a7b7fa6884f4fd6235888d1cbf8a2c543b5d8f9c9fdedf00a.
Independent root and helper pinned NXDK target OFF8004 normalized
adc92481dd6cde5518f7e99dfc2a5674a5796a5ea590a486d644cf7931ff7afb
matches existing R54 owner byte for byte after COFF timestamp normalization;
ON9409 normalized c66f95e041730b5192303d6146e7c9c87251d2bd5409324f81475e5de2c84951.
Only one public typed receipt and four private accumulator locals are
added; imports unchanged. Default path unchanged. No new normal link or
native receipt result claimed yet. Improving ordinary render throughput
remains the preferred fix; do not force or rewrite the camera based on
this isolated numerical observation.

R55 isolated normal link from exact R54 replaces only private argv51
`xbox_system.obj`; all68 absolute original input rows unchanged,
baseline relink map exact apart from timestamp. All previous definitions,
constructor/module identities and 29 explicit mapped receipt owner/ranges
and initialized bytes preserved, one public 100B receipt at0x46d760 and
four exact private accumulator locals. Existing strong equal-set audit
unchanged; separate exact additive check 25→26 automatic roots. XBE
5d241798aa550e006cc0f60a9e3c10b5294698b1d7e07c6061ac958099ea24c7,
ISO 7eb03e4d840938d5bb618217d7b3afece13a7d2c73cecdb9f0eab3fa89d7c1bf;
27 exact private disc identities except XBE. Native cold trial begins
from separately verified ordinary ventilation rooftop save. No native
frame-timer timing result, camera cause, or production policy change claimed.

Actual R55 normal cold diagnostic from exact ventilation checkpoint
restored A01 ACK745 then F9 A02 ACK953, actual submitted876 same
upright Duke/HP68/pistol154/pipe8/Nuke1 and visible `PROGRESS SAVED`.
The new typed receipt is valid (status1/backwards0), duplicate stable
sampling. Neutral window calls896→912 (16 intervals), >400ms37→48
(+11), ≥500ms26→34 (+8), while completed presents894→911; previous
16-interval block max862984µs. Subsequent upright frame927 shows
camera can remain centered when target stationary despite slow inputs.
Before real Ctrl/Right double jump, calls965, >400ms53, ≥500ms37,
completed964 and previous block max221774µs. After actual input
released, calls987, >400ms65 (+12/22), ≥500ms46 (+9/22), completed985;
current block max942150µs and run12. Frame978 showed Duke at the
higher ventilation unit. While the camera then swept away to glass
wall997, calls1001, >400ms76 (+11/14), ≥500ms54 (+8/14), current block
max1409137µs, longest consecutive slow13; by calls1007/presents1005,
+15/20 and +12/20 beyond400/500ms from prior movement-end sample.
All from actual source integer clock, not load cumulative max,
vblank or overlay FPS. Strong measured association with original
spring dt instability, not direct camera operand/causation proof.
No camera forcing or simulation policy change; optimize shared
render/upload/reclaim work first. Further level completion remains
unverified.

R55 baseline continued repeated camera rotations while neutral and
HP68/pistol154/pipe8; no new clear checkpoint. Original Escape957–962
returned to menu. Last sampled completed1371/1371, resource42832/42832
GL0, physical141, no persisted abort. Exact disposable disk
SHA aae02d34176a42f1ba8e91bee42d6fa6c994412371dd379bc5c67cce56c42559;
pristine ventilation master unchanged. Optional independent R56 normal
slab lookup trial from same saved master retains identical timer owner.

## Current ordinary A02 initial gap observation, 2027-01-01 07:11 ET

After independently verified cold restore, actual ordinary movement
fell at the first gap three times and genuine game recovery returned
to the same HP27/pistol123/pipe8/Nuke1 save. Prior actual normal
R48/R50 crossed the same gap, so these are failed current inputs,
not proof of a broken collision or a wrong time unit. Current
100-byte timer observations have positive even sequence, status1,
no backwards clock: calls2838→2864 saw >400ms count166→192 and
>=500ms152→178 (26 of26 intervals in both counts). Calls2945→2964
saw >400ms248→263 and >=500ms228→242. Later settled recovery
calls3002→3038 had no new >400ms/≥500ms counts, latest 145109µs,
previous 16-interval block max279440µs. The ordinary runner sampled
single even snapshots for timer (not dedicated paired-byte
qualification), so treat these as descriptive observations.

Original process caps dt to .5s; original fresh boost gate needs
elapsed >.2s and height >= launch−50, and airborne deceleration is
10 vs grounded2000 units/sec². At slow actual intervals, both
overshooting a roof and missing a fresh boost window are plausible.
The prior unchanged original detached numerical jump model PASS29
is not a native collision reproduction. Try only ordinary genuine
controls in a naturally warmer, settled window with recent clock
blocks below ~.30s: Ctrl+Right together, one observed completed
frame, release Ctrl while keeping Right, one observed frame, fresh
Ctrl, one observed frame, then release. Do not pause or capture
midair. Frame waits after HID edges are lower bounds, not exact
source action times. No forced dt, no camera/physics alteration and
no claim that this procedure guarantees a successful crossing.

## January 2, 01:25 ET: host observer cadence comparison

Exact same ordinary stock 480p XBE, original Load Game/Play ACK745,
fresh copied genuine ledge checkpoint, completed f779 HP52/pistol107/
Nuke1. No input, guest pause or framebuffer capture in three adjacent
settled host windows. Only the **host-side** cadence changed: normal
reads display/entry/log/source on every loop, five extra named numeric
receipts each one second; light reads display each loop, other owners
and extras each two seconds. All actual reads retain the existing
named-symbol, duplicate-byte, identity/version and stable-even checks.
Same .2-second loop sleep, unchanged native source/clock/renderer.
Five-second guard intervals after host cadence switches were excluded.

| Cadence | Completed presents | Host seconds | Descriptive presents/s | Source intervals >400ms / >=500ms |
|---|---:|---:|---:|---:|
| Normal | 90 (813→903) | 69.742 | 1.290 | 57 / 50 of 89 |
| Light | 75 (905→980) | 70.886 | 1.058 | 61 / 48 of 74 |
| Normal repeat | 119 (984→1103) | 70.460 | 1.689 | 54 / 44 of 118 |

All three actual display scopes have GL0 and unchanged upload count.
The strict existing sampled performance oracle returns HOLD in all
three (largest changed-receipt gap 6.139/5.254/4.140 s), so the above
are explicitly descriptive deltas, not even full coverage of the
emulator threshold, much less physical Xbox FPS. Source timer paired
stable samples are nearby, independent of display endpoints. Final
actual completed f1114 shows the same position/HUD. The changed host
polling schedule did not improve the observed rate; retain the ordinary
observation cadence, no source/physics/timing change. This is not a
claim that emulator overhead explains the port's performance or that
physical 30 FPS has been demonstrated.
