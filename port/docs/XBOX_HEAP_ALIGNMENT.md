# Native shared heap alignment

The actual V13 normal New Game source run reached first original
world, avatar and HUD script, then recorded access violation in
make_level_view at VA 0x001a2744. Exact native primary stack CONTEXT
saved EAX=0x02b16dd8; the actual MOVAPS memory operand EAX+0x20
was 0x02b16df8, eight modulo sixteen. The source spheres_t uses
vector lanes: pinned i386 MS target ABI aligns the aggregate to
16 bytes (80-byte stride, z offset32). The SDK ordinary heap
provided 8-byte alignment. This is a shared heap compatibility
issue, not a reason to skip rendering or alter original game state.

Pinned public domain dlmalloc source SHA256
2671f19838010ef0d1bce228dd6157e1d287ae453f25077d20a8eb585c3fee7c
documents MALLOC_ALIGNMENT; default 2*sizeof(void*) means eight
bytes on i386. Regenerate the exact same SDK object with only
-DMALLOC_ALIGNMENT=16 through pinned nxdk-cc, no SDK edit.
Verify original object byte identity with only COFF timestamp
normalized, regenerated object normalized hash, actual section
machine and exact set of 21 allocator functions. Link this one
explicit object first in LDFLAGS, before SDK archive extraction.
The map verifier rejects mixed allocator ownership or original
SDK archive member selection. Allocation, reallocation, freeing
and usable-size all retain this same real owner.

Actual V16 normal source link using previous verified source pool
configuration succeeded, and map verified all 21 allocator functions
one explicit owner. The native paired fixture compares baseline8
and configured16 with mixed ordinary allocation/calloc/realloc,
explicit alignment 16/64, actual usable sizes, byte preservation
and the real target vector-lane record layout. Baseline probe
actual PASS: 114 alloc samples; 69 only8-aligned, 45 16-aligned,
10 unsafe record arrays deliberately skipped, 56 actual vector
lane writes. Requested126768, usable127224; peak simultaneous
84047 requested/84232 usable. Native aligned16 probe and real
normal campaign rerun are pending.

Actual configured16 native PASS, same 114 allocation samples,
all114 16-aligned, zero 8-only, 160 real vector lane writes,
zero skipped record arrays, 32 actual realloc moves, 66 frees,
requested126768/usable127736 and peak84047/84432. Compared with
baseline8, the observed usable-size overhead was 512 bytes across
all allocation samples and 200 at simultaneous peak, not an assumed
total physical memory increase. Exact stable native 32-word
receipt:
[1162564932,1346454856,827214913,1414546258,1,128,1,0,1,24,24,64,2,114,114,0,32,160,0,126768,127736,84047,84432,66,16,0,0,0,0,0,0,0].
The actual normal source game rerun remains a separate validation.

V16 normal source native rerun (XBE
7cac9d6b87f0ea6c66e48125b85d0c488f3be1246a8693b61be254fb92cbd299):
ordinary USB Up/Return, original first campaign world/server/player
ACK and avatar/camera script through log serial555 observed. The
guest did not reach the former HUD/geometry access in this run.
It held at 560 actual presents,47 texture uploads,559 last
observed physical pages, with final native ESP 0xd04b670c within
the actual decoder worker's verified stack 0xd0477000..0xd04b7000.
Last decoder snapshot was work279 started/278 returned, decode268
started/268 returned, source cache4,554,324 bytes and phase22
(lock returned). Exact decoder instruction/fault cause not yet
established. This is distinct from the former make_level_view
primary-thread alignment fault; do not claim gameplay or a proven
world renderer until the original source reaches it. The shared
allocator remains verified in its actual isolated native fixture.

V17 independent original -nosound diagnostic (no -map, original
New Game Normal UI, same aligned allocator and previous verified
16 MiB source budget), XBE
2620ddf877779f9b7caaaaf1ca1a8947fa4f74797119fc4f2795a863717441b7.
Real source reached rendered HUD, original story text and scene,
genuine Enter from visible Press Any Key, original animated TV
news scene with rendered 3D geometry and actors, then naturally
requested e01p01_a01. The former make_level_view MOVAPS alignment
fault was traversed in this actual diagnostic; at 1,194 real
presents, 47,781 draws, 28,779 indexed draws and 355 actual uploads,
first playable-world loading was held after source pig script read.
The captured primary exception now points instead to actual
bmem_manager::alloc at 0x00201341, write through ECX=0 after original
virtual source allocation returned NULL. Exact allocation exhaustion
cause/size under investigation. Last renderer snapshot 1,362
physical pages was earlier than late loading and is not actual
fault-time available memory. This separate sound-disabled run proves
the intro renderer/transition path, not completed normal gameplay.
