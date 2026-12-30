#!/bin/sh
# Direct official SDK SDL2 audio callback probe: no shared mixer or game.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
cp "$root/port/tests/xbox_sdl2_audio_probe.cpp" "$out/src/main.cpp"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ SDL2\ audio\ probe
GEN_XISO = duke-sdl2-audio-probe.iso
SRCS = $(CURDIR)/src/main.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
sha256sum "$out/bin/default.xbe" "$out/duke-sdl2-audio-probe.iso"
grep -i duke_sdl2_audio_probe "$out/main.map"
