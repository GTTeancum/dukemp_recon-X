#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$root/port/tests/xbox_audio_s16_packed_native/main.cpp" "$out/src/"
cp "$root/port/platform/xbox_audio_s16_packed.h" "$out/src/"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ numeric\\ S16
GEN_XISO = duke-audio-s16-probe.iso
SRCS = $out/src/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
grep -E '_duke_audio_s16_(native|scalar_kernel|packed_kernel)' "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-audio-s16-probe.iso"
