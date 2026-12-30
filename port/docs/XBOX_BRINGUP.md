# Original Xbox bring-up — 30 December 2026

The existing fully reconstructed source and SDL3 PC port are the foundation.
Do not change the matching original implementation under src/. The
Xbox platform must be native OG Xbox Pentium III (i386, SSE1, no SSE2)
with a 64 MiB physical budget. The original Windows executables are not
run by this work. Users supply their own game data.

## Actual baseline and progress

- Exact upstream fork baseline 63944274e99e01ca62725f898826a279fab3dfb0.
  Root built the unchanged Linux port using pinned Clang/SDL3/Xiph and
  ran the upstream owner-input-free empty.py: real exit 0, all expected
  modules, 273 classes, OpenGL llvmpipe mode initialization and clean
  shutdown. This is a host baseline, not Xbox gameplay or a game-data test.
- Actual Xbox isolated platform diagnostic v3, with only synthetic disc
  data, ran on Xemu and passed all 27 real native checks: physical memory,
  allocator block size, actual E mount, disjoint data/home roots, native
  fd reads/copy-on-change/append/seek/metadata, read-only data, directories
  and cleanup, real timer/frame feedback, mutex and ordinary non-executable
  memory allocation/free. Stable receipt: status1, checks27, expected27,
  mode640x480x32 60Hz, total16384 and free15855 4KiB pages, E initially
  absent and actual native mount succeeded. Diagnostic framebuffer
  SHA256 bb8fa7b17c5c2bb63c3dea288bd5bd8ac218edb7eeb3505d928b8e514b1f646.
- Actual isolated Xbox module/constructor diagnostic v3 passed: module
  opening uses the existing ordinary module table, duplicate register
  names isolated, dependency loaded first, delayed ctor trace 1234,
  dependency value17, separate register results101/202, repeated open
  unchanged, unknown lookup rejected. Stable result [0,1234,17,101,202,1234,1,1].
  Framebuffer SHA256 3e4d95af8ce3621774db95d940324bfe0ffb909b0a46d8470e19783d7f4f4710.
  The previous split writable/read-only sentinel sections returned no
  constructors; the NXDK target source fix uses const sentinel sections
  matching the C++ constructor pointer section. The real linked test then
  executed the constructors. See tests/xbox_module_smoke/build.sh.
- New source in port/ adapts the ordinary file/FD/time/memory layer and
  prelude with DUKEMP_XBOX guards. Platform helper compiled the relevant
  real original-overlay file, archive, sys and memory source against the
  pinned SDK. The complete game executable is not yet linked for Xbox.

## Current remaining milestones

Actual core archive build, existing game entry/module sequence on Xbox,
real game data access, native graphics implementation (existing SDL3
OpenGL code is not an Xbox GPU backend), audio and input integration,
memory/stack budget, and existing Granny exception-runtime requirements.
The original retail disc data was staged privately, but the upstream
normal-startup test additionally requires the installed 1.01 patch
archive. The supplied patch installer was not executed. No false gameplay
or menu claims, no original data/assets/firmware or binaries in Git.

## Native fixed-function renderer candidate

The pinned MIT [PBGL](https://github.com/fgsfdsfgs/pbgl) candidate
commit 017ab17c4530bf3e2ad446a50de9b18ea6011548 is built
outside this source tree. Native Xemu fixed-function diagnostic passed all
12 checks, using the actual SDK/PBKit-backed GL state, matrix transforms,
contiguous interleaved vertex arrays, texture upload/subimage update,
glDrawArrays and glDrawElements, glReadPixels, and buffer presentation.
GL reported 4 texture units and 4096 maximum texture size. The native
RGBA samples were FF0000FF, FF00FF00 and FFFF0000 (little-endian words;
red, green and blue RGB). Actual 640x480x32 GPU buffer screenshot SHA256
5e1f80556cdbed1a528ce041dcf3fb494bc4a0fb643fe56a057c1d939a48a2b1.
Both observed vblank counters were 6: no observed vblank wait is claimed.
This synthetic fixture is not the game renderer or a gameplay screenshot.
Build with tests/build_xbox_pbgl_smoke.sh and an externally pinned
checkout; confirm runtime receipt independently. Original fixed-function
renderer adaptation is still in progress.
