#!/bin/sh
# Exact standalone metadata A/B fixture with the qualified game allocator.
# No owner data, game or firmware inputs; build only.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN baseline|candidate NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
case "$4" in baseline) META_DEFINE=-DDUKEMP_METADATA_BASELINE=1;; candidate) META_DEFINE=;; *) exit 2;; esac
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ "$(sha256sum "$root/port/tests/prepare_xbox_pbgl_metadata_probe.py" | cut -d' ' -f1)" = 39c77c091bbc33ef72d5f48a8838256a37d391926f0865c5be7f71c40ddec4a6 ] || exit 3
[ "$(sha256sum "$root/port/tests/xbox_pbgl_metadata_smoke.cpp" | cut -d' ' -f1)" = c7666fe3aeac382efaccf2fab2bf99cabb53f760eb8c0153679b1c83b02b211e ] || exit 3
[ ! -e "$5" ] || exit 2
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
export NXDK_DIR PBGL_DIR META_DEFINE PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$root/port/tests/xbox_pbgl_metadata_smoke.cpp" "$out/src/main.cpp"
for n in xbox_pbgl_display xbox_system; do cp "$root/port/platform/$n.cpp" "$root/port/platform/$n.h" "$out/src/";done
for f in port.h xbox_runtime_receipts.h; do cp "$root/port/platform/$f" "$out/src/";done
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --alignment 16 --output "$out/src/xbox_pdclib_malloc.obj"
python3 -I "$root/port/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$out/lifetime.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_census.py" "$out/lifetime.c" "$out/census.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_texture_owners.py" "$out/census.c" "$out/texture_census.c"
python3 -I "$root/port/tests/prepare_xbox_pbgl_metadata_probe.py" "$out/texture_census.c" "$4" "$out/src/texture_metadata.c"
for leaf in texture_census texture_metadata; do
    c="$out/$leaf.c"; [ "$leaf" != texture_metadata ] || c="$out/src/$leaf.c"
    o="$out/$leaf.obj"; [ "$leaf" != texture_metadata ] || o="$out/src/xbox_pbgl_metadata.obj"
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$o" "$c"
done
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ metadata\ fixture
GEN_XISO = duke-pbgl-metadata.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics $(META_DEFINE)
LDFLAGS += $(CURDIR)/src/xbox_pdclib_malloc.obj $(CURDIR)/src/xbox_pbgl_metadata.obj -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
python3 -I - "$LLVM_BIN/llvm-nm" "$out" <<'PY'
import pathlib,subprocess,sys
nm,p=sys.argv[1:];p=pathlib.Path(p)
def defs(path):
    return {v[2]:v[1] for line in subprocess.check_output([nm,"-g","--defined-only",str(path)],text=True).splitlines()
            if len(v:=line.split())==3 and v[1] in ("T","D","B")}
def undefs(path):
    return {v[1] for line in subprocess.check_output([nm,"-u",str(path)],text=True).splitlines()
            if len(v:=line.split())==2 and v[0]=="U"}
base=p/"texture_census.obj";new=p/"src"/"xbox_pbgl_metadata.obj"
expected=defs(base)
if len(expected)!=26:raise SystemExit("unexpected exact existing texture owner")
expected.update({"_duke_pbgl_metadata_"+s:"T" for s in ("select","bound","requested","growths","moves")})
if len(expected)!=31 or defs(new)!=expected or len(undefs(base))!=18 or undefs(new)!=undefs(base):
    raise SystemExit("changed metadata owner API/imports")
rows=[x.split() for x in (p/"main.map").read_text().splitlines()]
for symbol in expected:
    hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
    if hits!=[new.name]:raise SystemExit(f"wrong texture owner {symbol}: {hits}")
print("PASS 31 exact texture definitions with 18 unchanged imports and sole link owner")
PY
sha256sum "$out/src/main.cpp" "$out/src/texture_metadata.c" "$out/bin/default.xbe" "$out/duke-pbgl-metadata.iso"
grep -E 'duke_pbgl_metadata_(smoke|select|bound|requested|growths|moves)' "$out/main.map"
