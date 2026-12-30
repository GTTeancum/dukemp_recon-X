#!/usr/bin/env bash
set -euo pipefail
(($#==2)) || { echo "usage: NXDK_DIR=... LLVM_BIN=... bash build.sh /core /new-output" >&2; exit 2; }
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
B="$(cd "$1" && pwd)"
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
test ! -e "$2"
mkdir "$2"
O="$(cd "$2" && pwd)"
S="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R="$(cd "$S/../.." && pwd)"
cp "$S/main.c" "$R/platform/xbox_float_body.c" "$O/"
python3 -I "$R/tools/prepare_xbox_printf.py" "$NXDK_DIR" "$O/xbox_pdclib_print.c"
cat >"$O/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ shared\\ float\\ printf
GEN_XISO = duke-float-printf.iso
SRCS = $O/main.c $O/xbox_float_body.c $O/xbox_pdclib_print.c
CFLAGS += -std=gnu11 -O2 -fno-addrsig
LDFLAGS += $B/CMakeFiles/xbox_core_numeric.dir/platform/xbox_numeric.c.obj -map:$O/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$O" -j2
grep -Ei 'duke_float_printf_receipt|__PDCLIB_print ' "$O/main.map"
