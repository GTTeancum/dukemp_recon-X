# Detached native thumbnail parity fixture

This is an isolated synthetic GPU experiment, not a production screenshot
replacement. Its exact original `hbmp_flip`, `hbmp_resample` and RGB copy
reference is generated from the pinned existing source. The fixture uses
no game content or save files. It opens real PBGL twice, draws 16 distinct
RGB tiles each cycle, compares all 24,576 thumbnail bytes and equivalent
BMP payload ordering to the original whole-buffer path, and measures
actual allocator ownership and physical pages. It never emits an image.

Build with the pinned NXDK, PBGL and LLVM directories:

    sh port/tests/xbox_thumbnail_native/build.sh NXDK PBGL LLVM_BIN NEW_OUT

The separate host fixture can be compiled with C++17 and UB trapping:

    c++ -std=c++17 -O2 -fsanitize=undefined -fno-sanitize-recover=all \
        -Iport/platform port/tests/xbox_thumbnail_rgb/test.cpp -o /tmp/thumb-test
    /tmp/thumb-test

Actual host O0/O2 each passed eight RGB dimension cases, 953,409
exact RGB bytes, 578 row reads and 529 bounds/guard checks. The exact
original reference and native fixture were linked with the pinned SDK;
all 21 allocator functions had one explicit owner. Native XBE SHA-256:
`24c20064b6ba0fd67a8276f8f7612d824f3f18882c1ddd0894421dad7debac21`.

Native results must be obtained from the linked terminal receipt, not
inferred from compilation. No production behavior or defaults change
until actual GPU parity and original source publication/lifetime gates
are satisfied.

Actual Xemu terminal PASS: 226 checks, two fully completed open/draw/
readback/present/close cycles, zero GL and guard errors. Each cycle
produced 16 distinct tiles, 64 row reads, 24,576 exact RGB bytes and
24,576 exact BMP-order bytes; both independently established the same
vertical orientation. Two 200-byte terminal reads were identical.

| Physical/CRT observation | Cycle 1 | Cycle 2 |
|---|---:|---:|
| Whole-buffer free pages before → live | 14,530 → 14,303 | 14,529 → 14,302 |
| Whole-buffer actual usable bytes | 925,664 | 925,664 |
| Whole-buffer CRT footprint before → live | 196,608 → 1,122,304 | 196,608 → 1,122,304 |
| Free pages after whole-buffer free/trim | 14,530 | 14,529 |
| Row candidate free pages before → live | 14,530 → 14,530 | 14,529 → 14,529 |
| Row candidate output usable bytes | 24,588 | 24,588 |
| Row candidate CRT footprint before → live | 196,608 → 196,608 | 196,608 → 196,608 |

The 1,920-byte temporary row is caller stack storage, and the reference
thumbnail is retained for both measurements. In this synthetic native
allocation shape, the whole buffer consumed 227 physical pages and the
candidate consumed no additional physical pages. This establishes actual
GPU byte parity and the measured isolated allocation effect, not a
universal production saving or verified gameplay screenshot path.

## Optional production integration candidate

`-DDUKEMP_XBOX_MENU_THUMBNAIL=ON` is an explicit core-only opt-in; it is
OFF by default. The new independent overlay changes only original
`game_callbacks.cpp` and `rend_capture.cpp` under target guards; no
original source file or other default is changed. It gates on the
exact single original named menu callback, actual live 640×480 default
backbuffer, settled mode 7, no pending map request/demo/credits, and
menu-after-capture true with checkpoint-after-capture false. It retains
the existing screenshot callback and queue. All generic screenshots,
multiple callbacks and F5 checkpoint captures retain the original
whole-frame path. It checks the exact buffer identity before/after the
64 real row reads and refuses unexpected callback re-entry. A guarded
completion log is emitted only after the original callback returns.
Original normal Escape queues the screenshot before the callback sets
next mode 10, so the mode-7 gate is consistent with source ordering.

Actual CMake opt-in configured successfully and both real generated
COFF translation units compiled. Independent pinned O0/O2 builds of
both unmodified and disabled candidate source units are byte-identical
after normalizing only the COFF timestamp. ON object builds also passed.
This is a source-compiled candidate, **not yet a linked/normal-game
qualified replacement**. Native production acceptance requires actual
ordinary playable map → Escape → original named screenshot callback and
menu, an observed guarded completion log proving the row branch (not
legacy fallback), and resumed controls or genuine quit. Do not enable
by default or claim the detached measured savings for every scene.
