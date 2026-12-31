#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$root/port/tests/xbox_index_span_native/main.cpp" "$root/port/tests/xbox_index_span_native/scan.c" "$out/src/"
cp "$root/port/platform/xbox_gl1_index_span.h" "$root/port/platform/xbox_gl1_index_packed.h" "$out/src/"
for arm in scalar packed; do
    f=0; [ "$arm" = scalar ] || f=1
    nxdk-cc -std=gnu11 -Wall -Wextra -Werror -I"$out/src" -DDUKE_SCAN_ENTRY=duke_index_c_$arm -DDUKEMP_XBOX_GL1_INDEX_SPAN_PACKED=$f -c "$out/src/scan.c" -o "$out/c_$arm.obj"
    nxdk-cxx -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -I"$out/src" -DDUKE_SCAN_ENTRY=duke_index_cpp_$arm -DDUKEMP_XBOX_GL1_INDEX_SPAN_PACKED=$f -x c++ -c "$out/src/scan.c" -o "$out/cpp_$arm.obj"
done
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ numeric\\ index
GEN_XISO = duke-index-span-native.iso
SRCS = $out/src/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $out/c_scalar.obj $out/c_packed.obj $out/cpp_scalar.obj $out/cpp_packed.obj -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
python3 - "$out/main.map" <<'PYVERIFY'
import pathlib,sys
rows=[x.split() for x in pathlib.Path(sys.argv[1]).read_text().splitlines()]
for arm in ("c_scalar","c_packed","cpp_scalar","cpp_packed"):
    assert [v[-1] for v in rows if len(v)>=4 and v[1]=="_duke_index_"+arm]==[arm+".obj"],arm
assert [v[-1] for v in rows if len(v)>=4 and v[1]=="_duke_index_native"]==["main.obj"]
print("PASS exact four independent scan owners and named receipt")
PYVERIFY
sha256sum "$out/bin/default.xbe" "$out/duke-index-span-native.iso"
