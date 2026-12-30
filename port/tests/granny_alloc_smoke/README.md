# Actual Granny allocation/error lifetime qualification

This tests the original reconstructed module and original host C++ exception
path, not a standalone reimplementation. The optional instrumented overlay
wraps actual allocations and arms exactly four named source allocation
sites. The production Xbox no-exceptions adaptation remains separate.
The same fixture source on both targets warms actual module open/close, then
checks all four genuine failures, no handle publication, exact marker and
actual allocation ledger cleanup; finally reopens and closes successfully.

Create a separate host CMake build from the same port source using ordinary
host options (see docs/BUILD.md), `-DDUKEMP_MODULES=granny`
`-DDUKEMP_GRANNY_ALLOC_TEST=ON` and build the real `modules/granny.a`.
Use a normal full, uninstrumented host baseline build as the link
foundation. Compile `granny_alloc.cpp` and `host_main.cpp` with the
baseline target's platform include/compile flags. Compile the original
host SDL main again with `-Dmain=duke_original_main` (retains platform
helpers). Replay the actual baseline link command, replacing only the
Granny archive, renamed SDL main object and output, and append those two
fixture objects. Execute with real host SDL libs and inspect all 32 words.

For Xbox use the normal Xbox core-only CMake toolchain with explicit
`-DDUKEMP_MODULES=granny -DDUKEMP_XBOX_GRANNY_NOEXCEPT=ON
-DDUKEMP_GRANNY_ALLOC_TEST=ON`; build `xbox_core`. Then run
`build_native.sh <instrumented-core> <new-output>` with the pinned SDK and
LLVM variables. Run the resulting XBE/XISO in Xemu or a test console,
demonstrate stable terminal receipt from `duke_granny_receipt` (actual map
address). Compare native result/status0 and all 32 words with real host
original EH output. Actual observed both hosts:

```text
0 0 3 4294967295 2 1 0 0 0 1 4294967295 30 1 0 0 0
1 4294967295 30 1 0 0 0 1 4294967295 30 1 0 0 0 0 0
```

Native fixture actual XBE SHA256
a028bb71218951e0935168bf9103ea370f37ad0cc776a3f5d97a383faecdfe26
and XISO SHA256
d554cd9acf17e9ee1d526760f56efbe2f51c2ef6b8158e2979c41917a3167f58.
These hashes identify the first actual native fixture (not a distribution).
Use instrumented archives only for tests; never in production. The actual
normal Granny archive has no test hooks.
