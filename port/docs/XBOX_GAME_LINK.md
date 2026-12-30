# Complete Xbox source executable link

All twelve modules, 595 ordered core source units, 198 retained original
delayed constructors plus thirteen genuine native platform sources
linked successfully to an actual native XBE. Matching original src/
files remain untouched; Xbox adaptation is under port/. This is a
developer bring-up executable, not a release, and the initial native
audio callback fixture has a real outstanding hold.

Use the pinned SDK, LLVM, GNU COFF objcopy, PBGL and FFC dependencies
documented in XBOX_CORE_ARCHIVES.md and XBOX_GL1_BASELINE.md. Configure
core-only with all modules, XBOX_GRANNY_NOEXCEPT=ON (explicit audited
compatibility), GRANNY_ALLOC_TEST=OFF (ordinary production archive);
the option names are prefixed DUKEMP_. Select:
client;ds8;duke_base;gl;input;loaders;p3shared;pmd;prism3d;psm;skmod;granny.
Build target xbox_core. Build the external pinned MIT PBGL through its
own config file and the original Xiph decoder from pinned sources using
tests/build_xbox_xiph.sh. Then use tools/build_xbox_game.sh, passing
the core build and fresh output plus the named SDK/LLVM/PBGL/Xiph paths.
The script builds source and validates actual XBE stack header. It does
not package data. Users supply their legally obtained installed game
files; no game archives, executables, or generated artifacts in Git.

Actual complete first source link v2:
- PE SHA256 9a49f1ec145b947b86e6a9a7a903f2bae1f1bb611c39308c1912c671691d6910;
  i386, 16 sections, SizeOfImage 6,471,680B.
- XBE SHA256 7461ad8e31a5fbdcc8c0c0aef4e49700a6a1dc473bdb40a6efb6f0a4ee8a2685,
  5,398,528B, ordinary stack header 0x200000.
- Actual LLD map independently checked exactly 198 constructor target
  names/addresses in 12 sections in original order between retained
  sentinels; XBE raw/zero-fill matches PE. No auto game ctor or test hooks,
  no unresolved C++ throw/handler imports; genuine SDK kernel 87 ordinals;
  source port_main prism3d at 0x29f3b0; self-owned entry receipt 0x5168f0.
- Actual native stack fixture with the supported -stack:2097152 option
  passed 512 real ordinary writable pages, same thread, nested exact
  348508+195968-byte stack frames and preserved values, 15365 available
  pages before and after. Native entry v2 separately checks real current
  stack ownership. Dynamic source alloca extents remain runtime work.
- Actual native sound diagnostic opened SDK device2 with actual Xbox
  driver, 48000Hz, S16 stereo, 1024 sample blocks, but callback count
  remained zero and test cleanup failed to reach terminal status; this
  is a real hold. Source was linked, not proved audible or operational.
  Do not claim audio success until genuine callback result. The shared
  mixer uses source-derived SDL2/Xiph paths, not a dummy device.
- First actual Xemu game launch with exact user-supplied retail 1.0 disc
  files naturally reached receipt stage7: required original data files
  found, writable home initialized, source p3shared and prism3d module
  constructors returned, real port_main called. Native total16384,
  available13813 4KiB pages, actual primary stack span2097152. Installed
  1.01 patch archive is currently missing. No menu or gameplay claim;
  the next source frontier remains under investigation.

First runtime instrumented v3 XBE SHA256
0c5bdce6024e879187b506ffe672df50d4eeed632216b423cf041a955d14ef10.
Real source receipt completed 4 early steps, then p3shared_init held;
pre-GL, no menu. The SDK localtime, ctime and asctime stubs return NULL;
the actual game calls them. Separate shared Xbox calendar source uses
the real console time, current-config timezone bias and native
FileTimeToSystemTime, with explicit unavailable timestamp for actual
conversion errors; current game call scope, not general historical
time-zone conversion. The next native trace will establish the exact
first fault, rather than presuming a timestamp failure is the cause.

Actual v4 native launch XBE SHA256
7b0e2be554a97549c6149a1408a6f88f551201274c9fac484549bc1fa4eb1dc3
and private retail-data test XISO SHA256
0df5b80c55c73db3c4dd76d889ccb8bfab0e5b91e040fb7a545d8873a4dbe38e.
The shared calendar change and natural trace passed the former early
frontier: all 14 real interfaces returned; original source emitted
actual current timestamps and CPU 733 MHz, original p3shared_init
returned, original init.cfg read 831 bytes and mounted actual retail
database archives, registered source classes, initialized the 1.0.1
game process and read UI scripts. Actual hw_open returned 1, original
source selected real OpenGL 640x480x32 PBGL (not host shaders); source
ds8 reported native thread creation failure and naturally selected no
sound device. The original intro:screen handler loaded
ui/scripts/scr_intro.sc successfully. Native display receipt reported
5 actual completed presents, 4 source draw calls/16 vertices, 1 real
texture upload. Submitted actual framebuffer captured, black: not menu
or level proof. Real available physical pages were 1648 before mode,
282 after mode, and 52 at fifth submitted frame. This measured native
memory shortage motivates the next source-faithful pool-budget change.
No game assets in source commit. Installed 1.01 patch data still missing,
although the actual retail files sufficed to reach this intro frontier.

The v5 native default budgeting is a source-faithful mitigation for the
measured v4 52 pages: on a stock-sized Xbox and no explicit existing
mm_pool_size cvar, choose the original source minimum 32 MiB, rather
than 2/3 of reported physical RAM. All source raw physical values
remain accurate; the existing explicit byte-size cvar override and
real VirtualAlloc/malloc ownership remain unchanged. Before and after
the actual source pool registration, receipt stages120/121 record real
requested bytes and measured available physical pages. A second real
v5 source launch is required before claiming reclaimed memory or a menu.
The original GL1-specific menu source selection is confined to Xbox,
with the host modern UI bytes preserved in the independently audited
overlay; actual native UI execution is not yet proved.

## Real native main menu achieved

Actual v5 32 MiB source budget: real 33,554,432-byte pool allocated
(using original cvar precedence), 13,016 available pages before and
4,816 after registration. PBGL 4,382→3,016 pages. Source reported
actual SDL2 Xbox audio device, which is not playback/completion proof.
The original intro naturally rendered real Sunstorm/Arush/3D Realms
logos (actual guest PNG SHA256
5962c333220f17cd6552458736c365911db5bf7714baeda6f48b5cb7ba270bf1),
then loaded actual menu_nuke backdrop script. 152 real presents,
1,166 draws; only four physical pages free. Actual exception C0000005:
own PE VA 0x2cf1b4 (original Granny FindPoint, Normals array index0),
write to address0. Real allocation exhaustion is strongly supported;
no synthetic mesh or success fallback.

Actual v6 linked XBE SHA256
50c61689f2a9e36bafe31d510bdfcb991a89105db2f19c11e0fb87a5a79bccc6
and private test XISO SHA256
2705b64fb3a9fb5d6724e673ac026232cc6f76460004cf877a1e3719c0d8b0d7.
Measured stock 64 MiB target chooses 24 MiB through original real
pool allocation, explicit existing byte-size cvar remains authoritative.
Source requested 25,165,824 B, registered actual pool, real free pages
13,009→6,859. Actual PBGL 6,425→5,059 pages before audio and other
real resource allocation. At real menu source snapshot the original
pool had cap25,165,824 B, used6,063,000, free/largest19,101,432,
header/gaps1,392, sum exact; physical free about 429 pages at later
menu sample. Source naturally loaded the genuine main menu script
ui/scripts/scr_mmenu.sc. Actual native Xemu framebuffer displayed
Duke Nukem Manhattan Project logo, NEW GAME / LOAD GAME / OPTIONS /
HELP / QUIT and the original textured rotating three-dimensional
menu backdrop. Authentic guest buffer screenshot SHA256
53be2c22fb4427cd847b6dbed46293b517fa2c147979fb8ea02b5638547b1748.
Observed more than 1,000 actual presents with real indexed triangles
and texture uploads. No gameplay/level entry yet; ordinary physical
controller/emulation input to navigate New Game is next.
Source log also reported actual theme sound load error; no claim of
audible playback or assumption about why a particular audio asset
fails. Retail data reached menu and is sufficient for current bring-up;
installed patch is not a blocker unless a concrete content issue arises.

## Explicit source-command-line level diagnostic

The normal game build still has no added game arguments. Separately,
setting DUKEMP_XBOX_DIAGNOSTIC_MAP=e01p01_a01 for the native builder
opts into the original source -map startup argument with the real
loaded XBE path. The name is an actual first playable original map,
confirmed as an existing world.scr in the owner-provided retail
archive metadata and in upstream test source. This is a legitimate
original command-line route through normal source entry/port_main,
cmd_map, source VFS open, queued map request, world open and precache.
It is not physical controller input, menu New Game or campaign proof.

Actual V7 diagnostic stock budget16MiB (v6 menu source pool had 19.1MiB
spare and only429 physical pages). Actual real 16MiB source pool,
valid sample cap16777216/used25020/free16751652/overhead544, actual
4545 physical pages then. Source argc3 and original map command
accepted, normal menu scripts loaded and original map-request step
began. Actual first specific hold: original optional UI hide log
format "<ui> (h) %s:%s was not found" passed a genuine null pointer;
pinned SDK PDCLib string formatting dereferenced strlen(NULL) at
0x00345b44. Actual own source stack confirmed null read, original
vprocess::verror→v_vsnprintf→SDK formatter. This is not a missing map,
not proven memory exhaustion, and not a reason to skip source UI.

The generated target formatter from the exact pinned public-domain
PDCLib source leaves SDK checkout unchanged, changes only null
string handling to the original Windows-compatible "(null)" display,
and links explicitly in the Xbox game executable. Actual V8 link
map proves __PDCLIB_print owned by that object, ordinary source
printf argument handling otherwise stays intact. Native execution
pending. No injected input or asset changes.

Actual V8 XBE SHA256
e3088f390699239a460f6ef33dcedfca45eb0da74721a36a6a5cc3f0cee97a50
and private test XISO SHA256
564ffc0adc5cd9c950c0b06fc337e5004ff9cad59ca172fcad38083d74938d75.
Native shared formatter fix cleared the earlier actual nullable
optional UI diagnostic: real requested first playable map proceeds
into loading source areas, real server/local loop connection,
original source resource precache, player script, spawn/connection
ACKs and actual player entity found. Genuine loading/title frames
captured. No visible in-level/HUD/player camera yet. At that frontier
14 actual presents, 96 draws, 28 real uploads, 1056 available physical
pages at display; actual kernel halt observed on a stack not within
the declared main-thread range, cause undetermined. Don't claim
controller-driven New Game, gameplay rendering, audio or level
completion. Real game content not reported missing.

V9 separately labeled original -nosound plus -map e01p01_a01
diagnostic (normal game defaults unchanged) naturally advanced
beyond player acknowledgment to original HUD attachment but then
repeated actual token 'coords' errors and faulted on a real NULL
dstring read inside ui_hdl_hud_e::on_window_attach. Actual physical
3597 pages remained; this is not the same observed V8 unknown
secondary-thread halt, and does not establish the cause of audio's
prior fault. Source inspection identified the pinned SDK's lack of
floating-point format conversion as an independent real shared
compatibility gap, under investigation. No visible level claim yet.

V10 actual normal game entry (no -map/-nosound) with optional real
SDK USB boot keyboard reached main menu, real Up moved selection to
NEW GAME's difficulty group and visible Normal highlighted, real
standard Enter triggered original new 1, source world_alloc(e01_intro),
server_load and original world.scr read. Actual USB HID reports
and screen observed; no programmatic game state or menu command
injection. See XBOX_USB_KEYBOARD.md for actual exact source/input
evidence. No physical gamepad test or audible playback claim.

V10 ordinary keyboard-driven campaign route also reached actual HUD
initialization and the same repeated source coords errors before the
identical primary-thread dstring get_length read fault as V9. Actual
source audit: the existing script processor substitutes variables
using sprintf("%f", value). Pinned SDK float formatting is unimplemented
(and fails to consume the promoted argument), so real generated HUD
coords and ID variables become invalid. The actual V9 HUD attach
observed a failed ID0 lookup/type interpretation followed by the null
dstring read; the original dstring constructor normally supplies a real
empty sentinel. Do not mask this with a dummy HUD or fabricated string:
fix shared real floating formatting to preserve original source script
semantics. No missing game content is established by this fault.
