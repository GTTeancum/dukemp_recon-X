#!/bin/sh
set -eu
[ "$#" -eq 4 ] || exit 2
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
core=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
"$LLVM_BIN/clang++" --version | grep -q '20\.1\.8'
[ ! -e "$4" ] || exit 2
python3 -I "$root/port/tests/xbox_projection_cache/generate_native.py" "$4"
out=$(CDPATH= cd -- "$4" && pwd)
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
python3 -I - "$core/compile_commands.json" "$out" "$LLVM_BIN/clang++" <<'PY'
import hashlib,json,shlex,subprocess,sys,pathlib
entries=json.loads(pathlib.Path(sys.argv[1]).read_text());out=pathlib.Path(sys.argv[2]);e=next(x for x in entries if x['file'].endswith('/rend_projection.cpp'))
cmd=shlex.split(e['command']);assert pathlib.Path(cmd[0]).resolve()==pathlib.Path(sys.argv[3]).resolve()
assert [x for x in cmd if x.startswith('-O')][-1]=='-O0'
for name,flag in [('old','0'),('new','1')]:
    a=cmd[:];i=a.index('-o');a[i+1]=str(out/(name+'.obj'));j=a.index('-c');a[j+1]=str(out/'src'/f'{name}.cpp')
    a[1:1]=['-DDUKEMP_XBOX_TRUE_WIDESCREEN=1','-DDUKEMP_XBOX_PROJECTION_CACHE='+flag,'-DDUKEMP_PROJECTION_NATIVE_SET=duke_projection_'+name+'_set','-DDUKEMP_PROJECTION_NATIVE_CALC=duke_projection_'+name+'_calc','-Dport_edges=duke_projection_'+name+'_edges','-Drend_get_workspace=duke_projection_'+name+'_workspace']
    subprocess.run(a,cwd=e['directory'],check=True)
PY
"$LLVM_BIN/clang++" --target=i386-pc-win32 -march=pentium3 -ffreestanding -nostdlib -fno-builtin -fms-extensions -Wno-builtin-macro-redefined -DNXDK -DXBOX=1 -D__STDC__=1 -U__STDC_NO_THREADS__ \
 -isystem "$root/port/include/xbox" -isystem "$root/port/platform" \
 -isystem "$NXDK_DIR/lib" -isystem "$NXDK_DIR/lib/xboxrt/libc_extensions" -isystem "$NXDK_DIR/lib/pdclib/include" -isystem "$NXDK_DIR/lib/pdclib/platform/xbox/include" \
 -isystem "$NXDK_DIR/lib/winapi" -isystem "$NXDK_DIR/lib/xboxrt/vcruntime" -isystem "$root/src/include" -Wall -Wextra -Werror -Wno-sign-compare \
 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fno-strict-aliasing -ffp-contract=off -fno-addrsig -O2 -std=c++17 -Wno-missing-field-initializers -c "$out/src/main.cpp" -o "$out/src/main.obj"
main_sha=$(sha256sum "$out/src/main.obj" | cut -d' ' -f1)
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\ projection\ CPU
GEN_XISO = duke-projection-native.iso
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
 for suffix in ('_set','_calc'):
  name='_duke_projection_'+arm+suffix
  assert [r[-1] for r in rows if len(r)>=4 and r[1]==name]==[arm+'.obj'],name
assert [r[-1] for r in rows if len(r)>=4 and r[1]=='_duke_projection_native']==['main.obj']
print('PASS five exclusive native timing owners')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-projection-native.iso"
