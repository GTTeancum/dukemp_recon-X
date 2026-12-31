# Detached Xbox PE linker dead-strip qualification

The existing original PC link configuration, config/link.json, used
/opt:ref. The current Xbox production build, port/tools/build_xbox_game.sh
(blob 73ea45c86bebdd227af4afbb81d610ce812f9813 at checkpoint a34a383),
explicitly uses -opt:noref -opt:noicf. This is a potential port-side
memory/footprint cost, not measured savings or a game-content defect.

## Build-only diagnostic, not production behavior

Retain the exact baseline core and platform object/archive input hashes,
generated module table, SDK/PBGL/Xiph dependencies, allocator owner,
ordinary source entry and 2 MiB stack. Record the actual link command and
reproduce the baseline in a separate private output. Then make a separate
diagnostic link with just -opt:noref changed to -opt:ref (and changed
output/map filenames). Preserve -opt:noicf, the same twelve wholearchives,
all source inputs, and the original entry. Do not alter the production
build script to obtain these results, discard a module, fold function
pointer identities or lower the stack.

The existing source module generator (modules.py blob
56e2646f124a841efa776e508ee3ad024bd92bde) constructs exact dynamic API
names/addresses and ordered constructor groups from the original module
inventory. modules.h (blob 9e4a60596e5058658d05d07dbb66a1f16e36b54a)
and modules.cpp (blob 95dddc588234c04f9d3341663a70b400e30e06a2)
retain ordinary delayed constructor and GetProcAddress ownership.
The read-only host checker verifies the linked i386 PE32 table against the
existing generated modules_table.cpp, exact map symbol identities and
owners, twelve actual mapped module records, original dependencies, the
198 non-skipped constructor pointer entries and their order, both ctor
range sentinels, all dynamic API identities, entry identity and existing
named receipt roots. Raw addresses may legitimately relocate. Unknown
or ambiguous map identity, generic-only constructor symbol, changed
owner/order or missing named root holds the diagnostic. A map is not an
independent source or linker-input manifest.

Run the synthetic fixtures, which construct only fake metadata in memory:

    python3 -B port/tools/test_audit_xbox_link_gc.py

18 fixture methods are prepared but were **not executed at this checkpoint**
because the cloud workspace did not attach. The fixture is not a game
executable, does not execute its synthetic instructions and proves no
native state. The actual candidate and baseline link have not been built
or measured by this detached audit.

After both exact private links exist, use the PE and actual LLD map:

    python3 -B port/tools/audit_xbox_link_gc.py \
      --baseline-pe private-baseline/main.exe \
      --baseline-map private-baseline/main.map \
      --candidate-pe private-ref/main.exe \
      --candidate-map private-ref/main.map \
      --modules-source actual-core/modules_table.cpp \
      --module-table-symbol 'EXACT_DECORATED_SYMBOL_FROM_TABLE_OBJECT'

Use exact decorated symbols from the original table object's llvm-nm
output; do not guess names. Optional repeated --receipt-root arguments
qualify any additional ordinary existing receipt name not matched by the
standard receipt pattern. Do not silently omit a baseline named root or
add unrelated source state as a root.

Independently collect ordered ctor relocations using the existing
modules.py nxdk_coff_ctors qualification on each original isolated COFF
member in actual archive order and its exact mapped owner spelling.
Pass --ctor-manifest PRIVATE_MANIFEST.json with a dictionary of module key
to ordered [relocation_symbol, exact_map_owner] pairs (non-skipped entries).
Do not derive this manifest from the candidate PE/map result itself.
The checker reports whether that independent manifest was supplied and
matched. Before promotion it is required in addition to input identity
and real runtime qualification, even though a map-only audit can report
its narrower result.

Section virtual/raw bytes, file length, SizeOfImage and page-union
estimates are printed along with per-section deltas. They are PE static
estimates, not measured native resident or free physical pages. A hold
does not justify removing source registration, lowering quality or forcing
source state. If static invariants fail, preserve the original link and
report the concrete reason.

After static qualification, the actual native module fixture, ordinary
entry, original constructors/registered classes, menu and further real
playable content must be checked on the diagnostic image. Static agreement
alone is not a production go-ahead, memory-saving claim, native execution
proof or completed campaign. Keep binary/maps/receipts and original user
data private; only source of the read-only checker, synthetic fixtures and
this scope note belong in source control.

## Actual source-identical compiler qualification (not OPT:REF)

After VM recovery, the actual existing CMake Release C/CXX flags
were empty and the generated Clang core commands had no optimization
token. A separate fresh all12-module build of the same original and
port source with only Release -O2, all other ABI/FP/prelude options
unchanged, compiled all595 ordered units and linked normally with
the same one-owner allocator and PBGL. Same source-generated module
table was byte-identical. Actual PE raw size 5,375,488→4,305,408 bytes;
SizeOfImage delta −1,081,344 B, static mapped page estimate −264.
Actual .text virtual delta −1,086,176 B. This is a real port-code
footprint measurement, not actual native free RAM.

The strict actual auditor passes baseline12/198 and 3,111 original
dynamic API entries, detects 10 ordinary receipt roots. It holds the
all-O2 candidate because compiler output has 44 delayed constructor
pointers instead of 198. Actual COFF member inventory confirms
154 original pointer entries removed by the compiler. API identities
match in the independent observational comparison, but we do not
infer compiler-eliminated initialization is benign. No native or
production all-O2 promotion.

Next source-identical hybrid diagnostic preserves all198 actual
original constructor-bearing TUs at baseline compiler settings and
uses O2 for only 397 verified ctor-free TUs. Actual archival COFF
section census estimates 797,120 fewer code bytes for those selected
objects; actual hybrid link and full strict identity checks then
native behavior required before any promotion. No fabricated ctor
slots or relaxing the strict checker.

Actual host static checker fixtures 18/18 passed after cloud recovery.
The parser now follows the existing generated symbol and module
terminal rows exactly (no trailing comma); synthetic tests updated
to same grammar. No production linker garbage collection change.

## Actual hybrid source-identical static qualification

A separate fresh full build kept the original baseline compile
optimization for all198 baseline ctor-bearing TUs and applied O2 only
to the 397 verified ctor-free TUs. The creator read actual baseline
Ninja source/object paths, actual ordered archive members, and both
pre-isolation and isolated native COFF ctor relocations; it generated
private per-source final -O0 properties. Actual compile_commands
matched the all-O2 command for all595 units except the sole final
-O0 token on the 198, and all595 actual raw objects matched their
selected earlier baseline or O2 normalized COFF SHA (timestamp only).
Generated modules_table.cpp remained byte-identical. The private
tool `derive_xbox_hybrid_flags.py` reproduces the manifest/private
CMake include from those actual approved build directories, not
a production flag change or binary splice.

Actual full V22 hybrid diagnostic link passed all21 allocator and23
texture owner checks and the strict PE/map auditor:
12 modules,198 original ordered delayed constructor pointers,
3,111 dynamic API name/symbol/owner identities, 10 original ordinary
receipt roots. Relative to V20 baseline PE file bytes down570368,
image bytes down573440 (140 mapped page estimate), actual virtual
section bytes down570080. No actual native free-page saving or
normal game behavior claimed until an actual original entry run.

## V25 isolated OPT:REF comparison

Same V24 core and platform sources, private link with only -opt:noref replaced
by -opt:ref, retaining -opt:noicf. Strict static diagnostic PASS 12 modules,
198 ordered constructors, 3111 dynamic API identities, 10 receipt roots;
all21 allocator/23 PBGL/30 SDL owners. PE file -5120 bytes, SizeOfImage
-12288 bytes, estimated three mapped pages. No native behavior or physical
savings measured. Not promoted: the benefit is small relative to the
controlled 384-page audio stack and 64-page rendering allocation savings.

## V28 separate size-optimized hybrid

Fresh all-595-source target build with the same original 198 ctor-owning
units final O0 and only ctor-free units switched from O2 to Os. Every one
of the 198 actual pre-isolation normalized COFF objects matches V24 exactly
and generated module table stayed byte-identical. Strict linked diagnostic
PASS12/198 constructors/3111 dynamic API identities/10 receipt roots.
Actual PE file -204288 bytes, image -204800 (50 mapped pages estimated)
versus V24. No native behavior or performance claim; not promoted.

## R20 private current-image OPT:REF comparison

Current combined native R19 baseline vs private R20 link used exactly
identical 28 platform COFF object hashes, same original archive inputs,
same 1280KiB diagnostic stack and no identical-code folding. Actual
static auditor PASS with independently extracted exact 198 constructor
relocation identities in archive member order, 3111 dynamic API
identities, 12 module records and 13 named receipt roots. PE file
actual 4616192→4611072 bytes, mapped image
5689344→5681152, static estimated pages1389→1387. This remains a
private link diagnostic, not a production flag change.

Native R20 ordinary original New Game reached intro avatar653/camera656,
then genuinely failed contiguous vertex allocation. Exact persisted
request was 160 bytes for six vertices, no previous owner and zero
physical free pages. The two-page static gain does not guarantee
progress on its own, and R19 had reached HUD665. No first-level
control or campaign claim is implied.

## R26 private read-only constructor-section merge

Same exact core archives and all 29 platform COFF object hashes as R25;
only the twelve `-merge:ctor_MODULE=.rdata` linker switches were added
for client, ds8, duke_base, gl, granny, input, loaders, p3shared, pmd,
prism3d, psm and skmod. Retains `-opt:noref -opt:noicf`. The strict
PE/map auditor and independent archive-member-order relocation manifest
passed all 198 original constructors, 3111 API identities, twelve modules
and the existing named receipt roots. PE file size decreased 6144 bytes,
SizeOfImage decreased 49152 bytes (12 mapped 4 KiB pages); section virtual
bytes increased three. No production linker default changed.

Actual normal New Game R26 entry published 14399 available pages vs
R25's 14387; display initialization 9284→8346 vs R25's 9273→8335.
The original intro avatar, camera and HUD script reached serials 653,
656 and 665. A later texture upload, ID84, 256×128 RGBA8, no mip chain,
requested 131072 bytes (32 pages); actual free pages were two, GL1285.
Duplicate 200-byte failure records matched SHA256
`8e32ef0c8f356d6d6685bcbe9440beb5d0e390ca2338fa2d93156c0ea85bfd8c`.
This is a measured startup gain, not a proof of playable first level.

Independent strict selective optimization audit compiled all 198 existing
constructor-bearing source units in O0, Os and O2 (594 compiles, zero
errors). Every current O0 normalized COFF matched the exact archived
object before isolation; all ordered constructor relocation and full
external definitions matched the isolated archive after original renaming.
Os preserved constructor identity in 46 units and O2 in 44, but only
`src/prism3d/material.cpp` preserved both ordered constructor identity
and *all* emitted external definitions (including COMDAT) in either
optimized mode. Direct LLVM symbol enumeration independently verified
all thirteen definitions. Os saved 512 code bytes and O2 368, with no
BSS/data reduction. No optimization settings or original source changed;
this is insufficient to justify a separate native candidate.
