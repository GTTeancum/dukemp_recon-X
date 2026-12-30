# Controlled original texture-detail experiment

The actual V10/V16 normal-menu path has already demonstrated genuine USB
keyboard navigation (Up and Return selecting the visible New Game group).
The graphics options page itself has not yet been visited in an observed
native run. Follow the actual visible UI rather than assuming tab counts.

1. Start the ordinary source build, no forced map or command-line change.
   In the real main menu, Up/Down or Tab until OPTIONS is visibly focused,
   then a real Return press/release. Navigate the visible submenu to
   GRAPHICS using ordinary focus and Return. Record the actual screenshot
   and configuration before changes; do not infer the page was reached.
2. On the actual graphics page, focus TEXTURE DETAIL, the original source
   `ui_slider_e` ID13, using ordinary navigation. The original range is
   0..2. `game_callbacks.cpp::control_flags` maps Left set1 0xcb **key-up**
   to flag4; selected horizontal `ui_slider_e::handle_ui_event` decreases
   and clamps one step. Real Left down/up twice from full (slider2) should
   reach minimum slider0. Confirm visually. Leave texture quality, filter,
   resolution, effect setting and every other option unchanged.
3. Focus the visible ACCEPT button (original graphics source ID2) and real
   Return down/up. Original source accept reads actual slider value, sets
   `r_tex_detail=2-value`, invokes `rend_restart` then `rend_hw_flush` and
   returns to previous menu through the ordinary handler. Expect actual
   source renderer shutdown/init and a new real mode-open count; no result
   until the native menu really renders again. A restart itself can change
   resource state and must be observed, not silently omitted.
4. After stable actual menu, confirm read-only source cvar value, source
   graphics receipts and original New Game path. Use real Up/Down and
   Return as appropriate to actual visible UI; no direct game-state write,
   forced selection, direct map or cvar. Repeat the already observed
   e01_intro and story transition to e01p01_a01 by actual normal gameplay
   inputs. Record comparable same-source milestones, not elapsed time alone.

## Source-owned observation fields

On the exact V18 XBE SHA256
`943f2c203858eff3dfafe072c4ab986c3ddf8c232cca8390be878e1039ca26b7`,
actual linked map gives `r_tex_detail` 0x519a78 and `gl_tex_detail`
0x4de9a8. Recompute these addresses on every new build. The original cvar
layout is 0xd0 bytes with name+0, text+0x72, value pointer+0xb4 and linked
source target+0xbc. On stable actual renderer initialization, the renderer
interface cvar target must point to actual GL cvar; verify GL cvar is its
own ordinary terminal text owner, then observe short ASCII value changing
0→2. No pointer or cvar writes. Control values can be observed similarly in
actual source owners (`gl_tex_quality` 0x4de8d8, `gl_tex_filter` 0x4dea78,
`g_effects` 0x4d5350). Read only corresponding bounded named cvar fields.

The exact V18 linked receipts (recompute each candidate):

| Source receipt | Actual VA | Observation |
|---|---:|---|
| duke_xbox_display_receipt (120 bytes) | 0x51ddd0 | mode attempts8/opens9, presents18, cumulative uploads22, free pages before/after mode26/27, last present28 |
| duke_xbox_resource_receipt (120 bytes) | 0x51de50 | actual upload attempt/result/texture name, level, width/height, source/internal/native formats, input/scratch bytes and before/converted/uploaded/released page counts |
| duke_xbox_pool_receipt (72 bytes) | 0x51dd80 | source cap9, used10, free11, largest12, actual page count14/valid15 |
| duke_xbox_audio_cache_split_receipt (128 bytes) | 0x51dfd0 | separate decoded/encoded/ring metadata, unchanged sound path |

Stable committed receipts and source milestones before the option change,
after actual successful mode reopen while main menu visibly rendered,
first original intro story view, and first actual playable map allocation
allow useful comparison. Exact free pages vary with source progression and
actual allocations. Display free-at-present is from most recent completed
present, not automatically current fault-time physical memory. Cumulative
texture uploads count levels across all modes; use actual deltas with
comparable source milestones and source wire dimensions rather than
interpreting this as live texture count. Do not claim RAM savings, physical
sound, or full campaign success until actual appropriate evidence exists.

Actual V19 native UI experiment: real keyboard opened original
Graphics Options, tab focus reached the Texture Detail slider,
two genuine left releases moved full→middle→minimum, other
visible settings remained unchanged. Real Accept caused actual
source renderer shutdown/reinit at same 640x480x32 and native mode
reopened; last main-menu physical pages1664→2370 (restart confounds
comparison). Graphics screen then showed full detail again, and
the last validated cvar snapshot was 0. No applied detail or
load result claimed. Original accept has a prior r_device
normalization branch which restarts and re-reads settings only,
returning false before detail assignment when selected ref_name
differs from cvar. This is a plausible source explanation, not
an observed r_device mismatch yet. Next genuine UI experiment
first verifies normalization and repeats the original slider
and Accept if required; no cvar write or forced game state.
