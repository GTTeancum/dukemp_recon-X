#!/usr/bin/env bash
# Detached tests only; no game data or runtime state. Reuses the already
# verified combined D16 link owners for the GPU arm, with no fence changes.
set -euo pipefail
[[ ( $# == 4 && "$1" == numeric ) || ( $# == 6 && "$1" == gpu ) ]] || { echo 'usage: build.sh numeric NXDK LLVM NEW_OUT | gpu NXDK LLVM NEW_OUT PBGL VERIFIED_D16_LINK' >&2; exit 2; }
kind="$1"; N=$(cd "$2" && pwd); L=$(cd "$3" && pwd); R=$(cd "$(dirname "$0")/../.." && pwd); root=$(cd "$R/.." && pwd)
[[ "$(git -C "$N" rev-parse HEAD)" == 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ]]
"$L/clang" --version | grep -Fx 'clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)' >/dev/null
export NXDK_DIR="$N" PATH="$L:$N/bin:$PATH"
python3 -I "$R/tests/xbox_hd_thumbnail/generate.py" "$kind" "$4"; O=$(cd "$4" && pwd)
nxdk-cxx -std=gnu++98 -nostdinc++ -fms-extensions -DDUKEMP_XBOX=1 -fno-rtti -fno-threadsafe-statics -fno-strict-aliasing -fwrapv -fno-strict-enums -fno-delete-null-pointer-checks -Wno-everything -Werror=return-type-c-linkage -O2 \
 -I"$R/include/xbox" -I"$R/include" -I"$R/platform" -I"$root/src" -I"$root/src/include" -include "$R/include/prelude.h" -c "$O/reference.cpp" -o "$O/reference.obj"
[[ -z "$("$L/llvm-nm" --undefined-only "$O/reference.obj")" ]]
cp "$R/platform/xbox_thumbnail_rgb.h" "$O/src/"
flags=''; owners=''; extra=''; title='Duke\ HD\ checkpoint\ identity'
if [[ "$kind" == gpu ]]; then
 P=$(cd "$5" && pwd); B=$(cd "$6" && pwd); export PBGL_DIR="$P"; [[ "$(git -C "$P" rev-parse HEAD)" == 017ab17c4530bf3e2ad446a50de9b18ea6011548 ]]
 sig=$(python3 -I "$R/tools/verify_xbox_pbgl_compact_consumers.py" "$L" "$P" "$R" "$B" --d16)
 python3 -I "$R/tools/verify_xbox_pbgl_compact_consumers.py" "$L" "$P" "$R" "$B" "$sig" --d16
 python3 -I "$R/tests/xbox_dual_color/verify.py" "$B/dual-color/owner-objects" "$L/llvm-nm" "$B/main.map" --wrap --d16
 cp "$R/platform/"{xbox_system.h,xbox_pbgl_display.h} "$O/src/"
 for n in xbox_pdclib_malloc xbox_pbgl_display xbox_system xbox_pbgl_texture_slab xbox_pbgl_index_range; do owners+=" $B/src/$n.obj"; done
 for n in xbox_pbkit_color_owner xbox_pbgl_color_owner xbox_pbgl_d16_state xbox_pbgl_d16_info xbox_pbgl_d16_misc; do owners+=" $B/dual-color/owner-objects/$n.obj"; done
 flags='-DDUKEMP_XBOX_DUAL_COLOR_720P=1 -DDUKEMP_XBOX_DX8_D16_DEPTH=1'
 extra="include $P/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)"
 title='Duke\ HD\ Thumbnail\ GPU'
fi
cat >"$O/Makefile" <<MAKE
XBE_TITLE = $title
SRCS = $O/src/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics $flags
LDFLAGS += $owners $O/reference.obj -map:$O/main.map
include $N/Makefile
$extra
MAKE
make -C "$O" -j4
"$N/tools/extract-xiso/build/extract-xiso" -c "$O/bin" "$O/fixture.iso"
python3 -I - "$kind" "$O/main.map" <<'PY'
import sys,pathlib
kind=sys.argv[1]; rows=[r.split() for r in pathlib.Path(sys.argv[2]).read_text().splitlines()]
want={'_duke_thumbnail_reference':'reference.obj'}
if kind=='numeric':want.update({'_duke_checkpoint_image_identity':'main.obj','_duke_checkpoint_thumbnail_identity':'reference.obj'})
else:want.update({'_duke_thumbnail_native':'main.obj','_glReadPixels':'xbox_pbgl_d16_misc.obj','_glFinish':'xbox_pbgl_d16_misc.obj'})
for s,o in want.items():assert [r[-1] for r in rows if len(r)>=4 and r[1]==s]==[o],s
print('PASS exact detached HD thumbnail link owners')
PY
sha256sum "$O/bin/default.xbe" "$O/fixture.iso"
