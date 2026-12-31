# Optional closed-block 128 KiB PBKit push-buffer wrap

This opt-in changes only the pinned public PBKit command-memory lifecycle.
It does not remove any draw, alter textures or geometry, or claim that DMA
command retirement is equivalent to GPU rendering completion. In the optional
dual-color diagnostic's 640×480 mode, selecting
`DUKEMP_XBOX_PBKIT_PUSH_KIB=128` uses the wrapped owner. Other modes use 256
and no mid-frame wrap. The unselected normal and originally qualified 256
paths remain unchanged.

The candidate reserves a bounded 8192-byte closed CPU block; it checks the
actual command's declared extent before the public PBKit command header and
parameter writes and independently checks the actual submitted block end.
When the remaining nominal extent is too small, it waits for the real DMA
GET to match the old submitted PUT, uses the original jump-to-head word,
then waits for the real DMA GET to match HEAD **before allowing CPU reuse**.
It must not infer draw completion or wait for PGRAPH idle within an indexed
primitive. A hold, malformed offset, excessive declared extent or failed
bounded wait is fatal, not an omitted command. The separately qualified dual
display retains its real present and close guards.

## Reproduction

With pinned nxdk `112f0f4a52076a6db1f8f67c6ca7b118cc9341e9`, PBGL
`017ab17c4530bf3e2ad446a50de9b18ea6011548` and LLVM 20.1.8:

```sh
port/tests/xbox_push_wrap/build.sh /path/nxdk /path/pbgl /path/llvm/bin /new/private/out
```

The generated source SHA-256 is
`0b3dadd51aeb5776b821220fe0cee389ec5ae2a89bc7c2c3c86150a0bc68ec9b`.
The actual fixture and optional normal-game link maps verify the exact 48
PBKit definitions/38 imports, 10 PBGL core definitions/33 imports, 26 texture
definitions and exclusive 21 allocator definitions. Game also verifies 30 SDL
and six HAL owners. Both freshly rebuilt fixture and game generated owner
copies matched this hash, not an executable identity claim.

The fixture uses real PBGL indexed primitives and readbacks, not screenshots.
Its bounded named receipt `duke_push_wrap_fixture` has size492, terminal
sequence2/status1/hold0. It repeats 256,256,128,256 KiB with the same dual
640×480 framebuffer. Each mode draws two large actual primitives: 90000
uint16 indices and 45000 uint32 indices, 375 visible marker triangles per
draw interspersed with degenerate triangles. It checks all marker pixels and
neighboring background pixels, actual presents, exact bytes/blocks, wrap
conservation, and a true close. `duke_pbkit_wrap_note` is the fixed named
96-byte owner receipt; no arbitrary memory scan.

## Actual native qualification

64 MiB Xemu fixture returned duplicate 492-byte terminal receipts SHA-256
`4e10ca4fa51054861950da5589466ef120a41f4da698bc7afa0052aaad8d3d96`.
PASS6067, four completed cycles, 6000 real numeric RGB comparisons, 8 real
presents. All eight large draws sent **181516 bytes in 377 blocks**. Baseline
nominal maxima181936/182220, candidate123364, actual max block492 bytes.
Both candidate draws wrapped once; actual old-GET and new-head-GET matches
equal attempted wraps. No wraps in any 256 cycle. Actual push owner backing
270336→139264 bytes (32 physical pages). Warm baseline open14801/free after
close15771, candidate open14833/close15771; same color backing2457600 and
depth1228800 in all cycles. The actual close VBlank and DMA proofs each true.

This fixture confirms the selected shape, not an exhaustive normal-game
performance or campaign-completion guarantee. A native normal game trial
must still prove progress on the original code flow and real inputs. No
game data, frame outputs, binaries or firmware accompany this source.
