#!/bin/sh
# Two detached exact legal WC GPU stage arms; no game data.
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
[ "$(sha256sum "$PBGL_DIR/src/memory.c" | cut -d' ' -f1)" = b66b556b048a301c1f43b87190b6b2d7e27f92eba84dbe8511177f572ec18e84 ] || exit 3
[ ! -e "$5" ] || exit 2
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$R/tests/xbox_gl1_wc_gpu_smoke.cpp" "$out/src/main.cpp"
for n in xbox_pbgl_display xbox_system; do cp "$R/platform/$n.cpp" "$R/platform/$n.h" "$out/src/";done
for f in port.h xbox_runtime_receipts.h xbox_pbgl_compat.h xbox_gl1_resource_receipt.h xbox_gl1_pixel_math.h xbox_gl1_wc_copy.h; do
 cp "$R/platform/$f" "$out/src/"
done
python3 -I "$R/tests/prepare_xbox_gl1_wc_gpu_fixture.py" "$R/platform/xbox_pbgl_compat.cpp" "$R/platform/xbox_gl1_wc_copy.h" "$out/src/xbox_pbgl_compat.cpp"
python3 -I "$R/tools/prepare_xbox_pbgl_client_state.py" "$PBGL_DIR/src/state.c" "$out/state_client.c"
compile() { nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 "$@"; }
compile -c -o "$out/state_baseline.obj" "$PBGL_DIR/src/state.c"
compile -c -o "$out/xbox_pbgl_client_state.obj" "$out/state_client.c"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ WC\ GPU
GEN_XISO = duke-wc-gpu.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_pbgl_compat.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $(CURDIR)/xbox_pbgl_client_state.obj -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
$(CURDIR)/src/main.obj: CXXFLAGS += -DDUKE_WC_GPU_ARM=$(DUKE_WC_GPU_ARM)
$(CURDIR)/src/xbox_pbgl_compat.obj: CXXFLAGS += -DDUKEMP_XBOX_STAGE_PRESSURE=1 -DDUKEMP_XBOX_STAGE_CAPACITY=1 -DDUKEMP_XBOX_GL1_WC_COPY=$(DUKE_WC_GPU_ARM)
MAKE
make -C "$out" DUKE_WC_GPU_ARM="$arm" -j4
python3 -I - "$LLVM_BIN/llvm-nm" "$out" "$arm" <<'PY'
import pathlib,subprocess,sys
nm=sys.argv[1]; out=pathlib.Path(sys.argv[2]); arm=int(sys.argv[3])
def sym(name,options):
 return subprocess.check_output([nm,*options,str(out/name)],text=True).splitlines()
def defs(name):
 return {r[2]:r[1] for l in sym(name,["-g","--defined-only"]) if len(r:=l.split())==3 and r[1] in ("T","B","D")}
def und(name):
 return {r[1] for l in sym(name,["-u"]) if len(r:=l.split())==2 and r[0]=="U"}
old="state_baseline.obj"; new="xbox_pbgl_client_state.obj"
expected=defs(old); assert len(expected)==32 and defs(new)==expected and und(new)==und(old)
assert ("_pbgl_aligned_copy" in und("src/xbox_pbgl_compat.obj"))==bool(arm)
rows=[r.split() for r in (out/"main.map").read_text().splitlines()]
for n in expected: assert [r[-1] for r in rows if len(r)>=4 and r[1]==n]==[new],n
for n,owner in {
 "_duke_wc_gpu":"main.obj","_duke_wc_gpu_stage_bytes":"xbox_pbgl_compat.obj",
 "_duke_wc_gpu_stage_match":"xbox_pbgl_compat.obj","_duke_wc_gpu_stage_aligned":"xbox_pbgl_compat.obj",
 "_pbgl_aligned_copy":"libpbgl:memory.obj","_memcpy":"pdclib:memcpy.obj",
 "_duke_xbox_resource_receipt":"xbox_pbgl_compat.obj",
}.items():
 assert [r[-1] for r in rows if len(r)>=4 and r[1]==n]==[owner],n
print("PASS corrected 32 state owners, exact selected WC import and named fixture owners")
PY
sha256sum "$out/src/xbox_pbgl_compat.cpp" "$out/bin/default.xbe" "$out/duke-wc-gpu.iso"
