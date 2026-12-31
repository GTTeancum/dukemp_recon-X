#!/bin/sh
# Build only: current source app callback, explicit packed arm, synthetic tests.
set -eu
[ "$#" -eq 7 ] || { echo "usage: $0 NXDK XIPH_PARENT LLVM_BIN XIPH_LIB cpu|composite|hdtv 0|1 NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
R="$root/port"
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
XIPH_DEPS=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
XIPH_LIB=$(CDPATH= cd -- "$(dirname -- "$4")" && pwd)/$(basename -- "$4")
case "$5" in cpu) mode=cpu; DUKEMP_TEST_AV_PACK=0;; composite) mode=device; DUKEMP_TEST_AV_PACK=1;; hdtv) mode=device; DUKEMP_TEST_AV_PACK=4;; *) exit 2;; esac
case "$6" in 0|1) S16_ARM="$6";; *) exit 2;; esac
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$NXDK_DIR/lib/sdl/SDL2" rev-parse HEAD)" = 6e358f7ae77c2df55541cf63a6b1c878764ee1f5 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libogg-1.1.3" rev-parse HEAD)" = 3daf430dd4186a450caaaa8bd19b3ef2942cfe40 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libvorbis-1.2.0" rev-parse HEAD)" = aa7deae7d778550e5e9e16d6318c72a1f5f42a99 ] || exit 3
[ -f "$XIPH_LIB" ] && [ "$("$LLVM_BIN/llvm-ar" t "$XIPH_LIB" | wc -l)" -eq 23 ] || exit 3
[ ! -e "$7" ] || exit 2
mkdir -p "$7/src"
out=$(CDPATH= cd -- "$7" && pwd)
export NXDK_DIR XIPH_DEPS XIPH_LIB DUKEMP_TEST_AV_PACK S16_ARM
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for leaf in xbox_sdl2_audio.h xbox_audio_receipt.h xbox_audio_threads.h xbox_audio_cache_split.h xbox_audio_s16_packed.h xbox_optional.cpp port.h; do cp "$R/platform/$leaf" "$out/src/";done
python3 -I "$R/tools/prepare_xbox_app_stack_candidate.py" "$R/platform/sdl_sound.cpp" "$out/app128.cpp"
python3 -I "$R/tools/prepare_xbox_audio_s16_packed.py" "$out/app128.cpp" "$out/packed.cpp"
if [ "$mode" = cpu ]; then inc="$R/tests/xbox_mixer_stack_probe.inc"; else inc="$R/tests/xbox_app_mix_sustain_256.inc"; fi
python3 -I "$R/tests/prepare_xbox_audio_s16_app_fixture.py" "$out/packed.cpp" "$inc" "$mode" "$out/src/sdl_sound.cpp"
ALLOCATOR_OBJ="$out/src/xbox_pdclib_malloc.obj"
ATOMIC_OBJ="$out/src/xbox_sdl_atomic.obj"
export ALLOCATOR_OBJ ATOMIC_OBJ
python3 -I "$R/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$ALLOCATOR_OBJ"
python3 -I "$R/tools/prepare_xbox_sdl_atomic_owner.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$ATOMIC_OBJ"
DEVICE_OBJS=""
if [ "$mode" = device ]; then
    python3 -I "$R/tools/prepare_xbox_hal_audio.py" "$NXDK_DIR" "$out/src/xbox_hal_audio.c"
    python3 -I "$R/tools/prepare_xbox_sdl_audio_trace.py" "$NXDK_DIR" "$out/src/xbox_sdl_audio_trace.c" stack
    python3 -I "$R/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/generated"
    nxdk-cc -std=gnu11 -O2 -fno-addrsig -c -o "$out/src/xbox_hal_audio.obj" "$out/src/xbox_hal_audio.c"
    nxdk-cc -std=gnu11 -O2 -fno-addrsig -I"$NXDK_DIR/lib/sdl/SDL2/src/audio" -I"$NXDK_DIR/lib/sdl/SDL2/include" -c -o "$out/src/xbox_sdl_audio_trace.obj" "$out/src/xbox_sdl_audio_trace.c"
    nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$out/src/xbox_sdl_driver_trace.obj" "$out/generated/xbox_sdl_driver_trace.c"
    DEVICE_OBJS="$out/src/xbox_hal_audio.obj $out/src/xbox_sdl_audio_trace.obj $out/src/xbox_sdl_driver_trace.obj"
fi
export DEVICE_OBJS
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ packed\ app\ mixer
GEN_XISO = duke-packed-app.iso
SRCS = $(CURDIR)/src/sdl_sound.cpp $(CURDIR)/src/xbox_optional.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1 -DDUKEMP_XBOX_AUDIO_PACKED_S16=$(S16_ARM) -DDUKEMP_TEST_AV_PACK=$(DUKEMP_TEST_AV_PACK) -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics
CXXFLAGS += -isystem $(XIPH_DEPS)/libogg-1.1.3/include -isystem $(XIPH_DEPS)/libvorbis-1.2.0/include
LDFLAGS += $(ALLOCATOR_OBJ) $(ATOMIC_OBJ) $(DEVICE_OBJS) -opt:noref -opt:noicf -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
main.exe: $(XIPH_LIB)
MAKE
make -C "$out" -j4
python3 -I "$R/tools/prepare_xbox_allocator.py" --map "$out/main.map"
python3 -I "$R/tools/prepare_xbox_sdl_atomic_owner.py" --map "$out/main.map"
if [ "$mode" = device ]; then
    python3 -I "$R/tools/verify_xbox_sdl_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/audio/SDL_audio.obj" "$out/src/xbox_sdl_audio_trace.obj" "$out/main.map"
    python3 -I "$R/tools/verify_xbox_hal_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/hal/audio.obj" "$out/src/xbox_hal_audio.obj" "$out/main.map"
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
    if [v[-1] for v in rows if len(v)>=4 and v[1]==symbol]!=["xbox_sdl_driver_trace.obj"]:
        raise SystemExit("wrong SDL driver owner "+symbol)
if any(v and v[-1] in ("nxdk_hal:audio.obj","SDL2:SDL_xboxaudio.obj","xbox_hal_audio_trace.obj") for v in rows):
    raise SystemExit("unexpected baseline or trace HAL owner")
print("PASS clean analog HAL and actual SDL driver metadata owner")
PY
    grep -iE 'duke_app_mix_sustain|duke_sdl_audio_device_trace|duke_xbox_mix_thread_receipt' "$out/main.map"
else
    grep -iE 'duke_mixer_stack_probe|duke_xbox_mix_thread_receipt' "$out/main.map"
fi
sha256sum "$out/src/sdl_sound.cpp" "$out/bin/default.xbe" "$out/duke-packed-app.iso"
printf 'Build only: %s arm %s, no game/media execution.\n' "$5" "$S16_ARM"
