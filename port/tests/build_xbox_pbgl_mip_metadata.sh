#!/bin/sh
# Detached matched corrected PBGL owners; never runs a guest.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN baseline|compact NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd); PBGL_DIR=$(CDPATH= cd -- "$2" && pwd); LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
case "$4" in baseline) MIP_BYTES=388;; compact) MIP_BYTES=148;; *) exit 2;; esac
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ "${DUKEMP_XBOX_PBGL_CLIENT_STATE_FIX:-0}" = 1 ] || { echo "corrected client-state owner required" >&2; exit 2; }
[ ! -e "$5" ] || exit 2
mkdir -p "$5/src";out=$(CDPATH= cd -- "$5" && pwd)
R="$root/port";export NXDK_DIR PBGL_DIR MIP_BYTES PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
python3 -I "$R/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$out/texture.c"
python3 -I "$R/tests/prepare_xbox_pbgl_texture_census.py" "$out/texture.c" "$out/texture_census_base.c"
python3 -I "$R/tests/prepare_xbox_pbgl_texture_owners.py" "$out/texture_census_base.c" "$out/texture_census.c"
python3 -I "$R/tools/prepare_xbox_pbgl_metadata_growth.py" "$out/texture_census.c" census 64 "$out/texture_metadata.c"
python3 -I "$R/tests/xbox_small_texture_storage/generate.py" "$out/texture_metadata.c" "$out/texture_slab.c"
python3 -I "$R/tools/prepare_xbox_pbgl_shared_stage.py" "$out/texture_slab.c" "$out/texture_slab_stage.c"
python3 -I "$R/tools/prepare_xbox_pbgl_dxt_owner.py" "$out/texture_slab_stage.c" "$out/texture_dxt.c"
[ "$(sha256sum "$out/texture_dxt.c" | cut -d' ' -f1)" = 8fe713c8019b41a475ee8e9174d90fd44a12f735df9d4d5716754e2dc71b6cdf ] || exit 3
python3 -I "$R/tools/prepare_xbox_pbgl_client_state.py" "$PBGL_DIR/src/state.c" "$out/state_client.c"
python3 -I "$R/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --alignment 16 --output "$out/xbox_pdclib_malloc.obj"
python3 -I "$R/tools/prepare_xbox_pbgl_mip_layout.py" "$out/texture_dxt.c" "$PBGL_DIR/src/texture.h" "$out/compact.c" "$out/compact.h"
python3 -I - "$PBGL_DIR" "$out" <<'PY'
import json,pathlib,sys
p,o=map(pathlib.Path,sys.argv[1:]);(o/'mip-vfs.json').write_text(json.dumps({'version':0,'use-external-names':False,'roots':[{'type':'file','name':str(p/'src/texture.h'),'external-contents':str(o/'compact.h')}]},indent=2))
PY
# Both arms compile only approved baseline corrected owners; compact header mapped at canonical identity.
nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/texture_original_api.obj" "$PBGL_DIR/src/texture.c"
if [ "$4" = compact ]; then
    nxdk-cc -ivfsoverlay "$out/mip-vfs.json" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/texture_dxt.obj" "$out/compact.c"
    nxdk-cc -ivfsoverlay "$out/mip-vfs.json" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -O2 -c -o "$out/xbox_pbgl_client_state.obj" "$out/state_client.c"
else
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$out/texture_dxt.obj" "$out/texture_dxt.c"
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -O2 -c -o "$out/xbox_pbgl_client_state.obj" "$out/state_client.c"
fi
cp "$R/tests/xbox_pbgl_mip_metadata_native.cpp" "$out/src/main.cpp"
for f in xbox_pbgl_display.cpp xbox_pbgl_display.h xbox_system.cpp xbox_system.h port.h xbox_runtime_receipts.h;do cp "$R/platform/$f" "$out/src/";done
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ mip\ metadata\ fixture
GEN_XISO = duke-pbgl-mip-metadata.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_MIP_METADATA_BYTES=$(MIP_BYTES)
LDFLAGS += $(CURDIR)/xbox_pdclib_malloc.obj $(CURDIR)/texture_dxt.obj $(CURDIR)/xbox_pbgl_client_state.obj -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I "$R/tools/prepare_xbox_allocator.py" --map "$out/main.map"
python3 -I "$R/tools/verify_xbox_pbgl_cache_owner.py" "$LLVM_BIN/llvm-nm" "$out/texture_original_api.obj" "$out/texture_dxt.obj" "$out/main.map" --slab --shared-stage --dxt
python3 - "$LLVM_BIN/llvm-nm" "$PBGL_DIR/src/state.obj" "$out/xbox_pbgl_client_state.obj" "$out/main.map" <<'PY'
import pathlib,subprocess,sys
nm,base,new,link=sys.argv[1:]
def defs(path):return {(v[2],v[1]) for row in subprocess.check_output([nm,'-g','--defined-only',path],text=True).splitlines() if len(v:=row.split())==3 and v[1] in ('T','B','D','R')}
def imports(path):return {row.split()[-1] for row in subprocess.check_output([nm,'-u',path],text=True).splitlines() if row.split()}
b=defs(base);assert b==defs(new) and sum(t in ('T','B') for _,t in b)==32 and sum(t=='R' for _,t in b)==9;assert imports(base)==imports(new) and len(imports(base))==15
rows=[x.split() for x in pathlib.Path(link).read_text().splitlines()]
for sym,t in b:
    if t in ('T','B'):assert [v[-1] for v in rows if len(v)>=4 and v[1]==sym]==['xbox_pbgl_client_state.obj'],sym
assert [v[-1] for v in rows if len(v)>=4 and v[1]=='_duke_mip_metadata_receipt']==['main.obj']
print('PASS corrected client state owner and exact named fixture receipt')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-pbgl-mip-metadata.iso"
