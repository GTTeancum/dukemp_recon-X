#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd);LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ ! -e "$3" ] || exit 2;mkdir -p "$3";out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for mode in baseline native; do
 d="$out/$mode";mkdir "$d";cp "$root/port/tests/xbox_sdl_atomic_native/main.cpp" "$d/"
 flag="";[ "$mode" = baseline ] && flag=--baseline
 python3 -I "$root/port/tools/prepare_xbox_sdl_atomic_owner.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$d/xbox_sdl_atomic.obj" $flag
 cat > "$d/Makefile" <<MAKE
XBE_TITLE = Duke\\ SDL\\ atomic\\ $mode
GEN_XISO = duke-atomic.iso
SRCS = $d/main.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $d/xbox_sdl_atomic.obj -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
 make -C "$d" -j2
 python3 -I "$root/port/tools/prepare_xbox_sdl_atomic_owner.py" --map "$d/main.map"
 sha256sum "$d/bin/default.xbe" "$d/duke-atomic.iso"
done
