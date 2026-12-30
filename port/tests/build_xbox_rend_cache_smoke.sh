#!/bin/sh
# Standalone baseline / synchronous cache fixture. No game data.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for mode in base sync; do
    d="$out/native-$mode"
    mkdir -p "$d/port/functions" "$d/port/tests"
    cp "$root/port/functions/rend_cache.cpp" "$d/port/functions/"
    cp "$root/port/tests/xbox_rend_cache_smoke.cpp" "$d/port/tests/"
    python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$d/xbox_pdclib_malloc.obj"
    flag=""
    [ "$mode" = base ] || flag="-DDUKEMP_XBOX=1"
    cat > "$d/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ cache\\ $mode
GEN_XISO = duke-rend-cache.iso
SRCS = $d/port/tests/xbox_rend_cache_smoke.cpp
CXXFLAGS += -std=c++17 -O2 -fno-exceptions -fno-rtti -fno-threadsafe-statics -DNXDK=1 $flag
LDFLAGS += $d/xbox_pdclib_malloc.obj -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
    make -C "$d" -j4
    python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$d/main.map"
    sha256sum "$d/bin/default.xbe" "$d/duke-rend-cache.iso"
    grep -i duke_render_cache_fixture "$d/main.map"
done
