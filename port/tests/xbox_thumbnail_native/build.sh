#!/bin/sh
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ ! -e "$4" ] || exit 2
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
R="$root/port"
export NXDK_DIR PBGL_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
python3 -I "$R/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/xbox_pdclib_malloc.obj"
python3 -I "$R/tests/xbox_thumbnail_native/generate_reference.py" "$root/src/p3shared/hbmp.cpp" "$out/reference.cpp"
nxdk-cxx -std=gnu++98 -nostdinc++ -fms-extensions -DDUKEMP_XBOX=1 -fno-rtti -fno-threadsafe-statics -fno-strict-aliasing -fwrapv -fno-strict-enums -fno-delete-null-pointer-checks -Wno-everything -Werror=return-type-c-linkage -O2 \
    -I"$R/include/xbox" -I"$R/include" -I"$R/platform" -I"$root/src" -I"$root/src/include" -include "$R/include/prelude.h" -c "$out/reference.cpp" -o "$out/reference.obj"
[ -z "$("$LLVM_BIN/llvm-nm" --undefined-only "$out/reference.obj")" ] || exit 3
cp "$R/tests/xbox_thumbnail_native/main.cpp" "$out/src/"
for f in xbox_pbgl_display.cpp xbox_pbgl_display.h xbox_system.cpp xbox_system.h port.h xbox_runtime_receipts.h xbox_thumbnail_rgb.h; do cp "$R/platform/$f" "$out/src/"; done
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ thumbnail\\ probe
GEN_XISO = duke-thumbnail-native.iso
SRCS = $out/src/main.cpp $out/src/xbox_pbgl_display.cpp $out/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $out/xbox_pdclib_malloc.obj $out/reference.obj -map:$out/main.map
include $NXDK_DIR/Makefile
include $PBGL_DIR/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I "$R/tools/prepare_xbox_allocator.py" --map "$out/main.map"
grep -iE 'duke_thumbnail_native|duke_thumbnail_reference|duke_thumbnail_second_flip' "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-thumbnail-native.iso"
