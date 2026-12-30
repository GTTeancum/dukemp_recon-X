# Original Xbox ordinary platform bring-up

The reconstructed src/ remains unchanged. Baseline fork
63944274e99e01ca62725f898826a279fab3dfb0 is the upstream SDL3 native port,
not an existing OG Xbox target. The platform below is a distinct target
adapter, not a claim that the original game has booted.

## Actual SDK constraints

Pinned NXDK 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 includes native
i386-pc-win32/Pentium III tooling, WinAPI ordinary file handles,
critical sections, performance counter, virtual allocations and memory
statistics, plus its Xbox SDL2 video/audio/joystick and software-render
backend, not an SDL3/OpenGL shader backend. Existing upstream PC32 uses
Pentium4/SSE2 settings; these are not safe to reuse on OG Xbox.
The port's graphics must eventually use a real Xbox rendering backend.
The existing SDL/OpenGL module/render entry cannot report success until
a genuine backend exists.

NXDK direct.c implements _chdir only for D: and _getcwd as D:\.
Its SDK startup automounts D; the official winapi_drivelist sample
explicitly mounts E to \\Device\\Harddisk0\\Partition1\\.
A console launch must check the real mount; do not remap an existing link
or format a disk to make a diagnostic pass.

## Xbox target adapter

Add xbox_files.cpp, xbox_fd.cpp, xbox_memory.cpp, xbox_system.cpp and the
guarded platform/store.cpp to the Xbox platform build. Do not also compile
sdl_files.cpp or sdl_system.cpp for the same target. Platform owners include
real NXDK headers, while the reconstructed engine uses its existing port
compatibility headers. Define DUKEMP_XBOX for engine compilation; put
port/include/xbox before port/include and SDK includes for engine units
(plus port/platform), not port/include/posix. Preserve the upstream
overlay generator. The added port/functions replacements are selected by
DUKEMP_XBOX and preserve existing non-Xbox behavior.

Launch order before original module constructors: choose explicit existing
disjoint absolute data and writable home directories; verify native home
write probe via port_xbox_set_paths; initialize port_xbox_fd_init and
port_xbox_system_start; query port_xbox_memory_info and hold if the
actual available pages cannot support the intended pool and other live
needs. No actual source startup failure is deemed success. The source core
defaults to max(32 MiB, 2/3 physical total), bounded at 100 MiB, and explicitly
supports mm_pool_size cvar override. The original 64 MiB physical cap is
not an available-memory guarantee; measure actual free pages at the real
entry before selecting an ordinary pool budget. The actual core memory
bridge allocates one owned non-executable read/write native pool; it
returns the native result, allowing source's existing malloc fallback.
The native memory adapter reports actual physical total/free, not the
upstream unknown-RAM 1024 MiB fallback or invented virtual capacity.

There is no general POSIX file-descriptor API in this SDK. The narrow
VC6 binary fd subset has real owned handle open/read/write/seek/close,
actual size/time metadata, native lock and checked shutdown. Relative
engine names resolve first to the writable home, then immutable data
for reads; changes copy from data to a newly created home file.
Invalid paths, unsupported extents, failed operations and attempts to
write outside home hold rather than silently truncating or mutating
original data. The source's separate PDCLib FILE* size operation uses
fseek/ftell and restores position, not an unrelated CRT fd alias.
The presenter must report its real sync rate to port_xbox_frame_sync;
native timer does not use a synthetic fixed-step clock for normal starts.

## Smallest real native entry diagnostic (no game)

The isolated source port/tests/xbox_platform_smoke.cpp exercises actual
memory, owned file paths, home/data copy, native fd operations, directory
enumeration, clock, archive lock and ordinary virtual pool.
Build from the exact patched checkout with already-installed pinned tools:

```sh
sh port/tests/build_xbox_platform_smoke.sh /absolute/pinned/nxdk \
   /absolute/pinned/llvm/bin /absolute/fresh/output
```

The new XISO contains only the generated diagnostic XBE and two tiny
synthetic text files. No game data, firmware, production links or host
game executables are accessed. The root diagnostic launch should use a
disposable formatted HDD; E:\DukeMP-platform-smoke-v3 must not already
exist. The source mounts E only if absent, checks the actual directory,
and creates its dedicated home without overwriting old content. Failed
checks leave a visible HOLD and the dedicated test folder for inspection;
successful checks delete only their own files and restore the mount if
they created it. No format or unrelated file deletion.

The diagnostic draws actual debug text and commits a self-owned, stable
128-byte receipt at the linker-mapped _duke_platform_receipt symbol.
The 32 little-endian dwords begin with magic DUKFPLATSMK3RCPT, version 3,
size 128 and sequence (1 only after all final real writes); status 1 is
PASS, 2 HOLD, 0 running. Next are completed count, hold ordinal, expected
count (27), actual video-mode success, framebuffer pointer, width,
height, bpp, refresh, total/available pages and page bytes. Appended
fields are actual failure error, E link before, mount attempted/result/error,
E root attributes/error, drive bits, elapsed microseconds low/high,
counts per microsecond, and actual tested pool bytes. The entire receipt
must be read and validated before a native claim; acquire framebuffer
only if mode/pointer and bounds are real. A PASS is only isolated native
platform qualification, never original module registration/menu/gameplay.
