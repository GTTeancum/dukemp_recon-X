#!/bin/sh
set -eu
[ "$#" -eq 3 ] || exit 2
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
"$LLVM_BIN/clang++" --version | grep -q '20\.1\.8'
[ "$(sha256sum "$root/port/functions/rend_projection.cpp" | cut -d' ' -f1)" = 614cb3132a9edd7be5d3443da04b969f09f1a332661cefa6028455d810f482f2 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for f in fixture_vectors.h scan.cpp main.cpp; do cp "$root/port/tests/xbox_frustum_native/$f" "$out/src/"; done
cp "$root/port/functions/rend_projection.cpp" "$out/src/"
compile(){
    "$LLVM_BIN/clang++" --target=i386-pc-win32 -march=pentium3 -ffreestanding -nostdlib -fno-builtin -fms-extensions -Wno-builtin-macro-redefined -DNXDK -DXBOX=1 -D__STDC__=1 -U__STDC_NO_THREADS__ \
      -isystem "$root/port/include/xbox" -isystem "$root/port/platform" \
      -isystem "$NXDK_DIR/lib" -isystem "$NXDK_DIR/lib/xboxrt/libc_extensions" \
      -isystem "$NXDK_DIR/lib/pdclib/include" -isystem "$NXDK_DIR/lib/pdclib/platform/xbox/include" \
      -isystem "$NXDK_DIR/lib/winapi" -isystem "$NXDK_DIR/lib/xboxrt/vcruntime" \
      -isystem "$root/src/include" -Wall -Wextra -Werror -Wno-sign-compare \
      -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-strict-aliasing -ffp-contract=off -fno-addrsig "$@"
}
for arm in old dp; do
    f=0; [ "$arm" = old ] || f=1
    compile -O0 -std=gnu++98 -ftrivial-auto-var-init=zero -ftrivial-auto-var-init-max-size=64 \
      -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_FRUSTUM_DP=$f -DDUKE_FRUSTUM_RUN=duke_frustum_$arm \
      -DDUKE_FRUSTUM_SET=duke_frustum_${arm}_set -DDUKE_FRUSTUM_CHECK=duke_frustum_${arm}_check \
      -c "$out/src/scan.cpp" -o "$out/$arm.obj"
done
compile -O2 -std=c++17 -Wno-missing-field-initializers -c "$out/src/main.cpp" -o "$out/src/main.obj"
main_sha=$(sha256sum "$out/src/main.obj" | cut -d' ' -f1)
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\ frustum\ CPU
GEN_XISO = duke-frustum-native.iso
SRCS = $out/src/main.cpp
LDFLAGS += $out/old.obj $out/dp.obj -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
[ "$(sha256sum "$out/src/main.obj" | cut -d' ' -f1)" = "$main_sha" ] || exit 3
python3 -I - "$out/main.map" <<'PY'
import pathlib,sys
rows=[r.split() for r in pathlib.Path(sys.argv[1]).read_text().splitlines()]
for arm in ('old','dp'):
 for suffix in ('','_set','_check'):
  name='_duke_frustum_'+arm+suffix
  assert [r[-1] for r in rows if len(r)>=4 and r[1]==name]==[arm+'.obj'],name
assert [r[-1] for r in rows if len(r)>=4 and r[1]=='_duke_frustum_native']==['main.obj']
print('PASS seven exclusive native timing owners')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-frustum-native.iso"
