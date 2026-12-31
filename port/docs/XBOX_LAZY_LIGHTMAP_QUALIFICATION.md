# Optional stable virtual commitment of original light-map scratch

The original shared renderer holds a process-long 262232-byte pixel
surface plus its bitmap header in static data. The actual Xbox PE maps
it before any source light processing. This candidate retains the small
static bitmap identity and uses a stable exact process-long virtual
reserve for the original pixel surface; commit the missing page-aligned
prefix only when original light_map processing needs it. Existing source
partial/whole copy, patch, light callback, renderer and texture upload
paths are unchanged. No old committed byte is overwritten by the owner
and the committed extent never shrinks or moves.

For a valid single-level surface, the requirement covers both actual
original and padded source dimensions at four bytes per pixel and the
original extra 88 bytes. A non-single-level, degenerate, uncertain
previous rectangle or patch extent uses the entire original capacity;
unsupported products exceeding original storage hold. The source still
performs its existing update logic and callback operations. This is
memory ownership only, not changed lighting quality or content.

Opt in to DUKEMP_XBOX_LAZY_LIGHTMAP=ON (Xbox core). Only actual
p3shared/r_device.cpp receives the source definition and the native link
adds the owner. The fixed named 60-byte receipt records calls, request,
actual committed prefix and before/after native free pages. The ordinary
OFF build is unchanged.

## Detached actual native proof

```sh
port/tests/xbox_lightmap_lazy/build.sh /path/nxdk /path/llvm/bin /new/private/out
```

Actual Xemu 64 MiB PASS86, terminal duplicate72B SHA
96355acf21f57c008be36c45d8c0b2a5bb4b2c1a225733b986cd83937deb1f44.
Same stable reserved base, initial small request commits one page.
Mid source-shaped request commits a total of five, smaller later
request retains the entire old prefix, invalid oversized geometry
holds without changing that prefix, and an uncertain multi-level
request commits the full65 pages. Actual VirtualQuery checks committed
and reserved regions. Verified exact old-prefix bytes65,536 and all65
new page sentinels zero. Actual available pages 15916→15915→15911→15851
then 15916 after fixture-only true release, no observed extra reserve
physical cost in this shape. Game owner retains original process lifetime.

Actual normal isolated source-linked candidate BSS from 0xf8578 to
0xb8548 bytes (static difference262192); native retail committed amount
must be observed, not assumed to be the full saving. No game data,
executables or firmware distributed. No first-level or campaign
qualification is implied by this fixture.
