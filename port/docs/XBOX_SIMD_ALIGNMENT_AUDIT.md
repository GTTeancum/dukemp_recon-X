# Shared native SIMD alignment audit

The actual V13 primary-source fault was a MOVAPS load for the Z lane
of a four-mesh visibility record, not evidence of an audio-thread fault.
The native record stride is 0x50 (80 bytes); the actual realloc request
is room × 0x50, and the record pointer is base + index × 0x50. Every
record and every observed vector field is correctly aligned only if
the real ordinary allocator provides a 16-byte base. That global
allocator contract is the appropriate shared owner; no instruction is
NOPed, no SIMD disabled and no game record format is altered.

## Actual unflagged core census

An independent disassembly pass of the twelve actual V13 core archives
counted 741 aligned memory moves: 468 direct stack, 222 static, and 51
register-addressed in 16 functions. All 468 direct stack moves occur in
66 functions whose actual compiled prologue aligns ESP to 16 bytes.
The linked V13 image has 232 absolute MOVAPS memory operands including
the SDK/library objects; all are aligned to 16 bytes. A broader census
of legacy 128-bit memory operands (excluding explicit unaligned forms)
finds only five additional ADDPS operations: three direct aligned-stack
and two local aligned-row aliases, yielding 746 operands total
(471 stack, 222 static, 53 register). No new owner family.

The 51 register-addressed operations were checked against their owners:
- Eight `make_level_view` / `hide_spheres` operations access the actual
  heap vector records. The ordinary realloc base and 80-byte stride
  determine alignment.
- Seven `warn_light_e::luminate`, six `psm_update_skeleton`, and four
  `uv_environment` operations use a register alias of a realigned
  local stack frame.
- Five `physics_t::simulate` operations use a dynamic actual aligned
  stack allocation, not a heap object.
- `DeformFast`, `cpu_mult_matrix`, `mult_sparse_matrix`, and the
  `shine_all` template use actual local aligned vector arrays.
- The remaining `turn3`, `point4`, and `get_points` vector pointers
  are passed from those actual aligned local vector arrays. Their
  external packed scalar points and normals are loaded component-wise.

This census is evidence from the built objects, not a claim that all
possible later game code or external hardware is already qualified.

## Existing source interior allocations

A 16-byte ordinary heap base does not make every engine interior pointer
16-aligned. The real `memory_manager::alloc_mem` rounds block sizes to
four bytes and returns a block payload after its 16-byte x86 header.
The actual `bmem_manager` uses a four-byte block link and four-byte
rounded stride. `rend_cache_alloc` advances by eight-byte rounded
extents. Those original managers' ordinary scalar contracts must not
be silently widened or globally relaid out.

The current shared vector helpers preserve those boundaries: `get3`,
`put3`, and `get_points` operate on scalar point arrays; matrix routines
copy packed source matrices to typed aligned local rows; color streams
and lighting use memcpy bridges between ordinary packed color arrays
and local vector values. Skinning pose data uses scalar vectors and
local aligned column vectors. The census found no separate demonstrated
unaligned full-vector load/store into a source-manager interior pointer.

## Independent no-game compatibility fixture

`test_xbox_vector_alignment_host.sh` and
`build_xbox_vector_alignment_smoke.sh NXDK LLVM_BIN ALLOC_OWNER_COFF NEW_OUT O0|O2`
use the **unchanged** existing `vectors.h`, legal synthetic scalar input
addresses at every 4-byte residue (0/4/8/12 modulo 16), and actual typed
heap vectors through the explicitly provided ordinary allocator owner.
This demonstrates shared buffer compatibility, not execution of the
original source pool manager or gameplay.

Both host O0/O2 UBSan runs passed 5,362 actual checks, all four residues,
228 math lane values, 2,048 packed color lane values, 9,376 untouched
guard values/bytes, and 64 packed cases. Native O0/O2 linked against the
same explicitly supplied independent allocator COFF owner used by the
V15 source build (SHA256 cc04f665c988b5b79855777a376cd12c7615a6673396ee4fae4c029163c0b511).
Both maps name that owner for actual malloc, calloc, realloc and free.
The cp15 generator can prepare an exact private owner with
`python3 -I port/tools/prepare_xbox_allocator.py --nxdk NXDK --llvm LLVM_BIN --output NEW/xbox_pdclib_malloc.obj`.
The fixture checks its exact normalized COFF SHA256
`ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12`
(excluding only the standard timestamp) and uses the project map validator
to confirm all 21 allocator functions have one explicit owner.
No game asset, source geometry, audio file or user data is in the test.

Native receipt `duke_vector_alignment_receipt` is 72 bytes, words
magic0–3, version4, size5, committed even sequence6, status7, checks8,
failed9, residue mask10, actual heap alignment residue11, compiler
vector alignment12, successful heap growth13, math values14, color
values15, guard values16, packed cases17. The coordinator's native
execution is required before claiming native fixture success.
