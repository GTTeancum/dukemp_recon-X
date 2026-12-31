# Optional original four-color stream arithmetic

The existing shared color stream adapter already loads groups of
four 32-bit colors before writing them. The candidate returns the
four add, no-alpha add, scale, and constant scale operations to
bounded register MMX groups, retaining the original port adapter's
load-before-store grouping, exact per-byte arithmetic and scalar
tails. Shifted overlapping arrays within a valid allocation preserve
the earlier adapter grouping; no claim about a wider overlap
contract in the original executable. The two scaled-add wrappers
remain unchanged. All new MMX groups perform EMMS and declare the
x87/MMX clobbers. No output format, shader, texture, table owner,
or source timing changes.

Default-OFF Xbox-only `DUKEMP_XBOX_RGB_STREAM_MMX=ON` scopes to
the existing p3shared rgb_stream source. Root host O0/O2/Os
OFF and ON all passed 14,843,846 assertions per configuration:
independent byte-pair reference in all four lanes, untouched input,
valid in-place/overlap groups, exact one-to-seven color extents,
empty input, constant/null second input and x87 restoration. Root
combined prior packed RGB option at O2 trap-UBSan OFF/ON stream
also passed the same count. The explicit MMX memory widths are
qualified by source/target inspection, not assumed from a sanitizer.

Fresh root CMake OFF/ON each 100 compile rows, only ON rgb_stream
has the new definition. Generated exact SHA256
0314d1ccc52df870c0ea19fd2e2dbf91f034a71cf8f31235a1126e3b58950aa6.
Actual pinned target -Os compiler output OFF6365B/ON2766B, with
.text5030→1236 (-3794), BSS24 unchanged, readonly constants
16→12 bytes. The original game archive has the same OFF code
plus two zero padding bytes; the symbolic relocations and other
section data/flags match. All six public stream functions and six
stream-pointer storage identities are retained; scalar rgb_add
and rgb_scale are already-existing imports, unused memcpy import
removed, compiler-local constants differ. No native FPS or
campaign-parity claim. Keep option OFF until genuine qualification.

Host reproduction from port:
```sh
{ printf '#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n'
  sed -e 's/unsigned long/uint32_t/g' -e 's/__fastcall//g' functions/rgb_add.cpp functions/rgb_scale.cpp functions/rgb_stream.cpp
  cat tests/xbox_rgb_stream_mmx_smoke.inc
} > /tmp/rgb-stream-smoke.cpp
for on in 0 1; do
  clang++ -std=gnu++98 -O2 -fno-builtin -Iinclude -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_RGB_STREAM_MMX=$on /tmp/rgb-stream-smoke.cpp -o /tmp/rgb-stream-smoke
  /tmp/rgb-stream-smoke
done
```

## Isolated normal-campaign candidate R47

A private ordinary R45 link replay reproduced the exact original map
except the timestamp. Candidate R47 replaces only the single
071_rgb_stream.cpp.obj member in the existing p3shared archive;
all96 ordered member names retained, other95 member bytes exact,
original member6367 bytes to candidate2766. All other66 original
link inputs plus the two qualified USB owners remain pinned; no
other compile setting or current production default modified.
Only the old compiler vector literal was removed and two compiler
scalar literals added in that same member. All unrelated public
and private map identities, constructor layout, exact module/
dynamic-symbol table and named receipt roots were preserved:
12 modules, 198 constructors, 3111 dynamic identities, 23 receipt
roots. Static link diagnostic passed. Estimated mapped pages1288→1287
from the PE layout, not a measurement of actual free Xbox pages.

The actual private XBE SHA256
497a8e51320cde6635f7bc03ab2207eb05d94c6a176baf50af6af5f0a788351f,
normal disc ISO SHA256
de9d91ec37e00f8ee6938acf0c8d8ca0a5e86d9eb590c6fa4c30adc5e4838654.
All27 original private disc files identical except that XBE, using
the already supplied original game data privately. No new asset,
renderer state, audio, input, physics or camera modification and
no R46 append epoch enabled. Ordinary cold campaign replay with
a separate copy of the latest verified combat-cleared saved master
is the next qualification; no claim of frame-time improvement or
production parity from linking alone.

Actual R47 normal startup reached real title, Load/Play and
original F9 confirmation, source ACK882 and settled submitted1199
from copied latest combat-cleared save. Same HP45/pistol115/Nuke1,
same lower enemy/barrels removed, pickup retained. Against R45
cold replay submitted2922, 303,070 of307,200 RGB pixels matched
exactly despite ordinary different actor animation timing.
Representative fixed regions were all byte-exact:
left wall48,450 pixels, overhang7,452, floor13,200 and HUD24,960.
No artificial frame matching or source timing change. This is a
specific normal scene visual/control checkpoint, not complete
campaign parity or controlled FPS improvement. Ordinary input
and additional transitions still need qualification.

## R47 ordinary first-map progression beyond the AC obstruction

After the combat-cleared cold restore, normal USB keyboard movement
returned Duke to the left of the lower overhang. A real Right edge,
three completed frames, Space edge, three frames, Space release,
three frames, then Right release and twelve frames produced a
sliding pose at submitted1634 and standing beyond the air-conditioner
at1646. Two more actual Right frames followed by release and five
completed frames collected the original health and ammunition pickups:
submitted1701 showed +100 and 10 AMMO and HP144/pistol125/Nuke1.
The ordinary overhealth decay reached HP100 before saving. The upper
pig remains; no map-exit or complete-route claim.

Normal F5 produced submitted1993 with PROGRESS SAVED,
HP100/pistol125/Nuke1 and source serial887 quicksave, 888–889 original
128x64 screenshot, 890 saving e01p01_a01, 891 saving e01_sky. Normal
Escape reached original pause/menu at submitted2019 and serial892–897,
including the original thumbnail callback. The private guest was stopped
only after this, preserving a new immutable save master; independent
cold replay is still required. No injected game state, artificial
camera placement, or source override was used. This is a progression
checkpoint with R47 enabled, not whole-game qualification.

## Independent cold return, crate mantle and next building

The previous save's separate disk metadata probe returned two equal
terminal132-byte records, status1/checks266, exact3,447,758 bytes.
The untouched private master was independently copied for a normal
cold boot. Original title613, Load615, actual profile and Play ACK745,
F9 prompt and second F9 restore ACK882 led to submitted4977 on the
far side of the AC, HP100/pistol125/Nuke1 with both pickups absent.
Distinct Right HID input led to the crate at submitted5005. A
real jump and Up mantle reached the top of the crate (5115) and the
original double-jump instruction. Two attempts fell and the game
restored its checkpoint normally (ACK1003 and1091), retaining
HP100/pistol125/Nuke1 at the previous safe position. No synthetic
progress was recorded from those attempts.

A further original two-jump crate approach reached submitted5537;
the separate jump sequence started with Ctrl down, one frame, Right
down, one frame, Ctrl release, one frame, Ctrl down, two frames,
Ctrl release, two frames, Right release, three frames. Actual
submitted5580 showed the first jump; 5583–5585 traversed the gap and
grabbed the next building's ladder; 5588 displayed PRESS UP ARROW
TO CLIMB. Four actual Up1500 HID pulses with completed-frame waits
climbed the ladder, mantle visible5680, then safely standing on the
new building's balcony submitted5690, HP40/pistol125/Nuke1.
The upper pig remained behind. Native F5 source1093–1097 and
PROGRESS SAVED submitted5721 confirmed the new checkpoint; Escape
1098–1103 returned to the original pause/menu and thumbnail callback.
The guest was stopped only afterward; independent metadata on a
separate copied disk passed266, two exactly equal132-byte terminal
records, 3,449,255 bytes in844 reads including EOF and verified close.
Both previous and new private masters retained. The next building
cold load, subsequent route and first-map exit remain unverified.

A second independent normal cold boot from the new next-building
save (title613, Load615, normal Play ACK745, two-step F9 ACK882)
restored the new balcony at submitted1464, HP40/pistol125/Nuke1.
Distinct Right2 completed frames and release collected the original
10 pipebombs and displayed the game's control explanation at1500,
confirmed 10 in the ammo HUD at1521. An attempted backward approach
to the second AC fell and the original game restored normally;
no new save or first-map exit was claimed.

After the ordinary restore (ACK1005), the player recollected the ten
pipebombs and reached the second AC via a normal double-jump and
Up mantle (1775 hanging,1802 safely standing). Walking four
completed frames to the right reached the next pig at the stairs;
the player took damage at1841 and the original game restored the
earlier checkpoint (ACK1129). That attempt is not an advancement.

The next genuine Right input recollected ten pipebombs at1899.
Ctrl held two completed frames, Right held two, Ctrl release one,
fresh Ctrl held two, then both released and three frames produced
standing on the top AC/ledge at1991 without nearby attack. Real F5
submitted2035 with PROGRESS SAVED, HP40/pistol125/pipebombs10/Nuke1;
original source1134–1138 saved the map and sky. Actual Escape2064
source1139–1144 completed original menu/thumbnail. The new private
master was preserved after the guest stopped; its independent
metadata probe on a separate copy passed266 with two exactly
equal132-byte terminal records, 3,449,255 bytes read/844 calls
including EOF, clean closure and a distinct saved-file digest from
the previous master. Earlier immutable saved masters retained.
Independent cold replay of this latest ledge is pending. No first
map exit or progression claim beyond the new saved position.

## Natural second-area load and controlled movement

A fresh independent ordinary R47 cold boot from the high-ledge
checkpoint reached main title613, normal Load615, Play ACK745,
original F9 prompt and second F9 ACK884. Submitted912 restored
the safe high ledge, HP40/pistol125/pipebombs10/Nuke1. Distinct
Right2 reached submitted943 overlooking the stair pig. Actual Z160
then Z400 produced an original pipebomb detonation at976, the pig
was removed, +7 HP, HP47/pistol125/pipebombs9/Nuke1. Source888–894
loaded original weapon/projectile/explosion scripts. Actual F5
source895–899 and submitted1001 preserved the cleared high ledge.
Further Right2 collected 10 pistol ammunition at1027, then Right1
stood on the next box (1088).

Ordinary further movement reached a lower doorway and another
enemy. Source902–906 recorded world allocation, server loading
and original world script read for e01p01_a02, with real original
area definitions and actor scripts 948–967. The next scene was
visibly distinct at submitted1227, HP47/pistol124/pipebombs9/Nuke1.
Source1091–1098 also loaded the original e01_stats world. Source
serials 968–1083 were not captured by this bounded source logger;
no missing connection or transition ACK is inferred. Actual F5
at1289 saved both e01p01_a01 and e01p01_a02 plus sky and stats
(source1100–1106). Distinct normal Right2 inputs moved through the
new rooftop across submitted1316,1352,1378, ending safely before
the next gap. Normal F5 at1417 saved all four worlds (1108–1114)
with HP47/pistol124/pipebombs9/Nuke1. Normal Escape1441 and
1115–1120 returned to the original menu with thumbnail callback.
Independent metadata on separate copy: PASS266, two equal132B
receipts, 3,568,171 bytes read in873 calls including EOF; clean
closure and distinct digest. Previous masters retained unchanged.

This proves normal load/save of the second area and actual movement
in the new scene, not a full episode part clear; exact active-map
connection evidence is still needed in the independent cold replay.
No synthetic state, map command, manual later function entry,
or claimed first-part completion.

Independent normal cold replay now proves the active second-area
identity. Original title613, Load615, Play ACK745 at the earlier
first-area checkpoint, then normal two-step F9 source746–748.
Source768 restored e01p01_a02,835 confirmed restored from saved file,
926–927 actual A02 connection,952–953 actual A02 accepting and ACK.
Submitted1045 restored the new roof before the sloped-roof gap,
HP47/pistol124/pipebombs9/Nuke1. Distinct actual Ctrl/Right and
second Ctrl produced submitted1065 and1068 beyond the near edge;
the attempt fell and the original game began restoring the saved
state normally. No successful slope crossing claimed. This
establishes actual A01-to-A02 normal progression, correct second
area identity and cold resume with genuine control. The overall
Rooftop Rebellion Part 1 remains incomplete (profile still reports
no completed parts), and the remaining campaign is unverified.
