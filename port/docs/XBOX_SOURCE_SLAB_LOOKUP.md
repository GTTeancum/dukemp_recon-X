# Optional bounded source slab lookup

Actual R54 ordinary game samples (96 terminal reclaim frames1186–1454)
recorded at least844 completed original frees and 350,494 full-LRU nodes
scanned, with max12,731 in one observed frame. Existing source slab
membership uses a linear scan of the real source owner table, which had
23 slabs in the latest observed cache. Reclamation also involves
necessary GPU completion, texture release and later reload, mip/codec
work; slab comparisons alone are not a measurement of total CPU time.

Default-off `DUKEMP_XBOX_SOURCE_SLAB_LOOKUP` is scoped to Xbox core
`prism3d/rend_if.cpp`, with existing source texture cache enabled.
Rebuild the bounded stack table of sorted non-overlapping source slab
ranges within each real `choose_cold` call, never retained across the
actual free callback. Existing full tail-to-head traversal, link and
image validation, candidate order, admission, reserve, texture formats,
actual delete conditions and postcallback checks are preserved. For
unusable table/overlap/invalid extent or more than64 slabs, use the
existing linear owner check. For a range hit retain exact original slot,
manager, index and anonymous-layout checks. No allocated lookup owner,
resource policy changes or new observer; only fewer range comparisons.

Actual independent host tests root and helper O0/O2 PASS1,104,812
numeric lookup rows and2080 modeled complete selection traversals.
Representative 23-slab numeric probes 142,922→45,900, not actual timing;
no game object dereferences in fixture. Run with ordinary host C++98
compiler on `port/tests/xbox_source_slab_lookup_smoke.cpp`.

Exact header f8282c6f893ad67c9263428fcd918c761f904153f8d13de0979aa440047c6c8a;
updated reclaim inc cc64b689284554bc0190a60acd9897a9c4fcd2d17c798e2347c93df7415e0900.
Root and helper actual canonical prior `rend_if.cpp` command and VFS:
OFF57268 normalized SHA06843ab8993ab22fe8e5e6fb1e7d26abbed247aab1ee5da31d4924cf2722db87 byte-identical existing raw member;
ON59433 normalized SHA4b7503c48538e6d621dc2c9b12605d45a1e71fff3f4413cc461f97e4acf9fd7d.
No new imports or public definitions; independent helper compile shows
five private functions added. Native normal integration/throughput
qualification pending; no native speed gain or completion claim.

Full default OFF/ON CMake configure validated 599 compile rows: exactly
`src/prism3d/rend_if.cpp` receives the option. Normal root namespace
replay of actual prior archive member042 59303B exact
SHA a3b6168dfcfdd993f66ed7243446e593d8be11083dc31c6c5c038cdb2e29df9f;
ON61468B normalized 1fd63d8b414eb22ec5d0b46c85bd76b30487afbe49e21cf2ffeeecdd4cb6843f.
All63 original prism3d archive member identities/order exact except
sole042. Isolated R56 normal link replaces only prior R55 argv32
archive, exact baseline map replay excluding timestamp. All public
symbols, constructors, modules and old private symbols preserved;
only five exact private lookup functions added. Ordinary equal-set
image audit PASS, all30 explicit previous receipt initialized bytes,
owner and writable ranges unchanged; resolve addresses from new map.
XBE d9a7043200c9fb97b1b9a2ba8b3c5f67fb89f2efd71a4d7583ac496f470ad4dd,
ISO a220f5c6f35a413a68fa27f1f6f754bc6a9533f85954c559951bd93c2b06feeb;
27 private disc identities except XBE. Actual native cold trial from
same pristine ventilation checkpoint launched; no native speed result
yet. R55 comparison stopped after ordinary menu transition; no new save.
