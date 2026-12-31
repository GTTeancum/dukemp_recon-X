#!/usr/bin/env bash
set -euo pipefail
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
(($#==1 || $#==2))
sizes="2097152 1572864"
if (($#==2)); then
    case "$2" in
        1280) sizes="1572864 1310720";;
        1152) sizes="1310720 1179648";;
        *) exit 2;;
    esac
fi
test ! -e "$1"
mkdir -p "$1"
O="$(cd "$1" && pwd)"
S="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
test "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9
for size in $sizes; do
 d="$O/native-$size";mkdir -p "$d";cp "$S/primary_ab.c" "$d/main.c"
 cat > "$d/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ primary\\ stack\\ $size
GEN_XISO = duke-primary-stack-ab.iso
SRCS = $d/main.c
CFLAGS += -O2 -fno-addrsig -Wall -Wextra -Werror -DDUKEMP_PRIMARY_STACK_BYTES=$size
LDFLAGS += -stack:$size -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
 make -C "$d" -j2
 python - "$d" "$size" <<'PY'
import pathlib,struct,sys
d=pathlib.Path(sys.argv[1]);sz=int(sys.argv[2]);a=(d/'main.exe').read_bytes();o=struct.unpack_from('<I',a,0x3c)[0];assert a[o:o+4]==b'PE\0\0';assert struct.unpack_from('<I',a,o+24+72)[0]==sz
b=(d/'bin/default.xbe').read_bytes();assert b[:4]==b'XBEH' and struct.unpack_from('<I',b,0x130)[0]==sz
print('exact PE/XBE stack',sz)
PY
 grep -i duke_stack_receipt "$d/main.map"
 sha256sum "$d/bin/default.xbe" "$d/duke-primary-stack-ab.iso"
done
