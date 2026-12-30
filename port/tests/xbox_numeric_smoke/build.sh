#!/usr/bin/env bash
set -euo pipefail
if (($# != 1)); then
  echo "usage: NXDK_DIR=/path/nxdk LLVM_BIN=/path/llvm/bin FFC_DIR=/path/ffc bash build.sh /new/private/output" >&2
  exit 2
fi
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
: "${FFC_DIR:?set FFC_DIR to the pinned MIT checkout}"
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
FFC_DIR="$(cd "$FFC_DIR" && pwd)"
test -f "$FFC_DIR/LICENSE-MIT"
test "$(sha256sum "$FFC_DIR/ffc.h" | cut -d' ' -f1)" = efadfb5acdd4c25132ed371f95e933bd4a951f092adf0db3b7a355055ebc669c
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
test ! -e "$1"
mkdir -p "$1"
O="$(cd "$1" && pwd)"
S="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
P="$(cd "$S/../../platform" && pwd)"
cp "$S/main.c" "$S/parser_check.cpp" "$P/xbox_numeric.c" "$P/xbox_numeric.h" "$O/"
cat >"$O/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ numeric\\ smoke
GEN_XISO = duke-numeric-smoke.iso
SRCS = $O/main.c $O/parser_check.cpp $O/xbox_numeric.c
CFLAGS += -I$FFC_DIR -std=gnu11 -O2 -ffp-contract=off -fno-addrsig
CXXFLAGS += -std=c++17 -O2 -ffp-contract=off -fno-addrsig
LDFLAGS += -map:$O/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$O" -j2
echo "Native numeric XBE and XISO built. Native execution is still required."
