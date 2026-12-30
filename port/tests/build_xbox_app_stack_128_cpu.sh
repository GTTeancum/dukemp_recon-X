#!/bin/sh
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
[ "$(git -C "$NXDK_DIR/lib/sdl/SDL2" rev-parse HEAD)" = 6e358f7ae77c2df55541cf63a6b1c878764ee1f5 ] || exit 3
[ "$(sha256sum "$root/port/platform/sdl_sound.cpp" | cut -d' ' -f1)" = 1e828628a375d0c7724d1ccae7d40daeda6477b088d2e6a6b3891962d201d82a ] || exit 3
[ "$(sha256sum "$root/port/tests/xbox_mixer_stack_probe.inc" | cut -d' ' -f1)" = 9b13fbfe52697f4dcf5e46a13827f5024587a26a879648c5d23e71bd2ca6f09b ] || exit 3
[ ! -e "$5" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
for leaf in sdl_sound.cpp xbox_sdl2_audio.h xbox_audio_receipt.h xbox_audio_threads.h xbox_audio_cache_split.h xbox_optional.cpp port.h; do
    cp "$root/port/platform/$leaf" "$out/src/"
done
rm "$out/src/sdl_sound.cpp"
python3 -I "$root/port/tests/prepare_xbox_app_stack_128_fixture.py" "$root/port/platform/sdl_sound.cpp" "$root/port/tests/xbox_mixer_stack_probe.inc" cpu "$out/src/sdl_sound.cpp"
ALLOCATOR_OBJ="$out/src/xbox_pdclib_malloc.obj"
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$ALLOCATOR_OBJ"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ mixer\ stack
GEN_XISO = duke-mixer-stack.iso
SRCS = $(CURDIR)/src/sdl_sound.cpp $(CURDIR)/src/xbox_optional.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1 -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics
CXXFLAGS += -isystem $(XIPH_DEPS)/libogg-1.1.3/include -isystem $(XIPH_DEPS)/libvorbis-1.2.0/include
LDFLAGS += $(ALLOCATOR_OBJ) -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
main.exe: $(XIPH_LIB)
MAKE
export NXDK_DIR XIPH_DEPS XIPH_LIB ALLOCATOR_OBJ
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-mixer-stack.iso"
grep -i duke_mixer_stack_probe "$out/main.map"
grep -i duke_xbox_mix_thread_receipt "$out/main.map"
