#!/bin/bash
# Detached numeric GPU fixture; no game assets required or packaged.
set -euo pipefail
[[ $# == 4 ]] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../../.." && pwd)
t="$root/port/tests/xbox_d16_depth"
NXDK_DIR=$(cd "$1" && pwd); PBGL_DIR=$(cd "$2" && pwd); LLVM_BIN=$(cd "$3" && pwd)
test ! -e "$4"; mkdir -p "$4"; out=$(cd "$4" && pwd)
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
base="$out/baseline"
bash "$root/port/tests/xbox_dual720/build.sh" "$NXDK_DIR" "$PBGL_DIR" "$LLVM_BIN" "$base"
g="$out/generated"; mkdir "$g"
python3 -I "$t/generate.py" pbkit "$base/generated/pbkit_dual720.c" "$g/pbkit.c"
python3 -I "$t/generate.py" core "$base/generated/pbgl.c" "$g/pbgl.c"
for unit in state info misc; do python3 -I "$t/generate.py" "$unit" "$PBGL_DIR/src/$unit.c" "$g/$unit.c"; done
python3 -I "$t/generate.py" display "$base/fixture/src/xbox_pbgl_display.cpp" "$g/xbox_pbgl_display.cpp"
python3 -I "$t/generate-fixture.py" "$g/main.cpp"
for arm in 0 1; do
    d="$out/arm$arm"; o="$d/owner-objects"; mkdir -p "$o" "$d/src"
    flags="-DDUKEMP_XBOX_DUAL_COLOR_720P=1 -DDUKEMP_XBOX_DX8_D16_DEPTH=$arm"
    common=(-I"$root/port/platform" -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2)
    cp "$base/owner-objects/pbkit_baseline.obj" "$base/owner-objects/pbgl_base.obj" "$base/owner-objects/xbox_pdclib_malloc.obj" "$base/owner-objects/xbox_pbgl_texture_census.obj" "$o/"
    nxdk-cc $flags -I"$root/port/platform" -I"$NXDK_DIR/lib/pbkit" -O0 -c -o "$o/xbox_pbkit_color_owner.obj" "$g/pbkit.c"
    nxdk-cc $flags "${common[@]}" -c -o "$o/xbox_pbgl_color_owner.obj" "$g/pbgl.c"
    state_owners=""
    for unit in state info misc; do
        nxdk-cc "${common[@]}" -std=gnu11 -O2 -fno-addrsig -c -o "$o/pbgl_${unit}_baseline.obj" "$PBGL_DIR/src/$unit.c"
        nxdk-cc $flags "${common[@]}" -std=gnu11 -O2 -fno-addrsig -c -o "$o/xbox_pbgl_d16_${unit}.obj" "$g/$unit.c"
        state_owners="$state_owners $o/xbox_pbgl_d16_${unit}.obj"
    done
    cp "$g/main.cpp" "$g/xbox_pbgl_display.cpp" "$d/src/"
    cp "$base/fixture/src/"{xbox_pbgl_display.h,xbox_system.cpp,xbox_system.h,port.h,xbox_runtime_receipts.h} "$d/src/"
    for neg in 0 1; do
        # Keep each linked executable separate. Changing the define requires
        # recompiling main only; the other source owners remain unchanged.
        if [[ $neg == 1 && $arm == 0 ]]; then continue; fi
        mkdir -p "$d/run$neg"
        rm -f "$d/src/main.obj" "$d/main.exe" "$d/bin/default.xbe" "$d/game.iso"
        cat > "$d/Makefile" <<MAKE
XBE_TITLE = Duke\\ HD\\ Depth\\ Qualification
GEN_XISO = game.iso
SRCS = $d/src/main.cpp $d/src/xbox_pbgl_display.cpp $d/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKE_HD_DUAL_NEGATIVE=$neg $flags -I$root/port/platform
LDFLAGS += $o/xbox_pdclib_malloc.obj $o/xbox_pbkit_color_owner.obj $o/xbox_pbgl_color_owner.obj $o/xbox_pbgl_texture_census.obj $state_owners -map:$d/main.map
include $NXDK_DIR/Makefile
include $PBGL_DIR/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
        make -C "$d" -j4
        opts=(--wrap); if [[ $arm == 1 ]]; then opts+=(--d16); fi
        python3 -I "$root/port/tests/xbox_dual_color/verify.py" "$o" "$LLVM_BIN/llvm-nm" "$d/main.map" "${opts[@]}"
        cp "$d/main.map" "$d/bin/default.xbe" "$d/game.iso" "$d/run$neg/"
        sha256sum "$d/run$neg/default.xbe" "$d/run$neg/game.iso"
    done
done
