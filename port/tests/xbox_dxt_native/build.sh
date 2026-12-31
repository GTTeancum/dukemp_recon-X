#!/bin/sh
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd); PBGL_DIR=$(CDPATH= cd -- "$2" && pwd); LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ ! -e "$4" ] || exit 2
mkdir -p "$4";out=$(CDPATH= cd -- "$4" && pwd); mkdir "$out/src"
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
R="$root/port"
python3 -I "$R/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$out/texture.c"
python3 -I "$R/tests/prepare_xbox_pbgl_texture_census.py" "$out/texture.c" "$out/texture_census_base.c"
python3 -I "$R/tests/prepare_xbox_pbgl_texture_owners.py" "$out/texture_census_base.c" "$out/texture_census.c"
python3 -I "$R/tools/prepare_xbox_pbgl_metadata_growth.py" "$out/texture_census.c" census 64 "$out/texture_metadata.c"
python3 -I "$R/tests/xbox_small_texture_storage/generate.py" "$out/texture_metadata.c" "$out/texture_slab.c"
python3 -I "$R/tools/prepare_xbox_pbgl_shared_stage.py" "$out/texture_slab.c" "$out/texture_slab_stage.c"
python3 -I "$R/tools/prepare_xbox_pbgl_dxt_owner.py" "$out/texture_slab_stage.c" "$out/texture_dxt.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/texture_dxt.obj" "$out/texture_dxt.c"
nxdk-cc -I"$PBGL_DIR/include" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/texture_baseline.obj" "$PBGL_DIR/src/texture.c"
cp "$R/tests/xbox_dxt_native/main.cpp" "$out/src/"
for f in xbox_pbgl_display.cpp xbox_pbgl_display.h xbox_system.cpp xbox_system.h port.h xbox_runtime_receipts.h xbox_dxt_codec.cpp xbox_dxt_codec.h xbox_pbgl_dxt.h; do cp "$R/platform/$f" "$out/src/"; done
cp "$R/third_party/stb_dxt.h" "$out/src/"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ DXT\\ probe
GEN_XISO = duke-dxt-native.iso
SRCS = $out/src/main.cpp $out/src/xbox_pbgl_display.cpp $out/src/xbox_system.cpp $out/src/xbox_dxt_codec.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Wno-unused-function -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $out/texture_dxt.obj -map:$out/main.map
include $NXDK_DIR/Makefile
include $PBGL_DIR/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I "$R/tools/verify_xbox_pbgl_cache_owner.py" "$LLVM_BIN/llvm-nm" "$out/texture_baseline.obj" "$out/texture_dxt.obj" "$out/main.map" --slab --shared-stage --dxt
sha256sum "$out/bin/default.xbe" "$out/duke-dxt-native.iso"
