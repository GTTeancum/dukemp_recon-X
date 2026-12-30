# Xbox source-style texture release and rebind qualification

This detached native test checks the shared Xbox GL1 adapter and pinned
PBGL texture owner using synthetic integer pixel patterns only. It does
not start the game, read assets, generate screenshots, or evict a game
cache item. Original source cache eligibility and reload still require a
normal native game test.

The ordinary source gl_device_t::hw_free completes and deletes the real
texture, then clears and unbinds every currently matching texture unit.
The fixture repeats this order on all four units. It verifies another
still-owned texture remains readable, a deleted valid PBGL slot is
actually absent, a newly generated reused numeric name owns no storage
until re-upload, and the reloaded name contains distinct new synthetic
content. This is a backend prerequisite for refreshing source handles
against their actual source image and reloading a valid source eviction.

Diagnostic owner exports return physical allocation bytes only for actual
live table-owned texture names with verified native contiguous allocation
bases; exact absence is true only for a valid slot whose existing
tex_free cleared used/allocated/data/size/total metadata. Zero bytes
alone is not absence proof. Neither query reads pixel content or mutates
texture, GL error or census state.

Native Xemu 0.8.141 / 64 MiB, Dec 30 2026, stable terminal receipt:
**PASS 113 checks**; 16 real texture readbacks / 8,617,984 exact
synthetic bytes / zero mismatches, 10 genuine unbound checks, 16
source-style explicit binds/unbinds, four real frees, 16 physical
queries and 17 absence checks. Actual names 1 and 2 were reused as names
1 and 2 for different content. A/C match the original failing 512x512
RGB8 storage request; B/D use distinct RGBA8 sizes.

| Actual texture | Backing bytes | Free pages before -> after upload | Free pages before -> after delete | Recovered pages |
| --- | ---: | --- | --- | ---: |
| A ID1 RGB8 512² | 1,048,576 | 13950 -> 13694 | 13690 -> 13946 | 256 |
| B ID2 RGBA8 64² | 16,384 | 13694 -> 13690 | 13690 -> 13694 | 4 |
| C reused ID1 RGB8 512² | 1,048,576 | 13946 -> 13690 | 13678 -> 13934 | 256 |
| D reused ID2 RGBA8 128² | 65,536 | 13694 -> 13678 | 13934 -> 13950 | 16 |

All four actual texture frees recovered exactly their physical backing
pages (532 cumulative lifecycle pages, not simultaneous new free pages).
Final all-deleted free pages match opened pages, 13950. Overall
before-open/after-close 15315/15284 is not a claim that every mode or
other allocation was released.

Reproduce with the exact pinned SDK and PBGL:
```sh
sh port/tests/build_xbox_pbgl_source_rebind.sh NXDK PBGL LLVM_BIN NEW_OUT
```
Reproducible build exact owner check passed: 23 original texture public
symbols, two diagnostic owner queries and census have one actual owner.
Native terminal 220-byte duke_pbgl_rebind_smoke receipt sequence2/status1/
checks113/hold0. Fixture source SHA ac6dbb5ccbeeb3ee6503184188663a1e5c4520d74a9238576dfc5958e0679cc5,
generated diagnostic source SHA 95e0f4a7de435c08e85982c018e32a41618ed9ef788f63fe37ef2b32b12a9a94.
Generated native binaries/receipts and original assets remain private.
No game level or campaign acceptance follows from the isolated test.
