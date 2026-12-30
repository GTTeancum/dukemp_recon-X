# Original graphics settings and native texture lifetime audit

The target retains the game's original `ui_hdl_options_graphics_e` on the
original GL1 renderer, as described by `XBOX_GL1_BASELINE.md`. The normal
current V18 source run uses the verified 16 MiB source pool and genuine
audio/USB keyboard path. Neither is changed by the following experiment.

## One normal settings experiment

Use the visible Options / Graphics menu, set Texture Detail to minimum and
accept. The original slider ID13 has range 0..2, and accept converts its
value into `r_tex_detail = 2 - slider`. The original GL links it to
`gl_tex_detail`. Default is 0/full. In original `gl_device_t::hw_load`, for
mipped textures `first=max(min(detail,levels-1), max_texture_size_skip)`
and `count=levels-first`; the original mip iteration omits uploads for
negative level and begins the native allocation at source mip `first`.
Existing PBGL expected-mipmap hint allocates the actual reduced base and
complete supported mip chain. For example, a square 256x256 four-byte
texture including all mips through 1x1 has payload 349,524 bytes at full
quality, 21,844 at detail2 (64x64 base). The exact physical saving depends
on actual texture population, sizes and native page granularity. Textures
with original nonmip flag0x20 do not use this detail skip. This is an
actual supported graphical quality reduction, not skipping objects.

Texture Quality is another real original setting. UI button11 selects
Default, 16 bit or 32 bit, and accept stores `r_tex_quality = selection*16`.
The original GL uses current 32-bit mode for P_AUTO Default, explicitly
16-bit for P_AUTO quality16, and retains P_HIGH as 32-bit. Source explicit
low formats are not changed. PBGL supports genuine RGB5, RGB5_A1 and RGBA4
at two bytes per texel versus RGB8/RGBA8 at four. The existing platform
bridge packs correct native words and releases temporary conversions. A
quality16 trial is separately valid, but change one variable (detail) first.
Keep resolution/filter/effects and other source settings unchanged. The
actual original acceptance path calls `rend_restart()` and `rend_hw_flush()`;
this entails real renderer mode close/reopen, not merely cvar mutation.
Record actual visual setting and subsequent original source progression.

## Original map/texture ownership

`game_base_proc_t::spawn_map()` calls `release_maps(0)` then
`rend_hw_flush()` which calls `mm_hw_free_all(0)` and `(1)`. `memory_manager`
releases real used hardware items subject to `hw_refs<=0`. Original
`gl_device_t::hw_free` deletes the actual GL name, clears original bound
handles and removes the hardware LRU item. Existing target GL1 adapter
`port_xbox_gl1_delete` waits for actual GPU completion, calls PBGL
`glDeleteTextures`, and removes its own metadata. PBGL `tex_free` returns
actual contiguous allocation via `MmFreeContiguousMemory`.

A normal `game_base_proc_t::change_map()` can intentionally retain the
old world until real destination actor/arrival conditions complete.
`map_change_e::advance_map_change` queues older-world release when the
original corresponding change type requires; game update calls `world_free`
which decrements users and when eligible genuinely disconnects, saves,
deallocates and removes world. Therefore do not preemptively release old
world or force early rendering cleanup. The reported 355 texture uploads
is a count of uploads including individual mip levels, not the number of
currently allocated textures or a leak measurement.

## Independent pinned PBGL sparse texture defect hypothesis

The exact pinned MIT PBGL `src/texture.c` uses `tex_count` for live-name
count (starts 1, increments on generation/decrements on deletion) and
`tex_cap` for slots. Names are sparse after deletion. Both
`pbgl_tex_get_used_memory()` and `pbgl_tex_free()` iterate `i<tex_count`
instead of `i<tex_cap`. For generated names1,2,3 then deleted name1,
count3 skips still-live slot3. `pbgl_mem_shutdown()` is empty, so omitted
live native allocations cannot be reclaimed there. This predicts incorrect
used-memory census and a mode-shutdown leak when live high names remain.
The explicit glDelete path itself correctly frees known names. Do not
claim this caused the game failure or assume native mode teardown leaves
such names until there is real evidence.

`tests/xbox_pbgl_sparse_smoke.cpp` is an independent no-game native test.
It opens real modes and uploads three 256x256 RGBA8 synthetic textures per
cycle, deletes the lowest ID in both, then deletes both retained names in
control or leaves them to actual shutdown in sparse case. It records
actual per-stage free pages, names/count/used-byte query, control and sparse
close deltas, and a real subsequent reopen/close. Terminal status1 means
the observation sequence completed, not leak-free; compare actual receipt.
The exact pinned dependency has not been modified. Only after actual
confirmation should a narrow dependency-lifecycle correction be considered.

Actual independent pinned PBGL sparse fixture returned a stable
19/19 observation receipt. Three 256x256 RGBA8 native texture
allocations consumed 192 physical pages. Deleting the low name
returned 64 pages; two textures actually remained (524,288 bytes)
but PBGL's helper counted only 262,144. Sparse shutdown lost 65
pages relative to its own pre-open count; warmed empty mode reopen
and close lost one page. The differential is 64 pages (256 KiB),
consistent with the omitted sparse high-ID texture. Initial clean
cycle close also included first-session warm-up (32 pages), so its
direct delta is not an isolated leak measurement. Actual native
sparse defect is established; not proof ordinary game transitions
currently leak. No dependency correction yet in this checkpoint.
