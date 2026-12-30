#!/bin/sh
# Actual standard-AV endpoint fixture, no game or media assets.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
python3 -I "$root/port/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/lifecycle"
python3 -I "$root/port/tests/prepare_xbox_standard_av_probe.py" "$out/lifecycle/xbox_hal_audio_trace.c" "$root/port/tests/xbox_sdl2_audio_probe.cpp" "$out/generated"
cp "$out/generated/xbox_standard_av_probe.cpp" "$out/src/main.cpp"
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
HAL_TRACE_OBJ="$out/src/xbox_hal_audio_analog_trace.obj"
SDL_DRIVER_TRACE_OBJ="$out/src/xbox_sdl_driver_trace.obj"
nxdk-cc -std=gnu11 -c -o "$HAL_TRACE_OBJ" "$out/generated/xbox_hal_audio_analog_trace.c"
nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$SDL_DRIVER_TRACE_OBJ" "$out/lifecycle/xbox_sdl_driver_trace.c"
export HAL_TRACE_OBJ SDL_DRIVER_TRACE_OBJ
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ standard\ AV\ trace
GEN_XISO = duke-standard-av-probe.iso
SRCS = $(CURDIR)/src/main.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $(HAL_TRACE_OBJ) $(SDL_DRIVER_TRACE_OBJ) -opt:noref -opt:noicf -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
make -C "$out" -j4
python3 - "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/hal/audio.obj" "$HAL_TRACE_OBJ" "$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox/SDL_xboxaudio.obj" "$SDL_DRIVER_TRACE_OBJ" "$out/main.map" <<'PY'
import sys,subprocess,pathlib
nm,basehal,newhal,basedriver,newdriver,mapfile=sys.argv[1:]
def defs(path):
    return {v[2] for x in subprocess.check_output([nm,'-g','--defined-only',path],text=True).splitlines() if len(v:=x.split())==3 and v[1] in ('T','B','D')}
for base,new,extra,owner,count in ((basehal,newhal,{'_duke_hal_audio_device_trace','_duke_hal_analog_route'},'xbox_hal_audio_analog_trace.obj',6),(basedriver,newdriver,{'_duke_sdl_audio_device_trace'},'xbox_sdl_driver_trace.obj',1)):
    expected=defs(base)
    assert len(expected)==count and defs(new)==expected|extra,(base,expected,defs(new))
    lines=pathlib.Path(mapfile).read_text().splitlines()
    for symbol in expected|extra:
        hits=[v[-1] for x in lines if len(v:=x.split())>=4 and v[1]==symbol]
        assert hits==[owner],(symbol,hits)
    assert not any(x.split() and x.split()[-1] in ('nxdk_hal:audio.obj','SDL2:SDL_xboxaudio.obj') for x in lines)
print('PASS actual HAL + SDL original symbol owners and trace metadata')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-standard-av-probe.iso"
grep -iE 'duke_sdl2_audio_probe|duke_hal_audio_device_trace|duke_sdl_audio_device_trace|duke_hal_analog_route|duke_standard_av_probe' "$out/main.map"
