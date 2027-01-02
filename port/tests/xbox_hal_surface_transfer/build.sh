#!/usr/bin/env bash
# Detached ownership-only candidate; exact original verified game owners.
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
python3 -I "$R/tests/xbox_hal_surface_transfer/generate.py" "$N/lib/hal/video.c" "$B/dual-color/generated/pbkit_d16.c" "$O/generated"
nxdk-cc -c "$N/lib/hal/video.c" -o "$O/hal-baseline.obj"
nxdk-cc -c "$O/generated/video.c" -o "$O/xbox_hal_video_transfer.obj"
flags=(-DDUKEMP_XBOX_DUAL_COLOR_720P=1 -DDUKEMP_XBOX_DX8_D16_DEPTH=1 -I"$R/platform" -I"$N/lib/pbkit" -O0)
nxdk-cc "${flags[@]}" -c "$B/dual-color/generated/pbkit_d16.c" -o "$O/pbkit-baseline.obj"
nxdk-cc "${flags[@]}" -c "$O/generated/pbkit.c" -o "$O/xbox_pbkit_transfer.obj"
python3 -I - "$N" "$L" "$B" "$O" <<'PY'
import pathlib, subprocess,sys
N,L,B,O=map(pathlib.Path,sys.argv[1:]); nm=L/'llvm-nm'
def norm(p):
 a=p.read_bytes();assert a[:2]==b'\x4c\x01';return a[:4]+a[8:]
assert norm(N/'lib/hal/video.obj')==norm(O/'hal-baseline.obj')
assert norm(B/'dual-color/owner-objects/xbox_pbkit_color_owner.obj')==norm(O/'pbkit-baseline.obj')
def external(p):
 lines=subprocess.check_output([nm,'--extern-only','--format=posix',p],text=True).splitlines()
 return {(a[0],a[1]) for a in (line.split() for line in lines) if len(a)>=2 and not a[0].startswith('??_C@')}
for name,base,defs,refs in (
 ('xbox_hal_video_transfer','hal-baseline',{'duke_hal_surface_can_borrow','duke_hal_surface_borrow','duke_hal_surface_is_borrowed','duke_hal_surface_adopt','duke_hal_surface_owned_bytes'},set()),
 ('xbox_pbkit_transfer','pbkit-baseline',{'duke_pbkit_hal_detach','duke_pbkit_hal_is_borrowed'},{'duke_hal_surface_can_borrow','duke_hal_surface_borrow','duke_hal_surface_is_borrowed','duke_hal_surface_adopt'})):
 a=external(O/(base+'.obj'));b=external(O/(name+'.obj'))
 assert not a-b, (name,a-b)
 assert b-a=={('_'+x,'T') for x in defs}|{('_'+x,'U') for x in refs},(name,b-a)
 print('PASS exact additive owner symbols',name,len(a),len(b))
PY
cp "$R/tests/xbox_hal_surface_transfer/main.cpp" "$O/src/"
cp "$R/platform/"{xbox_system.h,xbox_pbgl_display.h} "$O/src/"
owners=" $O/xbox_hal_video_transfer.obj $O/xbox_pbkit_transfer.obj"
for n in xbox_pdclib_malloc xbox_pbgl_display xbox_system xbox_pbgl_texture_slab xbox_pbgl_index_range; do owners+=" $B/src/$n.obj"; done
for n in xbox_pbgl_color_owner xbox_pbgl_d16_state xbox_pbgl_d16_info xbox_pbgl_d16_misc; do owners+=" $B/dual-color/owner-objects/$n.obj"; done
cat >"$O/Makefile" <<MAKE
XBE_TITLE = Duke\\ HAL\\ surface\\ transfer
SRCS = $O/src/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX_DUAL_COLOR_720P=1 -DDUKEMP_XBOX_DX8_D16_DEPTH=1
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
want={'_duke_hal_surface_transfer':'main.obj','_glReadPixels':'xbox_pbgl_d16_misc.obj','_glFinish':'xbox_pbgl_d16_misc.obj'}
for x in ('duke_pbkit_dual_state','duke_pbkit_hal_detach','duke_pbkit_checked_kill','duke_pbkit_hal_is_borrowed'):want['_'+x]='xbox_pbkit_transfer.obj'
for x in ('XVideoGetFB','XVideoSetFB','XVideoInit','XVideoSetMode','duke_hal_surface_borrow','duke_hal_surface_adopt','duke_hal_surface_is_borrowed','duke_hal_surface_owned_bytes'):want['_'+x]='xbox_hal_video_transfer.obj'
for s,o in want.items():assert [r[-1] for r in rows if len(r)>=4 and r[1]==s]==[o],(s,[r for r in rows if len(r)>=4 and r[1]==s])
assert not any(r[-1]=='nxdk_hal:video.obj' for r in rows if len(r)>=4)
print('PASS exact detached HAL and PBKit transfer owners')
PY
sha256sum "$O/bin/default.xbe" "$O/fixture.iso"
