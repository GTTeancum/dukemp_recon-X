#!/bin/sh
# Standalone native synthetic qualification; no owner/game/firmware input.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ ! -e "$4" ] || exit 2
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$root/port/tests/xbox_pbkit_size_smoke.cpp" "$out/src/main.cpp"
for n in xbox_pbgl_display xbox_system; do cp "$root/port/platform/$n.cpp" "$root/port/platform/$n.h" "$out/src/";done
for f in port.h xbox_runtime_receipts.h; do cp "$root/port/platform/$f" "$out/src/";done
# Fixture controls the size explicitly via the public setter; no opt-in macro.
python3 -I "$root/port/tools/prepare_xbox_pbkit_push_note.py" "$NXDK_DIR/lib/pbkit/pbkit.c" "$out/src/pbkit_push_size_probe.c" --allocation-fixture
nxdk-cc -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$out/pbkit_baseline.obj" "$NXDK_DIR/lib/pbkit/pbkit.c"
nxdk-cc -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$out/src/xbox_pbkit_push_size_probe.obj" "$out/src/pbkit_push_size_probe.c"
python3 -I "$root/port/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$out/lifetime.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_census.py" "$out/lifetime.c" "$out/census.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_owners.py" "$out/census.c" "$out/src/texture_census.c"
nxdk-cc -I"$PBGL_DIR/include" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/texture_baseline.obj" "$PBGL_DIR/src/texture.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/src/xbox_pbgl_texture_census.obj" "$out/src/texture_census.c"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ PBKit\ lifecycle
GEN_XISO = duke-pbkit-size.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $(CURDIR)/src/xbox_pbkit_push_size_probe.obj $(CURDIR)/src/xbox_pbgl_texture_census.obj -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I "$root/port/tools/verify_xbox_pbkit_push_owner.py" "$LLVM_BIN/llvm-nm" "$out/pbkit_baseline.obj" "$out/src/xbox_pbkit_push_size_probe.obj" "$out/main.map" --allocation-fixture
python3 -I "$root/port/tools/verify_xbox_pbgl_cache_owner.py" "$LLVM_BIN/llvm-nm" "$out/texture_baseline.obj" "$out/src/xbox_pbgl_texture_census.obj" "$out/main.map"
sha256sum "$out/src/main.cpp" "$out/src/pbkit_push_size_probe.c" "$out/bin/default.xbe" "$out/duke-pbkit-size.iso"
grep -E 'duke_pbkit_(push_highwater|push_allocation_bytes|size_smoke)' "$out/main.map"
