#!/bin/sh
# Build game-free synthetic WAV-only application/admission lifecycle fixture.
# No encoded fixture input; the unchanged pinned archive is link-only.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK XIPH_PARENT LLVM_BIN BASELINE_LINK_LIB NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
XIPH_DEPS=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
XIPH_LIB=$(CDPATH= cd -- "$(dirname -- "$4")" && pwd)/$(basename -- "$4")
"$LLVM_BIN/clang" --version | grep -Fx 'clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)' >/dev/null
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libogg-1.1.3" rev-parse HEAD)" = 3daf430dd4186a450caaaa8bd19b3ef2942cfe40 ] || exit 3
[ "$(git -C "$XIPH_DEPS/libvorbis-1.2.0" rev-parse HEAD)" = aa7deae7d778550e5e9e16d6318c72a1f5f42a99 ] || exit 3
[ "$(git -C "$NXDK_DIR/lib/sdl/SDL2" rev-parse HEAD)" = 6e358f7ae77c2df55541cf63a6b1c878764ee1f5 ] || exit 3
[ -f "$XIPH_LIB" ] && [ "$("$LLVM_BIN/llvm-ar" t "$XIPH_LIB" | wc -l)" -eq 23 ] || exit 3
[ ! -e "$5" ] || exit 2
mkdir -p "$5/src"
out=$(CDPATH= cd -- "$5" && pwd)
export NXDK_DIR XIPH_DEPS XIPH_LIB LLVM_BIN PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
fixture="$root/port/tests/xbox_wav_admission_lifecycle.cpp"
printf '%s  %s\n' 'a2a976a0b3f624bcf7ded8ba1198b0d73f10061d23ea8045c98733a0d745780b' "$fixture" | sha256sum -c -
printf '%s  %s\n' '0c88d3d9d3882cc0108ad3be94310d02665e8dc2073a58163abb0ab3d1b0bcd0' "$root/port/platform/sdl_sound.cpp" | sha256sum -c -
cp "$fixture" "$out/src/main.cpp"
for name in xbox_sdl2_audio.h xbox_audio_receipt.h xbox_audio_threads.h xbox_audio_cache_split.h xbox_optional.cpp port.h xbox_sdl_audio_thread_trace.h xbox_sdl_audio_thread_trace.cpp xbox_audio_admission.h; do
 cp "$root/port/platform/$name" "$out/src/"
done
python3 -I "$root/port/tools/prepare_xbox_app_stack_candidate.py" "$root/port/platform/sdl_sound.cpp" "$out/app128.cpp"
printf '%s  %s\n' '7ebed2d5421d8deacbf34046baaa740b92659bb462b588e5e9c8419da5893edf' "$out/app128.cpp" | sha256sum -c -
python3 -I "$root/port/tools/prepare_xbox_audio_admission.py" "$out/app128.cpp" "$out/src/sdl_sound.cpp"
printf '%s  %s\n' '96cbcdbc99f278612b7c5a2f6648075055750c26b86cd9a09d5a88766773b828' "$out/src/sdl_sound.cpp" | sha256sum -c -
printf '%s  %s\n' '1a478d75f3f875ba5a54460c8ef5f28cf8f1edeef1e7eb6842f3539b3e99da2a' "$out/src/xbox_audio_admission.h" | sha256sum -c -
printf '%s  %s\n' '01f1d19a479b7b6dbe60aaf15a10ab638873da872af9422527e0c9aa0f16987a' "$root/port/tests/xbox_audio_admission_smoke.cpp" | sha256sum -c -
printf '%s  %s\n' 'c317ce80b5db4addd1c5f9c19238fcf812c32daa54945935617c29cbfafbc39b' "$out/src/xbox_sdl_audio_thread_trace.cpp" | sha256sum -c -
printf '%s  %s\n' '512ef08f29aa818a0a80f02c8ce1654b731e63ec0aa07e7a3ac02c5883ec70e2' "$out/src/xbox_sdl_audio_thread_trace.h" | sha256sum -c -
# Independently test synthetic metadata recorder, without constructing a device.
for opt in O0 O2; do
 "$LLVM_BIN/clang++" -std=c++17 -"$opt" -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-trap=undefined -I"$out/src" -emit-llvm -c "$root/port/tests/xbox_audio_admission_smoke.cpp" -o "$out/host-$opt.bc"
 "$LLVM_BIN/lli" "$out/host-$opt.bc" > "$out/host-$opt.log"
 grep -Fx 'PASS 55 exact admission-record checks (metadata only)' "$out/host-$opt.log"
done
# Same virtual input name for all three compilations, no private path identity
# change. This preflight verifies the *fixture* flags, in addition to the prior
# independently verified exact OFF normal-game object.
for mode in baseline off on; do
 input="$out/src/sdl_sound.cpp"; enable=0
 if [ "$mode" = baseline ]; then input="$out/app128.cpp"; fi
 if [ "$mode" = on ]; then enable=1; fi
 nxdk-cxx -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses \
  -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_DIAGNOSTIC=1 -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1 -DDUKEMP_XBOX_AUDIO_ADMISSION_MEASURE="$enable" \
  -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-addrsig \
  -I"$out/src" -I"$NXDK_DIR/lib/sdl/SDL2/include" -isystem "$XIPH_DEPS/libogg-1.1.3/include" -isystem "$XIPH_DEPS/libvorbis-1.2.0/include" \
  -c -x c++ - -o "$out/pre-$mode.obj" < "$input"
done
python3 -I - "$LLVM_BIN/llvm-nm" "$out" <<'PY'
import pathlib,subprocess,sys
nm,o=sys.argv[1],pathlib.Path(sys.argv[2])
def data(name):
    b=bytearray((o/f'pre-{name}.obj').read_bytes())
    if b[:2]!=b'\x4c\x01':raise SystemExit('not i386 COFF')
    b[4:8]=b'\0'*4
    return bytes(b)
def symbols(name,*flags):
    lines=subprocess.check_output([nm,'--format=posix',*flags,str(o/f'pre-{name}.obj')],text=True).splitlines()
    return sorted(tuple(x.split()[:2]) for x in lines if x.strip())
if data('baseline')!=data('off'):raise SystemExit('fixture OFF bytes differ')
if symbols('off','--undefined-only')!=symbols('on','--undefined-only'):raise SystemExit('fixture admission imports changed')
a=symbols('off','--extern-only','--defined-only')
b=symbols('on','--extern-only','--defined-only')
if sorted(a+[('_duke_xbox_audio_admission_receipt','D')])!=b:raise SystemExit('fixture admission exports changed')
print('PASS strict fixture COFF: OFF exact excluding timestamp, ON sole receipt, imports exact')
PY
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/src/xbox_pdclib_malloc.obj"
python3 -I "$root/port/tools/prepare_xbox_sdl_atomic_owner.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$out/src/xbox_sdl_atomic.obj"
python3 -I "$root/port/tools/prepare_xbox_hal_audio.py" "$NXDK_DIR" "$out/generated_hal.c"
nxdk-cc -std=gnu11 -O2 -fno-addrsig -c -o "$out/src/xbox_hal_audio.obj" "$out/generated_hal.c"
python3 -I "$root/port/tests/prepare_xbox_audio_device_trace.py" "$NXDK_DIR" "$out/generated"
nxdk-cc -std=gnu11 -I"$NXDK_DIR/lib/sdl/SDL2/include" -I"$NXDK_DIR/lib/sdl/SDL2/src/audio/xbox" -c -o "$out/src/xbox_sdl_driver_trace.obj" "$out/generated/xbox_sdl_driver_trace.c"
python3 -I "$root/port/tools/prepare_xbox_sdl_audio_trace.py" "$NXDK_DIR" "$out/src/xbox_sdl_audio_trace.c" stack-trace
printf '%s  %s\n' 'b4f03c36cc9a55ffab830d09d4f6ed308ef2958f1907ce52a5b9faa03411aaba' "$out/src/xbox_sdl_audio_trace.c" | sha256sum -c -
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ WAV\ admission\ lifecycle
GEN_XISO = duke-wav-admission.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/sdl_sound.cpp $(CURDIR)/src/xbox_optional.cpp $(CURDIR)/src/xbox_sdl_audio_thread_trace.cpp $(CURDIR)/src/xbox_sdl_audio_trace.c
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1 -DDUKEMP_XBOX_AUDIO_DIAGNOSTIC=1 -DDUKEMP_XBOX_AUDIO_ADMISSION_MEASURE=1 -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-addrsig
CXXFLAGS += -isystem $(XIPH_DEPS)/libogg-1.1.3/include -isystem $(XIPH_DEPS)/libvorbis-1.2.0/include
$(CURDIR)/src/xbox_sdl_audio_trace.obj: CFLAGS := -I$(NXDK_DIR)/lib/sdl/SDL2/src/audio
LDFLAGS += $(CURDIR)/src/xbox_pdclib_malloc.obj $(CURDIR)/src/xbox_sdl_atomic.obj $(CURDIR)/src/xbox_hal_audio.obj $(CURDIR)/src/xbox_sdl_driver_trace.obj -opt:noref -opt:noicf -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
main.exe: $(XIPH_LIB)
MAKE
make -C "$out" -j4
python3 -I - "$LLVM_BIN/llvm-nm" "$out" <<'PY'
import pathlib,subprocess,sys
nm,o=sys.argv[1],pathlib.Path(sys.argv[2])
def syms(p,*flags):
    data=subprocess.check_output([nm,'--format=posix',*flags,str(p)],text=True)
    return sorted(tuple(x.split()[:2]) for x in data.splitlines() if x.strip())
for flags in [('--undefined-only',),('--extern-only','--defined-only')]:
    if syms(o/'pre-on.obj',*flags)!=syms(o/'src/sdl_sound.obj',*flags):
        raise SystemExit('actual fixture audio link input changed imports/public definitions')
print('PASS actual fixture audio link input agrees with strict preflight')
PY
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
python3 -I "$root/port/tools/prepare_xbox_sdl_atomic_owner.py" --map "$out/main.map"
python3 -I "$root/port/tools/verify_xbox_hal_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/hal/audio.obj" "$out/src/xbox_hal_audio.obj" "$out/main.map"
python3 -I "$root/port/tools/verify_xbox_sdl_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/audio/SDL_audio.obj" "$out/src/xbox_sdl_audio_trace.obj" "$out/main.map"
python3 -I - "$out/main.map" <<'PY'
import pathlib,sys
rows=[x.split() for x in pathlib.Path(sys.argv[1]).read_text().splitlines()]
for name,owner in (('?port_sound_open@@YAPBDH@Z','sdl_sound.obj'),('?port_sound_new@@YAPAUport_sound_t@@PBXH@Z','sdl_sound.obj'),('?port_sound_close@@YAXXZ','sdl_sound.obj'),('_main','main.obj'),('_XBOXAUDIO_bootstrap','xbox_sdl_driver_trace.obj'),('_duke_sdl_audio_device_trace','xbox_sdl_driver_trace.obj'),('_duke_wav_audio_lifecycle_receipt','main.obj'),('_duke_xbox_audio_admission_receipt','sdl_sound.obj'),('_duke_xbox_audio_cache_split_receipt','sdl_sound.obj'),('_duke_xbox_sdl_audio_thread_receipt','xbox_sdl_audio_thread_trace.obj'),('_duke_xbox_mix_thread_receipt','sdl_sound.obj'),('_duke_xbox_decoder_thread_receipt','sdl_sound.obj')):
 hits=[v[-1] for v in rows if len(v)>=4 and v[1]==name]
 if hits!=[owner]:raise SystemExit(f'wrong owner {name}: {hits}')
if any(v and v[-1] in ('SDL2:SDL_xboxaudio.obj','xbox_hal_audio_trace.obj') for v in rows):
 raise SystemExit('unexpected baseline/trace owner')
print('PASS actual fixture/mixer/worker/device metadata owners')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-wav-admission.iso"
grep -E 'duke_wav_audio_lifecycle_receipt|duke_xbox_audio_admission_receipt|duke_xbox_audio_cache_split_receipt|duke_xbox_sdl_audio_thread_receipt|duke_sdl_audio_device_trace|duke_xbox_(mix|decoder)_thread_receipt' "$out/main.map"
