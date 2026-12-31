# Detached exact saved-file metadata test

This standalone Xbox test probes exactly one private test-game file, the
existing original "My Game" save, on a disposable copy of its quiescent
test HDD. No game assets, directory enumeration, unrelated files, file
parser, modification, or output file. Existing genuine E volume mount is
used (or mounted temporarily by the fixture and reconciled on close).
Original game source game_state_t::save uses save/my game.sav; actual
original init.cfg fallback mount is "$GAME"/base/, original prism3d.ini
sets GAME to duke, and the Xbox port's explicit home is E:\DukeMP-port.
Consequently the actual sole path is:
E:\DukeMP-port\duke\base\save\my game.sav.

Read-only CreateFileA OPEN_EXISTING; exact length and raw last-write
FILETIME on same handle before and after, streaming standard SHA256 over
<=4096-byte chunks, bounded64MiB, genuine additional EOF, actual close and
temporary mount cleanup. Digest is emitted only through the independent
named typed receipt after success. Guest FILETIME is observed guest
metadata, not an assertion of host wall time. Filesystem access metadata
may still change, so never use the retained master HDD copy for the probe.

Host: compile host.cpp with C++17 and UBSan, O0/O2. Actual both PASS266
synthetic hash checks, including empty, standard vectors, deterministic
boundary vectors at multiple chunk sizes, million-a and invalid arguments.
Native: build.sh NXDK LLVM_BIN NEW_OUT and boot ISO on a **copy** of the
retained test HDD in the normal native emulator. Verify exact map symbol
_duke_test_save_metadata and two stable raw132-byte terminal reads.
First25 little-endian words: identity DUKE/SAVE/S256/RCPT, version1,
size132, seq2, status1, stage0, WinAPI error0, hash checks266,
mount before/owned/after, closed/unmounted, size low/high, last-write
FILETIME low/high, actual bytes low/high, reads, EOF1, metadata_same1.
The final32 bytes are raw SHA256, not little-endian word-formatted hex.
Require actual bytes equal nonempty size and legitimate mount flags:
(1,0,1,0) or (0,1,0,1), closed1. Do not accept status2 or an empty file.

R40 original F5 and visible named save UI generated genuine state. The
first detached lookup missed the intermediate original fallback path:
stage4 WinError3 on the old assumed path, not evidence of save absence.
Corrected exact path native fixture on fresh byte-equal quiescent copy
then returned actual terminal PASS, 3,397,062 bytes, 831 read calls
including EOF, 266 hash self-checks, stable same-handle metadata, clean
close/owned-volume unmount, and two exact duplicate132-byte records.
Private digest and original HDD copy are retained separately and never
published as game assets. This proves independently that the original
save was durable on the test HDD, not that the game can load it or that
the entire mission is complete.
