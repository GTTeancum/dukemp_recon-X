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

All remaining selected-recipient checks completed independently:
13 actually linked libpbgl archive members are raw-byte identical to
their on-disk objects; exact original/compact forced header compile
matches all15 selected C recipient objects normalized. Display and
compatibility C++ source dependency lists use public GL/gl.h,
GL/glext.h and pbgl.h only, not private texture.h/state.h; exact old
replay matches their actual normalized objects. Do not force private
header into C++ adapter, whose unrelated local texture_t is distinct.
Independent exact generated value-view helper host O0/O2 trap-UBSan
passed32 checked value/negative cases and8192 immutable bytes each,
including rebased palette migration and prior mipmax1 view.

New detached native direct fixture builds both arms against current
published corrected owners, exact allocator alignment16 and exclusive
35 texture API/12 new query owners and corrected client-state owner.
Actual built baseline XBE6d604129ee026cffb70a098a50f51b88f75a9df55fc7770016a644dfb61b4972,
ISO f7c04b6597206488b8366160851aca935e70a79aa7c277038b870dc13794004e;
compact XBE019d2b44be74f10bda585edefac3312912607f7c9be2f4a4fc3afde796372fd5,
ISO0977199113a6533994b591ff09997de4582f481f33526f3a7e4569e8e7cec84d.
Expected58,146 checks, two cycles, per row20 source mips/63 exact
real readbacks/4834 compared bytes,511 names, four storage checks,
one migration/replacement/automatic-mip and zero errors, actual
census and physical pages to be checked. Original corrected baseline
runs first; if it fails, do not run compact or weaken oracle. Separate
current fenced BC1/BC3 native fixture remains required. No production
link or memory benefit asserted.

Actual initial corrected-owner baseline ran all20 explicit levels,
63 readbacks with4834 compared bytes,511 name checks, four storage
checks and actual migration/replacement/automatic mip each1 with
zero read errors. It held at check28560 in the final census oracle,
not a pixel mismatch. Compact not launched. An exact unchanged
baseline diagnostic rerun captured two equal168B existing census
records: seq42/status1/invalid0/capacity512/current_names511/
default_allocs1/default_payload64/default_physical4096; actual
metadata198656, sampled payload1709, physical24576. Original source
explicitly excludes default from `used` user-generated names; its
separate `pbgl_tex_get_num()` counts default. The originally predicted
512 for census named-user count was therefore wrong. Corrected only
that predicate to511 AND one actual default allocation with64B payload;
the original positive count512 from `pbgl_tex_get_num()` and all
other exact output/guard/ownership assertions remain. No baseline
check is skipped. New exact fixture SHA256
badf0b97703331fe0be9e846a532033cc7b4000c97442199c1a534d4bb8fbebc.
Rebuilt matched baseline XBE1bd64a25dc8996aa8cba2be0f90eb5b61b986b3fd8e79a297fed4d4f07071a61,
ISO364a8a84be4b50426399d9ea2dc9af95ec86fdb3276a2bd6342aed9f8f85e589;
compact XBEf413a05e9cab27c332159256e8dbe676fbd28cc7690777dd777d2fb8277b6654,
ISOc0bf83a6546c4b1894d9b9e209e3d9f5baa16c34a88ea8682d8ddf894ca96ad5.
Original corrected baseline running first; do not run compact until
actual corrected baseline PASS.
