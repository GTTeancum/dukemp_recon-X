#!/bin/sh
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK LLVM_BIN GENERATED_FRAME_SOURCE NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd); LLVM_BIN=$(CDPATH= cd -- "$2" && pwd); generated="$3"
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$4" ] || exit 2;mkdir -p "$4";out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
python3 -I - "$generated" "$out/frame_owner_under_test.inc" <<'PY'
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text(encoding='latin1');mark='static unsigned int cache_size = 0x40000;';assert s.count(mark)==1
start=s.index('static char *cache_buffer;');end=s.index('\nstatic const vec3_t *v_stream(',start);body=s[start:end]
assert 'port_xbox_lazy_scratch_retire_to' in body and 'xbox_lazy_frame_cache.inc' in body and 'cache_exceeded=true;return 0;' in body
Path(sys.argv[2]).write_text(mark+'\nstatic cvar_t r_cache_stats = { "r_cache_stats", "0" };\n\n'+body,encoding='latin1')
PY
cp "$root/port/tests/xbox_lazy_frame_cache/main.cpp" "$out/"
cp "$root/port/include/xbox_lazy_frame_cache.inc" "$out/"
cp "$root/port/platform/xbox_lazy_scratch.cpp" "$root/port/platform/xbox_lazy_scratch.h" "$out/"
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/xbox_pdclib_malloc.obj"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ lazy\\ frame\\ owner
GEN_XISO = duke-lazy-frame.iso
SRCS = $out/main.cpp $out/xbox_lazy_scratch.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_LAZY_FRAME_CACHE=1
LDFLAGS += $out/xbox_pdclib_malloc.obj -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j2
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-lazy-frame.iso"
