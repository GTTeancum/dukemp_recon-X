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
