# Detached 1280×720 named thumbnail qualification

The ordinary 720p checkpoint request was falling through the legacy
640×480 eligibility guard to the original full-frame RGB allocation.
This test work keeps the original 128×64 sampling, second callback
resample, and original per-row completion/readback calls. It does not
change fences, screenshot output quality, source callbacks or save state.

Reproduce the two independent synthetic tests with pinned public tools:

```
build.sh numeric NXDK LLVM NEW_OUT
build.sh gpu NXDK LLVM NEW_OUT PBGL VERIFIED_D16_LINK
```

The GPU arm requires an already verified combined D16/compact-mip game
link, not a game disc. It revalidates the actual selected owners and
uses its existing display/system, allocator, PBGL and PBKit objects;
no original game data or save is linked. Both generators pin the exact
old fixture files and original `hbmp.cpp` helper extraction. The only
numeric changes are the 1280×720 extent and original 16.16 sampling
row expectation `(45*row)/4`. The synthetic GPU tiles fill the actual
HD surface and compare original full RGB capture against the same
ordinary 64 per-row reads, including BMP row/order identity. Check
its exact backbuffer before and after the transaction. No one-fence
or alternate synchronization path is tested.

## Actual tests, January 1 evening

- Host original row sampler at O0/O2 UBSan: 9 cases, 977,985 exact
  bytes, 642 source rows, 593 bounds/guard checks in each arm.
- Detached native numeric receipt: two equal 64-byte terminal records,
  seq2/status1, checks36, failure0, four patterns, 256 source rows,
  98,304 exact initial RGB and 98,304 exact second-callback bytes,
  22,118,656 compared source bytes, 512 guard bytes; emulator exit0.
- Actual detached 720p GPU with the exact combined-game D16 owners:
  two equal 200-byte records, seq2/status1, 230 checks, hold0, GL error0.
  Both cycles completed 64 rows, 24,576 exactly compared RGB and
  BMP bytes, all 16 actual tile colors, original row inversion,
  same backbuffer owner, 16 draws, actual present and checked close.
  Both actual cycles measured 12,965 free pages before full allocation,
  12,288 while live (677 physical pages); full allocator usable
  2,768,864 bytes and footprint grew 65,536→2,834,432. After freeing
  full storage free pages restored to 12,965. Row-only allocation
  used 24,588 bytes; no additional physical pages or arena footprint
  growth in this isolated steady allocator scope. This is not a
  universal memory-saving guarantee. Both actual display closes
  passed; the host emulator quit stalled after the terminal receipt
  and the isolated task was stopped (exit130), not a normal runner
  exit claim. No game data or state was used.

The generated numeric reference and test source are exactly byte-equal
to the native-tested fixture (SHA-pinned generator), as are the GPU
reference and test source. Native fixture XBEs respectively
`58b8d4a484f1fc07cc0d6c2d1d3060e90701804ea5ea01ca3baf9abf676f2999`
and `ce1bb4fa2e99861cc103741d7599f1c534bee1722d1ba3e301e74c20e111d2ba`.
No binary or private frame is committed.

## Game source candidate

`DUKEMP_XBOX_HD_THUMBNAIL=ON` is explicit and default OFF. It requires
the existing named menu/checkpoint capture and qualified D16/truewide
Graphics-720 profile. The new case accepts exactly 1280×720/pitch5120
with a valid actual backbuffer, keeps the existing 640×480/pitch2560
case, and verifies extent/owner before and after. Only the one named
original callback may use this row path; it still performs the real
second resample, bitmap write and ordinary state-save callback. All
other captures use their original path. No screen image is synthesized.

Actual legacy OFF render-capture COFF is identical after timestamp-only
normalization to the prior D16 build (3,642 bytes); ON is 4,096 bytes,
with exact original exposed/undefined symbols. All 595 ordered original
archive members were independently checked; only `prism3d:043_rend_capture`
changed (3,791→4,245 bytes), with 198 original constructor triples and
identical generated module table. Existing menu/checkpoint bridge host
checks 32/44 passed unchanged. The ordinary D16 game candidate links
with all prior owner checks; generated 70 platform C/C++/header inputs
are byte-identical to the preceding native D16 build. Thirty-three of
41 platform objects matched normalized bytes; the eight others have
only output-path local symbol/assertion-string differences, with
identical path-normalized disassembly and external symbols. Game
candidate SHA256 `0d940e09f2454547a34e9f7364e2570a7258b33bee28856141a68eda2a56d350`.

## Actual ordinary 720p gameplay save, January 1 evening

The exact above candidate cold-started from the separately verified
normal persisted 720p menu profile. Actual main menu f77, normal
My Game/Play f248/f363, ordinary A01 load ACK745 and f444 real
GraffitiRoof (HP52, pistol107, Nuke1). Actual USB Right edge f454
moved Duke from the original saved roof; f457 showed settled lower
billboard ledge with unchanged HUD. These are native 1280×720,
pitch5120 completed frames, not a manually entered level.

The genuine F5 source sequence was 748 quicksave, 749 screenshot
128×64, 750 bitmap completion, 751 A01 state save, 752 sky state
save, 753 `Xbox checkpoint thumbnail: completed 64 original source
row reads and callback`. Actual completed f469 displayed PROGRESS
SAVED at the new ledge. Ordinary Escape also performed the original
menu thumbnail bitmap and real callback (754–757), then actual main
menu f488. Normal Quit via original dialog and Y (762–776) disconnected,
saved both worlds and unloaded original libraries; completed display
close status5 f528, 4,456 free physical pages, expected new stage7 and
first completed 720p frame. Runner exited 0. The cumulative display GL
error counter was 1 during initial level loading and remained 1 through
both captures and Quit; no zero-error gameplay claim. Sampled complete
f444–528 minimum free821 pages (60.793 MiB occupied), and f465/f469
free1,025. This is a successful real 720p save, not a matched memory
pressure experiment or a demonstrated 30 FPS/50 MiB result.

The actual stopped HDD's separate byte-equal copy was tested by the
existing detached exact saved-file metadata fixture: two stable
132-byte records, seq2/status1, 266 hash self-checks, actual 3,408,359
bytes/834 reads including EOF, stable same-handle metadata, successful
close and owned-volume unmount, normal emulator exit0. Exact digest
was distinct from the earlier GraffitiRoof save; the private unchanged
master and verified durable checkpoint archive are retained outside
Git. No game assets, saved bytes or screenshots are published.

Independent ordinary cold replay is a separate required test; no
full-campaign acceptance is implied by this save.

Separate fresh cold replay from an exact copy of that stopped master
started normally in native 1280×720, original menu f88 and Load Game
f911 with the new ledge thumbnail. Original My Game/Play f1000,
A01 and sky initialization and connection ACK745, actual completed
f1049 at the settled lower billboard ledge with HP52/pistol107/Nuke1.
Genuine Left down/up moved Duke back to the ledge's left edge in
f1067 and retained the same HUD. This independently verifies durable
720p original save and normal load followed by genuine control.
Two ordinary run/kick trials remained at the AC obstruction; no new
map transition or completion claim. This further confirms the save
path, not full gameplay parity or sustained performance.

On that same independent cold replay, a second ordinary F5 at the
settled ledge also completed real state/sky saves and the original
64-row callback (749–754), with visible PROGRESS SAVED f1212.
Last sampled completed frame before input had 678 free pages;
post-input completed f1204 reached 463 free pages (62.191 MiB
occupied), below the full 720p RGB allocation's nominal 675-page
requirement. This is not the exact sampled free memory at allocation
or a counterfactual claim about the old renderer. Actual Escape
755–760 completed the menu's same 64-row callback; normal Quit
763–777 saved both worlds and shut down. Actual terminal display
status5 f1305/1305, free4,080, expected new entry and native 720p
frame1, host exit0. Cumulative GL error remained 1 throughout these
captures and Quit. The independently verified earlier master was
not modified. Thus save, reload and repeated save/menu/close are
verified in a real stock-console 720p title run; memory and frame
rate remain well short of the user's overall targets.

Separate cross-profile trial: exact stopped 720p ledge master copied
into the earlier independently verified 640×480 stock build with
original 4:3 console settings. Ordinary original menu f120, saved
thumbnail f280, Play f351, A01 + sky ACK745, actual f427 same ledge
and HUD HP52/pistol107/Nuke1 in genuine 640×480/pitch2560. Genuine
Left moved to the left edge f442. Two ordinary running-kick trials
and a jump trial remained at the AC, not a source-state or collision
fault diagnosis. Same ledge/HUD at f536 and f712. No input or captures
within the selected neutral f536–700 interval t327.427–508.943:
164 completed presents over181.516 emulator-host seconds (0.9035/s
only descriptive), free min2,129 pages. Existing scope oracle HOLD
because largest changed-receipt sample gap4.276s. No physical Xbox
FPS assertion. Actual normal Escape with original menu callback
749–754 then Quit757–771, map and sky saved, terminal display
status5/f846, free4892, expected new entry and genuine 640 frame1;
runner exit0. Cumulative GL count1, unchanged through exit. Original
720p checkpoint master exact unchanged. This proves compatible
ordinary stock 480p load of the native 720p save, not campaign advance.
