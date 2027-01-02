# Recovered normal 64 MiB source profile (December 31)

This is a fresh build after a workspace reset, not a byte-identical recovery
of the R60/R61 executable, private diagnostics, or campaign checkpoint.
Source commit `5816bbdad4cae4a03c9e760026d2f22385bc4fc1` was intact. No
original game data, executable assets, firmware, captures, or private saves
are included with this source checkpoint.

## Dependency and core profile

Use empty build directories with the original source checkout and the public
dependency pins listed below. Follow XBOX_REPRODUCIBLE_RECOVERY.md for the
original installed-data layout and the pinned SDK build.

- NXDK `112f0f4a52076a6db1f8f67c6ca7b118cc9341e9`, all eleven recursive
  gitlinks verified; PBGL `017ab17c4530bf3e2ad446a50de9b18ea6011548`.
- LLVM official 20.1.8 Linux-X64 archive 2,021,269,412 bytes, SHA256
  `1ead36b3dfcb774b57be530df42bec70ab2d239fbce9889447c7a29a4ddc1ae6`.
- FFC `7ded1cc961cc725b8cf9dfe0d0762a562716e9d0`, header SHA256
  `efadfb5acdd4c25132ed371f95e933bd4a951f092adf0db3b7a355055ebc669c`.
- Ordinary Xiph libogg `3daf430dd4186a450caaaa8bd19b3ef2942cfe40` and
  libvorbis `aa7deae7d778550e5e9e16d6318c72a1f5f42a99`, using existing
  public source build recipe. No experimental decoder modifications.
- Actual host CMake 4.5.2, Ninja 1.13.2, GNU objcopy; SDK cxbe and
  extract-xiso host tools. Keep host dependencies outside source.

Let S be the checkout, N the NXDK directory, L the LLVM bin directory,
P PBGL, and F FFC. The common CMake configure uses:

```sh
cmake -S "$S/port" -B NEW_CORE -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$S/port/toolchain-xbox-core.cmake" \
  -DCMAKE_BUILD_TYPE=Release -DDUKEMP_NXDK_DIR="$N" \
  -DDUKEMP_LLVM_DIR="$L" -DDUKEMP_BINUTILS="$L" \
  -DDUKEMP_NXDK_COFF_OBJCOPY=/usr/bin/objcopy \
  -DDUKEMP_FFC_DIR="$F" -DDUKEMP_PBGL_DIR="$P" \
  '-DDUKEMP_MODULES=client;ds8;duke_base;gl;input;loaders;p3shared;pmd;prism3d;psm;skmod;granny'
```

For the actual fresh normal profile, append `-DDUKEMP_XBOX_<name>=ON`
for each of these switches:

```text
CAMERA_SPRING_SLOW CHECKPOINT_THUMBNAIL COMPACT_DIR_INODE
COMPACT_ZIP_INODE CORE_ONLY CPU_COPY_BLOCKS DUAL_COLOR_DIAG DXT_TEXTURES
FRUSTUM_DP GRANNY_NOEXCEPT HWLRU_HEAD_FIX LAZY_CHECK_STORAGE
LAZY_FRAME_CACHE LAZY_IMMEDIATE LAZY_LIGHTMAP LAZY_PARTICLE_ARRAYS
MENU_THUMBNAIL RGB_STREAM_MMX SOURCE_RECLAIM_DETAIL SOURCE_SLAB_LOOKUP
SOURCE_SMALL_STORAGE SOURCE_TEXTURE_CACHE VFS_INLINE_Q4 VFS_SMALL_BUCKETS
ZIP_LAZY_WINDOW
```

All other optional Boolean switches OFF, including GRANNY_ALLOC_TEST OFF.
SOURCE_CACHE_RESERVE_PAGES=1024 and VFS_BUCKET_QUANTUM=4. Original 16 MiB
fixed source pool retained. First compile the same source with both C/C++
release flags `-O0 -DNDEBUG`; discover actual .CRT$XCU relocations, write
a local CMake source-property include with exactly the original
constructor-bearing files and `COMPILE_OPTIONS -O0`. Then configure
the separate hybrid output with both release flags `-Os -DNDEBUG`
and CMAKE_PROJECT_INCLUDE pointing to that manifest. Confirm all 198
actual constructor-bearing objects and generated modules_table.cpp.obj
equal after normalization of only the COFF timestamp. Actual core counts:
client3/ds8 1/duke_base317/gl3/granny86/input1/loaders14/p3shared96/pmd5/
prism3d63/psm4/skmod2 = 595 units in 12 archives.

## Platform profile

Use a fresh private source checkout copy Q. The unchanged published dual
generator requires the older exact original display source from commit
`b6052725d26f9d757aa285aaff8f7be909d6f8e6`:

```sh
git -C "$S" show b6052725d26f9d757aa285aaff8f7be909d6f8e6:port/platform/xbox_pbgl_display.cpp \
  > "$Q/port/platform/xbox_pbgl_display.cpp"
```

The exact file SHA256 is
`6cfaeddb5c8a048300821e811d22ca28984ce0d1b5e3fa1aec7294ece4969bba`.
The later source adds optional census calls (OFF in this profile);
do not weaken the generator's source identity assertions. Actual generated
dual/wrap/slab SHA256
`d94e730f5695b2a5c10155b405d9dca4a6fb1068c2cc3cc5525aa34d4d875bff`.
Set NXDK_DIR, LLVM_BIN, PBGL_DIR, XIPH_DEPS and XIPH_LIB to the pinned
local public dependencies and ordinary built Xiph archive. Set the
following build_xbox_game.sh environment options:

```text
DUKEMP_XBOX_USB_KEYBOARD=1
DUKEMP_XBOX_USB_STABLE_POLL=1
DUKEMP_XBOX_SDL_NATIVE_ATOMICS=1
DUKEMP_XBOX_AUDIO_QUEUE_TRACE=1
DUKEMP_XBOX_AUDIO_THREAD_TRACE=1
DUKEMP_XBOX_AUDIO_STREAM_MEASURE=1
DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M=1
DUKEMP_XBOX_AUDIO_DECODE_DEPTH=1
DUKEMP_XBOX_SDL_AUDIO_THREAD_TRACE=1
DUKEMP_XBOX_APP_STACK_KIB=128
DUKEMP_XBOX_PBGL_METADATA_STEP=64
DUKEMP_XBOX_COMPACT_MIP_METADATA=1
DUKEMP_XBOX_PBKIT_PUSH_KIB=128
DUKEMP_XBOX_STAGE_PRESSURE=1
DUKEMP_XBOX_STAGE_CAPACITY=1
DUKEMP_XBOX_STAGE_SHARED_SLAB=1
DUKEMP_XBOX_GL1_INDEX_RANGE=1
DUKEMP_XBOX_SMALL_CONVERSION=1
DUKEMP_XBOX_HEAP_PRESSURE_TRIM=1
DUKEMP_XBOX_FRAME_TIMER_MEASURE=1
DUKEMP_XBOX_GL1_WC_COPY=1
```

Invoke `bash "$Q/port/tools/build_xbox_game.sh" HYBRID_CORE NEW_GAME_OUT`
with other platform options unset. Actual Makefile used NXDK_SDL=y,
NXDK_USB_ENABLE_HID=y and link `-stack:2097152 -opt:noref -opt:noicf`.
Ordinary owner checks passed: allocator21, texture35, indexed11,
PBKit48, PBGL10, SDL audio30, HAL6, atomic9, HID/OHCI18, compact mip
13 archive plus 2 replacement recipients. Fresh XBE SHA256
`601382438ed435d65ac3bc452d4a40f768aa4df5c9be1d9e1121138d6df0a55d`.
Packaging and compile timestamps may vary. The profile does not include
the separate stage-heap trim, C-only packed index, or reduced primary
stack diagnostics. Those are individually qualified options, not
silently selected here.

## Actual normal source observations

Fresh regular entry stage7 reported 16,384 total physical pages, 14,154
free, 2,097,152-byte real primary stack, 640x480x32. Original menu
script594 and attract-demo ACK596. Genuine ordinary keyboard selection
Easy (new 0) and ordinary intro e01_intro ACK656, spawn657, avatar659,
camera662 and HUD671. Real Return dismissed the story; original TV
finished naturally, then actual e01p01_a01 and sky allocation/HUD805/811.
Submitted native frame654 showed the actual first campaign world, Duke
and HUD. Original F5 at source818–825 saved map and sky state, completed
the 64 original thumbnail row reads, opened the name dialog; ordinary
Return closed it, and the visible Load Game screen frame839 subsequently
listed My Game, Episode 1 Part 1, no parts completed. This is a visible
named slot, not yet independent saved-file metadata or matched restored
control. Ordinary Quit confirmation issued source841 quit, followed by
disconnect and state-saving 845–847; subsequent automatic boot was
observed, but no stage9 sample captured. Therefore no strict clean
quit or cold-resume validator claim.

The next normal attract mode e02p01_a02 reached actual source ACK719,
then logged light map backing allocation failed (720). The runner's
bounded frame query stopped on an unavailable receipt and closed the
guest; this is separate from a campaign restore and not a proved
underlying failure mechanism. A quiescent test HDD copy is retained for
independent original named-file metadata and subsequent normal load.
The earlier high-roof/catwalk save was lost with the workspace reset.
Analog audio selection is genuine; physical output audibility and full
campaign completion remain unverified.

### Independent actual save verification

The published single-path detached save metadata diagnostic, on an exact
disposable copy of the quiescent test HDD, independently returned two
identical terminal132-byte PASS receipts: seq2/status1/stage0/WinError0,
266 hash self-checks, actual 3,372,077 bytes in 825 reads including EOF,
same-handle unchanged metadata, actual close and owned E mount cleanup.
This proves the visible My Game slot was written to the original named
file. A private checkpoint archive outside the temporary VM retains a
hash-verified copy of that generated test HDD. No game media or test HDD
is in Git. Strict original quit/stage9 and matched cold-resume control
remain separate open tests.

### Separate reduced-primary-stack trial

After the second attract demo lightmap allocation failure, the existing
previously qualified 1536 KiB stack diagnostic was selected for a new
separately labeled link, not made the production default. Only actual
xbox_main.obj changed (18,259 to 18,273 bytes); the other 34 local
platform/SDK replacement objects were byte-equal. The same core archives
and SDK dependencies were reused. Actual PE reserve/commit changed
2,097,152/4,096 to 1,572,864/4,096; every one of the other 26 original
disc files is byte-equal and only the XBE differs. Candidate SHA256
`0f54553ee555077dd5f34ba7bab2c3776e1a0301e0f481bf1ebda1bd6726f740`.
Native cold boot and original named save restoration are the next tests;
no universal stack margin or corrected gameplay claim yet.

#### Follow-up classification and ordinary menu settings

The source lightmap fatal message does not by itself identify the reason.
The existing named 60-byte `duke_xbox_lightmap_receipt` in the ordinary
lightmap owner records status3 for rejected dimensions/extent, status4
for virtual reserve failure, and status5 for commitment failure. Collect
the valid unchanged receipt in a later normal run, not unrelated memory.
The last R62 samples before the fatal message were 857 available pages
and 3,035,136 bytes of live GPU storage; neither is a fault-time sample.
The original static bitmap's published identity and process-long lifetime
are essential. Do not shrink the surface, free it on a frame boundary,
skip its guard or claim a specific memory shortage without the actual
request result.

Original Game Options exposes a legitimate Demos ON/OFF toggle. Use only
the actual visible menu, navigate to Demos, accept OFF through the separate
Accept button, and verify the UI and original subsequent behavior.
Original handler ID50 toggles demo selection; Accept ID2 applies archived
g_demo=-1. The original quit path stores configuration. This is an
ordinary optional player setting, not an edit to the saved profile,
skipping original gameplay, or changing lighting quality.

The isolated reduced-stack candidate's first cold attempt stopped on a
host QMP timeout before a nonzero entry receipt. This is not proof of a
game fault or a stack failure. Its actual PE entry RVA, XBE encoded entry,
image extents and owner identity were independently checked; only the
existing stack guard literal and matching reserve differ. The actual
guest stack bounds and original startup must still be observed.

The second reduced-stack cold attempt was stopped after three host minutes
without a nonzero entry. The unchanged 2 MiB baseline on the preserved
save copy subsequently did report native stage7 and 14,150 free pages.
The original menu reopened and showed the durable My Game slot again;
the second attract demo nevertheless restarted the guest after actual
connection ACK, before a confirmed Play/resume action. The new lightmap
receipt remained at its static initial value in the collected samples;
the earlier fatal message remains genuine, but no precise failure status
was recovered from this run. The source and actual saved HDD are retained.
An independent fresh ordinary launch is testing the actual menu's
original Demos Off setting before starting gameplay. Neither failure
reason nor restored player control is certified yet.

Host-only regression: 78 existing campaign collect/pacing/validator
tests passed. The audio cache-budget test had a stale extraction boundary
inside the newer conditional loop threshold; the split test hardcoded
the old threshold. The test-only correction extracts balanced original
source, preserves default host/native 16/2 MiB soft targets, and executes
the original observer with both 4 MiB and 1 MiB loop criteria. Actual
O0/O2 direct scripts passed all seven budget cases each, all four split
configurations and 25 loop policy checks each in four configurations.
The original production audio source and both threshold definitions are
unchanged. These synthetic metadata tests do not prove audible output.

#### Fresh blank profile and original attract-demo data risk

The fresh ordinary blank profile reached real source startup, menu and
the original first attract demo (e03p01_a02). Its visible Game Options
screen could be opened through ordinary keyboard input, but the guest
restarted before a confirmed Demos Off acceptance. Sampling every
existing stable lightmap receipt in this epoch produced 67 nonzero
samples, all status1. The last had 938 requests, five actual growths,
102,400 committed bytes, request304, and 49 available pages before and
after. This is real pressure, not a captured lightmap rejection. A later
original launch again selected Easy through genuine New Game input and
entered e01_intro. No saved-game restoration or completed map claimed.

Ten actual plain-loader ENOENT messages in the preceding e03p01_a02
attract demo name one expected volume, maps/e03p01_a02/area_switch3/avolume.
Read-only exact membership checks of the supplied installed and staged
ZIPFS central-directory manifests found no such normalized case-folded
entry or standalone file. Source item registration does not prove
payload existence: the original plain loader leaves memory absent on
failed reads, the original area's volume use safely returns false
when no volume is available, and its ordinary switch overlap cannot
trigger without a valid volume. The demo continued; whether the
corresponding campaign transition is affected must be observed during
genuine play. No invented volume, source event shortcut or external
game data will be substituted. Preserve this content risk separately
from memory and port behavior.

#### Actual normal first-level control and persistent menu option

In the next ordinary blank-profile epoch, genuine keyboard New Game Easy
(selected source600 new 0) went through e01_intro and the naturally
completed original TV scene. Actual e01p01_a01 source load/allocation
753/754, avatar/connection and HUD805 progressed to the actual
completed non-letterboxed frame623 with Duke and health100.
Real Right+Attack and ordinary jump/rejump key edges produced actual
successive frame639/661/685/701 movement across the rooftop. An actual
enemy fell on the pipe platform, Duke's visible health recovered to81,
and the HUD showed pistol ammo30. This is actual local gameplay and
combat, not a scripted simulated route. Normal Escape was accepted and
the original pause menu opened. From the resulting settled playable
position, ordinary F5 created source833–840 save/thumbnail/name dialog,
then genuine Return accepted My Game. Independent file verification of
this newer save is in progress; the earlier verified backup remains
intact.

While paused in that actual first level, ordinary Options → Game
was opened. Four genuine Up taps focused Demos; its ON glyph was visibly
selected, and one real Return changed the original control to OFF.
Down navigation and a verified highlighted Accept returned to the menu.
Reopening the same original Game Options subsequently showed Demos OFF
(frame903), with the other settings unchanged. Actual original Quit
confirmation issued source860 quit, state saves864/865, unloaded original
modules866–873 and source874 system shutdown. The next automatic original
boot reached menu scripts610–613 without starting an attract demo; native
submitted frame218 showed the ordinary black-background menu. This
verifies the legitimate player setting persists across the observed
restart. It is not a change to the original defaults or source. Stage9
was not captured, so the formal strict clean-quit receipt remains held.
The guest was closed through standard host QMP after the new menu, and a
quiescent test HDD copy retained for independent metadata verification.
Full A01 exit and campaign completion remain unverified.

One new original sound admission error appeared at source793 for the
first map music entry. Exact directory membership confirms the entry is
present in both authorized installed and staged archives; no music bytes
were extracted or reproduced. Original sound_device_t::read_sound logs
this after the file-read path if the real port_sound_new returns NULL.
The exact rejection reason is not exposed by this message or the existing
published-sound receipts. The 1 MiB loop-stream classification occurs
after successful sound admission, not at this return. The game continued
to actual control, but full soundtrack/audio parity remains unverified.

The newer rooftop My Game file subsequently passed the existing independent
native read-only metadata diagnostic on a disposable byte-equal copy of
the quiescent HDD: two identical 132-byte terminal records, seq2/status1,
all 266 native hash checks, 3,377,495 bytes in 826 reads, actual EOF,
stable same-handle metadata, real close and temporary mount cleanup.
The first attempted host receipt timed out before a terminal record;
the second completed successfully. The newer exact generated HDD is now
privately backed up outside the temporary VM; the previous independently
verified backup remains separate. The next original same-build launch
will use a fresh copy of the newer master. A durable save is not itself
proof of matching cold restore or subsequent gameplay.

### Actual same-build cold Play, F9 and real movement

A fresh ordinary same-build native launch from the exact newer verified
HDD copy reached stage7 with 14,148 available physical pages, the original
black-background menu, actual Load Game My Game card and original episode
selector. Actual normal Play selected Rooftop Rebellion Part 1; the
original connection and HUD appeared, including source745 real A01 ACK.
The bounded source ring did not retain all early load lines, so the
missing serials are held. Native frame1944 showed the same rooftop
green box/pipe and health81/pistol30 as the prior saved position.
Original F9 produced the actual confirmation screen (source746–748),
and a separate real F9 confirmed it (source751 quickload 1 and source752
load My Game q). The source sky restore878/879 and actual connection
ACK882 were observed. Native frame1985 independently showed the same
roof position, health81, ammo30. Distinct real Ctrl/Right edges then
crossed the box to the pipe, picked up +10 ammo, and actual submitted
frame2002 showed new location and ammo40. This is genuine same-build
cold named-slot and quicksave response with separate subsequent controls,
not a fixture or synthetic state. Formal exact checkpoint-name and
stage9 lifecycle gates are still held, not inferred.

Later actual ordinary jumps reached the first gap hanging prompt,
actual Up and subsequent real Up+Right reached the roof edge
(frame2314). The original Nuke pickup and second roof descent
(frame2387/2393), then real jump/combat and another enemy fall
(frame2415) were observed. During subsequent ordinary combat,
the game automatically returned to the original saved world, with
source1005 connection ACK and frame2541 showing the saved rooftop
HP81/ammo30. The bounded source ring missed the exact initiating
event; don't infer a specific death cause or a full A01 exit.
Normal campaign progression is still ongoing.

### Further ordinary antenna-roof combat and incremental saves

The second manually confirmed F9 recovered ACK1141 and actual frame3423
at the original saved rooftop. Repeated ordinary jump movement reached
the pipe, +10 ammo (HP81/40); F5 source1144–1149 and actual frame3548
showed PROGRESS SAVED. Another genuine jump crossed to the upper Nuke
and dark antenna roof (frame3600) and landed. Actual new F5
1161–1166 with frame3685 showed HP61, ammo40, Nuke1. Direct crouched
individual attack presses, separated by released input and ordinary
Escape pauses, cleared two visible pig enemies, with real drops and
health/ammo changes (frames3803/3818/4150). The original saved map
automatically restored during later live combat, including ACK1332 and
ACK1518. Bounded source samples do not identify every initiating event.
The actual SWAT at the shed subsequently disappeared after genuine
crouching attack (visible blood, ammo and health changes); actual frame4487
showed HP52/47 with PROGRESS SAVED. Ordinary movement/jump then reached
the exposed shed interior, collecting the visible 50-ammo pickup and
HUD107 ammunition (frame4566). A further original F5 saved this state,
then actual movement returned to the exterior upright rooftop between the
antenna and shed. The final visible PROGRESS SAVED frame4804 showed
HP52, pistol107, Nuke1 at this later safe position (source1772–1774).
Ordinary Quit source1783–1788 saved map/sky state, followed by actual
automatic original startup to the Demos Off title source612–613; standard
QMP closed the new menu. The exact quiescent generated test HDD is
backed up privately; independent original-file metadata is next.
No actual A01 exit or full campaign completion is implied.

Current native cache/resource samples in the earlier cold A01 restores
showed substantially healthier headroom than prior low-memory runs:
sampled valid completed frame2936 had 795 free pages, no GL error, and
the existing lightmap owner committed only8192 bytes. These are observed
samples, not a universal memory bound. Retain the ordinary build;
previously qualified stage-owner trim is reserved for a demonstrated
matching shortage. No new quality reduction or source-state shortcut.

The latest subsequent antenna exterior My Game file independently passed
two identical native 132-byte terminal receipts: seq2/status1/stage0,
266 hash checks, actual 3,405,109 bytes in 833 reads including exact EOF,
stable metadata, actual close and owned-volume cleanup. The verified
generated HDD is retained privately outside the VM; earlier independently
verified saves remain separately preserved. Cold resume of this latest
slot is a new separate test.

### Subsequent same-build antenna-to-parapet native traversal

The exact original normal game XBE cold-loaded the verified antenna save
through Load Game/Play (A01 connection ACK745, actual HUD HP52/pistol107/
Nuke1 frame3006). F9 then used the game's own quickload confirmation,
`load My Game q`, ACK882, and the same settled HUD/pose at frame3094.
After multiple actual tower climbs, ordinary shed-edge control succeeded:
from the exterior, a fresh Ctrl+Right 250ms produced visible edge hang
(frame4662); Up 400ms and Up+Right 600ms followed by a valid submitted
frame4732 showed Duke upright on the narrow left parapet of the next
building beyond the shed, with the same HUD. No manual entry or game
state modification. F5 source885–890 saved both A01 and sky and completed
64 original source thumbnail reads. A separate F9 source891–896 again
restored this save, ACK1025 and frame4911 matched the new parapet pose
and HUD. Subsequent ladder attempts did not prove the higher roof mantle.
Original Quit source1034–1042 saved both worlds, unloaded the client and
returned to the normal Demos Off title (new boot source612–613); the guest
then closed normally. No full Part 1 exit or campaign completion implied.

At 10:20 PM ET, the live actual video receipt's completed-present sample
4720 had 1,284 available physical 4 KiB pages (5.016 MiB), with 927 pages
(3.621 MiB) the minimum among 477 valid completed-present samples since
frame3006. All observed GL error fields were zero. These are sampled
physical headroom measurements, not worst-case/campaign guarantees. The
running normal build remains the ordinary 2 MiB stack and 16 MiB source
pool, without optional audio admission instrumentation enabled.

The new parapet save separately passed the exact native saved-file
metadata fixture on a copy of the quiescent generated test HDD: duplicate
132-byte terminal receipts sequence2/status1/error0, 266 checks, exact
3,405,109 bytes, 833 reads including exact EOF, stable metadata, actual
file close and owned-volume cleanup. The file digest differs from the
prior antenna save. The exact master remains privately backed up; a new
cold load on another identical copy is the next test.

Subsequent verified parapet cold Play ACK745 (frame1379) and ordinary
F9 ACK882 (frame1505) matched HP52/pistol107/Nuke1. Actual Right+Up
ladder approach and ordinary Up pulses, followed by a continuous Up
across two bounded eight-present waits, reached the higher roof
frame1832 under original movement. F5 source885–890 and visible
PROGRESS SAVED frame1862; actual Right reached the green-arrow room
exterior (frame1874). Two genuine Ctrl+Right pulses followed by Up
mantled the adjacent graffiti roof (frame2137). Original F5
source893–898, then ordinary Right to settled roof center frame2191,
final F5 source899–904. Original Quit source913–918 saved both
worlds and returned through normal entry to the Demos Off menu,
then the guest shut down. No A01 exit or new objective claimed.
The owner has now directed distinct scenario interaction tests;
see XBOX_INTERACTION_SCENARIOS.md.

### Current exact stock 480p GraffitiRoof cold restore (Jan 1)

A fresh byte-identical copy of the privately retained actual GraffitiRoof
HDD (SHA-256 `f4b0d95a379e9c3fac1e0d0350e39aeb96c3ef84c46ed43ed7948875b200d96f`)
launched the current ordinary D16/truewide optional-source binary at
stock 64 MiB and its original saved 640×480×32 mode. No old master was
modified. Actual original menu Load Game, My Game card, and Play led to
original A01/sky and connection ACK745. Genuine completed frame1542
showed the previously saved graffiti-roof pose, HP52/pistol107/Nuke1.
Actual F9 dialog and second genuine F9 restored original file and ACK882;
completed frame1712 matched the saved pose and HUD. A distinct real
paired Right edge moved to the lower billboard ledge (frame1888), with
same HUD. No fake position or source injection. Second actual F9 dialog
and genuine confirmation restored ACK1019, completed frame2020 showed
the original roof pose and same HUD again. The saved-file restore is
verified on this binary at 480p; no new A01 exit or 720p control yet.
A separate neutral performance window is now underway, with no input
or capture interruptions while timing. Not a physical-hardware fps claim.

Stock 480p neutral gameplay scope: after repeat F9 ACK1019 and genuine
previous distinct movement, observed actual stationary rooftop pose and
same HUD in completed frames2020 and2266; no input or capture during
the measured interval. Exact valid display receipts t369.910 to435.495
s, presents2068→2229 (161 completed in65.585 s), mean2.455 accepted
presents per emulator-host second, minimum sampled ten-second rate0.660,
maximum gap2.659 s, 41,377 submitted draws and zero uploads; minimum
completed free physical pages1790. Existing display_perf.py returned
BELOW_SAMPLED_30, not a settled 30 FPS acceptance. The source sparse
frame phase interval2112→2176 had just four actual sampled frames;
inclusive QPC mean539.27 ms, priority99 client view/update/draw345.70 ms,
UI116.21, game33.31, present30.54, server12.30. These are broad
inclusive emulator measurements, not exclusive CPU costs or physical
Xbox frame rate. This is 480p functional/diagnostic evidence and does not
satisfy the 720p target. The pose/HUD remained stable across the window.

After the neutral timing scope, genuine paired Right crossed from the
roof onto the lower billboard ledge (completed2340). Several ordinary
run/kick attempts remained at the AC. A fresh approach with Left retreat,
Right four completed frames, Space down two/release and Right four
more then release reached the far side of the original AC (3020).
The observed intermediate running pose (3012) and later completed scene
prove movement through that obstruction; no isolated sliding-state
receipt or exact sliding-pose proof is claimed. Ordinary crouch+Alt
attack removed the barrels and revealed original health pickup, wounded
lower enemy, and actual player health fell52→22, pistol107→106 (3098).
The next ordinary attempted movement/attack encountered death recovery
with original A01 ACK1146, then same rooftop visible at3161 with HP52
and pistol106. No new checkpoint or A02 exit claimed. Original Escape
1148–1153 completed genuine thumbnail callback; original Quit1156 and
module shutdown1165–1170, actual checked close3471/3471 free4355, expected
new stage7 entry and runner exit0. Original private master unchanged.

## 2027-01-01 06:45–06:56 ET current ordinary baseline A01→A02

The previous scalar candidate was not enabled: this is the exact
current stock480 normal baseline, independently copied genuine
GraffitiRoof master. Original cold Load My Game/Play source ACK745,
actual completed frame1961 with HP52, pistol107, Nuke1. Real Right
moved to lower billboard ledge f1990. First crouched shot hit metal
rather than the barrel, pistol106, HP52. Fresh Left retreat f2175,
Right4/Space2/Right4 completed-frame sequence reached original far
side of AC f2296, HP52. Two actual crouched shots destroyed the
barrels, revealed health, and damaged the lower enemy; f2350 HP22,
pistol104. A short paired Right/Alt approach genuinely collected the
health and ammo and removed the lower enemy from the path, f2394
+100 HP / 10 AMMO, HP128/pistol113. Normal grounded F5 f2459
PROGRESS SAVED and source756–761 original map/sky/thumbnail.

Original Ctrl+Up and genuine Up mantle reached the crate f2595,
HP100, original DOUBLE JUMP instruction and F5 f2606 with source
762–767. Paired Ctrl/Right/double-jump sequence reached original
next-building ladder f2671 PRESS UP ARROW TO CLIMB. Six ordinary
Up1500 pulses with waits climbed and mantled f2753 onto the balcony,
HP100; original F5 f2787/source769–774. Actual Right collected
10 PIPEBOMBS at f2806 and original Z control hint. Second genuine
double-jump and Up mantle reached standing on high AC f2857,
original F5 f2901/source775–780.

Real right traversal reached stair enemy f3066. Player damage brought
HP50 f3115 then HP10 f3157. Ordinary Z release/detonation with actual
pipebomb projectile and explosion source781–786 produced f3197
enemy defeat, +7 HP (HP17), pipebomb10→9, and original F5 f3244/source
787–792. Genuine right movement picked up 10 AMMO at f3258
(pistol123), then box landing f3316 and +10 health f3331 HP27.
A second ordinary pipebomb used at lower doorway area (pipebomb8),
but no second-enemy defeat claim. Real right movement reached original
loading f3434 and source884–898 genuine A02 connection, spawn,
ACK892, avatar/camera; HUD source908, sky/stats through920.
Actual f3451 controllable A02 original scene with HP27/pistol123/
pipebomb8/Nuke1 and natural PROGRESS SAVED. Distinct paired Right
then submitted3507 showed new settled position, same HUD. Ordinary
F5 source922–928 saved A02, sky, stats and real thumbnail;
f3568 PROGRESS SAVED. This proves an ordinary current-build A01→A02
transition and genuine new controlled position, not first part
completion or formal ordered campaign validator acceptance. Next
positive gate is actual A02 room switch, yellow key, captive/defuse
and lock, none yet claimed on this run. Private images/disk remain
outside Git.

Actual original Escape returned menu via thumbnail source929–934;
visible Quit confirmation and Yes produced source937 quit, 941–943
A02/stats/sky save. Actual closed display status5/3646 returned
of3646, 3,967 free pages, and runner normal exit0. The new private
A02-entry master is a byte-verified copy of the stopped guest disk,
not the prior GraffitiRoof master; both remain intact. Independent
file metadata/cold restore on the new master remains pending.

Independent save metadata diagnostic from a fresh private copy of
the stopped A02-entry disk returned two equal 132-byte terminal
receipts, seq2/status1/checks266/failure0. Actual existing file
3,552,758 bytes, 869 read calls including EOF and verified close.
The original private master hash remained identical and the diagnostic
runner exited normally. This validates file presence/integrity, not
cold gameplay restoration; a new ordinary game run is separate.

Fresh copy of the verified A02-entry master ordinary baseline cold
boot/Load My Game/Play reached A02 ACK746 and frame2470 HP27,
pistol123/pipebomb8/Nuke1. Actual F9 confirmation f2500 and second
F9 restored A02/sky/stats, connection ACK887 and frame2620 same
settled roof/HUD. No change in keyboard receipt across stationary
measurement 365.135–441.359 host seconds; no input/capture/pause
during the interval, same actual roof f2840 after endpoint.
Full 76.224-second candidate scope observed183 completed returns but
existing display oracle held due maximum changed-receipt gap4.053s.
A separately explicit contiguous subscope after the initial two
gaps (373.225–441.359) passed coverage: 181 completed in68.134s,
2.65653 per emulator-host second, minimum sampled10s .98118,
largest gap2.905s, 41,464 draws, no new uploads, minimum completed
free pages2281. BELOW_SAMPLED_30, not physical console FPS. Exact
existing sparse frame-phase scope2688–2752 four samples broad
inclusive mean441.35ms, client252.45/UI117.41/game30.73/server23.60/
present14.09; not exclusive cost or a causal renderer optimization.

Actual distinct Right moved from saved rooftop under the platform
f2861; further ordinary Right overshot the edge and fell, automatic
restore ACK1009. Another legitimate jump+Right then short Right
also fell, restore ACK1132. A fresh Ctrl/Right double-jump input
attempt fell, third automatic restore ACK1255 with actual matching
roof/HUD f3022. This proves original recovery and distinct real
control after cold restore; it is not a new gap-crossing success.
No confirmed source timing error, no artificial change to movement
or saved state. Existing previous-build A02 catwalk proof remains
historical, with current-build room/key/rescue/unlock still pending.

Baseline cold replay ordinary Escape thumbnail1259 and real Quit1264
saved A02/sky/stats1268–1270, valid close status5 3123/3123 with
4,015 free pages, expected new stage7 and normal runner exit0.
Private original A02 master remains unchanged.

## 2027-01-01 07:20–07:31 ET ordinary A02 platform and rim checkpoint

Fresh ordinary baseline copy from the independently verified A02
entry save, Play ACK746 / actual f2724 same HP27/pistol123/pipe8/Nuke1.
Prior warm source timer observed previous block249906µs and
current324641µs. Genuine simultaneous Ctrl+Right, one complete
observed frame, release Ctrl only one, fresh Ctrl one, release
both reached visibly hanging left crane-platform edge f2840.
Ordinary Up1500 then actual settled elevated platform f2884
HP27. Normal F5 source748–754, actual f2907 PROGRESS SAVED.
Short genuine Right100 collected observed **50 AMMO** f2925,
pistol123→173, no health claim. Actual settled right rim f3142
HP27/pistol173/pipe8/Nuke1, normal F5 source756–762 real
A02/sky/stats writes and thumbnail, visible PROGRESS SAVED.

Further ordinary combined fresh jump sequence at rim reached first
sloped roof vent f3380, visibly lying/knocked pose, HUD still27.
Subsequent original source764–768 restored A02, actual ACK885,
same rim upright f3642 with HP27/pistol173/pipe8/Nuke1. Not a
stable slope control pass or known damage source. Original ordinary
landing plays contact and a hard-landing animation but does not
deduct health by itself; original bottomless-pit area can kill
regardless of HP, other damage separate. Previous R50 reached
slope HP47, saved pre-damage, later lost40 and could subsequently
traverse the vents at HP47. No demonstrated source physics defect.
Potential ordinary grounded brake: release Right and hold Down only
at real grounded landing, because original crouch can clear
horizontal movement when not busy. It does not brake in air.
Observe stable upright/grounded control after release before F5.

Actual Esc original menu thumbnail889 and real Quit894,
A02/stats/sky saves898–900, valid display close status5 3935/3935,
4206 free pages, expected new stage7 and runner exit0. New separate
private rim master is byte-identical copy of stopped disk; prior
A02-entry master retained. Independent metadata/cold replay
of new rim master is pending.

Independent native read-only file metadata test on a fresh copy of
the new rim master returned exactly two equal132-byte terminal
records, seq2/status1/checks266/failure0, file3,552,758 bytes,
869 read operations including EOF and verified close. Actual
digest differs from the earlier entry checkpoint despite same file
size; exact private master retained, diagnostic exit0. Cold ordinary
rim restoration now a separate run.

The narrower original grounded-brake analysis confirms that Down
sets crouch on actual ground and clears normal movement when not
busy (player_state_3:139–151, actor_player_e:603–615). It does not
act as airborne braking. Original mover floor normal y<.7 is
sliding regardless of apparent surface contact, and hard-landing
animation may delay ordinary input; target broad vent/solid
surface, release Down and confirm stable grounded HUD before F5.
There is no original ordinary hard-landing HP deduction; the
actual restore reason still unclassified, not presumed fall damage.

### Independent cold replay of the private rim save (07:32–07:40 ET)

Fresh exact private rim-master copy, unchanged ordinary stock 480p
baseline (optional optimization and render observer disabled). Original
Load My Game / Play reached A02 connection ACK746 and actual f2774,
matching saved rim HP27 / pistol173 / pipe8 / Nuke1. Original F9
confirmation f2876 and subsequent normal F9 reached ACK888, actual
settled same rim f3018. This verifies cold gameplay replay independently
of the read-only file-metadata fixture.

Two further genuine short Ctrl+Right / release Ctrl / fresh Ctrl /
release movement attempts reached the first vent: f3177 and f3262
showed the first attempt at the vent with HUD HP27, followed by original
restore ACK1019. F5 issued during that restore produced genuine rim
quicksave/thumbnail/A02/sky/stats writes (source1012–1017), not a
slope checkpoint. Second attempt f3380 showed a lying pose on the vent
with the same HUD, subsequently original A02 restore ACK1144. Neither
attempt proves stable grounded control on the slope. No confirmed damage
cause or demonstrated physics defect; no artificial movement/state change.
The independently verified stopped rim master is retained unchanged.

## 2027-01-01 evening workspace recovery

The temporary cloud workspace was reset after the morning A02 rim
verification. The source checkpoint `aada29850f7d8c7582e0ee63d0e654e7f55dd0d5`
(tree `322a96728ff1c5481b7e7c3a8275fde190a1b7bb`) was intact.
The newer private A02 rim HDD and earlier native binaries/receipts
were not retained across the reset. An earlier independently verified
private GraffitiRoof HDD was restored byte-identically from its durable
backup. Its previous real cold replay is documented above; no later
A02 state is fabricated. Original user-provided disc and firmware
were restored privately, with the disc checksum verified and the 26
original installed data files retained as exact bytes. No installer
or patch executable was run; no original content is in Git.

Fresh public dependencies independently matched the original pinned
NXDK plus all eleven recursive gitlinks, LLVM 20.1.8, PBGL, FFC, Ogg
and Vorbis source identities. Ordinary host SDK tools and the SDL/HID
SDK libraries were rebuilt. The two fresh core configurations use the
original recovery-profile options listed above, plus the separately
qualified Granny compact endpoints, compact rotations, immutable
knot sharing and frame-phase measurement. For the attempted 720p
configuration only, add D16 depth, true widescreen and Graphics-menu
720p switches. Both fresh O0/hybrid combinations independently
compiled 595 original source units into 12 archives. All 198 actual
constructor-bearing COFF objects and the generated original module
registration object matched their own O0 reference after normalizing
only the COFF timestamp. The prior optional yaw/scalar/projection
candidates and held diagnostic options remain disabled.

The fresh combined 720p/D16 and compact-mip platform build stopped at
its existing explicit compact-mip ABI preflight on
`xbox_pbgl_color_owner.obj`. The generated D16 core differs from the
replay target in the compact verifier. The check remains intact; no
qualified 720p executable or new 720p result is claimed. This is a
repository build-verification hold, not a runtime diagnosis.

The independent stock legacy 480p profile instead omits the three
720p/widescreen core switches and the 720p dual-color option, while
retaining the documented ordinary compact-mip, wrapped 128 KiB
PBKit, source reclaim and existing memory-census options. Normal
2 MiB primary stack, 16 MiB source pool, 32-bit color, analog-only
audio and original data remain. All actual link owner checks passed,
including the explicit compact-mip 13 archive plus two replacement
owners, allocator21, texture35, indexed11, PBKit48, PBGL10, SDL audio30,
HAL6, atomics9, and 18 HID/OHCI exports. Fresh linked XBE SHA256
`ade82fc70fc7b05285367dcdf26db1ae6e909d103a59c793f8381eee4141c61e`;
private 27-file disc image (26 exact inputs plus only that XBE)
SHA256 `597cd4e9397dc6e52b71a0ff484ed6b96535e4c3a79893b9cd7900c5a48ab43b`.
This is not a byte-identical recovery of the earlier ordinary build.

Actual Xemu 0.8.141 stock64 native entry stage7 recorded 16,384
physical pages, 14,135 free pages, 640x480x32, 60 Hz mode and 2,097,152
bytes of actual primary stack. Original normal intro source607 and
main-menu script613 loaded, frame131 showed the original main menu.
Actual USB keyboard Return selected Load Game, source615, visible
My Game card f407; ordinary Down/Down and Return reached original
Episode menu616–619, visible Play f733. Genuine Return started the
original A01 saved-file load at source629–630. Matching restored
player state and ordinary gameplay are separate pending checks.

The fresh independent stock 480p native guest restored the original
A01 save via connection ACK745. Actual frame812 matched the saved
graffiti rooftop and HP52/pistol107/Nuke1. Paired genuine Right input
moved down to the lower billboard ledge (f838), and several ordinary
run/kick attempts did not pass the air-conditioner in this trial.
Original F9 dialog f1026, confirmation source757–758, and reconnect
ACK887 restored the same rooftop and HUD at f1054. Actual Escape
thumbnail source889–891 followed by original Quit896, original A01
and sky writes901–902, module shutdown903–907, terminal display status5
1188/1188 with 4,230 physical pages free, and a new ordinary stage7
entry. The controlled guest stopped normally with exit0. Earlier
private GraffitiRoof master remains byte-identical. This is regained
cold playback, original controls and cleanup; not a new route pass or
proof of 720p gameplay.

### Explicit compact-mip verifier composition for D16

The failed combined build exposed a verifier ownership mismatch:
its old replay always compiled generated non-D16 `pbgl.c` while the
actual D16 link selected generated `pbgl_d16.c`, `state.c`, `info.c`
and `misc.c` owners. The verifier was extended with an explicit
`--d16` profile tied to the actual build flag, not an automatic
fallback. It retains the original complete archive comparisons and
compact-header/actual-object identity checks. It additionally requires
exact generated-source hashes for all four D16 units, replays each
with the exact D16 compile flags with and without the compact header,
binds the actual replacements into the pre/post-link signature, and
checks that the three displaced original archive owners cannot be
linked. The non-D16 path and its checks remain unchanged.

Independent replay of the four actual failed-build objects showed
byte-identical timestamp-normalized i386 COFF using the full versus
compact headers, exactly matching the actual objects. The earlier
stock 480p actual link requalified the unchanged 13 archive/two
replacement owner profile. The default verifier still rejects the
D16 objects; explicit D16 rejects the legacy outputs, and a copied
D16 generated state source with one extra byte is rejected by its
source identity guard. The fresh full D16 executable then passed
preflight and post-link with exactly 10 selected archive plus five
replacement C owners, no private C++ header dependencies; the
existing independent D16 checks proved 49 PBKit, 10 core PBGL, 32
state, five info and four misc exclusive exports, with real depth
query imports. All other original owner checks passed as well.
Fresh XBE SHA256 `e1785ce06f3c844f065a10a2c7fde65496cf7f1e009a4e480c8d4b1047e48487`.
No runtime allocation, rendering, source-game or fixed-pool change
was made by this verifier correction. Actual native 720p gameplay and
30 FPS qualification remain separate and pending.
