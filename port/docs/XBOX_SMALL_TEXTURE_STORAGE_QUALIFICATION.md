# Optional shared 4 KiB small texture backing

The pinned public texture implementation normally gives every small texture
a separate page of physical storage. This candidate retains the original GL
name, size, mip offsets, pixels, filtering and upload path while sharing
actual aligned physical backing pages for eligible RGB/RGBA 2D textures up
to 2048 bytes. Four classes (256, 512, 1024, 2048) have explicit per-slot
identity, occupancy and lifetime checks. Last release frees the actual page;
other releases do not. A palette transition migrates to dedicated backing,
preserving texels. Default (unselected) owners remain unchanged.

The optional normal build selects DUKEMP_XBOX_SOURCE_SMALL_STORAGE=ON with
source cache, dual-color diagnostic and explicit metadata step 64. Source
cache and census version 4 and 2 respectively count shared pages once, and
the original source retirement callback is eligible for physical reclaim
only when a real last-owner release can free bytes. The draw measurement
variant is not compatible with this selection. Original src/ is intact.

## Reproduction

With the exact pinned nxdk and PBGL revisions and LLVM 20.1.8:

```sh
port/tests/xbox_small_texture_storage/build.sh /path/nxdk /path/pbgl /path/llvm/bin /new/private/out
```

Generated owner SHA-256:
78569ac350171f9c6b04429c700af4a9addd4943a18bff20d389359e2484b9df.
The actual game link map confirms all 28 texture definitions and the
exclusive allocator owner. The detached fixture uses the same public
texture owner and real NXDK rendering; its targeted named 412-byte
duke_small_texture_fixture receipt has terminal seq2/status1/hold0.

## Native qualification

Actual 64 MiB Xemu fixture PASS2087, four cycles disabled/disabled/enabled/
disabled, duplicate terminal receipt SHA-256
79bd0aa9b40c2b987bcb3d03936abad277ffb5b4b3118bc840ee680dc5ded945.
42 live independent names (30/2/5/5 by class) occupy 42 independent pages
in baseline versus 8 actual shared pages in candidate, 172032 to 32768
bytes. Warm baseline free14879 versus candidate14913 at full allocation:
34 genuine recovered pages. Warm closes returned15890 pages. Each cycle
checked 50 actual glGetTexImage comparisons (27796 bytes), 246 real GPU
RGB checks, 4 name reuses, 3 mip checks, actual palette migration and
invalid-call state preservation. Non-last and first-of-pair releases
returned zero pages in candidate; actual final owners each returned one.

This is a qualification of the exact measured shape, not a universal
34-page saving or full-game completion claim. A real normal-entry trial
was linked with the optional owner and reached the original main menu and
demo camera. A later texture allocation still failed; campaign control is
not established. No game data, firmware or executable is distributed.
