# Optional native Xbox DXT texture storage

The original Windows renderer already supports S3TC selection, including
an explicit no-compression layer flag. The port formerly disabled those
features because the pinned PBGL API did not implement compressed
storage. This candidate uses a narrow explicit native backend owner,
not a fake desktop GL extension or altered global compression cvar.
Original source dimensions, mip levels, texture state, source ownership,
filter, addressing, draw, and lifetime are preserved. Native RGB8→BC1
opaque; RGBA8→BC3 with full alpha semantics. Only large (>=4096 texels)
deep source textures which pass original no-compression/lightmap and
existing dynamic-owner checks are admitted. Small or unsuitable
textures keep their prior path. BC3 encoding is perceptually lossy by
nature; visual/gameplay parity, not pixel identity, is the acceptance bar.

`port/third_party/stb_dxt.h` is exact upstream stb_dxt v1.13, by Fabian
Giesen and stb, original permissive license intact. Git blob
`f8661d0d7772a1e5818911a7c86d643471f3996d`, SHA256
`8f1a6cc3af7057679a36d32915aff15894521170bcdf95f47c101fdbb1f90500`,
source https://github.com/nothings/stb/blob/master/stb_dxt.h .
The wrapper uses high-quality two-refinement block encoding with no
whole-image malloc, exact original source component ordering and alpha.
Edge texels replicate only for required block padding, not dimensions.
An unaligned source update decodes only the prior compressed block,
updates overlapped texels then re-encodes; dynamic/no-compress owners
are excluded to avoid repeated degradation. No generated mip chain:
all explicit original source levels, including 1-block tails, remain.
Optional separate numeric color-cardinality observation returns only
bounded count/extent and theoretical indexed minimum, never pixel
values or a palette; no indexed storage policy is implemented.

Synthetic independent host ASan/UBSan (leak detector disabled because
ptrace does not support it) O0/O2 PASS6463 checks each: RGB squared
error904773/36864, max12; alpha squared error424960/12288, max17;
canonical BGR/RGB ordering, alpha endpoints, 1×2 edge replication,
BC1/BC2/BC3, invalid extent and unaligned source partial update;
512² BC1=131072 bytes, BC3=262144 bytes. No original textures in fixture.

Actual native detached fixture PASS330, zero GL errors, real NV2A
112 framebuffer reads, max RGB difference0 for the synthetic point,
linear, repeat/clamp, texture env, alpha blending, aligned update and
explicit mip comparisons. Direct 512² RGBA8 physical1048576 bytes,
BC3 actual262144 bytes. Physical free14554→14298 (direct256 pages)
vs14554→14490 (BC3 64 pages), exact192-page savings and return14554.
Four real original mips including 2×2/1×1 tails; 16401 encoded/uploaded
blocks, two actual updates, eight owner deletes. Direct compressed
owner guards reject ordinary image/subimage/readback, mip generation
and palette calls before legacy pixel paths. Duplicate 92-byte terminal
receipt SHA256 `554b32ef0d12d46157e590bb0878f2a212ba907ade2d75d70faf2b6c21128ea9`.
The private host runner's final post-receipt comparison initially used
wrong array indexes; the recorded actual guest status/checks and
independent 256/64-page observations above are the authoritative result.
Reproduce `port/tests/xbox_dxt_native/build.sh NXDK PBGL LLVM_BIN NEW_OUT`.
An actual normal-game candidate is separately required; no game control
or whole-campaign parity inferred from synthetic qualification.

## Actual normal-game R32

Source integration uses the existing source layer flags, bitmap dynamic
flags, owner relationships and actual mip count. In the actual linked
normal game only the GL archive member `001_gl.cpp.obj` changed, with all
112 original definitions retained; all 12 module records, 198 original
ordered constructors, 3111 API identities and old14 receipt roots passed.
The explicit new DXT owner has exactly the original 23 PBGL texture API
symbols and 12 expected additional ownership/observation methods, each
single linked owner. Mapped image +5 pages. No original source file,
asset, texture resolution or original cvar was modified. Exact CMake
option `DUKEMP_XBOX_DXT_TEXTURES=ON` selects the actual path.

Actual normal New Game reached original intro avatar653, camera656,
HUD665, shadow666 and story667, with 1193 free pages at the story versus
448 in the earlier R29 candidate; timing and residency differ, so the
whole difference is not attributed solely to DXT. A real ordinary
Return then reached source668 hide-story and 669 TV overlay.
Actual 512×512 logical RGBA8 texture98 stored through BC3/DXT5 with
262144 bytes (64 pages), 16384 actual encoded blocks, zero errors,
free1126→1062. Earlier normal R29 had genuinely failed the same-sized
logical 1 MiB/256-page request with64 free. Texture IDs differ; this is
an actual storage-shape breakthrough, not a proved asset-identity match.
R32 observed96 compressed allocations,399 complete original mip/image
uploads, no compressed updates or errors, 486/486 complete logical
uploads and408 completed presents. The guest remained running with
source669 and all these resource/display counts stable for the bounded
120-second observation; no fatal record and1062 free at last completed
present. This is a new source-flow/synchronization hold rather than the
previous measured texture OOM. No first-map-control or campaign claim.
