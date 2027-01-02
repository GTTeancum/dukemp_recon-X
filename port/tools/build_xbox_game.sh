#!/usr/bin/env bash
# Normal source entry and modules. No game data is packaged by this script.
set -euo pipefail
if (($# != 2)); then
    echo "usage: NXDK_DIR=... LLVM_BIN=... PBGL_DIR=... XIPH_DEPS=... XIPH_LIB=... bash build_xbox_game.sh /absolute/core /new/private/output" >&2
    exit 2
fi
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
: "${PBGL_DIR:?set PBGL_DIR}"
: "${XIPH_DEPS:?set XIPH_DEPS containing the pinned libogg and libvorbis}"
: "${XIPH_LIB:?set XIPH_LIB to native COFF Xiph build}"
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
PBGL_DIR="$(cd "$PBGL_DIR" && pwd)"
XIPH_DEPS="$(cd "$XIPH_DEPS" && pwd)"
XIPH_LIB="$(realpath "$XIPH_LIB")"
test "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9
test "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548
test "$(git -C "$XIPH_DEPS/libogg-1.1.3" rev-parse HEAD)" = 3daf430dd4186a450caaaa8bd19b3ef2942cfe40
test "$(git -C "$XIPH_DEPS/libvorbis-1.2.0" rev-parse HEAD)" = aa7deae7d778550e5e9e16d6318c72a1f5f42a99
test -f "$XIPH_LIB"
export NXDK_DIR PBGL_DIR XIPH_DEPS XIPH_LIB PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
B="$(cd "$1" && pwd)"
grep -qx 'DUKEMP_XBOX_CORE_ONLY:BOOL=ON' "$B/CMakeCache.txt"
grep -qx 'DUKEMP_GRANNY_ALLOC_TEST:BOOL=OFF' "$B/CMakeCache.txt"
grep -qx 'DUKEMP_XBOX_GRANNY_NOEXCEPT:BOOL=ON' "$B/CMakeCache.txt"
modules=(client ds8 duke_base gl input loaders p3shared pmd prism3d psm skmod granny)
archives=()
for m in "${modules[@]}"; do test -f "$B/modules/$m.a"; archives+=("-wholearchive:$B/modules/$m.a"); done
for f in "$B/CMakeFiles/xbox_core_table.dir/modules_table.cpp.obj" "$B/CMakeFiles/xbox_core_table.dir/engine/modules.cpp.obj" "$B/CMakeFiles/xbox_core_numeric.dir/platform/xbox_numeric.c.obj" "$B/CMakeFiles/xbox_core_calendar.dir/platform/xbox_calendar.c.obj"; do test -f "$f"; done
source_cache_math_owner=""
if grep -qx 'DUKEMP_XBOX_SOURCE_CACHE_MATH_O2:BOOL=ON' "$B/CMakeCache.txt"; then
    grep -qx 'DUKEMP_XBOX_SOURCE_TEXTURE_CACHE:BOOL=ON' "$B/CMakeCache.txt"
    grep -qx 'DUKEMP_XBOX_SOURCE_SMALL_STORAGE:BOOL=ON' "$B/CMakeCache.txt"
    source_cache_math_owner="$B/CMakeFiles/xbox_core_cache_math.dir/platform/xbox_source_cache_math.cpp.obj"
    test -f "$source_cache_math_owner"
fi
# Do not link any test-only Granny instrumentation or unresolved test hooks.
if "$LLVM_BIN/llvm-nm" -u "$B/modules/granny.a" | grep -q 'port_granny_test_'; then echo "instrumented Granny is forbidden in game build" >&2; exit 3; fi
test ! -e "$2"
mkdir -p "$2/src"
O="$(cd "$2" && pwd)"
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
names=(xbox_main xbox_files xbox_fd xbox_memory xbox_system xbox_optional store sort xbox_pbgl_display xbox_pbgl_compat xbox_window xbox_gamepad sdl_sound xbox_runtime_receipts)
dxt_flag=""
if grep -qx 'DUKEMP_XBOX_DXT_TEXTURES:BOOL=ON' "$B/CMakeCache.txt"; then
    names+=(xbox_dxt_codec)
    dxt_flag="-DDUKEMP_XBOX_DXT_TEXTURES=1"
    cp "$R/platform/xbox_dxt_codec.h" "$R/platform/xbox_pbgl_dxt.h" "$R/third_party/stb_dxt.h" "$O/src/"
fi
if [[ -n "${DUKEMP_XBOX_DXT_OPACITY_MEASURE:-}" ]]; then
    [[ "$DUKEMP_XBOX_DXT_OPACITY_MEASURE" == 1 && -n "$dxt_flag" ]] || { echo "opacity measurement requires DXT" >&2; exit 2; }
    cp "$R/platform/xbox_dxt_opacity_math.h" "$R/platform/xbox_dxt_opacity_observer.inc" "$O/src/"
    dxt_flag="$dxt_flag -DDUKEMP_XBOX_DXT_OPACITY_MEASURE=1"
fi
if grep -qx 'DUKEMP_XBOX_LAZY_IMMEDIATE:BOOL=ON' "$B/CMakeCache.txt" || grep -qx 'DUKEMP_XBOX_LAZY_FRAME_CACHE:BOOL=ON' "$B/CMakeCache.txt"; then
    names+=(xbox_lazy_scratch)
fi
if grep -qx 'DUKEMP_XBOX_LAZY_LIGHTMAP:BOOL=ON' "$B/CMakeCache.txt"; then
    names+=(xbox_lightmap)
fi
hid_flag=""
hid_make=""
if [[ -n "${DUKEMP_XBOX_USB_KEYBOARD:-}" ]]; then
    [[ "$DUKEMP_XBOX_USB_KEYBOARD" == 1 ]] || { echo "invalid USB keyboard opt-in" >&2; exit 2; }
    names+=(xbox_keyboard)
    cp "$R/platform/xbox_keyboard.h" "$O/src/"
    hid_flag="-DDUKEMP_XBOX_USB_KEYBOARD=1"
    hid_make="NXDK_USB_ENABLE_HID = y"
fi
# Independent qualified USB HID scheduling owner; original SDK is default.
usb_interval_owners=""
if [[ -n "${DUKEMP_XBOX_USB_STABLE_POLL:-}" ]]; then
    [[ "$DUKEMP_XBOX_USB_STABLE_POLL" == 1 && "${DUKEMP_XBOX_USB_KEYBOARD:-}" == 1 ]] || { echo "stable USB poll requires native keyboard opt-in" >&2; exit 2; }
    python3 -I "$R/tools/prepare_xbox_usb_interval.py" "$NXDK_DIR" "$R/platform/xbox_usb_interval.h" "$O/usb_interval"
    printf '%s  %s\n' '7d6300cefef7b23b0d6dec44c6156f81fbeb6969e0f2d19d5933241deab50a57' "$O/usb_interval/hid_core.c" | sha256sum -c -
    printf '%s  %s\n' '69355d1fb0dbdab3c397c73f50436d4aedcc36a304bb807166ebee4f3b2dc8ad' "$O/usb_interval/ohci.c" | sha256sum -c -
    usb="$NXDK_DIR/lib/usb/libusbohci"
    usbx="$NXDK_DIR/lib/usb/libusbohci_xbox"
    nxdk-cc -std=gnu11 -O2 -fno-addrsig -I"$usb/inc" -I"$usbx" '-DUSBH_USE_EXTERNAL_CONFIG="usbh_config_xbox.h"' -c -o "$O/src/xbox_hid_interval.obj" "$O/usb_interval/hid_core.c"
    nxdk-cc -std=gnu11 -O2 -fno-addrsig -I"$usb/inc" -I"$usbx" '-DUSBH_USE_EXTERNAL_CONFIG="usbh_config_xbox.h"' -c -o "$O/src/xbox_ohci_interval.obj" "$O/usb_interval/ohci.c"
    usb_interval_owners="$O/src/xbox_hid_interval.obj $O/src/xbox_ohci_interval.obj"
fi
sdl_y_owner=""
case "${DUKEMP_XBOX_SDL_Y_COMPARE:-0}" in
    0) ;;
    1) bash "$R/tools/build_xbox_sdl_y_owner.sh" "$NXDK_DIR" "$LLVM_BIN" "$O/sdl_y"; sdl_y_owner="$O/sdl_y/xbox_sdl_y_compare.obj" ;;
    *) echo "invalid SDL joystick Y opt-in" >&2; exit 2 ;;
esac
audio_trace_flag=""
if [[ -n "${DUKEMP_XBOX_AUDIO_QUEUE_TRACE:-}" ]]; then
    [[ "$DUKEMP_XBOX_AUDIO_QUEUE_TRACE" == 1 ]] || { echo "invalid audio queue trace" >&2; exit 2; }
    audio_trace_flag="-DDUKEMP_XBOX_AUDIO_QUEUE_TRACE=1"
fi
if [[ -n "${DUKEMP_XBOX_AUDIO_THREAD_TRACE:-}" ]]; then
    [[ "$DUKEMP_XBOX_AUDIO_THREAD_TRACE" == 1 ]] || { echo "invalid optional audio thread trace" >&2; exit 2; }
    cp "$R/platform/xbox_audio_threads.h" "$R/platform/xbox_audio_cache_split.h" "$O/src/"
    audio_trace_flag="$audio_trace_flag -DDUKEMP_XBOX_AUDIO_THREAD_TRACE=1"
fi
if [[ -n "${DUKEMP_XBOX_AUDIO_STREAM_MEASURE:-}" ]]; then
    [[ "$DUKEMP_XBOX_AUDIO_STREAM_MEASURE" == 1 && "${DUKEMP_XBOX_AUDIO_THREAD_TRACE:-}" == 1 ]] || { echo "stream source measurement requires audio thread trace" >&2; exit 2; }
    cp "$R/platform/xbox_audio_stream_sources.inc" "$O/src/"
    audio_trace_flag="$audio_trace_flag -DDUKEMP_XBOX_AUDIO_STREAM_MEASURE=1"
fi
if [[ -n "${DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M:-}" ]]; then
    [[ "$DUKEMP_XBOX_AUDIO_LOOP_STREAM_1M" == 1 ]] || { echo "invalid native loop stream budget" >&2; exit 2; }
    audio_trace_flag="$audio_trace_flag -DDUKEMP_XBOX_AUDIO_LOOP_STREAM_1M=1"
fi
if [[ -n "${DUKEMP_XBOX_AUDIO_DECODE_DEPTH:-}" ]]; then
    [[ "$DUKEMP_XBOX_AUDIO_DECODE_DEPTH" == 1 && "${DUKEMP_XBOX_AUDIO_THREAD_TRACE:-}" == 1 ]] || { echo "decode depth measurement requires audio thread trace" >&2; exit 2; }
    cp "$R/platform/xbox_audio_decode_depth.inc" "$O/src/"
    audio_trace_flag="$audio_trace_flag -DDUKEMP_XBOX_AUDIO_DECODE_DEPTH=1"
fi
# Use the qualified app-only playback stack owner in every normal target build.
# Optional SDK metadata tracing remains independent and keeps its prior opt-in.
sdk_audio_mode=stack
if [[ -n "${DUKEMP_XBOX_SDL_AUDIO_THREAD_TRACE:-}" ]]; then
    [[ "$DUKEMP_XBOX_SDL_AUDIO_THREAD_TRACE" == 1 ]] || { echo "invalid optional SDK playback trace" >&2; exit 2; }
    names+=(xbox_sdl_audio_thread_trace)
    cp "$R/platform/xbox_sdl_audio_thread_trace.h" "$O/src/"
    sdk_audio_mode=stack-trace
fi
python3 -I "$R/tools/prepare_xbox_sdl_audio_trace.py" "$NXDK_DIR" "$O/src/xbox_sdl_audio_trace.c" "$sdk_audio_mode"
sdk_audio_trace_rule="$O/src/xbox_sdl_audio_trace.obj: CFLAGS := -I$NXDK_DIR/lib/sdl/SDL2/src/audio"
if grep -qx 'DUKEMP_XBOX_SOURCE_DRAW_MEASURE:BOOL=ON' "$B/CMakeCache.txt"; then
    names+=(xbox_source_draw_mark)
fi
sources=()
for f in "${names[@]}"; do cp "$R/platform/$f.cpp" "$O/src/"; sources+=("$O/src/$f.cpp"); done
# Independent opt-in app playback stack candidate; all other SDK, decoder
# and primary stack owners remain unchanged. Keep default prior selector.
if [[ -n "${DUKEMP_XBOX_APP_STACK_KIB:-}" ]]; then
    [[ "$DUKEMP_XBOX_APP_STACK_KIB" == 128 ]] || { echo "invalid app stack candidate" >&2; exit 2; }
    rm "$O/src/sdl_sound.cpp"
    python3 -I "$R/tools/prepare_xbox_app_stack_candidate.py" "$R/platform/sdl_sound.cpp" "$O/src/sdl_sound.cpp"
fi
source_sound_cache_flag=""
if grep -qx 'DUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE:BOOL=ON' "$B/CMakeCache.txt"; then
    python3 -I "$R/tools/prepare_xbox_source_sound_cache.py" "$O/src/sdl_sound.cpp" "$O/src/sdl_sound_source_cache.cpp"
    mv "$O/src/sdl_sound_source_cache.cpp" "$O/src/sdl_sound.cpp"
    source_sound_cache_flag="-DDUKEMP_XBOX_SOURCE_SOUND_CACHE_MEASURE=1"
fi
if grep -qx 'DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM:BOOL=ON' "$B/CMakeCache.txt"; then
    [[ -n "$source_sound_cache_flag" ]] || { echo "source sound reclaim requires measurement" >&2; exit 2; }
    python3 -I "$R/tools/prepare_xbox_source_sound_reclaim.py" "$O/src/sdl_sound.cpp" "$O/src/sdl_sound_source_reclaim.cpp"
    mv "$O/src/sdl_sound_source_reclaim.cpp" "$O/src/sdl_sound.cpp"
    cp "$R/platform/xbox_audio_source_reclaim.inc" "$O/src/"
    source_sound_cache_flag="$source_sound_cache_flag -DDUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM=1"
fi
idle_cache_pressure_flag=""
if [[ -n "${DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE:-}" ]]; then
    [[ "$DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE" == 1 ]] || { echo "invalid idle decoded-cache pressure candidate" >&2; exit 2; }
    grep -qx 'DUKEMP_XBOX_SOURCE_SOUND_CACHE_RECLAIM:BOOL=ON' "$B/CMakeCache.txt"
    python3 -I "$R/tools/prepare_xbox_audio_idle_cache_pressure.py" "$O/src/sdl_sound.cpp" "$O/src/sdl_sound_idle_pressure.cpp"
    mv "$O/src/sdl_sound_idle_pressure.cpp" "$O/src/sdl_sound.cpp"
    cp "$R/platform/xbox_audio_idle_cache_pressure.inc" "$O/src/"
    idle_cache_pressure_flag="-DDUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE=1"
fi
if [[ -n "${DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE_TIGHT:-}" ]]; then
    [[ "$DUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE_TIGHT" == 1 && -n "$idle_cache_pressure_flag" ]] || { echo "tight pressure band requires explicit idle pressure candidate" >&2; exit 2; }
    idle_cache_pressure_flag="$idle_cache_pressure_flag -DDUKEMP_XBOX_AUDIO_IDLE_CACHE_PRESSURE_TIGHT=1"
fi
texture_meta_flag=""
if [[ -n "${DUKEMP_XBOX_GL1_TEXTURE_META:-}" ]]; then
    [[ "$DUKEMP_XBOX_GL1_TEXTURE_META" == 1 || "$DUKEMP_XBOX_GL1_TEXTURE_META" == 2 ]] || { echo "texture metadata mode must be 1 (shadow) or 2 (direct)" >&2; exit 2; }
    cp "$R/platform/xbox_gl1_texture_meta_lookup.inc" "$O/src/"
    texture_meta_flag="-DDUKEMP_XBOX_GL1_TEXTURE_META=$DUKEMP_XBOX_GL1_TEXTURE_META"
fi
sources+=("$O/src/xbox_sdl_audio_trace.c")
cp "$R/platform/"{port.h,xbox_files.h,xbox_fd.h,xbox_memory.h,xbox_system.h,xbox_paths.h,xbox_pbgl_display.h,xbox_pbgl_compat.h,xbox_gamepad.h,xbox_sdl2_audio.h,xbox_audio_receipt.h,xbox_runtime_receipts.h,xbox_gl1_resource_receipt.h,xbox_gl1_pixel_math.h} "$O/src/"
if [[ -n "${DUKEMP_XBOX_DIAGNOSTIC_MAP:-}" ]]; then
    [[ "$DUKEMP_XBOX_DIAGNOSTIC_MAP" =~ ^[a-z0-9_]{1,64}$ ]] || { echo "invalid explicit diagnostic map name" >&2; exit 2; }
    printf '#define DUKEMP_XBOX_DIAGNOSTIC_MAP "%s"\n' "$DUKEMP_XBOX_DIAGNOSTIC_MAP" > "$O/src/diagnostic_map.h"
    map_flag="-include $O/src/diagnostic_map.h"
else
    map_flag=""
fi
if [[ -n "${DUKEMP_XBOX_DIAGNOSTIC_NOSOUND:-}" ]]; then
    [[ "$DUKEMP_XBOX_DIAGNOSTIC_NOSOUND" == 1 ]] || { echo "invalid explicit no-sound diagnostic flag" >&2; exit 2; }
    map_flag="$map_flag -DDUKEMP_XBOX_DIAGNOSTIC_NOSOUND=1"
fi
python3 -I "$R/tools/prepare_xbox_printf.py" "$NXDK_DIR" "$O/src/xbox_pdclib_print.c"
python3 -I "$R/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$O/src/xbox_pdclib_malloc.obj"
# Explicit pinned PBGL texture owner, qualified by real sparse-close fixture.
# Preserve the dependency's original C flags, not the game's global -O2.
python3 -I "$R/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$O/src/texture.c"
nxdk-cc -I"$PBGL_DIR/include" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 \
    -c -o "$O/src/pbgl_texture_baseline.obj" "$PBGL_DIR/src/texture.c"
metadata_step="${DUKEMP_XBOX_PBGL_METADATA_STEP:-}"
mip_mode=${DUKEMP_XBOX_COMPACT_MIP_METADATA:-0}
mip_vfs=()
case "$mip_mode" in 0|1) ;; *) echo 'invalid compact mip metadata opt-in' >&2; exit 2;; esac
if [[ -n "$metadata_step" && "$metadata_step" != 64 && "$metadata_step" != 256 ]]; then
    echo "invalid PBGL metadata step candidate" >&2; exit 2
fi
slab_mode=0
slab_verify=()
shared_stage_flag=""
if grep -qx 'DUKEMP_XBOX_SOURCE_SMALL_STORAGE:BOOL=ON' "$B/CMakeCache.txt"; then
    [[ "$metadata_step" == 64 ]] || { echo "small storage requires exact metadata64 owner" >&2; exit 2; }
    slab_mode=1
    slab_verify=(--slab)
fi
pbgl_cache_mode=0
pbgl_texture_owner="$O/src/xbox_pbgl_texture_lifetime.obj"
if grep -qx 'DUKEMP_XBOX_SOURCE_TEXTURE_CACHE:BOOL=ON' "$B/CMakeCache.txt"; then
    pbgl_cache_mode=1
    pbgl_texture_owner="$O/src/xbox_pbgl_texture_census.obj"
    python3 -I "$R/tests/prepare_xbox_pbgl_texture_census.py" "$O/src/texture.c" "$O/src/texture_census_base.c"
    python3 -I "$R/tests/prepare_xbox_pbgl_texture_owners.py" "$O/src/texture_census_base.c" "$O/src/texture_census.c"
    metadata_source="$O/src/texture_census.c"
    if [[ -n "$metadata_step" ]]; then
        python3 -I "$R/tools/prepare_xbox_pbgl_metadata_growth.py" "$metadata_source" census "$metadata_step" "$O/src/texture_metadata.c"
        metadata_source="$O/src/texture_metadata.c"
    fi
    if [[ "$slab_mode" == 1 ]]; then
        python3 -I "$R/tests/xbox_small_texture_storage/generate.py" "$metadata_source" "$O/src/texture_slab.c"
        metadata_source="$O/src/texture_slab.c"
        pbgl_texture_owner="$O/src/xbox_pbgl_texture_slab.obj"
        if [[ -n "${DUKEMP_XBOX_STAGE_SHARED_SLAB:-}" ]]; then
            [[ "$DUKEMP_XBOX_STAGE_SHARED_SLAB" == 1 && "${DUKEMP_XBOX_STAGE_CAPACITY:-}" == 1 && "${DUKEMP_XBOX_STAGE_PRESSURE:-}" == 1 ]] || { echo "shared stage requires explicit capacity and pressure owners" >&2; exit 2; }
            python3 -I "$R/tools/prepare_xbox_pbgl_shared_stage.py" "$metadata_source" "$O/src/texture_slab_stage.c"
            metadata_source="$O/src/texture_slab_stage.c"
            slab_verify+=(--shared-stage)
            shared_stage_flag="-DDUKEMP_XBOX_STAGE_SHARED_SLAB=1"
        fi
    fi
    if [[ -n "$dxt_flag" ]]; then
        [[ "$metadata_source" == "$O/src/texture_slab_stage.c" ]] || { echo "DXT requires the exact qualified staged texture owner" >&2; exit 2; }
        python3 -I "$R/tools/prepare_xbox_pbgl_dxt_owner.py" "$metadata_source" "$O/src/texture_dxt.c"
        metadata_source="$O/src/texture_dxt.c"
        slab_verify+=(--dxt)
        if [[ "$mip_mode" == 1 ]]; then
            [[ "$metadata_step" == 64 ]] || { echo 'compact mips require exact metadata64 DXT stage' >&2; exit 2; }
            python3 -I "$R/tools/prepare_xbox_pbgl_mip_layout.py" "$metadata_source" "$PBGL_DIR/src/texture.h" "$O/src/compact.c" "$O/src/compact.h"
            python3 -I - "$PBGL_DIR" "$O/src" <<'PYMIP'
import json,pathlib,sys
p,o=map(pathlib.Path,sys.argv[1:]); f=o/'mip-vfs.json'
with f.open('x') as w: json.dump({'version':0,'use-external-names':False,'roots':[{'type':'file','name':str(p/'src/texture.h'),'external-contents':str(o/'compact.h')}]},w,indent=2)
PYMIP
            metadata_source="$O/src/compact.c"
            mip_vfs=(-ivfsoverlay "$O/src/mip-vfs.json")
        fi
    fi
    nxdk-cc "${mip_vfs[@]}" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 \
        -c -o "$pbgl_texture_owner" "$metadata_source"
else
    [[ -z "$dxt_flag" ]] || { echo "DXT requires source texture-cache/lifetime owner" >&2; exit 2; }
    metadata_source="$O/src/texture.c"
    if [[ -n "$metadata_step" ]]; then
        python3 -I "$R/tools/prepare_xbox_pbgl_metadata_growth.py" "$metadata_source" lifetime "$metadata_step" "$O/src/texture_metadata.c"
        metadata_source="$O/src/texture_metadata.c"
    fi
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 \
        -c -o "$pbgl_texture_owner" "$metadata_source"
    python3 -I "$R/tools/verify_xbox_pbgl_texture_owner.py" "$LLVM_BIN/llvm-nm" "$O/src/pbgl_texture_baseline.obj" "$pbgl_texture_owner"
fi
if [[ "$mip_mode" == 1 && ${#mip_vfs[@]} == 0 ]]; then echo 'compact mip metadata requires exact staged DXT' >&2; exit 2; fi
mip_receiver=()
if [[ "$mip_mode" == 1 ]]; then mip_receiver=("${mip_vfs[@]}" -include "$PBGL_DIR/src/texture.h"); fi
# Explicit opt-in candidate uses the qualified public setting and exact
# software-extent observer. The unselected build uses the existing SDK path.
allocator_threshold_flag=""
if [[ -n "${DUKEMP_XBOX_ALLOC_MMAP_128K:-}" ]]; then
    [[ "$DUKEMP_XBOX_ALLOC_MMAP_128K" == 1 ]] || { echo "invalid allocator threshold opt-in" >&2; exit 2; }
    allocator_threshold_flag="-DDUKEMP_XBOX_ALLOC_MMAP_128K=1"
fi
memory_census_flag=""
if [[ -n "${DUKEMP_XBOX_MEMORY_CENSUS:-}" ]]; then
    [[ "$DUKEMP_XBOX_MEMORY_CENSUS" == 1 ]] || { echo "invalid memory census opt-in" >&2; exit 2; }
    cp "$R/platform/xbox_memory_census.inc" "$O/src/"
    memory_census_flag="-DDUKEMP_XBOX_MEMORY_CENSUS=1"
fi
case "${DUKEMP_XBOX_MEMORY_CENSUS_LOW512:-0}" in
    0) ;;
    1) [[ "${DUKEMP_XBOX_MEMORY_CENSUS:-}" == 1 ]] || { echo "low512 requires existing numeric memory census" >&2; exit 2; }
       memory_census_flag+=" -DDUKEMP_XBOX_MEMORY_CENSUS_LOW512=1" ;;
    *) echo "invalid low512 memory census opt-in" >&2; exit 2 ;;
esac
stage_pressure_flag=""
if [[ -n "${DUKEMP_XBOX_STAGE_PRESSURE:-}" ]]; then
    [[ "$DUKEMP_XBOX_STAGE_PRESSURE" == 1 ]] || { echo "invalid stage pressure opt-in" >&2; exit 2; }
    stage_pressure_flag="-DDUKEMP_XBOX_STAGE_PRESSURE=1"
fi
if [[ -n "${DUKEMP_XBOX_STAGE_CAPACITY:-}" ]]; then
    [[ "$DUKEMP_XBOX_STAGE_CAPACITY" == 1 && "${DUKEMP_XBOX_STAGE_PRESSURE:-}" == 1 ]] || { echo "stage capacity requires explicit stage pressure owner" >&2; exit 2; }
    stage_pressure_flag="$stage_pressure_flag -DDUKEMP_XBOX_STAGE_CAPACITY=1"
fi
case "${DUKEMP_XBOX_STAGE_APPEND_EPOCH:-0}" in
    0) ;;
    1) [[ "${DUKEMP_XBOX_STAGE_CAPACITY:-}" == 1 && "${DUKEMP_XBOX_STAGE_PRESSURE:-}" == 1 ]] || { echo "append epoch requires explicit checked capacity and pressure" >&2; exit 2; }
       stage_pressure_flag="$stage_pressure_flag -DDUKEMP_XBOX_STAGE_APPEND_EPOCH=1" ;;
    *) echo "invalid append epoch opt-in" >&2; exit 2 ;;
esac
if [[ -n "${DUKEMP_XBOX_STAGE_SHARED_SLAB:-}" && -z "$shared_stage_flag" ]]; then echo "shared stage requires slab owner" >&2; exit 2; fi
stage_uv_flag=""
case "${DUKEMP_XBOX_STAGE_UV_DEDUP:-0}" in
    0) ;;
    1) stage_uv_flag="-DDUKEMP_XBOX_STAGE_UV_DEDUP=1" ;;
    *) echo "invalid shared UV staging opt-in" >&2; exit 2 ;;
esac
heap_trim_flag=""
if [[ -n "${DUKEMP_XBOX_HEAP_PRESSURE_TRIM:-}" ]]; then
    [[ "$DUKEMP_XBOX_HEAP_PRESSURE_TRIM" == 1 ]] || { echo "invalid heap pressure trim opt-in" >&2; exit 2; }
    heap_trim_flag="-DDUKEMP_XBOX_HEAP_PRESSURE_TRIM=1"
fi
color_cardinality_flag=""
if [[ -n "${DUKEMP_XBOX_COLOR_CARDINALITY:-}" ]]; then
    [[ "$DUKEMP_XBOX_COLOR_CARDINALITY" == 1 ]] || { echo "invalid cardinality observation" >&2; exit 2; }
    color_cardinality_flag="-DDUKEMP_XBOX_COLOR_CARDINALITY=1"
fi
small_conversion_flag=""
if [[ -n "${DUKEMP_XBOX_SMALL_CONVERSION:-}" ]]; then
    [[ "$DUKEMP_XBOX_SMALL_CONVERSION" == 1 ]] || { echo "invalid small conversion opt-in" >&2; exit 2; }
    small_conversion_flag="-DDUKEMP_XBOX_SMALL_CONVERSION=1"
fi
index_range_flag=""
index_range_owner=""
if [[ -n "${DUKEMP_XBOX_GL1_INDEX_RANGE:-}" ]]; then
    [[ "$DUKEMP_XBOX_GL1_INDEX_RANGE" == 1 ]] || { echo "invalid indexed range opt-in" >&2; exit 2; }
    index_range_flag="-DDUKEMP_XBOX_GL1_INDEX_RANGE=1"
    python3 -I "$R/tools/prepare_xbox_pbgl_index_range.py" "$PBGL_DIR/src/array.c" "$O/src/array_range.c"
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$O/src/pbgl_array_baseline.obj" "$PBGL_DIR/src/array.c"
    index_range_owner="$O/src/xbox_pbgl_index_range.obj"
    nxdk-cc "${mip_receiver[@]}" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -I"$R/platform" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$index_range_owner" "$O/src/array_range.c"
fi
pbkit_flag=""
pbkit_owner=""
pbgl_core_owner=""
dual_color=0
wrap_color=0
dual720_flag=""
d16_flag=""
d16_state_owners=""
case "${DUKEMP_XBOX_DUAL_COLOR_720P:-0}" in
    0) ;;
    1) dual720_flag="-DDUKEMP_XBOX_DUAL_COLOR_720P=1" ;;
    *) echo "invalid 720p dual-color opt-in" >&2; exit 2 ;;
esac
if grep -qx 'DUKEMP_XBOX_DUAL_COLOR_DIAG:BOOL=ON' "$B/CMakeCache.txt"; then
    # Dual color is explicit, experimental and linked with checked display ownership.
    case "${DUKEMP_XBOX_PBKIT_PUSH_KIB:-}" in
        256) ;;
        128) wrap_color=1 ;;
        *) echo "dual-color qualification requires a measured 256 or wrapped 128 KiB push setting" >&2; exit 2 ;;
    esac
    dual_color=1
fi
if [[ -n "$dual720_flag" && ( "$dual_color" != 1 || "$wrap_color" != 1 ) ]]; then
    echo "720p dual-color opt-in requires the qualified wrapped 128/256 KiB display profile" >&2; exit 2
fi
if grep -qx 'DUKEMP_XBOX_DX8_D16_DEPTH:BOOL=ON' "$B/CMakeCache.txt"; then
    [[ -n "$dual720_flag" && "$dual_color" == 1 && "$wrap_color" == 1 ]] || {
        echo "DX8 D16 requires the exact dual720 owner profile" >&2; exit 2;
    }
    d16_flag="-DDUKEMP_XBOX_DX8_D16_DEPTH=1"
fi
if [[ "$dual_color" == 1 ]]; then
    pbkit_flag="-DDUKEMP_XBOX_PBKIT_PUSH_KIB=$DUKEMP_XBOX_PBKIT_PUSH_KIB"
    d="$O/dual-color"
    mkdir -p "$d/owner-objects"
    o="$d/owner-objects"
    python3 -I "$R/tests/xbox_dual_color/generate.py" "$R/.." "$NXDK_DIR" "$PBGL_DIR" "$d/generated" --game-display
    pbkit_source="$d/generated/pbkit.c"
    if [[ "$wrap_color" == 1 ]]; then
        python3 -I "$R/tests/xbox_push_wrap/generate.py" "$pbkit_source" "$d/generated/pbkit_wrap.c"
        pbkit_source="$d/generated/pbkit_wrap.c"
        python3 -I "$R/tests/xbox_push_wrap/generate.py" --display "$d/generated/xbox_pbgl_display.cpp" "$O/src/xbox_pbgl_display.cpp"
    else
        cp "$d/generated/xbox_pbgl_display.cpp" "$O/src/xbox_pbgl_display.cpp"
    fi
    if [[ "$slab_mode" == 1 ]]; then
        python3 -I "$R/tests/xbox_small_texture_storage/generate.py" --display "$O/src/xbox_pbgl_display.cpp" "$O/src/xbox_pbgl_display_slab.cpp"
        mv "$O/src/xbox_pbgl_display_slab.cpp" "$O/src/xbox_pbgl_display.cpp"
    fi
    if [[ -n "$dual720_flag" ]]; then
        python3 -I "$R/tests/xbox_dual720/generate.py" --pbkit "$pbkit_source" "$d/generated/pbkit_dual720.c"
        pbkit_source="$d/generated/pbkit_dual720.c"
        python3 -I "$R/tests/xbox_dual720/generate.py" --display "$O/src/xbox_pbgl_display.cpp" "$O/src/xbox_pbgl_display_dual720.cpp"
        mv "$O/src/xbox_pbgl_display_dual720.cpp" "$O/src/xbox_pbgl_display.cpp"
    fi
    pbgl_source="$d/generated/pbgl.c"
    if [[ -n "$d16_flag" ]]; then
        gen="$R/tests/xbox_d16_depth/generate.py"
        python3 -I "$gen" pbkit "$pbkit_source" "$d/generated/pbkit_d16.c"
        pbkit_source="$d/generated/pbkit_d16.c"
        python3 -I "$gen" core "$pbgl_source" "$d/generated/pbgl_d16.c"
        pbgl_source="$d/generated/pbgl_d16.c"
        python3 -I "$gen" display "$O/src/xbox_pbgl_display.cpp" "$O/src/xbox_pbgl_display_d16.cpp"
        mv "$O/src/xbox_pbgl_display_d16.cpp" "$O/src/xbox_pbgl_display.cpp"
        for unit in state info misc; do
            python3 -I "$gen" "$unit" "$PBGL_DIR/src/$unit.c" "$d/generated/$unit.c"
            nxdk-cc "${mip_receiver[@]}" -I"$R/platform" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -std=gnu11 -O2 -fno-addrsig -c -o "$o/pbgl_${unit}_baseline.obj" "$PBGL_DIR/src/$unit.c"
            nxdk-cc "${mip_receiver[@]}" $dual720_flag $d16_flag -I"$R/platform" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -std=gnu11 -O2 -fno-addrsig -c -o "$o/xbox_pbgl_d16_${unit}.obj" "$d/generated/$unit.c"
            d16_state_owners="$d16_state_owners $o/xbox_pbgl_d16_${unit}.obj"
        done
    fi
    pbkit_owner="$o/xbox_pbkit_color_owner.obj"
    pbgl_core_owner="$o/xbox_pbgl_color_owner.obj"
    nxdk-cc -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$o/pbkit_baseline.obj" "$NXDK_DIR/lib/pbkit/pbkit.c"
    if [[ -n "$d16_flag" ]]; then
        nxdk-cc $dual720_flag $d16_flag -I"$R/platform" -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$pbkit_owner" "$pbkit_source"
    else
        nxdk-cc $dual720_flag -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$pbkit_owner" "$pbkit_source"
    fi
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$o/pbgl_base.obj" "$PBGL_DIR/src/pbgl.c"
    if [[ -n "$d16_flag" ]]; then
        nxdk-cc "${mip_receiver[@]}" $dual720_flag $d16_flag -I"$R/platform" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$pbgl_core_owner" "$pbgl_source"
    else
        nxdk-cc "${mip_receiver[@]}" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 -c -o "$pbgl_core_owner" "$d/generated/pbgl.c"
    fi
elif [[ -n "${DUKEMP_XBOX_PBKIT_PUSH_KIB:-}" ]]; then
    [[ "$DUKEMP_XBOX_PBKIT_PUSH_KIB" == 256 ]] || { echo "invalid PBKit push candidate" >&2; exit 2; }
    pbkit_flag="-DDUKEMP_XBOX_PBKIT_PUSH_KIB=256"
    pbkit_owner="$O/src/xbox_pbkit_push_note.obj"
    python3 -I "$R/tools/prepare_xbox_pbkit_push_note.py" "$NXDK_DIR/lib/pbkit/pbkit.c" "$O/src/pbkit_push_note.c"
    nxdk-cc -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$O/src/pbkit_baseline.obj" "$NXDK_DIR/lib/pbkit/pbkit.c"
    nxdk-cc -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$pbkit_owner" "$O/src/pbkit_push_note.c"
fi
# Independent read-only HAL owner measurement after all checked display generators.
case "${DUKEMP_XBOX_HAL_SURFACE_MEASURE:-0}" in
    0) ;;
    1) [[ -n "$d16_flag" && -n "$dual720_flag" && "$wrap_color" == 1 && "$slab_mode" == 1 ]] || { echo "HAL surface measurement requires the exact D16 display owner" >&2; exit 2; }
       python3 -I "$R/tools/prepare_xbox_hal_surface_measure.py" "$O/src/xbox_pbgl_display.cpp" "$O/src/xbox_pbgl_display_measure.cpp"
       mv "$O/src/xbox_pbgl_display_measure.cpp" "$O/src/xbox_pbgl_display.cpp"
       cp "$R/platform/xbox_hal_surface_measure.inc" "$O/src/" ;;
    *) echo "invalid HAL surface measurement opt-in" >&2; exit 2 ;;
esac
cp "$R/platform/xbox_float_body.c" "$O/src/"
sources+=("$O/src/xbox_pdclib_print.c" "$O/src/xbox_float_body.c")
# Optional exact public SDL atomic translation unit using upstream native x86
# atomics; no SDK global config, audio scheduling, or caller changes.
native_atomic_owner=""
if [[ -n "${DUKEMP_XBOX_SDL_NATIVE_ATOMICS:-}" ]]; then
    [[ "$DUKEMP_XBOX_SDL_NATIVE_ATOMICS" == 1 ]] || { echo "invalid SDL native atomic opt-in" >&2; exit 2; }
    native_atomic_owner="$O/src/xbox_sdl_atomic.obj"
    python3 -I "$R/tools/prepare_xbox_sdl_atomic_owner.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$native_atomic_owner"
fi
# Exact public pinned HAL owner, native standard AV ownership tested.
python3 -I "$R/tools/prepare_xbox_hal_audio.py" "$NXDK_DIR" "$O/src/xbox_hal_audio.c"
nxdk-cc -std=gnu11 -O2 -fno-addrsig -c -o "$O/src/xbox_hal_audio.obj" "$O/src/xbox_hal_audio.c"
cat >"$O/Makefile" <<MAKE
XBE_TITLE = Duke\\ Nukem\\ Manhattan\\ Project
SRCS = ${sources[*]}
NXDK_SDL = y
$hid_make
CXXFLAGS += $source_sound_cache_flag $texture_meta_flag $idle_cache_pressure_flag $map_flag $hid_flag $audio_trace_flag $pbkit_flag $allocator_threshold_flag $memory_census_flag $stage_pressure_flag $stage_uv_flag $index_range_flag $small_conversion_flag $color_cardinality_flag $dxt_flag $heap_trim_flag $shared_stage_flag -std=c++17 -O2 -Wall -Wextra -Wno-logical-op-parentheses -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_HOLD_SCREEN=1 -fms-extensions -fno-addrsig -fno-exceptions -fno-rtti -fno-threadsafe-statics
CFLAGS += -std=gnu11 -O2 -fno-addrsig
$sdk_audio_trace_rule
CXXFLAGS += -I$R/platform -I$R/engine -isystem $XIPH_DEPS/libogg-1.1.3/include -isystem $XIPH_DEPS/libvorbis-1.2.0/include
LDFLAGS += $native_atomic_owner $usb_interval_owners $sdl_y_owner $pbkit_owner $pbgl_core_owner $d16_state_owners $index_range_owner $O/src/xbox_pdclib_malloc.obj $pbgl_texture_owner $O/src/xbox_hal_audio.obj ${archives[*]} $B/CMakeFiles/xbox_core_table.dir/modules_table.cpp.obj $B/CMakeFiles/xbox_core_table.dir/engine/modules.cpp.obj $B/CMakeFiles/xbox_core_numeric.dir/platform/xbox_numeric.c.obj $B/CMakeFiles/xbox_core_calendar.dir/platform/xbox_calendar.c.obj $source_cache_math_owner -stack:2097152 -opt:noref -opt:noicf -map:$O/main.map
include $NXDK_DIR/Makefile
include $PBGL_DIR/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB) $XIPH_LIB
MAKE
if [[ -n "$dual720_flag" ]]; then
    printf '\n%s/src/xbox_pbgl_display.obj: CXXFLAGS += %s %s\n' "$O" "$dual720_flag" "$d16_flag" >> "$O/Makefile"
fi
if grep -qx 'DUKEMP_XBOX_TRUE_WIDESCREEN:BOOL=ON' "$B/CMakeCache.txt"; then
    printf '\n%s/src/xbox_window.obj: CXXFLAGS += -DDUKEMP_XBOX_TRUE_WIDESCREEN=1\n' "$O" >> "$O/Makefile"
fi
case "${DUKEMP_XBOX_QSORT_FIXED_SWAP:-0}" in
    0) ;;
    1) printf '\n%s/src/sort.obj: CXXFLAGS += -DDUKEMP_XBOX_QSORT_FIXED_SWAP=1\n' "$O" >> "$O/Makefile" ;;
    *) echo 'invalid fixed swap opt-in' >&2; exit 2 ;;
esac
case "${DUKEMP_XBOX_FRAME_TIMER_MEASURE:-0}" in
    0) ;;
    1) printf '\n%s/src/xbox_system.obj: CXXFLAGS += -DDUKEMP_XBOX_FRAME_TIMER_MEASURE=1\n' "$O" >> "$O/Makefile" ;;
    *) echo 'invalid frame timer measurement opt-in' >&2; exit 2 ;;
esac
case "${DUKEMP_XBOX_GL1_FENCE_MEASURE:-0}" in
    0) ;;
    1) cp "$R/platform/xbox_gl1_fence_measure.inc" "$O/src/"
       printf '\n%s/src/xbox_pbgl_compat.obj: CXXFLAGS += -DDUKEMP_XBOX_GL1_FENCE_MEASURE=1\n' "$O" >> "$O/Makefile" ;;
    *) echo 'invalid GL1 fence measurement opt-in' >&2; exit 2 ;;
esac
case "${DUKEMP_XBOX_GL1_DRAW_MEASURE:-0}" in
    0) ;;
    1) cp "$R/platform/xbox_gl1_draw_measure.inc" "$O/src/"
       printf '\n%s/src/xbox_pbgl_compat.obj: CXXFLAGS += -DDUKEMP_XBOX_GL1_DRAW_MEASURE=1\n' "$O" >> "$O/Makefile" ;;
    *) echo 'invalid GL1 draw phase measurement opt-in' >&2; exit 2 ;;
esac
case "${DUKEMP_XBOX_GL1_WC_COPY:-0}" in
    0) ;;
    1) printf '%s  %s\n' 'b66b556b048a301c1f43b87190b6b2d7e27f92eba84dbe8511177f572ec18e84' "$PBGL_DIR/src/memory.c" | sha256sum -c -
       printf '%s  %s\n' '186cddee664d3a39e5c28a9203257598bbb920e69d02518e02f2ff4d997770e5' "$R/platform/xbox_gl1_wc_copy.h" | sha256sum -c -
       cp "$R/platform/xbox_gl1_wc_copy.h" "$O/src/"
       printf '\n%s/src/xbox_pbgl_compat.obj: CXXFLAGS += -DDUKEMP_XBOX_GL1_WC_COPY=1\n' "$O" >> "$O/Makefile" ;;
    *) echo 'invalid packed WC stage copy opt-in' >&2; exit 2 ;;
esac
mip_sig=""
mip_verify_profile=()
if [[ -n "$d16_flag" ]]; then mip_verify_profile=(--d16); fi
if [[ "$mip_mode" == 1 ]]; then
    [[ "$dual_color" == 1 && "$wrap_color" == 1 && -n "$index_range_owner" ]] || { echo 'compact mip owner requires qualified selected recipients' >&2; exit 2; }
    make -C "$O" -j4 "$PBGL_DIR//libpbgl.lib"
    mip_sig=$(python3 -I "$R/tools/verify_xbox_pbgl_compact_consumers.py" "$LLVM_BIN" "$PBGL_DIR" "$R" "$O" "${mip_verify_profile[@]}")
fi
make -C "$O" -j4
if [[ "$mip_mode" == 1 ]]; then
    python3 -I "$R/tools/verify_xbox_pbgl_compact_consumers.py" "$LLVM_BIN" "$PBGL_DIR" "$R" "$O" "$mip_sig" "${mip_verify_profile[@]}"
fi
if [[ "${DUKEMP_XBOX_GL1_WC_COPY:-0}" == 1 ]]; then
    python3 -I - "$LLVM_BIN/llvm-nm" "$O/src/xbox_pbgl_compat.obj" "$O/main.map" <<'PYWC'
import pathlib,subprocess,sys
nm,obj,mapfile=sys.argv[1:]
imports={r[1] for l in subprocess.check_output([nm,"-u",obj],text=True).splitlines() if len(r:=l.split())==2 and r[0]=="U"}
assert {"_pbgl_aligned_copy","_memcpy"}<=imports
rows=[r.split() for r in pathlib.Path(mapfile).read_text().splitlines()]
for n,owner in {"_pbgl_aligned_copy":"libpbgl:memory.obj","_memcpy":"pdclib:memcpy.obj"}.items():
    assert [r[-1] for r in rows if len(r)>=4 and r[1]==n]==[owner],n
print("PASS selected guarded WC stage copy and exact existing pinned PBGL/CRT owners")
PYWC
fi
if [[ -n "$native_atomic_owner" ]]; then
    python3 -I "$R/tools/prepare_xbox_sdl_atomic_owner.py" --map "$O/main.map"
fi
python3 -I "$R/tools/prepare_xbox_allocator.py" --map "$O/main.map"
if [[ -n "$sdl_y_owner" ]]; then
    python3 -I "$R/tools/verify_xbox_sdl_y_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/joystick/xbox/SDL_xboxjoystick.obj" "$sdl_y_owner" "$O/main.map"
fi
if [[ -n "$usb_interval_owners" ]]; then
    python3 -I "$R/tools/verify_xbox_usb_interval_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR" "$O"
fi
if [[ "$pbgl_cache_mode" == 1 ]]; then
    python3 -I "$R/tools/verify_xbox_pbgl_cache_owner.py" "$LLVM_BIN/llvm-nm" "$O/src/pbgl_texture_baseline.obj" "$pbgl_texture_owner" "$O/main.map" "${slab_verify[@]}"
else
    python3 -I "$R/tools/verify_xbox_pbgl_texture_owner.py" "$LLVM_BIN/llvm-nm" "$O/src/pbgl_texture_baseline.obj" "$pbgl_texture_owner" "$O/main.map"
fi
if [[ -n "$index_range_owner" ]]; then
    python3 -I "$R/tools/verify_xbox_pbgl_index_range_owner.py" "$LLVM_BIN/llvm-nm" "$O/src/pbgl_array_baseline.obj" "$index_range_owner" "$O/main.map"
fi
if [[ "$dual_color" == 1 ]]; then
    wrap_verify=()
    if [[ "$wrap_color" == 1 ]]; then wrap_verify=(--wrap); fi
    if [[ -n "$d16_flag" ]]; then wrap_verify+=(--d16); fi
    python3 -I "$R/tests/xbox_dual_color/verify.py" "$O/dual-color/owner-objects" "$LLVM_BIN/llvm-nm" "$O/main.map" "${wrap_verify[@]}"
elif [[ -n "$pbkit_owner" ]]; then
    python3 -I "$R/tools/verify_xbox_pbkit_push_owner.py" "$LLVM_BIN/llvm-nm" "$O/src/pbkit_baseline.obj" "$pbkit_owner" "$O/main.map"
fi
python3 -I "$R/tools/verify_xbox_sdl_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/sdl/SDL2/src/audio/SDL_audio.obj" "$O/src/xbox_sdl_audio_trace.obj" "$O/main.map"
python3 -I "$R/tools/verify_xbox_hal_audio_owner.py" "$LLVM_BIN/llvm-nm" "$NXDK_DIR/lib/hal/audio.obj" "$O/src/xbox_hal_audio.obj" "$O/main.map"
python3 - "$O/bin/default.xbe" <<'PY'
import struct,sys
b=open(sys.argv[1],"rb").read(0x134)
if b[:4]!=b'XBEH' or struct.unpack_from("<I",b,0x130)[0]!=2097152:
    raise SystemExit("XBE does not declare the intended 2 MiB stack")
PY
grep -i duke_xbox_entry_receipt "$O/main.map"
echo "Native source executable linked. Game data and native execution are still required."
