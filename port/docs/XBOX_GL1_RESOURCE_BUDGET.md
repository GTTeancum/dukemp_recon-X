# Native GL1 resource-budget candidate

Actual source progression on 64 MiB:
- v4 default source pool: PBGL used 1366 pages from 1642 pages free before
  mode to 276 after; 52 free by the intro UI.
- v5 original explicit 32 MiB pool: 13016 pages before pool, 4816 after;
  PBGL 4382→3016, 1221 at fifth real present. Natural actual logo screen
  captured, then menu_nuke loaded; later only 4 pages free and real
  Granny geometry owner faulted.
- v6 original-source-compatible 24 MiB pool actually reached the normal
  main menu, with actual screenshot. The source pool was about 6.06 MB
  used, 19.1 MiB free; native display receipt reported 677 physical pages
  free. This is the stable menu candidate. No new resource changes are
  required merely to reproduce that achievement.

This independent candidate preserves source texture contents, mip order,
client arrays and final source filtering. The original GL1 method already
determines actual mip count; the target-only overlay sends the real PBGL
expected-mipmap parameter before original uploads, eliminating base-level
copy/reallocation when later source mips arrive. The backend's twelve
mip slots fit the full 2048..1 chain; the physical query may report 4096,
but the original renderer exposes the honest complete-chain compatible
limit. Original source mip skipping chooses the appropriate level; no
generated substitute is used.

Large temporary BGR/packed-pixel conversions (at least a page) use real
dedicated native VirtualAlloc reserve+commit, then actual VirtualFree
release after PBGL's synchronous upload. Existing small scratch stays on
the normal heap. Already-ready RGBA and opaque RGBA→RGB8 are handed
directly to PBGL. Contiguous GPU array staging grows only if the genuine
draw extent requires it; actual live/peak reservation is recorded.

The candidate's resource receipt contains format/size/real page counts
only, no actual game pixel content. It records attempted/successful
texture and update stages, original source input byte count, temporary
allocation type, genuine before/after conversion/upload/release page
snapshots, actual GL error and live/peak staging allocation. Status5 means
an actual scratch allocation failure, not successful conversion.

All three original GL source units compiled with this target-only overlay,
and the resource owner compiled strict Pentium III COFF. The independent
native Xemu resource diagnostic passed **21/21 actual checks**. It uploaded
eight real mip levels of synthetic 128×128 BGRA pixels with the actual
expected-mipmap parameter enabled. The base conversion committed 65,536
scratch bytes, with physical free pages 14,451 → 14,435 (conversion) →
14,413 (upload) → 14,429 (release): all sixteen real scratch pages returned.
A same-size subimage also returned sixteen pages. Texture deletion returned
physical free pages to 14,450. Both actual GPU color readbacks were orange
RGBA `0xff0080ff`; the genuine staging allocation was 80 bytes, one allocation.
The test does not use any original game data or establish level-playability.

Native diagnostic XBE SHA256:
`3d652bf841d5b18eba473218c702987c9c653c409e2d838d57c797c01a2c0ced`.
XISO SHA256:
`584a9dd4cb9381644822d1be0cdc72703f3011736e38af7a89c6b9cabe9b44c2`.

The verified v6 menu and v10 normal New Game path precede this candidate.
The standalone result qualifies the new owner; actual source use and
level allocation behavior require a new natural game run.
Rebuild the synthetic diagnostic with

```sh
port/tests/build_xbox_pbgl_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT resource
```

The source build also includes the Xbox-only `xbox_texture_overlay.json`
in its original GL1 overlay generation and its configure dependency list.
The final native link copies `xbox_gl1_resource_receipt.h` along with the
other platform headers. Host renderer selection is unchanged.
