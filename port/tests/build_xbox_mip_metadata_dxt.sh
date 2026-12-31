#!/bin/sh
# Private detached DXT comparison using the exact already-linked direct fixture owner.
set -eu
[ "$#" -eq 6 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN baseline|compact EXACT_DIRECT_ARM_DIR NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
R="$root/port"
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
ARM=$4
OLD=$(CDPATH= cd -- "$5" && pwd)
case "$ARM" in
 baseline) expect=f9ff29bab53a173dda7aebda1efe094ca92bfe711199699a4f30fe2d149f72b0;;
 compact) expect=8cf4ac325d3fa1830d087bb7b12f8b410a5d39dc54c7f4b1194fb0c08854885b;;
 *) exit 2;;
esac
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ "$(sha256sum "$R/tests/xbox_dxt_native/main.cpp" | cut -d' ' -f1)" = 85517ab4decbcb7d9f3b065693b67a82c9f5cc61c9172205b295418c9eec95f0 ] || exit 3
[ ! -e "$6" ] || exit 2
python3 -I - "$OLD" "$expect" <<'PY'
import sys,pathlib,hashlib
p=pathlib.Path(sys.argv[1])
pins={"texture_dxt.obj":sys.argv[2],"texture_original_api.obj":"7d3e0ef6e6397b2b008596a6bfa0abea81745973eafa244fb306dff83f83cbed",
"xbox_pbgl_client_state.obj":"cac4d305cf6946126805a83fd6ade47deab72e2b44795790a200cb9ae2df938d",
"xbox_pdclib_malloc.obj":"ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12"}
for k,v in pins.items():
 b=(p/k).read_bytes()
 if hashlib.sha256(b[:4]+bytes(4)+b[8:]).hexdigest()!=v:raise SystemExit("unexpected previously linked owner "+k)
PY
mkdir -p "$6/src";out=$(CDPATH= cd -- "$6" && pwd)
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for f in texture_dxt.obj texture_original_api.obj xbox_pbgl_client_state.obj xbox_pdclib_malloc.obj; do cp "$OLD/$f" "$out/";done
for f in xbox_pbgl_display.cpp xbox_pbgl_display.h xbox_system.cpp xbox_system.h port.h xbox_runtime_receipts.h; do cp "$OLD/src/$f" "$out/src/";done
for f in xbox_dxt_codec.cpp xbox_dxt_codec.h xbox_pbgl_dxt.h; do cp "$R/platform/$f" "$out/src/";done
cp "$R/third_party/stb_dxt.h" "$out/src/"
cp "$R/tests/xbox_dxt_native/main.cpp" "$out/src/"
cat >"$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ mip\ DXT\ fixture
GEN_XISO = duke-pbgl-mip-dxt.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_system.cpp $(CURDIR)/src/xbox_dxt_codec.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
$(CURDIR)/src/xbox_dxt_codec.obj: CXXFLAGS += -Wno-unused-function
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
python3 -I - "$LLVM_BIN/llvm-nm" "$out" <<'PY'
import sys,pathlib,subprocess
nm,p=sys.argv[1:];p=pathlib.Path(p)
owner=p/"xbox_pbgl_client_state.obj"
defs={(a[2],a[1]) for line in subprocess.check_output([nm,"-g","--defined-only",str(owner)],text=True).splitlines() if len(a:=line.split())==3 and a[1] in ("T","D","B","R")}
undefs={a[1] for line in subprocess.check_output([nm,"-u",str(owner)],text=True).splitlines() if len(a:=line.split())==2 and a[0]=="U"}
rows=[line.split() for line in (p/"main.map").read_text().splitlines()]
if sum(t in ("T","B") for _,t in defs)!=32 or sum(t=="R" for _,t in defs)!=9 or len(undefs)!=15:raise SystemExit("unexpected approved corrected-state owner")
for s,t in defs:
 if t not in ("T","B"):continue
 hit=[a[-1] for a in rows if len(a)>=4 and a[1]==s]
 if hit!=[owner.name]:raise SystemExit("wrong state owner "+s+":"+str(hit))
print("PASS exact 32 corrected-state code/data definitions, 9 readonly and 15 imports; sole ownership")
PY
sha256sum "$out/src/main.cpp" "$out/bin/default.xbe" "$out/duke-pbgl-mip-dxt.iso"
grep 'duke_dxt_native_fixture' "$out/main.map"
