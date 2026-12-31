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
cp "$root/port/tests/xbox_lightmap_lazy/main.cpp" "$out/"
cp "$root/port/platform/xbox_lightmap.cpp" "$root/port/platform/xbox_lightmap.h" "$out/"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ lightmap\\ owner
GEN_XISO = duke-lightmap-lazy.iso
SRCS = $out/main.cpp $out/xbox_lightmap.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX_LIGHTMAP_FIXTURE=1
LDFLAGS += -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j2
grep -E 'duke_lightmap_fixture|duke_xbox_lightmap_receipt' "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-lightmap-lazy.iso"
