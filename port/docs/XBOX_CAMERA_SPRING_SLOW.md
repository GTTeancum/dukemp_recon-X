# Optional slow-frame camera spring stabilization

Original R55 native clock measurements directly demonstrated repeated
400–500ms source-frame intervals after genuine jump motion, with camera
sweeping out of view. R57 retained identical timer and ordinary genuine
input; after another real jump from the restored ventilation roof,
actual1174 showed Duke at the taller ventilation unit, upright1188 at
its side, then subsequent frames sweep across other buildings. No new
stable checkpoint was committed. Original spring source has normal
`pos + force*dt` step; host characterization shows stationary spring K5
expands and alternates at .45/.5 instead of converging. Normal camera
location is required for practical control. The port should not force
camera targets or game state and does not change gameplay clock.

Default-off `DUKEMP_XBOX_CAMERA_SPRING_SLOW` only opts into exact
`game_module.cpp` camera helper. Normal dt≤.2s and custom/invalid
parameters fall through to byte-identical original implementation.
For actual admitted `.2<dt≤.5` and original default spring/damping,
use 2 equal substeps for dt≤.4 and 3 otherwise; same original target,
slack, full-frame original target displacement/damping, and the same
original source force/normalization arithmetic per step. Publish only
complete finite result; no target override, snap, dt/physics, controls,
actor/game state, input schedule or visual quality change. This is a
numerical correction for atypically slow frame intervals, not exact
legacy unstable slow-frame behavior. Default OFF retains it.

Actual host root/helper pinned O0/O2 both PASS 41,155 normal/custom
fallback bit-exact tests, 27,027 slow oracle tests using stationary
and moving 3D reference, 12 refused no-publication inputs (synthetic
ordinary numerical tests only). Source header
9e1cc0096f5a0209379203f1e6232d1d8f494851a5ceb1d5ad6d1c091f41cc89.
Full 599 CMake rows OFF/ON change only original game_module.cpp;
actual generated approved overlay exact source baseline
8aa7a7a7ee37cd5c65c4857d5384941f29dc4d799f3bce6dc3b89c9aeea8138d,
ON 853c47594b34bfd17e1682df91b2cf0d2cfc94433b15f5c58f7a9260854a4e3a.
Root/helper actual canonical target OFF56736 normalized
e689fa754efc522322af7106030315b16551931337d747b4ec27eeb4c39ccee8
exact original raw; ON59190 normalized
14a0dc3c1fc65063d197eb847f4af98ad0d10c8d15e466531b97edd02f508253.
Exact original namespace member240 59448B, ON61962B normalized
76ebc5757624d190a69305034ff51673d4127796e6a6b5549f7450f28305bc96.

R58 private isolated normal trial from R57, one duke_base archive
member240 changed (317 order/other exact members), only argv26.
Exact original relink map except timestamp, no omitted or new public
symbols, all previous imports, ctor/module audit and all30 named prior
receipt bytes/owners/writable ranges; exactly two new private math
helpers only. Six extra member read-only constants resolve to existing
same original module owners. XBE
a6a520afd632ac4193bea4a4884ed6add2af4cfcc957684bba4483e615d80c57;
ISO cc10b55ef0c8162c06f0a9b248d049325d9c37f1d2d4ef0183f4261ea539e5b4;
27 private disc identities exact except XBE. Same pristine ventilation
checkpoint normal cold diagnostic launched. No native stabilization,
frame rate gain, or completion claim yet.

Actual R58 normal trial from exactly same pristine ventilation save:
A01 ACK745/F9 A02 ACK953, upright1675 HP68/pistol154/pipe8/Nuke1.
Same genuine fresh Ctrl/Right double-jump edges as R55, prior calls1694
(44>400ms,27≥500ms) through1721 (53>400ms,29≥500ms), actual movement
1704 reached first ventilation top beside taller unit; after continued
neutral input, actual1780 camera stayed centered on upright Duke.
Between sampled calls1721→1787 there were66 intervals, only1>400ms,
0 additional≥500ms, and centered scene. This is observed behavior of
this trial, not a controlled performance comparison or proof that every
camera path is stable. Original F5 source955–962 saved first fan top,
frame1821 `PROGRESS SAVED`. Subsequent genuine double jump moved over
vent and reached adjacent taller building; settled upright1942 on its
new small rooftop (HP68/pistol154/pipe8/Nuke1). Actual F5 source963–970
original screenshot and four world states, frame1980 `PROGRESS SAVED`.
No other source or save shortcut.

Genuine Right and double-jump moved to next metal catwalk2057, actual
SWAT enemy visible and later combat HP56 then20. Actual original
automatic death recovery reconstructed saved worlds and completed A02
ACK1102 following original death, no manual F9 after combat; frame2124
upright at newly saved higher small rooftop HP68/154/8/Nuke1. This is
new genuine automatic death recovery success at this checkpoint, not
universal cure for R53's separate restore failure. Camera remained
usable through movements/combat in this sampled run. Escape1103–1108
normal menu; final display2127/2127, resource4743/4743 GL0/free567, no
persisted abort. New higher rooftop master SHA256
4f74b8adb06b99248b1f93c23c5f5e76d4d61fe430ca0dd7d378727c8d5a2607;
separate actual metadata and cold restore to follow. Earlier pristine
ventilation master remains. First part not yet completed.

Higher rooftop save independent actual readonly metadata PASS266,
duplicate132B,3813797B/933 reads, changed SHA256
dcc7ad506d96ac654f123d713241e59bb7c953d937e34726d12f46397e8755ed,
FILETIME134431971340000000. R59 normal independent cold test from exact
pristine 4f74b8… master adds only independently native-positive optional
particle owner; all camera/timer/diagnostic owners retained exact.
