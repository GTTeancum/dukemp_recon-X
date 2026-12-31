#!/bin/sh
# Build the ordinary clean audio owner or explicit WC-fence A/B test variant.
# No game files, audio media, or native launch.
set -eu
case "$#" in 4|5) ;; *) echo "usage: $0 NXDK LLVM_BIN composite|hdtv NEW_OUT [baseline|fence]" >&2; exit 2 ;; esac
mode=${5-baseline}
case "$mode" in baseline|fence) ;; *) echo "invalid audio fence variant" >&2; exit 2 ;; esac
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
case "$3" in composite) DUKEMP_TEST_AV_PACK=1 ;; hdtv) DUKEMP_TEST_AV_PACK=4 ;; *) exit 2 ;; esac
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR DUKEMP_TEST_AV_PACK
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
fixture="$root/port/tests/xbox_analog_cadence_probe.cpp"
printf '%s  %s\n' '8e1a89829e946eac9fdbbca31df2051fd0e50a31d70c87fc26a8a3c22b93de6e' "$fixture" | sha256sum -c -
cp "$fixture" "$out/src/main.cpp"
python3 -I "$root/port/tools/prepare_xbox_hal_audio.py" "$NXDK_DIR" "$out/generated_hal.c"
python3 -I - "$out/generated_hal.c" "$mode" <<'PY'
import hashlib,pathlib,sys
p=pathlib.Path(sys.argv[1]);mode=sys.argv[2]
s=p.read_bytes()
old="b0cbc5df7f6fe1628f98dda04429f630802e5c09891d028b8469f7b93d9659d9"
new="340a3deb2ef82c84d08c8439cd3684e94dabe1a2e3669115fd15e5988b9d485c"
if hashlib.sha256(s).hexdigest()!=old:raise SystemExit("unexpected clean HAL")
if mode=="fence":
    anchor=b'\tstruct duke_hal_submit_context c={'
    if s.count(anchor)!=1:raise SystemExit("unexpected WC handoff anchor")
    s=s.replace(anchor,b'\t__asm__ __volatile__("sfence" ::: "memory");\n'+anchor)
    if hashlib.sha256(s).hexdigest()!=new:raise SystemExit("unexpected WC source")
    p.write_bytes(s) # explicitly new private build directory, never SDK checkout
elif mode!="baseline":raise SystemExit("invalid variant")
print("verified",mode,hashlib.sha256(s).hexdigest())
PY
python3 -I "$root/port/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/generated"
HAL_OBJ="$out/src/xbox_hal_audio.obj"
SDL_DRIVER_TRACE_OBJ="$out/src/xbox_sdl_driver_trace.obj"
nxdk-cc -std=gnu11 -O2 -fno-addrsig -c -o "$HAL_OBJ" "$out/generated_hal.c"
nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$SDL_DRIVER_TRACE_OBJ" "$out/generated/xbox_sdl_driver_trace.c"
export HAL_OBJ SDL_DRIVER_TRACE_OBJ
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ analog\ cadence
GEN_XISO = duke-analog-cadence.iso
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
sha256sum "$out/generated_hal.c" "$out/bin/default.xbe" "$out/duke-analog-cadence.iso"
grep -iE 'duke_analog_cadence_receipt|duke_sdl_audio_device_trace' "$out/main.map"
printf 'Build only: %s; require native %s adapter %s and two genuine cadence cycles.\n' "$mode" "$3" "$DUKEMP_TEST_AV_PACK"
