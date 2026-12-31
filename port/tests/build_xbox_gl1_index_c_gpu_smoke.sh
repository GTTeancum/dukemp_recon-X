#!/bin/sh
# Legal public PBGL numeric range test: the only varied implementation is C owner.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN 0|1 NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
R="$root/port"
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
arm=$4
[ "$arm" = 0 ] || [ "$arm" = 1 ] || exit 2
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ ! -e "$5" ] || exit 2
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$R/tests/xbox_gl1_index_c_gpu_smoke.cpp" "$out/src/main.cpp"
for n in xbox_pbgl_display xbox_system; do cp "$R/platform/$n.cpp" "$R/platform/$n.h" "$out/src/";done
for f in port.h xbox_runtime_receipts.h; do cp "$R/platform/$f" "$out/src/";done
python3 -I "$R/tools/prepare_xbox_pbgl_index_range.py" "$PBGL_DIR/src/array.c" "$out/array_range.c"
python3 -I "$R/tools/prepare_xbox_pbgl_client_state.py" "$PBGL_DIR/src/state.c" "$out/state_client.c"
compile() { nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 "$@"; }
compile -c -o "$out/array_baseline.obj" "$PBGL_DIR/src/array.c"
compile -c -o "$out/state_baseline.obj" "$PBGL_DIR/src/state.c"
compile -DDUKEMP_XBOX_GL1_INDEX_SPAN_PACKED="$arm" -c -o "$out/xbox_pbgl_index_range.obj" "$out/array_range.c"
compile -c -o "$out/xbox_pbgl_client_state.obj" "$out/state_client.c"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ C\\ index\\ owner
GEN_XISO = duke-index-c-gpu.iso
SRCS = \$(CURDIR)/src/main.cpp \$(CURDIR)/src/xbox_pbgl_display.cpp \$(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -DDUKE_INDEX_C_ARM=$arm -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += \$(CURDIR)/xbox_pbgl_client_state.obj \$(CURDIR)/xbox_pbgl_index_range.obj -map:\$(CURDIR)/main.map
include \$(NXDK_DIR)/Makefile
include \$(PBGL_DIR)/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I "$R/tools/verify_xbox_pbgl_index_range_owner.py" "$LLVM_BIN/llvm-nm" "$out/array_baseline.obj" "$out/xbox_pbgl_index_range.obj" "$out/main.map"
python3 -I - "$LLVM_BIN/llvm-nm" "$out" <<'PY'
import pathlib,subprocess,sys
nm=sys.argv[1]; out=pathlib.Path(sys.argv[2])
def sym(name,options):
 return subprocess.check_output([nm,*options,str(out/name)],text=True).splitlines()
def defs(name):
 return {r[2]:r[1] for l in sym(name,["-g","--defined-only"]) if len(r:=l.split())==3 and r[1] in ("T","B","D")}
def und(name):
 return {r[1] for l in sym(name,["-u"]) if len(r:=l.split())==2 and r[0]=="U"}
old="state_baseline.obj"; new="xbox_pbgl_client_state.obj"
expected=defs(old); assert len(expected)==32 and defs(new)==expected and und(new)==und(old)
rows=[r.split() for r in (out/"main.map").read_text().splitlines()]
for n in expected: assert [r[-1] for r in rows if len(r)>=4 and r[1]==n]==[new],n
assert [r[-1] for r in rows if len(r)>=4 and r[1]=="_duke_index_c_gpu"]==["main.obj"]
print("PASS corrected 32 state owners, imports, and one named fixture receipt")
PY
sha256sum "$out/array_range.c" "$out/state_client.c" "$out/bin/default.xbe" "$out/duke-index-c-gpu.iso"
