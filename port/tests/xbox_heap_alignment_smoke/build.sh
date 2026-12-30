#!/usr/bin/env bash
set -euo pipefail
(($#==2)) || { echo 'usage: NXDK_DIR=... LLVM_BIN=... build.sh {8|16} /new-output' >&2; exit 2; }
: "${NXDK_DIR:?}" "${LLVM_BIN:?}"
A="$1"; case "$A" in 8) E=0;;16) E=1;; *) exit 2;; esac
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
LLVM_BIN="$(cd "$LLVM_BIN" && pwd)"
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
test ! -e "$2"; mkdir "$2"; O="$(cd "$2" && pwd)"
S="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R="$(cd "$S/../.." && pwd)"
cp "$S/main.cpp" "$O/"
python3 -I "$R/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --alignment "$A" --output "$O/xbox_pdclib_malloc.obj"
cat >"$O/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ heap\\ alignment
GEN_XISO = duke-heap-alignment.iso
SRCS = $O/main.cpp
CXXFLAGS += -std=c++17 -O0 -fno-exceptions -fno-rtti -fno-threadsafe-statics -DEXPECT_16=$E
LDFLAGS += $O/xbox_pdclib_malloc.obj -map:$O/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$O" -j2
python3 -I "$R/tools/prepare_xbox_allocator.py" --map "$O/main.map"
grep duke_heap_alignment_receipt "$O/main.map"
