#!/bin/sh
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ "${DUKEMP_XBOX_PBGL_CLIENT_STATE_FIX:-0}" = 1 ] || { echo "UV fixture requires corrected client-state owner" >&2; exit 2; }
[ ! -e "$4" ] || exit 2
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
python3 -I "$root/port/tools/prepare_xbox_pbgl_client_state.py" "$PBGL_DIR/src/state.c" "$out/state_client.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -O2 -c -o "$out/xbox_pbgl_client_state.obj" "$out/state_client.c"
cp "$root/port/tests/xbox_gl1_uv_gpu_smoke.cpp" "$out/src/main.cpp"
for n in xbox_pbgl_display xbox_pbgl_compat xbox_system; do cp "$root/port/platform/$n.cpp" "$root/port/platform/$n.h" "$out/src/";done
rm "$out/src/xbox_pbgl_compat.cpp"
python3 -I "$root/port/tests/prepare_xbox_gl1_stage_fixture.py" "$root/port/platform/xbox_pbgl_compat.cpp" "$out/src/xbox_pbgl_compat.cpp"
for f in port.h xbox_runtime_receipts.h xbox_gl1_resource_receipt.h xbox_gl1_pixel_math.h xbox_gl1_index_span.h xbox_gl1_uv_stage.h; do cp "$root/port/platform/$f" "$out/src/";done
cat >> "$out/src/xbox_pbgl_compat.cpp" <<'EXTRA'
extern "C" int duke_gl1_index_fixture_match(uint32_t off,const void* expected,uint32_t n){
    return arena&&expected&&off<=arena_size&&n<=arena_size-off&&!memcmp(arena+off,expected,n);
}
EXTRA
python3 -I "$root/port/tools/prepare_xbox_pbgl_index_range.py" "$PBGL_DIR/src/array.c" "$out/range.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$root/port/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/array_baseline.obj" "$PBGL_DIR/src/array.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$root/port/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/xbox_pbgl_index_range.obj" "$out/range.c"
python3 -I "$root/port/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$out/lifetime.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_census.py" "$out/lifetime.c" "$out/census.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_owners.py" "$out/census.c" "$out/src/texture_census.c"
nxdk-cc -I"$PBGL_DIR/include" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/baseline.obj" "$PBGL_DIR/src/texture.c"
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/src/xbox_pbgl_texture_census.obj" "$out/src/texture_census.c"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ UV\ staging\ fixture
GEN_XISO = duke-gl1-uv-gpu.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_pbgl_compat.cpp $(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $(CURDIR)/xbox_pbgl_client_state.obj $(CURDIR)/xbox_pbgl_index_range.obj $(CURDIR)/src/xbox_pbgl_texture_census.obj -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
MAKE
printf '\nCXXFLAGS += -DDUKEMP_XBOX_GL1_INDEX_RANGE=1\n' >> "$out/Makefile"
case "${DUKEMP_XBOX_STAGE_UV_DEDUP:-0}" in
    0) ;;
    1) printf '\nCXXFLAGS += -DDUKEMP_XBOX_STAGE_UV_DEDUP=1\n' >> "$out/Makefile" ;;
    *) echo "invalid UV staging fixture arm" >&2; exit 2 ;;
esac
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
sha256sum "$out/src/texture_census.c" "$out/bin/default.xbe" "$out/duke-gl1-uv-gpu.iso"
grep -E 'duke_pbgl_(owner_physical|owner_absent|stage_smoke)' "$out/main.map"

python3 -I "$root/port/tools/verify_xbox_pbgl_index_range_owner.py" "$LLVM_BIN/llvm-nm" "$out/array_baseline.obj" "$out/xbox_pbgl_index_range.obj" "$out/main.map"
grep duke_gl1_uv_gpu_fixture "$out/main.map"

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
print("PASS corrected public client-state owner, 32 exclusive API/state names, 9 constants, 15 imports")
PYVERIFY
