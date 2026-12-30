#!/bin/sh
# Native audio mechanism smoke; uses only a newly generated nonmusical click.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK XIPH_PARENT LLVM_BIN XIPH_LIB NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
XIPH_DEPS=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
XIPH_LIB=$(CDPATH= cd -- "$(dirname -- "$4")" && pwd)/$(basename -- "$4")
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ -f "$XIPH_LIB" ] || exit 3
[ "$("$LLVM_BIN/llvm-ar" t "$XIPH_LIB" | wc -l)" -eq 23 ] || exit 3
[ ! -e "$5" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
cp "$root/port/tests/xbox_audio_smoke.cpp" "$out/src/main.cpp"
for leaf in sdl_sound.cpp xbox_sdl2_audio.h xbox_audio_receipt.h xbox_optional.cpp port.h; do
    cp "$root/port/platform/$leaf" "$out/src/"
done
python3 "$root/port/tests/make_xbox_audio_probe.py" "$out"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ native\ audio\ probe
GEN_XISO = duke-native-audio.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/sdl_sound.cpp $(CURDIR)/src/xbox_optional.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_DIAGNOSTIC=1 -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics
CXXFLAGS += -isystem $(XIPH_DEPS)/libogg-1.1.3/include -isystem $(XIPH_DEPS)/libvorbis-1.2.0/include
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
main.exe: $(XIPH_LIB)
MAKE
export NXDK_DIR XIPH_DEPS XIPH_LIB
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
sha256sum "$out/bin/default.xbe" "$out/duke-native-audio.iso"
grep -i duke_audio_receipt "$out/main.map"
