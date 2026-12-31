#!/bin/sh
# Standalone synthetic qualification; no game assets or firmware inputs.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
fixture="$root/port/tests/xbox_shared_vertex_stage"
slab="$root/port/tests/xbox_small_texture_storage"
dual="$root/port/tests/xbox_dual_color"
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ ! -e "$4" ] || exit 2
mkdir -p "$4/owner-objects"
out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
o="$out/owner-objects"
python3 -I "$dual/generate.py" "$root" "$NXDK_DIR" "$PBGL_DIR" "$out/generated"
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$o/xbox_pdclib_malloc.obj"
nxdk-cc -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$o/pbkit_baseline.obj" "$NXDK_DIR/lib/pbkit/pbkit.c"
nxdk-cc -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$o/xbox_pbkit_color_owner.obj" "$out/generated/pbkit.c"
for kind in base owner; do
    if [ "$kind" = base ]; then input="$PBGL_DIR/src/pbgl.c"; output="$o/pbgl_base.obj"; else input="$out/generated/pbgl.c"; output="$o/xbox_pbgl_color_owner.obj"; fi
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$output" "$input"
done
python3 -I "$root/port/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$o/lifetime.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_census.py" "$o/lifetime.c" "$o/census.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_owners.py" "$o/census.c" "$o/texture_census.c"
nxdk-cc -I"$PBGL_DIR/include" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$o/texture_baseline.obj" "$PBGL_DIR/src/texture.c"
python3 -I "$root/port/tools/prepare_xbox_pbgl_metadata_growth.py" "$o/texture_census.c" census 64 "$o/texture_metadata.c"
python3 -I "$slab/generate.py" "$o/texture_metadata.c" "$o/texture_slab.c"
python3 -I "$root/port/tools/prepare_xbox_pbgl_shared_stage.py" "$o/texture_slab.c" "$o/texture_slab_stage.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$o/xbox_pbgl_texture_slab.obj" "$o/texture_slab_stage.c"
for mode in fixture; do
    d="$out/$mode"; mkdir -p "$d/src"
    cp "$fixture/main.cpp" "$d/src/"
    cp "$out/generated/xbox_pbgl_display.cpp" "$d/src/"
    cp "$root/port/platform/xbox_pbgl_compat.cpp" "$d/src/"
    for f in xbox_pbgl_compat.h xbox_gl1_resource_receipt.h xbox_gl1_pixel_math.h xbox_pbgl_display.h xbox_system.cpp xbox_system.h port.h xbox_runtime_receipts.h; do cp "$root/port/platform/$f" "$d/src/"; done
    flag=""
    cat > "$d/Makefile" <<MAKE
XBE_TITLE = Duke\\ Small\\ Texture
GEN_XISO = duke-shared-vertex-stage.iso
SRCS = $d/src/main.cpp $d/src/xbox_pbgl_compat.cpp $d/src/xbox_pbgl_display.cpp $d/src/xbox_system.cpp
CXXFLAGS += -DDUKEMP_XBOX_STAGE_SHARED_SLAB=1 -DDUKEMP_XBOX_STAGE_CAPACITY=1 -DDUKEMP_XBOX_STAGE_PRESSURE=1 -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics $flag
LDFLAGS += $o/xbox_pdclib_malloc.obj $o/xbox_pbkit_color_owner.obj $o/xbox_pbgl_color_owner.obj $o/xbox_pbgl_texture_slab.obj -map:$d/main.map
include $NXDK_DIR/Makefile
include $PBGL_DIR/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
    make -C "$d" -j4
    python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$d/main.map"
    python3 -I "$root/port/tools/verify_xbox_pbgl_cache_owner.py" "$LLVM_BIN/llvm-nm" "$o/texture_baseline.obj" "$o/xbox_pbgl_texture_slab.obj" "$d/main.map" --slab --shared-stage
    grep duke_shared_vertex_stage_fixture "$d/main.map"
    sha256sum "$d/bin/default.xbe" "$d/duke-shared-vertex-stage.iso"
done
python3 -I "$dual/verify.py" "$o" "$LLVM_BIN/llvm-nm" "$out/fixture/main.map"
