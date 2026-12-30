# Native allocation-size source qualification (execution pending)

This standalone fixture tests the actual physical-allocation query contract
before any production texture-budget observer is activated. It does not use
game data, media, audio, GPU textures, or gameplay. The currently published
native-verified PBGL lifetime correction remains unchanged.

Pinned public NXDK commit 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9
`lib/xboxkrnl/xboxkrnl.h` declares
`SIZE_T NTAPI MmQueryAllocationSize(IN PVOID BaseAddress)`, alongside
`MmQueryStatistics` and `MmAllocateContiguousMemoryEx`. This is a declaration,
not evidence of actual returned-size semantics. Pinned public MIT PBGL
017ab17c4530bf3e2ad446a50de9b18ea6011548 exports `pbgl_alloc(unsigned int)`
and `pbgl_free(void *)` in its C-linkage public header. Its ordinary allocator
delegates to MmAllocateContiguousMemoryEx with lowest address0, PBGL_MAXRAM
0x03FFAFFF, MEM_ALIGNMENT16, and write-combine/read-write flags. Its release
delegates to MmFreeContiguousMemory. The public wrappers do not require a
display mode. This matches the existing actual PBGL texture allocation path.

The native fixture requests six ordinary known sizes: 64, 256, 4095, 4096,
4097, and 65536 bytes. For each acquired owner, it records the actual known
allocation base, requested bytes, actual MmQueryAllocationSize return, and
actual valid MmQueryStatistics free pages before and after. It releases
each actual acquired base once in reverse, including on errors. It never
queries an interior, guessed, freed, or unknown allocation. It never reads
or writes payload bytes. The kernel query is not presumed to equal requested
bytes, page-rounded bytes or actual consumed physical pages: the experiment
measures all three and keeps those distinctions explicit.

Build, once the exact pinned SDK/PBGL toolchain is available:

    sh port/tests/build_xbox_pbgl_smoke.sh NXDK PBGL LLVM_BIN NEW_OUT allocsize

The executable/XISO must be a separate no-game test. Use the actual link map
to find `duke_pbgl_allocsize_receipt` for that exact image. Its 248-byte
receipt comprises 62 little-endian dwords, six records of eight words.
Header indices 0–3 magic; 4 version; 5 size; 6 sequence (2 terminal);
7 status (1 valid observation; 2 hold); 8 checks; 9 first hold;
10 initial free pages; 11 all-allocated free pages; 12 final free pages;
13 total physical pages. Each row: actual requested bytes, known returned
allocation base, actual size query, free pages before/after acquisition,
free pages before/after release, valid flag. Read two identical terminal
receipts. Expected 26 observation checks if all six orders succeed.

The source is prepared but **not yet compiled or natively executed after the
cloud interruption**. An actual successful native run must verify query
semantics and physical free-page deltas before introducing a sparse-safe
production texture allocation census. No game setting or resource allocation
behavior is changed by this fixture.

## Actual native qualification (Dec 30 07:17 ET)

R2 of the standalone no-game fixture reached stable terminal PASS26 on
Xemu 0.8.141, two identical actual receipt reads. Requested 64, 256, 4095,
and 4096 bytes each returned 4096 allocated bytes (one physical page);
4097 returned 8192 (two); 65536 returned 65536 (sixteen). Actual free pages
15835 -> 15813 -> 15835 across all six live owners and release. This proves
querying exact returned allocation bases and page granularity for those
owners, not the live game texture cohort or memory saved by a new allocator.
