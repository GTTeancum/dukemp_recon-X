#!/usr/bin/env bash
# Detached read-only ownership test. Existing checked production owners only.
set -euo pipefail
[[ $# == 5 ]] || { echo 'usage: build.sh NXDK LLVM NEW_OUT PBGL VERIFIED_D16_LINK' >&2; exit 2; }
N=$(cd "$1" && pwd); L=$(cd "$2" && pwd); O="$3"; P=$(cd "$4" && pwd); B=$(cd "$5" && pwd); R=$(cd "$(dirname "$0")/../.." && pwd)
[[ "$(git -C "$N" rev-parse HEAD)" == 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ]]
[[ "$(git -C "$P" rev-parse HEAD)" == 017ab17c4530bf3e2ad446a50de9b18ea6011548 ]]
"$L/clang" --version | grep -Fx 'clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)' >/dev/null
[[ ! -e "$O" ]]; mkdir -p "$O/src"; O=$(cd "$O" && pwd)
export NXDK_DIR="$N" PBGL_DIR="$P" PATH="$L:$N/bin:$PATH"
sig=$(python3 -I "$R/tools/verify_xbox_pbgl_compact_consumers.py" "$L" "$P" "$R" "$B" --d16)
python3 -I "$R/tools/verify_xbox_pbgl_compact_consumers.py" "$L" "$P" "$R" "$B" "$sig" --d16
python3 -I "$R/tests/xbox_dual_color/verify.py" "$B/dual-color/owner-objects" "$L/llvm-nm" "$B/main.map" --wrap --d16
cp "$R/tests/xbox_hal_surface_observe/main.cpp" "$O/src/"
cp "$R/platform/"{xbox_system.h,xbox_pbgl_display.h} "$O/src/"
owners=''
for n in xbox_pdclib_malloc xbox_pbgl_display xbox_system xbox_pbgl_texture_slab xbox_pbgl_index_range; do owners+=" $B/src/$n.obj"; done
for n in xbox_pbkit_color_owner xbox_pbgl_color_owner xbox_pbgl_d16_state xbox_pbgl_d16_info xbox_pbgl_d16_misc; do owners+=" $B/dual-color/owner-objects/$n.obj"; done
cat >"$O/Makefile" <<MAKE
XBE_TITLE = Duke\\ HAL\\ surface\\ observation
SRCS = $O/src/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX_DUAL_COLOR_720P=1 -DDUKEMP_XBOX_DX8_D16_DEPTH=1
LDFLAGS += $owners -map:$O/main.map
include $N/Makefile
include $P/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
make -C "$O" -j4
"$N/tools/extract-xiso/build/extract-xiso" -c "$O/bin" "$O/fixture.iso"
python3 -I - "$O/main.map" <<'PY'
import sys,pathlib
rows=[r.split() for r in pathlib.Path(sys.argv[1]).read_text().splitlines()]
want={'_duke_hal_surface_observe':'main.obj','_glReadPixels':'xbox_pbgl_d16_misc.obj','_glFinish':'xbox_pbgl_d16_misc.obj','_duke_pbkit_dual_state':'xbox_pbkit_color_owner.obj','_XVideoGetFB':'nxdk_hal:video.obj'}
for s,o in want.items():assert [r[-1] for r in rows if len(r)>=4 and r[1]==s]==[o],(s,[r for r in rows if len(r)>=4 and r[1]==s])
print('PASS exact detached HAL observation owners')
PY
sha256sum "$O/bin/default.xbe" "$O/fixture.iso"
