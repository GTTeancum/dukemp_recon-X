#!/bin/sh
# Build only: actual app-owned callback stack and clean analog-only device.
# Already prepared SDK/dependencies, no game/media/downloads/native launch.
set -eu
[ "$#" -eq 6 ] || { echo "usage: $0 NXDK XIPH_PARENT LLVM_BIN XIPH_LIB composite|hdtv NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
XIPH_DEPS=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
XIPH_LIB=$(CDPATH= cd -- "$(dirname -- "$4")" && pwd)/$(basename -- "$4")
case "$5" in composite) DUKEMP_TEST_AV_PACK=1;; hdtv) DUKEMP_TEST_AV_PACK=4;; *) exit 2;; esac
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$NXDK_DIR/lib/sdl/SDL2" rev-parse HEAD)" = 6e358f7ae77c2df55541cf63a6b1c878764ee1f5 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libogg-1.1.3" rev-parse HEAD)" = 3daf430dd4186a450caaaa8bd19b3ef2942cfe40 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libvorbis-1.2.0" rev-parse HEAD)" = aa7deae7d778550e5e9e16d6318c72a1f5f42a99 ] || exit 3
[ -f "$XIPH_LIB" ] && [ "$("$LLVM_BIN/llvm-ar" t "$XIPH_LIB" | wc -l)" -eq 23 ] || exit 3
[ "$(sha256sum "$root/port/platform/sdl_sound.cpp" | cut -d' ' -f1)" = 1e828628a375d0c7724d1ccae7d40daeda6477b088d2e6a6b3891962d201d82a ] || exit 3
[ "$(sha256sum "$root/port/tests/xbox_app_mix_sustain_256.inc" | cut -d' ' -f1)" = a132c3feaffe9bf4ab76d9d3975fe80b0446fd0b757d26c8153294a22a2c4814 ] || exit 3
[ ! -e "$6" ] || exit 2
mkdir -p "$6/src"
out=$(CDPATH= cd -- "$6" && pwd)
for leaf in sdl_sound.cpp xbox_sdl2_audio.h xbox_audio_receipt.h xbox_audio_threads.h xbox_audio_cache_split.h xbox_optional.cpp port.h; do cp "$root/port/platform/$leaf" "$out/src/";done
rm "$out/src/sdl_sound.cpp"
python3 -I "$root/port/tests/prepare_xbox_app_stack_128_fixture.py" "$root/port/platform/sdl_sound.cpp" "$root/port/tests/xbox_app_mix_sustain_256.inc" device "$out/src/sdl_sound.cpp"
export NXDK_DIR XIPH_DEPS XIPH_LIB DUKEMP_TEST_AV_PACK
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
ALLOCATOR_OBJ="$out/src/xbox_pdclib_malloc.obj";export ALLOCATOR_OBJ
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$ALLOCATOR_OBJ"
python3 -I "$root/port/tools/prepare_xbox_hal_audio.py" "$NXDK_DIR" "$out/src/xbox_hal_audio.c"
python3 -I "$root/port/tools/prepare_xbox_sdl_audio_trace.py" "$NXDK_DIR" "$out/src/xbox_sdl_audio_trace.c" stack
python3 -I "$root/port/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/generated"
nxdk-cc -std=gnu11 -O2 -fno-addrsig -c -o "$out/src/xbox_hal_audio.obj" "$out/src/xbox_hal_audio.c"
nxdk-cc -std=gnu11 -O2 -fno-addrsig -I"$NXDK_DIR/lib/sdl/SDL2/src/audio" -I"$NXDK_DIR/lib/sdl/SDL2/include" -c -o "$out/src/xbox_sdl_audio_trace.obj" "$out/src/xbox_sdl_audio_trace.c"
nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$out/src/xbox_sdl_driver_trace.obj" "$out/generated/xbox_sdl_driver_trace.c"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ app\ sustain\ 128
GEN_XISO = duke-app-sustain-128.iso
SRCS = $(CURDIR)/src/sdl_sound.cpp $(CURDIR)/src/xbox_optional.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1 -DDUKEMP_TEST_AV_PACK=$(DUKEMP_TEST_AV_PACK) -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics
CXXFLAGS += -isystem $(XIPH_DEPS)/libogg-1.1.3/include -isystem $(XIPH_DEPS)/libvorbis-1.2.0/include
LDFLAGS += $(ALLOCATOR_OBJ) $(CURDIR)/src/xbox_hal_audio.obj $(CURDIR)/src/xbox_sdl_audio_trace.obj $(CURDIR)/src/xbox_sdl_driver_trace.obj -opt:noref -opt:noicf -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
main.exe: $(XIPH_LIB)
MAKE
make -C "$out" -j4
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
python3 -I "$root/port/tools/verify_xbox_sdl_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/audio/SDL_audio.obj" "$out/src/xbox_sdl_audio_trace.obj" "$out/main.map"
python3 -I "$root/port/tools/verify_xbox_hal_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/hal/audio.obj" "$out/src/xbox_hal_audio.obj" "$out/main.map"
python3 -I - "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox/SDL_xboxaudio.obj" "$out/src/xbox_sdl_driver_trace.obj" "$out/main.map" <<'PY'
import pathlib,subprocess,sys
nm,base,new,mapfile=sys.argv[1:]
def defs(path):
    return {v[2] for line in subprocess.check_output([nm,"-g","--defined-only",path],text=True).splitlines()
            if len(v:=line.split())==3 and v[1] in ("T","B","D")}
expected=defs(base);extra="_duke_sdl_audio_device_trace"
if len(expected)!=1 or defs(new)!=expected|{extra}: raise SystemExit("unexpected SDL driver exports")
rows=[x.split() for x in pathlib.Path(mapfile).read_text().splitlines()]
for symbol in expected|{extra}:
    hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
    if hits!=["xbox_sdl_driver_trace.obj"]: raise SystemExit("wrong SDL driver owner "+symbol)
if any(v and v[-1] in ("nxdk_hal:audio.obj","SDL2:SDL_xboxaudio.obj","xbox_hal_audio_trace.obj") for v in rows):
    raise SystemExit("unexpected baseline or trace HAL owner")
print("PASS clean HAL and actual SDL driver metadata owner")
PY
sha256sum "$out/bin/default.xbe" "$out/duke-app-sustain-128.iso"
grep -iE 'duke_app_mix_sustain|duke_sdl_audio_device_trace|duke_xbox_mix_thread_receipt' "$out/main.map"
printf 'Build only. Run with actual %s adapter separately.\n' "$5"
