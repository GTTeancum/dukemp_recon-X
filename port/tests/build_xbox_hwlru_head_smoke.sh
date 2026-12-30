#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
"$LLVM_BIN/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3"
out=$(CDPATH= cd -- "$3" && pwd)
python3 -I - "$root" "$out" <<'PY'
from pathlib import Path
from hashlib import sha256
import sys
root,out=map(Path,sys.argv[1:])
s=(root/'src/prism3d/memory.cpp').read_bytes()
prefix=(root/'port/tests/xbox_hwlru_head_smoke.cpp').read_bytes()
assert sha256(s).hexdigest()=='16f41b7f767989f56afad4be0defd73b67f548c7478924d01e27c46cb6ce5cc5'
assert sha256(prefix).hexdigest()=='e4feea13f0e5938c85a4266eb994009df1d9d646e0a0210ea9596cfe6be2ed70'
a=s.index(b'void c_item_t::hwlru_remove()\n')
b=s.index(b'\nvoid c_item_t::hwlru_move_to_start()',a)
body=s[a:b];anchor=b'\t\tlru->first = hw_lru.next;\n'
assert body.count(anchor)==1
fixed=body.replace(anchor,anchor+b'\t\tif (lru->first)\n\t\t\tlru->first->hw_lru.prev = 0;\n')
for mode,code,want in [(0,body,'156060ff28a0c3ed4af302cf5580073add08fe0b1be50be1d8be6c269de258fc'),(1,fixed,'df59c56ced5da263df84a076bf1465d543be42eca348fa2af061ad15ce23fb5f')]:
 d=out/f'native-{mode}';d.mkdir(); data=prefix+b'\n'+code;assert sha256(data).hexdigest()==want;(d/'main.cpp').write_bytes(data)
PY
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for mode in 0 1; do
 d="$out/native-$mode"
 cat > "$d/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ hwlru\\ $mode
GEN_XISO = duke-hwlru.iso
SRCS = $d/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Wno-microsoft-enum-forward-reference -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX=1 -DTEST_FIXED=$mode -I$root/port/include/xbox -I$root/port/platform -I$root/src/include
LDFLAGS += -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
 make -C "$d" -j4
 "$LLVM_BIN/llvm-readobj" --file-headers "$d/main.obj" | grep IMAGE_FILE_MACHINE_I386
 grep -i duke_hwlru_fixture "$d/main.map"
 sha256sum "$d/main.cpp" "$d/bin/default.xbe" "$d/duke-hwlru.iso"
done
