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
