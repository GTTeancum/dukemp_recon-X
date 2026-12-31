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
