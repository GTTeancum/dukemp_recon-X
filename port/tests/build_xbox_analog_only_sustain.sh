#!/bin/sh
# Build the ordinary clean audio owner with the sustained synthetic test fixture.
# No game files, audio media, or native launch.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK LLVM_BIN composite|hdtv NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
case "$3" in composite) DUKEMP_TEST_AV_PACK=1 ;; hdtv) DUKEMP_TEST_AV_PACK=4 ;; *) exit 2 ;; esac
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR DUKEMP_TEST_AV_PACK
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$root/port/tests/xbox_analog_only_sustain_probe.cpp" "$out/src/main.cpp"
python3 -I "$root/port/tools/prepare_xbox_hal_audio.py" "$NXDK_DIR" "$out/generated_hal.c"
python3 -I "$root/port/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/generated"
HAL_OBJ="$out/src/xbox_hal_audio.obj"
SDL_DRIVER_TRACE_OBJ="$out/src/xbox_sdl_driver_trace.obj"
nxdk-cc -std=gnu11 -O2 -fno-addrsig -c -o "$HAL_OBJ" "$out/generated_hal.c"
nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$SDL_DRIVER_TRACE_OBJ" "$out/generated/xbox_sdl_driver_trace.c"
export HAL_OBJ SDL_DRIVER_TRACE_OBJ
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ analog\ only\ sustained
GEN_XISO = duke-analog-only-sustain.iso
SRCS = $(CURDIR)/src/main.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_TEST_AV_PACK=$(DUKEMP_TEST_AV_PACK)
LDFLAGS += $(HAL_OBJ) $(SDL_DRIVER_TRACE_OBJ) -opt:noref -opt:noicf -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
make -C "$out" -j4
python3 -I "$root/port/tools/verify_xbox_hal_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/hal/audio.obj" "$HAL_OBJ" "$out/main.map"
python3 - "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox/SDL_xboxaudio.obj" "$SDL_DRIVER_TRACE_OBJ" "$out/main.map" <<'PY'
import pathlib,subprocess,sys
nm,base,new,mapfile=sys.argv[1:]
def defs(path):
    return {v[2] for line in subprocess.check_output([nm,"-g","--defined-only",path],text=True).splitlines()
            if len(v:=line.split())==3 and v[1] in ("T","B","D")}
expected=defs(base)
extra="_duke_sdl_audio_device_trace"
if len(expected)!=1 or defs(new)!=expected|{extra}: raise SystemExit("unexpected SDL driver exports")
rows=[x.split() for x in pathlib.Path(mapfile).read_text().splitlines()]
for symbol in expected|{extra}:
    hits=[v[-1] for v in rows if len(v)>=4 and v[1]==symbol]
    if hits!=["xbox_sdl_driver_trace.obj"]: raise SystemExit(f"wrong SDL owner {symbol}: {hits}")
if any(v and v[-1] in ("nxdk_hal:audio.obj","SDL2:SDL_xboxaudio.obj","xbox_hal_audio_trace.obj") for v in rows):
    raise SystemExit("unexpected baseline or trace HAL owner")
print("PASS clean HAL and actual SDL driver metadata owner")
PY
sha256sum "$out/generated_hal.c" "$out/bin/default.xbe" "$out/duke-analog-only-sustain.iso"
grep -iE 'duke_standard_av_sustain_receipt|g_standard_av_sustain_receipt|duke_sdl_audio_device_trace' "$out/main.map"
printf 'Build only: require native %s adapter %s and both genuine sustained cycles.\n' "$3" "$DUKEMP_TEST_AV_PACK"
