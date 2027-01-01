# Compiled shader CPU metadata observation

Default-off `DUKEMP_XBOX_SHADER_CACHE_MEASURE`: original allocation,
free and swap observation only. Existing known shader owner header
and allocator usable sizes, no instructions, pixels or data read;
original release behavior untouched. `./build_host.sh LLVM_BIN NEW_OUT`
actual O0/O2 UBSan-trap positive typed metadata tests pass 26 checks,
including ownership retirement/reload and strict source references.
Exact target OFF reproduced the existing owner, ON modifies only one
of 96 p3shared members. Actual same source E03 native second epoch
observed 64 live owners with 58,108 requested and 58,480 usable bytes,
7 strict eligible owners at 5,248 requested/5,300 usable; an earlier
load held 7 live, 9,044 usable, strict zero. Not a substantive memory
saving priority; no retirement policy introduced.
