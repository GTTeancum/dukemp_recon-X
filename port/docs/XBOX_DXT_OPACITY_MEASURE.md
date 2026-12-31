# Actual DXT full-chain opacity measurement

Optional observation only, no changes to original dimensions, source texels,
logical internal format, compressed output or backing allocation selection.
DUKEMP_XBOX_DXT_OPACITY_MEASURE=1 requires existing DXT owner. For existing
BC3 GL_RGBA8, classify only exact legitimate successful source mip uploads
as unknown / some alpha below255 / every supplied alpha255. Retain 12-bit
known/opaque state for each existing adapter owner; no pixel bytes or names
are retained. A full overwrite may establish opacity; a partial opaque update
cannot establish unknown or previously nonopaque whole mip; an unexpected
upload or source-class mismatch clears proof. Entire chain must have all
original levels known and opaque and actual backend completeness. No change
to GL or NV texture format. Existing source DXT error path unchanged; a
forced observation immediately before the original hold does not guarantee
a host poll catches it before reboot.

The 156-byte independent typed receipt samples actual currently live
adapter IDs with the existing owned-base backend storage query, exact
dedicated total/physical extent and complete source mask. It computes
hypothetical BC1 payload/pages for proven opaque BC3 owners only
(same block count), plus small-dedicated class counts and ideal arithmetic
packing. It never requests or substitutes a texture and is not a claim
of BC1 alpha semantics, visual parity or alternate allocation savings.
Only stable even pre-reset actual records with status1 and no invalid
fields establish a measured cohort. Renderer close invalidates.

Numeric synthetic fixture port/tests/xbox_dxt_opacity_smoke.cpp links the
original codec chain budget and modeled owner registry; actual O0/O2 UBSan
PASS42, including exact 8-level completion, nonopaque partial invalidation,
full overwrite, unknown, bounds, 6→3 page model, invalid owner metadata,
deletion and close. Synthetic registry is not GPU evidence. Fixture
compiled strict warning flags; third-party stb unused entry warnings
suppressed only in standalone codec translation unit.

R40 actual linked candidate uses original 4 MiB loop-stream admission
(restored from R39 1MiB policy), optional audio depth observation retained,
new opacity receipt; two platform objects sdl_sound.obj and
xbox_pbgl_compat.obj changed from R39, mapped image1288 pages unchanged,
all22 previous receipt owners plus sole new unique writable opacity root,
12 modules/198 constructors and ordinary API identities preserved.
XBE SHA256 cb01a395344388a36a0bd785f537f69b3a90c45e5b5ad150a9f86bcdd88b196f.
Native source run pending. Default both opacity/decoded-depth observers
off; original 4 MiB stream selection default retained.

R40 actual initial 4MiB normal entry restored the playable first campaign
path with existing source sky/HUD. At t119.325 valid actual sample:
40 live BC3, all40 complete and known; 13 entirely opaque,
actual380928B/93p, modeled BC1 48p, difference45 pages.
Largest individual hypothetical saving5p. Largest observed small compressed
packing arithmetic difference4p; do not prioritize a slab redesign.
Later live opacity candidate shrank to six pages; no BC1 switch was made.
The native original first level progressed further than prior tests:
actual frame645 Duke health100/ammo25 at rooftop start, actual ordinary
right+alt moved/fired to frame705 health70/ammo23, later second rooftop
frame771 health15/ammo30 with original ammo powerup script817,
frame913 health20/ammo27 farther ahead on the pipe route. Genuine F5
source820 invoked original quicksave, screenshot 128x64 original state
file source821/822 and map/sky saves823/824; original name dialog
source825/826 then genuine keyboard acceptance. Actual original Load Game
menu displayed card "My Game", Episode1 Part1, original thumbnail and
"No Parts Completed" (frame1534). This is a genuine source/UI saved-slot
observation, not independent save-file size/hash verification or strict
cold restore acceptance. Original UI Quit source846, disconnected
source850 and map saves851/852 then new ordinary Xbox entry and source
receipt reset 852→15 with no prior abort. Same HDD was retained by emulator;
independent quiescent file verification and actual resumed controlled
state remain separate gates.
