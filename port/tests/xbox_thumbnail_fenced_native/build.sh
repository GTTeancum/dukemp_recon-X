#!/bin/sh
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ "${DUKEMP_XBOX_PBGL_CLIENT_STATE_FIX:-0}" = 1 ] || { echo "corrected client-state owner required" >&2; exit 2; }
[ ! -e "$4" ] || exit 2
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
R="$root/port"
export NXDK_DIR PBGL_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
fixture="$R/tests/xbox_thumbnail_fenced_native"
python3 -I "$R/tools/prepare_xbox_pbgl_client_state.py" "$PBGL_DIR/src/state.c" "$out/state_client.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -O2 -c -o "$out/xbox_pbgl_client_state.obj" "$out/state_client.c"
python3 -I "$R/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/xbox_pdclib_malloc.obj"
python3 -I "$R/tests/xbox_thumbnail_native/generate_reference.py" "$root/src/p3shared/hbmp.cpp" "$out/reference.cpp"
nxdk-cxx -std=gnu++98 -nostdinc++ -fms-extensions -DDUKEMP_XBOX=1 -fno-rtti -fno-threadsafe-statics -fno-strict-aliasing -fwrapv -fno-strict-enums -fno-delete-null-pointer-checks -Wno-everything -Werror=return-type-c-linkage -O2 \
    -I"$R/include/xbox" -I"$R/include" -I"$R/platform" -I"$root/src" -I"$root/src/include" -include "$R/include/prelude.h" -c "$out/reference.cpp" -o "$out/reference.obj"
[ -z "$("$LLVM_BIN/llvm-nm" --undefined-only "$out/reference.obj")" ] || exit 3
cp "$fixture/main.cpp" "$out/src/"
cat "$R/platform/xbox_pbgl_compat.cpp" "$fixture/adapter.inc" > "$out/src/xbox_pbgl_compat.cpp"
for f in xbox_pbgl_display.cpp xbox_pbgl_display.h xbox_system.cpp xbox_system.h port.h xbox_runtime_receipts.h xbox_thumbnail_rgb.h xbox_thumbnail_fenced.h xbox_pbgl_compat.h xbox_gl1_resource_receipt.h xbox_gl1_pixel_math.h; do cp "$R/platform/$f" "$out/src/"; done
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ fenced\\ thumbnail
GEN_XISO = duke-thumbnail-fenced-native.iso
SRCS = $out/src/main.cpp $out/src/xbox_pbgl_display.cpp $out/src/xbox_system.cpp $out/src/xbox_pbgl_compat.cpp
CXXFLAGS += -DDUKEMP_XBOX_MENU_THUMBNAIL_FENCED=1 -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $out/xbox_pdclib_malloc.obj $out/reference.obj $out/xbox_pbgl_client_state.obj -map:$out/main.map
include $NXDK_DIR/Makefile
include $PBGL_DIR/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I "$R/tools/prepare_xbox_allocator.py" --map "$out/main.map"
python3 - "$LLVM_BIN/llvm-nm" "$PBGL_DIR/src/state.obj" "$out/xbox_pbgl_client_state.obj" "$out/main.map" <<'PYVERIFY'
import pathlib,subprocess,sys
nm,base,new,link=sys.argv[1:]
def defs(path):
    return {(v[2],v[1]) for row in subprocess.check_output([nm,"-g","--defined-only",path],text=True).splitlines() if len(v:=row.split())==3 and v[1] in ("T","B","D","R")}
def imports(path):
    return {row.split()[-1] for row in subprocess.check_output([nm,"-u",path],text=True).splitlines() if row.split()}
b=defs(base);n=defs(new)
assert b==n and sum(t in ("T","B") for _,t in b)==32 and sum(t=="R" for _,t in b)==9
assert imports(base)==imports(new) and len(imports(base))==15
rows=[x.split() for x in pathlib.Path(link).read_text().splitlines()]
for sym,t in b:
    if t not in ("T","B"):continue
    assert [v[-1] for v in rows if len(v)>=4 and v[1]==sym]==["xbox_pbgl_client_state.obj"],sym
for sym in ("_port_xbox_gl1_thumbnail_fenced","_duke_thumbnail_fenced_fixture_counts"):
    assert [v[-1] for v in rows if len(v)>=4 and v[1]==sym]==["xbox_pbgl_compat.obj"],sym
print("PASS corrected public client state and exact fenced readback owners")
PYVERIFY
grep -iE 'duke_thumbnail_fenced_native|duke_thumbnail_reference|duke_thumbnail_second_flip|port_xbox_gl1_thumbnail_fenced' "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-thumbnail-fenced-native.iso"
