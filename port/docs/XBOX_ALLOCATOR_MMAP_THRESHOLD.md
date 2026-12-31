# Optional native direct-mapping threshold

The existing exact pinned aligned allocator has default direct mmap threshold
256KiB and normal noncontiguous arena granularity64KiB. Its public
dlmallopt(-3,131072) changes only future large-system allocations that
cannot already be satisfied by existing bins/top; it does not move or
release existing live memory. Whole direct mapped reservations can be
freed individually; interior free normal-heap segments cannot be assumed
physically reclaimable. R41 exact native census recorded large normal
arena growth and live interleaved free chunks at genuine memory pressure.
Do not claim all those free bytes were releasable.

The detached fixture uses the exact already-qualified allocator object
and startup-only default versus 128KiB threshold. It interleaves 48
temporary 96/128/160KiB allocations and 49 small live keepers, makes holes,
refills, grows/shrinks four owners, verifies data, trims with keepers
still live, reallocates a second cohort and finally releases all owners.
Real actual native A/B both PASS2520, 169 malloc,4 realloc,169 frees,
983 verifications,60,802,048 verified synthetic bytes, same peak request
6,675,456B and total request16,475,136B, zero live at end, every actual
mallinfo and physical sample valid. Both actual maps prove all21 allocator
functions from exact explicit owner, original archive absent, normalized
COFF ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12.

| Equal phase | Default available pages | 128 KiB available pages |
|---|---:|---:|
| Before | 16218 | 16218 |
| Full | 14633 | 14584 |
| Holes | 14633 | 15176 |
| Refill | 14633 | 14584 |
| Grown | 14505 | 14511 |
| Only keepers | 14505 | 15770 |
| After trim | 14633 | 15770 |
| Reuse full | 14585 | 14552 |
| Only keepers2 | 14585 | 15738 |
| After trim2 | 14633 | 15738 |
| Final | 16218 | 16218 |

Candidate pressure benefit varied by exact live ownership. Peak occupied
cost on full/refill was49 pages higher, partial holes gave543 pages back,
only live keepers gained1265 pages, after trim1137, second keeper cohort
1153, final identical. The fixture cannot establish normal campaign
savings, and direct mapped/residual aggregate is not literally just user
payload. Reproduce port/tests/build_xbox_allocator_mmap_smoke.sh NXDK
LLVM_BIN NEW_OUT and ordinary serial guest runs. Exact default XBE
b87f41254c6b94ca575c64f1f0d1cf9c7e9bcd81d14b2288952b8dd4e2d12f07,
128KiB fixture XBE403a65cb2239f45c53f786b39a4e17152befec1ab33a1bbb695949d0afb4ecd0.

R43 default-off optional DUKEMP_XBOX_ALLOC_MMAP_128K=1 invokes only the
same exact genuine mallopt once at actual native main entry, before engine
or audio worker startup. No allocator granularity, game pool, source
textures/quality, settings or save data changes. New 56-byte typed
startup receipt includes actual return, before/after footprint and pages.
Reject actual failure; no guarantee to release memory before subsequent
allocation lifetimes. Only xbox_main.obj changed from R41, same mapped1289
pages, 24 old receipt identities+one actual unique writable startup receipt,
12 modules/198 ordered constructors and usual API identities passed.
Actual linked R43 XBE SHA256
28655eb1aa1be840e834958d218ccb65df693b1147e2658ba028f3da9fb5c8d0.
Separate ordinary native test active on byte-equal copied test save HDD;
normal-game benefit remains pending.

R43 actual native main entry accepted the 131072 selector (result1),
footprint65536 unchanged, physical14684 unchanged at selector. Normal
saved-HDD copy booted actual original demo002; menu Load Game was
visible, Return opened source menu_loadgame719/720, but real dedicated
BC1 texture8 128x64 allocation subsequently failed GL1285 at zero free
before the actual card could be selected. Last valid memory census
frame268 free478 physical, arena28,901,304, mapped/residual2,953,288,
CRT used26,256,056/free5,598,536, top1,746,592. The detached interleaved
A/B advantage has not yet yielded a complete ordinary cold resume.
No universal savings or default change.
