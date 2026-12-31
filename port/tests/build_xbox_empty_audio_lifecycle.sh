#!/bin/sh
# Build game-free empty application mixer/worker repeat lifecycle fixture.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK XIPH_PARENT LLVM_BIN BASELINE_XIPH_LIB NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
XIPH_DEPS=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
XIPH_LIB=$(CDPATH= cd -- "$(dirname -- "$4")" && pwd)/$(basename -- "$4")
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libogg-1.1.3" rev-parse HEAD)" = 3daf430dd4186a450caaaa8bd19b3ef2942cfe40 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libvorbis-1.2.0" rev-parse HEAD)" = aa7deae7d778550e5e9e16d6318c72a1f5f42a99 ] || exit 3
[ "$(git -C "$NXDK_DIR/lib/sdl/SDL2" rev-parse HEAD)" = 6e358f7ae77c2df55541cf63a6b1c878764ee1f5 ] || exit 3
[ -f "$XIPH_LIB" ] && [ "$("$LLVM_BIN/llvm-ar" t "$XIPH_LIB" | wc -l)" -eq 23 ] || exit 3
[ ! -e "$5" ] || exit 2
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
export NXDK_DIR XIPH_DEPS XIPH_LIB LLVM_BIN PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
fixture="$root/port/tests/xbox_empty_audio_lifecycle.cpp"
printf '%s  %s\n' '7304a5939cecc4d37bf69a04d5c9b66d30e5923a2d398c37d2a9a5a2206d5175' "$fixture" | sha256sum -c -
printf '%s  %s\n' '0c88d3d9d3882cc0108ad3be94310d02665e8dc2073a58163abb0ab3d1b0bcd0' "$root/port/platform/sdl_sound.cpp" | sha256sum -c -
cp "$fixture" "$out/src/main.cpp"
for name in sdl_sound.cpp xbox_sdl2_audio.h xbox_audio_receipt.h xbox_audio_threads.h xbox_audio_cache_split.h xbox_optional.cpp port.h; do
 cp "$root/port/platform/$name" "$out/src/"
done
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/src/xbox_pdclib_malloc.obj"
python3 -I "$root/port/tools/prepare_xbox_sdl_atomic_owner.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/src/xbox_sdl_atomic.obj"
python3 -I "$root/port/tools/prepare_xbox_hal_audio.py" "$NXDK_DIR" "$out/generated_hal.c"
nxdk-cc -std=gnu11 -O2 -fno-addrsig -c -o "$out/src/xbox_hal_audio.obj" "$out/generated_hal.c"
python3 -I "$root/port/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/generated"
nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$out/src/xbox_sdl_driver_trace.obj" "$out/generated/xbox_sdl_driver_trace.c"
python3 -I "$root/port/tools/prepare_xbox_sdl_audio_trace.py" "$NXDK_DIR" "$out/src/xbox_sdl_audio_trace.c" stack
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ empty\ audio\ lifecycle
GEN_XISO = duke-empty-audio.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/sdl_sound.cpp $(CURDIR)/src/xbox_optional.cpp $(CURDIR)/src/xbox_sdl_audio_trace.c
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1 -DDUKEMP_XBOX_AUDIO_DIAGNOSTIC=1 -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-addrsig
CXXFLAGS += -isystem $(XIPH_DEPS)/libogg-1.1.3/include -isystem $(XIPH_DEPS)/libvorbis-1.2.0/include
$(CURDIR)/src/xbox_sdl_audio_trace.obj: CFLAGS := -I$(NXDK_DIR)/lib/sdl/SDL2/src/audio
LDFLAGS += $(CURDIR)/src/xbox_pdclib_malloc.obj $(CURDIR)/src/xbox_sdl_atomic.obj $(CURDIR)/src/xbox_hal_audio.obj $(CURDIR)/src/xbox_sdl_driver_trace.obj -opt:noref -opt:noicf -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
main.exe: $(XIPH_LIB)
MAKE
make -C "$out" -j4
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
python3 -I "$root/port/tools/prepare_xbox_sdl_atomic_owner.py" --map "$out/main.map"
python3 -I "$root/port/tools/verify_xbox_hal_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/hal/audio.obj" "$out/src/xbox_hal_audio.obj" "$out/main.map"
python3 -I "$root/port/tools/verify_xbox_sdl_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/audio/SDL_audio.obj" "$out/src/xbox_sdl_audio_trace.obj" "$out/main.map"
python3 -I - "$out/main.map" <<'PY'
import pathlib,sys
rows=[x.split() for x in pathlib.Path(sys.argv[1]).read_text().splitlines()]
for name,owner in (('_XBOXAUDIO_bootstrap','xbox_sdl_driver_trace.obj'),('_duke_sdl_audio_device_trace','xbox_sdl_driver_trace.obj'),('_duke_empty_audio_lifecycle_receipt','main.obj'),('_duke_xbox_mix_thread_receipt','sdl_sound.obj'),('_duke_xbox_decoder_thread_receipt','sdl_sound.obj')):
 hits=[v[-1] for v in rows if len(v)>=4 and v[1]==name]
 if hits!=[owner]:raise SystemExit(f'wrong owner {name}: {hits}')
if any(v and v[-1] in ('SDL2:SDL_xboxaudio.obj','xbox_hal_audio_trace.obj') for v in rows):
 raise SystemExit('unexpected baseline/trace owner')
print('PASS actual fixture/mixer/worker/device metadata owners')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-empty-audio.iso"
grep -E 'duke_empty_audio_lifecycle_receipt|duke_sdl_audio_device_trace|duke_xbox_(mix|decoder)_thread_receipt' "$out/main.map"
