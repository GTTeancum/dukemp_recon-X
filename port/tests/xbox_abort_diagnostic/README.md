# Detached CRT abort diagnostic

This is a test-only diagnostic, not a game feature or a production
exception handler. The stock SDK public-domain `abort()` calls
`raise(SIGABRT)` then `exit(EXIT_FAILURE)`. The ordinary SDK default
signal/exit path can quick-reboot the Xbox, so absence of a host reboot
event does not rule out a real explicit abort in the game.

The detached owner preserves those original two calls. It attempts a fixed
32-byte record to an already opened, dedicated synthetic test file,
recording the actual caller return address, thread and physical free-page
query (when successful), plus a checksum. One atomic first-writer guard
prevents recursive recording; original abort still executes. There is no
raw stack walk, arbitrary memory access, source state manipulation or
game data. The synchronous Xbox file operation is deliberately for this
isolated diagnostic only; blocking storage failure could delay abort,
so this is **not** proposed as a production fatal handler. A future
production diagnostic would need bounded I/O and independent failure
qualification. Missing persisted data is inconclusive.

Build with `sh build.sh NXDK LLVM_BIN NEW_OUT` using the pinned public
SDK/LLVM. The detached fixture uses its own `E:\DukeDiagProbe` directory
on a fresh disposable developer Xemu disk, not the game's save data.
It arms the record, calls actual `abort()` once from original fixture
code, then on the genuine quick-restart reads the previous exact record;
requires a valid checksum and stays in the ordinary test terminal loop.
Read only the named `duke_abort_diagnostic_receipt` exported in that
build's link map. It is 56 bytes. Two identical reads, sequence2, armed1,
previous_valid1 and the exact caller's linked return address are required.
Do not infer a result from the prior XBE or an unrelated guest reset.

Actual December 30 detached private build ran through that real abort
and readback: the named receipt had armed1/previous_valid1, caller
`0x110a5`, thread28, 16,219 real free physical pages, checksum
`0x35cf2035`. Independent disassembly put the actual fixture call at
`0x110a0`, and two separately captured fixed receipt copies were
byte-identical. Fresh published source builder compiled and linked the
same sole abort owner with original SDK raise/exit; its XBE and ISO have
not been separately native-run. No original game data, BIOS, save,
receipt dump, binary or framebuffer in this source directory.

## Exact terminal image detail (separate test-only game probe)

`prepare_game_probe.py EXACT_PORT_PLATFORM NEW_DIR` generates the two
private normal-entry/GL1 sources from exact hash-checked published inputs.
It reproduced both source files actually used in the subsequent native
fault-detail build byte-for-byte. Compile `xbox_abort_detail.c` with the
pinned SDK C compiler and place this sole abort owner explicitly before
SDK archives in a separate normal diagnostic link; use the generated
entry and GL1 files instead of their ordinary port copies. The original
engine source archives remain unchanged. The added GL1 terminal branch
only copies the already-returned error and release result and existing
same-owner numeric receipt, immediately before the identical fatal hold;
no second `glGetError()` or generated source state. The test-only I/O
caveat above still applies. No ordinary builder or production default
is changed.

The version3 own readback is 200 bytes (six header words, 176-byte record).
The record has eight numeric header fields, a bounded 64-byte literal from
the actual port hold and 20 terminal numeric values: kind, path (whole1,
chunk2), error, released flag, texture id, mip level, width, height, source
format, internal format, native type, input bytes, scratch bytes, expected
mips, before/converted/uploaded/released free pages, chunk count/done
(or UINT32_MAX if no matching terminal chunk receipt). It contains no
asset content. Verify the matching literal, caller, checksum, actual
kind and sequence, not a merely sampled previous completed upload.

Actual December 30 normal game diagnostic returned two identical stable
records, version3, valid1, checksum0xfccc2c77, actual caller0x28f89f (call
at0x28f89a from the shared GL1 hold to the sole diagnostic abort owner),
thread28, 76 actual physical pages free. Literal `texture upload/release`,
and actual terminal detail:

    1 2 1285 1 44 0 256 256 32992 32849 5121 196608 4096 1 61 76 76 76 0 0

Thus the actual `glTexImage2D(..., NULL)` backing allocation reported
GL_OUT_OF_MEMORY (1285), before any chunk subimage upload. It was a real
256×256 RGB8 level-zero mipmapped resource and the release flag was true;
not a conversion allocation or VirtualFree failure. The pinned backend
RGB8 backing uses 4 bytes/pixel and the full expected chain requires
349,524 bytes (calculated from the exact backend sizing algorithm), at
least 86 physical pages. Actual fault-time 76 is a minimum 10-page
shortage before accounting for physical contiguity. Do not reduce the
original texture or mip quality or change the real guard. The early
resource free count was61 and later converted/storage boundary76;
this is observed source metadata, not proof of any unsampled retirement.
The appropriate next work is independently qualified shared port
memory efficiency. Full campaign control remains unverified.
