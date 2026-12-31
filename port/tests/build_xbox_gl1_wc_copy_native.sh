#!/bin/sh
# Detached public PBGL write-combined copy benchmark; no game or media.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
R="$root/port"
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ "$(sha256sum "$PBGL_DIR/src/memory.c" | cut -d' ' -f1)" = b66b556b048a301c1f43b87190b6b2d7e27f92eba84dbe8511177f572ec18e84 ] || exit 3
[ ! -e "$4" ] || exit 2
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
cp "$R/tests/xbox_gl1_wc_copy_native.cpp" "$out/src/main.cpp"
cp "$R/platform/xbox_gl1_wc_copy.h" "$out/src/"
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ WC\ copy
GEN_XISO = duke-wc-copy.iso
SRCS = $(CURDIR)/src/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
MAKE
make -C "$out" -j4
python3 -I - "$out/main.map" <<'PY'
import pathlib,sys
rows=[l.split() for l in pathlib.Path(sys.argv[1]).read_text().splitlines()]
for name,owner in {
 "_duke_wc_stage_copy":"main.obj",
 "_pbgl_alloc":"libpbgl:pbgl.obj","_pbgl_free":"libpbgl:pbgl.obj",
 "_pbgl_aligned_copy":"libpbgl:memory.obj",
 "_pbgl_mem_alloc":"libpbgl:memory.obj","_pbgl_mem_free":"libpbgl:memory.obj",
 "_memcpy":"pdclib:memcpy.obj",
}.items():
 assert [r[-1] for r in rows if len(r)>=4 and r[1]==name]==[owner],name
print("PASS seven exclusive actual WC fixture and pinned copy/alloc owners")
PY
sha256sum "$out/bin/default.xbe" "$out/duke-wc-copy.iso"
