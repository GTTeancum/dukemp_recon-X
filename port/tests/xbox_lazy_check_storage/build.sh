#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3";out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for mode in off on; do
 d="$out/$mode";mkdir -p "$d";cp "$root/port/tests/xbox_lazy_check_storage/main.cpp" "$d/"
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$d/xbox_pdclib_malloc.obj"
 flag="";[ "$mode" = off ] || flag=-DDUKEMP_CHECK_LAZY_CANDIDATE=1
 cat > "$d/Makefile" <<MAKE
XBE_TITLE = Duke\\ test\\ storage\\ $mode
GEN_XISO = duke-check-storage.iso
SRCS = $d/main.cpp
CXXFLAGS += -I$root/port/include -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics $flag
LDFLAGS += $d/xbox_pdclib_malloc.obj -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
 make -C "$d" -j2
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$d/main.map"
 grep duke_check_lazy_fixture "$d/main.map"
 sha256sum "$d/bin/default.xbe" "$d/duke-check-storage.iso"
done
