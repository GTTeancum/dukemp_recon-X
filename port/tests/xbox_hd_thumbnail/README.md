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

Native ordinary 720p F5, saved-file identity, normal Quit, and independent
cold replay must still be proven on this game candidate. Prior D16
play and control are separate evidence, not a pass for this candidate.
