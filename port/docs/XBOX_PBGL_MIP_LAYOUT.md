# Detached compact PBGL mip metadata proposal

Actual R50 backend census observed a 512-slot texture metadata table
at sizeof(texture_t)=388, requested 198,656 bytes. Each record embeds
12 mip records of 20 bytes, even for a single-level image; these
records describe canonical contiguous level layout (width, height,
pitch, bytes, pointer). Derived on demand from validated 2D dimensions,
level count and format, the proposed private header removes only that
array, retaining the prefix fields and moving the trailing data owner
pointer from offset384 to144. New record148 bytes ×512 =75,776
requested bytes, a 122,880-byte/30-page logical difference. Physical
savings and runtime cost on native hardware are not yet measured.

`duke_mip_layout.h` is a detached numeric function with no allocation,
GPU operation, source game state or storage lifetime. It accepts one
level or the full canonical chain through 1×1 (maximum12 levels),
valid powers of two up to4096, direct bytes/texel1–4 or BC block
8/16 bytes. Both original direct and compressed formulas preserved.
Invalid requests leave output unchanged. Actual independent host O0/O2
trap-UBSan both passed1872 layouts,8340 individual levels and13
rejected controls. BC3 128×128 full chain is21872B; source RGBA
input65536B is *not* the compressed allocation size.

`prepare_xbox_pbgl_mip_layout.py` is a strict, detached generator,
not production wiring. It refuses any source/header except the exact
published fenced DXT owner and exact pinned PBGL texture.h; writes
fresh private output only. It replaces embedded records with checked
live value views and uses the same canonical sizes for allocation,
subimage/readback and mip generation. Palette migration validates
original owned ranges and retains offset via new base owner; original
replacement, free and binding lifecycle not changed. The ordinary
const source table and game asset data are untouched. Generated C
397be71dae2ab45cf6c46c097ad723f0c8ea26865a4e4b4860366a2a3972cc13,
header8af3dcec3ddf5592be296a6eefe8aa18c6dd41be8bd2cfb1f44de868dbb64a55.
Root reproduced actual pinned target O0/O2 compilation using canonical
header via compiler VFS mapping. Current fenced published original
COFF35214/26066B→36225/27696B with compact owner, all35 external
definitions and19 imports retained in each arm.

No mixed private/public header layout may be linked. Before any native
qualification, independently compile and compare every selected public
PBGL consumer (including external replacement owners) against the
same compact header; exact baseline archive/link ownership, legal
error behavior, palette, slab, normal direct1/2/4-byte, BC1/BC3,
rectangles, mip tails, name growth, replacement/readback, close/reopen
and actual physical pages must be verified. The R50 *actual* old DXT
owner is a distinct pinned source SHA2514680e…; it predates two narrowly
published error-exit fences. Do not combine source revisions or use
unsafe prior error behavior in tests. The current generator tests the
published fenced source in both arms only. No ordinary game candidate,
new default, gameplay result, or physical savings claimed yet.

Independent exact actual R50 compile audit: selected replacement
color and array/index C owners plus all13 selected pinned libpbgl
archive C owners (15 recipient TUs total) compile identically after
COFF timestamp normalization under either original or compact
force-included header, and original replay matched their actual
archived/linked objects. This indicates none of those selected
nontexture C objects consume the removed array or moved trailing
pointer. It does not replace native owner-lifecycle tests; private
archive membership and remaining display/compatibility owner source
check still underway.
