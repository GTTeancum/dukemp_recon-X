#!/bin/sh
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
cp "$root/port/tests/xbox_gl1_epoch_native_smoke.cpp" "$out/src/main.cpp"
for n in xbox_pbgl_display xbox_pbgl_compat xbox_system; do cp "$root/port/platform/$n.cpp" "$root/port/platform/$n.h" "$out/src/";done
rm "$out/src/xbox_pbgl_compat.cpp"
python3 -I "$root/port/tests/prepare_xbox_gl1_stage_fixture.py" "$root/port/platform/xbox_pbgl_compat.cpp" "$out/src/xbox_pbgl_compat_base.cpp"
python3 -I "$root/port/tests/prepare_xbox_gl1_epoch_fixture.py" "$out/src/xbox_pbgl_compat_base.cpp" "$out/src/xbox_pbgl_compat.cpp"
for f in port.h xbox_runtime_receipts.h xbox_gl1_resource_receipt.h xbox_gl1_pixel_math.h xbox_gl1_stage_epoch.h; do cp "$root/port/platform/$f" "$out/src/";done
python3 -I "$root/port/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$out/lifetime.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_census.py" "$out/lifetime.c" "$out/census.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_owners.py" "$out/census.c" "$out/src/texture_census.c"
nxdk-cc -I"$PBGL_DIR/include" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/baseline.obj" "$PBGL_DIR/src/texture.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/src/xbox_pbgl_texture_census.obj" "$out/src/texture_census.c"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ stage\ epoch\ fixture
GEN_XISO = duke-gl1-epoch.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_pbgl_compat.cpp $(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $(CURDIR)/src/xbox_pbgl_texture_census.obj -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
MAKE
case "${DUKEMP_XBOX_STAGE_APPEND_EPOCH:-0}" in 0|1) ;; *) exit 2;; esac
printf '\nCXXFLAGS += -DDUKEMP_XBOX_STAGE_PRESSURE=1 -DDUKEMP_XBOX_STAGE_CAPACITY=1 -DDUKEMP_XBOX_STAGE_APPEND_EPOCH=%s\n' "${DUKEMP_XBOX_STAGE_APPEND_EPOCH:-0}" >> "$out/Makefile"
make -C "$out" -j4
python3 - "$LLVM_BIN/llvm-nm" "$out/baseline.obj" "$out/src/xbox_pbgl_texture_census.obj" "$out/main.map" <<'PY'
import pathlib,subprocess,sys
nm,base,new,mapfile=sys.argv[1:]
def symbols(path):
    return {v[2]:v[1] for line in subprocess.check_output([nm,"-g","--defined-only",path],text=True).splitlines()
            if len(v:=line.split())==3 and v[1] in ("T","D","B")}
expected=symbols(base)
if len(expected)!=23:raise SystemExit("unexpected baseline texture API")
expected.update({"_duke_pbgl_owner_physical":"T","_duke_pbgl_owner_absent":"T","_duke_xbox_texture_census":"D"})
if symbols(new)!=expected:raise SystemExit("unexpected diagnostic texture API")
rows=[x.split() for x in pathlib.Path(mapfile).read_text().splitlines()]
for symbol in expected:
    hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
    if hits!=["xbox_pbgl_texture_census.obj"]:raise SystemExit(f"wrong texture owner {symbol}: {hits}")
print("PASS exact 23 original texture symbols + two owner queries + census")
PY
sha256sum "$out/src/texture_census.c" "$out/bin/default.xbe" "$out/duke-gl1-epoch.iso"
grep -E 'duke_pbgl_(owner_physical|owner_absent)|duke_gl1_stage_epoch_fixture' "$out/main.map"
