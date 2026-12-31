# Optional Xbox dual color-buffer diagnostic

This changes an independent pinned-public-dependency display owner, not game-owned
textures, geometry, source cache policy or image quality. Triple buffering is
still the default. The optional diagnostic chooses two 640x480 32-bit color
surfaces, with the same 640x480 depth surface and the qualified 256 KiB push
setting. Other modes request the prior triple configuration. No campaign
completion or default promotion is implied.

## Reproduce (source only)

The standalone positive and negative tests build from pinned nxdk
`112f0f4a52076a6db1f8f67c6ca7b118cc9341e9`, PBGL
`017ab17c4530bf3e2ad446a50de9b18ea6011548` and LLVM 20.1.8:

```sh
port/tests/xbox_dual_color/build.sh /path/nxdk /path/pbgl /path/llvm/bin /new/private/out
```

The two synthetic games share explicit aligned allocator, PBKit, PBGL core and
texture owners ahead of the stock archives. Compile and owner-map verification
must pass for both. Each ISO exposes a bounded named `duke_dual_color_fixture`
receipt; success sequence 2/status 1/hold 0. Positive is four open/draw/present/
close cycles with 3/3/2/3 color surfaces. Negative leaves a real submission ready,
checks close admission and rejects a reopen without dismantling the existing
owner, and then waits for an external stop. It does not assert successful
teardown of a deliberately held owner. Fixtures do not require game data.

The normal source game build explicitly selects
`-DDUKEMP_XBOX_DUAL_COLOR_DIAG=ON` on its Xbox-only core and
`DUKEMP_XBOX_PBKIT_PUSH_KIB=256` in the documented build_xbox_game.sh
environment. It generates the display owner with the actual 640x480 selection,
compiles the complete core and validates its link map. Unselected configuration
continues to use the previous builder path; the normal primary stack remains
2 MiB. The experimental native trial below separately used the 1536 KiB stack
diagnostic, not a new default.

## Actual native evidence

The two earlier actual Xemu v2 fixture runs returned duplicate 432-byte receipts:

- Positive: sha256 b01073a7730df8fcccdaaaf5afa22fa300cc0b0b024dcf75989ebc5abd76cb5a.
  175 checks, four complete cycles, 48 actual presents, 144 readbacks and 11
  old-front pixel comparisons. Warm free pages 15859; triple-open 14589;
  dual-open 14889; triple reopen 14589; all closes 15859. Color backing bytes
  3686400 vs 2457600, depth 1228800 and push backing 270336 in both. All dual
  send/queue/retire counters reached 13; actual VBlank/fallback and DMA-head
  close proofs each true. Synthetic warmed triple 12-frame time 96/62 ms,
  dual 280 ms: expect a latency tradeoff, not a real-game FPS conclusion.
- Negative: sha256 b695113340091eee1287930fa5557fa0fd2982304fd52c48d3569bd1f4ff0b3a.
  Eight checks, genuine pending READY phase 2/sent 2, retained context/texture/
  live state, 14891 free pages before and after, 2457600 bytes retained.
- Exact qualified generated source digests (fixture display, not game mode):
  PBKit 89e10be1d15b914e5875ba38d1ce80b7e91800d1bd7f08026ff49e24d01b547f;
  PBGL bfd9a402ff5fac2f5e705ac88f1728eedea8a1cec1d92f3158a1211b9733830f;
  display 92ae4dcef09e925176144f5846f3fafa1ebcb6e0ed871d7688821129f5aaa34b.
  Rebuilt from this standalone builder with exact matching generated source
  digests. The actual positive/negative and optional ordinary game link maps
  qualified 46 PBKit and 10 PBGL core definitions, 26 texture definitions and
  all 21 allocator owners. Ordinary game also qualified 30 SDL and six HAL
  symbols. Rebuilt executable identity is not assumed from source digest.

Actual normal R10 on original source startup, q4 VFS, explicit dual and
1536 KiB primary-stack diagnostic: display pre/post mode 9035/8065 free pages
versus R9 q4 post 7765 (+300 real pages). Real menu/New Game intro reached
original HUD source serial 665. A later actual source renderer fatal was
persisted: checksum 517eed4a, caller 0x29166f/TID28, four physical pages.
Texture 63 level 0, 256x64 RGBA to RGB8, 65536 bytes, GL_OUT_OF_MEMORY,
before chunk upload and after conversion buffer release. At least 16 physical
pages needed, minimum deficit 12 ignoring fragmentation. This is a subsequent
real allocation shortage, not a dual lifecycle failure; the extra memory was
consumed by later genuine resources. First-level control remains unverified.
No game assets, test receipts, frames or binaries accompany this source.
