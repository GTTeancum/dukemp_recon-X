#!/bin/sh
# No-media native link diagnostic. Public pinned SDK source generated locally.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK XIPH_PARENT LLVM_BIN XIPH_LIB NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
XIPH_DEPS=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
XIPH_LIB=$(CDPATH= cd -- "$(dirname -- "$4")" && pwd)/$(basename -- "$4")
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libogg-1.1.3" rev-parse HEAD)" = 3daf430dd4186a450caaaa8bd19b3ef2942cfe40 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libvorbis-1.2.0" rev-parse HEAD)" = aa7deae7d778550e5e9e16d6318c72a1f5f42a99 ] || exit 3
[ -f "$XIPH_LIB" ] || exit 3
[ "$("$LLVM_BIN/llvm-ar" t "$XIPH_LIB" | wc -l)" -eq 23 ] || exit 3
[ ! -e "$5" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
cp "$root/port/tests/xbox_audio_threads_link.cpp" "$out/src/main.cpp"
for leaf in sdl_sound.cpp xbox_sdl2_audio.h xbox_audio_receipt.h xbox_audio_threads.h xbox_optional.cpp port.h xbox_sdl_audio_thread_trace.h xbox_sdl_audio_thread_trace.cpp; do
    cp "$root/port/platform/$leaf" "$out/src/"
done
python3 -I "$root/port/tools/prepare_xbox_sdl_audio_trace.py" "$NXDK_DIR" "$out/src/xbox_sdl_audio_trace.c"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ SDK\ audio\ thread\ trace
GEN_XISO = duke-sdk-audio-thread.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/sdl_sound.cpp $(CURDIR)/src/xbox_optional.cpp $(CURDIR)/src/xbox_sdl_audio_thread_trace.cpp $(CURDIR)/src/xbox_sdl_audio_trace.c
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1 -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics
CXXFLAGS += -isystem $(XIPH_DEPS)/libogg-1.1.3/include -isystem $(XIPH_DEPS)/libvorbis-1.2.0/include
# The SDK source object must use the original SDK no-optimization flags.
$(CURDIR)/src/xbox_sdl_audio_trace.obj: CFLAGS := -I$(NXDK_DIR)/lib/sdl/SDL2/src/audio
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
main.exe: $(XIPH_LIB)
MAKE
export NXDK_DIR XIPH_DEPS XIPH_LIB
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
sha256sum "$out/bin/default.xbe" "$out/duke-sdk-audio-thread.iso"
grep -i duke_xbox_sdl_audio_thread_receipt "$out/main.map"
grep -E ' _SDL_RunAudio +[0-9a-fA-F]+ +xbox_sdl_audio_trace.obj$' "$out/main.map"
