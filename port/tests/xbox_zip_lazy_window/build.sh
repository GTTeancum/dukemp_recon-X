#!/bin/sh
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK LLVM_BIN ACTUAL_SOURCE_INFLATE_OBJ NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
inflate=$(realpath "$3")
[ -f "$inflate" ] && [ ! -e "$4" ] || exit 2
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
mkdir -p "$4"
out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for mode in off on; do
 d="$out/$mode";mkdir -p "$d"
 cp "$root/port/tests/xbox_zip_lazy_window/main.cpp" "$d/main.cpp"
 cp "$root/port/platform/xbox_fd.cpp" "$root/port/platform/xbox_files.cpp" "$d/"
 python3 -I "$root/port/tests/xbox_zip_lazy_window/prepare.py" "$root" "$d"
 cp "$inflate" "$d/inflate.obj"
 objcopy --redefine-sym _mem_sys_alloc=_fixture_inflate_alloc --redefine-sym _mem_sys_free=_fixture_inflate_free --redefine-sym _mm_memcpy=_fixture_inflate_copy "$d/inflate.obj"
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$d/xbox_pdclib_malloc.obj"
 flag="";[ "$mode" = off ] || flag=-DDUKEMP_XBOX_ZIP_LAZY_WINDOW=1
 cat > "$d/Makefile" <<MAKE
XBE_TITLE = Duke\\ ZIP\\ window\\ $mode
GEN_XISO = duke-zip-lazy.iso
SRCS = $d/main.cpp $d/xbox_fd.cpp $d/xbox_files.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-unused-function -Wno-unused-variable -Wno-unused-parameter -Wno-sign-compare -Wno-microsoft-enum-forward-reference -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX=1 -I$d -I$root/port/platform -I$root/port/include/xbox -I$root/port/include -I$root/src/include $flag
LDFLAGS += $d/xbox_pdclib_malloc.obj $d/inflate.obj -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
 make -C "$d" -j2
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$d/main.map"
 grep duke_zip_lazy_fixture "$d/main.map"
 sha256sum "$d/duke-zip-lazy.iso" "$d/bin/zip-lazy-data/fixture.zip"
done
