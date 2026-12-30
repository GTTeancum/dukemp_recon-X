#!/bin/sh
# Exact test-only standard endpoint lifecycle variants; no game or music assets.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT baseline|credit|descriptor|ring" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
mode="$4"
case "$mode" in baseline|credit|descriptor|ring) ;; *) exit 2;; esac
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
python3 -I "$root/port/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/lifecycle"
python3 -I "$root/port/tests/prepare_xbox_standard_av_probe.py" "$out/lifecycle/xbox_hal_audio_trace.c" "$root/port/tests/xbox_sdl2_audio_probe.cpp" "$out/analog"
hal="$out/analog/xbox_hal_audio_analog_trace.c"
if [ "$mode" != baseline ]; then
    python3 -I "$root/port/tests/prepare_xbox_hal_credit_probe.py" "$hal" "$out/credit.c"
    hal="$out/credit.c"
fi
if [ "$mode" = descriptor ] || [ "$mode" = ring ]; then
    python3 -I "$root/port/tests/prepare_xbox_hal_descriptor_trace.py" "$hal" "$out/descriptor.c"
    hal="$out/descriptor.c"
fi
if [ "$mode" = ring ]; then
    python3 -I "$root/port/tests/prepare_xbox_hal_analog_ring_probe.py" "$hal" "$out/ring.c"
    hal="$out/ring.c"
fi
cp "$root/port/tests/xbox_standard_av_sustain_probe.cpp" "$out/src/main.cpp"
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
HAL_TRACE_OBJ="$out/src/xbox_hal_trace.obj"
SDL_DRIVER_TRACE_OBJ="$out/src/xbox_sdl_driver_trace.obj"
nxdk-cc -std=gnu11 -c -o "$HAL_TRACE_OBJ" "$hal"
nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$SDL_DRIVER_TRACE_OBJ" "$out/lifecycle/xbox_sdl_driver_trace.c"
export HAL_TRACE_OBJ SDL_DRIVER_TRACE_OBJ
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ standard\ AV\ sustained
GEN_XISO = duke-standard-av-sustain.iso
SRCS = $(CURDIR)/src/main.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $(HAL_TRACE_OBJ) $(SDL_DRIVER_TRACE_OBJ) -opt:noref -opt:noicf -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
make -C "$out" -j4
python3 - "$out/main.map" "$mode" <<'PY'
import sys,pathlib
lines=pathlib.Path(sys.argv[1]).read_text().splitlines()
mode=sys.argv[2]
hal={'_XAudioInit','_XAudioPlay','_XAudioPause','_XAudioProvideSamples','_XDumpAudioStatus','_ac97Device','_duke_hal_audio_device_trace','_duke_hal_analog_route'}
if mode!='baseline':hal.add('_duke_hal_completion_credit')
if mode in ('descriptor','ring'):hal.add('_duke_hal_descriptor_trace')
if mode=='ring':hal.add('_duke_hal_analog_ring')
for syms,owner in ((hal,'xbox_hal_trace.obj'),({'_XBOXAUDIO_bootstrap','_duke_sdl_audio_device_trace'},'xbox_sdl_driver_trace.obj')):
    for sym in syms:
        hits=[x.split()[-1] for x in lines if len(x.split())>=4 and x.split()[1]==sym]
        assert hits==[owner],(sym,hits)
print('PASS actual exclusive HAL and SDL owners')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-standard-av-sustain.iso"
grep -iE 'duke_hal_|duke_sdl_audio_device_trace|g_standard_av_sustain_receipt' "$out/main.map" | grep -E 'receipt|trace|route|credit|ring'
