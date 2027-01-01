#!/bin/sh
set -eu
[ "$#" -eq 3 ] || exit 2
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
"$LLVM_BIN/clang++" --version | grep -q '20\.1\.8'
[ ! -e "$3" ] || exit 2
python3 -I "$root/port/tests/xbox_frustum_dist_reuse/generate_native.py" "$3"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
compile(){
    "$LLVM_BIN/clang++" --target=i386-pc-win32 -march=pentium3 -ffreestanding -nostdlib -fno-builtin -fms-extensions -Wno-builtin-macro-redefined -DNXDK -DXBOX=1 -D__STDC__=1 -U__STDC_NO_THREADS__ \
      -isystem "$root/port/include/xbox" -isystem "$root/port/platform" \
      -isystem "$NXDK_DIR/lib" -isystem "$NXDK_DIR/lib/xboxrt/libc_extensions" \
      -isystem "$NXDK_DIR/lib/pdclib/include" -isystem "$NXDK_DIR/lib/pdclib/platform/xbox/include" \
      -isystem "$NXDK_DIR/lib/winapi" -isystem "$NXDK_DIR/lib/xboxrt/vcruntime" \
      -isystem "$root/src/include" -isystem "$root/port/tests/xbox_frustum_native" -Wall -Wextra -Werror -Wno-sign-compare \
      -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-strict-aliasing -ffp-contract=off -fno-addrsig "$@"
}
for arm in old new; do
    f=0; [ "$arm" = old ] || f=1
    compile -O0 -std=gnu++98 -ftrivial-auto-var-init=zero -ftrivial-auto-var-init-max-size=64 \
      -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_FRUSTUM_DP=1 -DDUKEMP_XBOX_FRUSTUM_DIST_REUSE=$f \
      -DDUKEMP_DIST_SPHERE=duke_dist_${arm}_sphere -DDUKEMP_DIST_RUN=duke_dist_$arm \
      -DDUKEMP_DIST_SET=duke_dist_${arm}_set -DDUKEMP_DIST_CHECK=duke_dist_${arm}_check \
      -c "$out/src/$arm.cpp" -o "$out/$arm.obj"
done
compile -O2 -std=c++17 -Wno-missing-field-initializers -c "$out/src/main.cpp" -o "$out/src/main.obj"
main_sha=$(sha256sum "$out/src/main.obj" | cut -d' ' -f1)
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\ distance\ CPU
GEN_XISO = duke-dist-native.iso
SRCS = $out/src/main.cpp
LDFLAGS += $out/old.obj $out/new.obj -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
[ "$(sha256sum "$out/src/main.obj" | cut -d' ' -f1)" = "$main_sha" ] || exit 3
python3 -I - "$out/main.map" <<'PY'
import pathlib,sys
rows=[r.split() for r in pathlib.Path(sys.argv[1]).read_text().splitlines()]
for arm in ('old','new'):
 for suffix in ('','_sphere','_set','_check'):
  name='_duke_dist_'+arm+suffix
  assert [r[-1] for r in rows if len(r)>=4 and r[1]==name]==[arm+'.obj'],name
assert [r[-1] for r in rows if len(r)>=4 and r[1]=='_duke_dist_native']==['main.obj']
print('PASS nine exclusive native timing owners')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-dist-native.iso"
