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
cp "$root/port/tests/xbox_immediate_lazy/main.cpp" "$out/"
cp "$root/port/platform/xbox_lazy_scratch.cpp" "$root/port/platform/xbox_lazy_scratch.h" "$out/"
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/xbox_pdclib_malloc.obj"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ immediate\\ owner
GEN_XISO = duke-immediate-lazy.iso
SRCS = $out/main.cpp $out/xbox_lazy_scratch.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $out/xbox_pdclib_malloc.obj -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j2
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
grep -E 'duke_immediate_fixture|duke_xbox_lazy_scratch_receipt' "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-immediate-lazy.iso"
