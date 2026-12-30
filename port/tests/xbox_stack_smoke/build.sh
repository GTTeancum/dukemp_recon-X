#!/usr/bin/env bash
set -euo pipefail
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
(($#==1))
test ! -e "$1"
mkdir -p "$1"
O="$(cd "$1" && pwd)"
S="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$S/main.c" "$O/"
cat > "$O/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ primary\\ stack\\ test
GEN_XISO = duke-stack-smoke.iso
SRCS = $O/main.c
CFLAGS += -O2 -fno-addrsig
LDFLAGS += -stack:2097152 -map:$O/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$O" -j2
grep -i duke_stack_receipt "$O/main.map"
