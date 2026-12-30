#!/bin/sh
# Build only a game-free shared vector test against the explicitly supplied
# ordinary allocator owner. No game data, original geometry or media.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK LLVM_BIN ALLOC_OWNER_COFF NEW_OUT O0|O2" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
ALLOC_OBJ=$(CDPATH= cd -- "$(dirname -- "$3")" && pwd)/$(basename -- "$3")
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ -f "$ALLOC_OBJ" ] || exit 3
[ "$(basename "$ALLOC_OBJ")" = xbox_pdclib_malloc.obj ] || exit 3
python3 - "$ALLOC_OBJ" <<'PYALLOC'
from pathlib import Path
import hashlib,struct,sys
b=Path(sys.argv[1]).read_bytes()
if len(b)!=34388 or struct.unpack_from("<H",b,0)[0]!=0x14c:
    raise SystemExit("unexpected allocator owner COFF")
if hashlib.sha256(b[:4]+bytes(4)+b[8:]).hexdigest()!="ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12":
    raise SystemExit("allocator owner is not the exact verified 16-byte configuration")
PYALLOC
"$LLVM_BIN/llvm-readobj" --file-headers "$ALLOC_OBJ" | grep -q 'Format: COFF-i386' || exit 3
for symbol in _malloc _calloc _realloc _free;do
    "$LLVM_BIN/llvm-nm" -g --defined-only "$ALLOC_OBJ" | grep -qE "[[:space:]]T[[:space:]]+$symbol\$" || exit 3
done
case "$5" in O0|O2) opt="$5";; *) exit 2;; esac
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
cp "$root/port/tests/xbox_vector_alignment_smoke.cpp" "$out/src/main.cpp"
cp "$root/port/include/vectors.h" "$out/src/"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ shared\\ vector\\ alignment
GEN_XISO = duke-vector-alignment-$opt.iso
SRCS = \$(CURDIR)/src/main.cpp
CXXFLAGS += -std=c++17 -$opt -Wall -Wextra -Werror -DDUKEMP_VECTOR_NATIVE=1 -fno-addrsig -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $ALLOC_OBJ -map:\$(CURDIR)/main.map
include \$(NXDK_DIR)/Makefile
MAKE
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
sha256sum "$ALLOC_OBJ" "$out/bin/default.xbe" "$out/duke-vector-alignment-$opt.iso"
grep -i duke_vector_alignment_receipt "$out/main.map"
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
for symbol in _malloc _calloc _realloc _free;do
    grep -E " $symbol +[0-9a-fA-F]+ +$(basename "$ALLOC_OBJ")\$" "$out/main.map"
done
