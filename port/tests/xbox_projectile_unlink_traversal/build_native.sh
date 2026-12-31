#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
"$LLVM_BIN/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3"
d=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
alloc="$root/port/tests/xbox_skmod_anim_flush/native_alloc.cpp"
[ "$(sha256sum "$alloc" | cut -d' ' -f1)" = 3c53e50299c43091e3723ad8931d72928b6309c86a14d81468ddfe1c1907c8c1 ] || exit 3
python3 -I "$root/port/tests/xbox_projectile_unlink_traversal/prepare_fixture.py" "$d/main.cpp"
cp "$alloc" "$d/native_alloc.cpp"
cat > "$d/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ projectile\\ unlink\\ fixture
GEN_XISO = duke-projectile-unlink-fixture.iso
SRCS = $d/main.cpp $d/native_alloc.cpp
CXXFLAGS += -std=gnu++98 -O2 -fms-extensions -fms-compatibility -Wno-microsoft-enum-forward-reference -Wno-ignored-attributes -Wno-parentheses -fno-exceptions -fno-rtti -fno-threadsafe-statics -DNXDK=1 -DDUKEMP_XBOX=1 -I$root/port/include/xbox -I$root/port/platform -I$root/src/include
LDFLAGS += -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$d" -j4
"$LLVM_BIN/llvm-readobj" --file-headers "$d/main.obj" | grep IMAGE_FILE_MACHINE_I386
grep -i projectile_unlink_receipt "$d/main.map"
sha256sum "$d/main.cpp" "$d/bin/default.xbe" "$d/duke-projectile-unlink-fixture.iso"
