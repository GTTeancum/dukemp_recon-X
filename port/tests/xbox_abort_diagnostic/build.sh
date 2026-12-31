#!/bin/sh
# Detached synthetic CRT abort fixture; never package game data.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$here/main.c" "$here/xbox_abort_diag.c" "$out/"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\\ Abort\\ Diagnostic\\ Fixture
GEN_XISO = duke-abort-fixture.iso
SRCS = $out/main.c $out/xbox_abort_diag.c
CFLAGS += -std=gnu11 -O2 -fno-optimize-sibling-calls -fno-addrsig
LDFLAGS += -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
python3 - "$out/main.map" <<'PY'
import re,sys
text=open(sys.argv[1]).read()
for symbol,owner in [('_abort','xbox_abort_diag.obj'),('_duke_abort_diagnostic_receipt','xbox_abort_diag.obj'),('_raise','pdclib:raise.obj'),('_exit','pdclib:exit.obj')]:
    matches=[line for line in text.splitlines() if re.search(r'\s'+re.escape(symbol)+r'\s',line)]
    assert len(matches)==1 and matches[0].strip().endswith(owner),(symbol,matches)
    print(matches[0])
assert not re.search(r'pdclib:abort\.obj',text)
PY
sha256sum "$out/bin/default.xbe" "$out/duke-abort-fixture.iso"
