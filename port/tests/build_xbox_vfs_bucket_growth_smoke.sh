#!/bin/sh
set -eu
usage() { echo "usage: $0 NXDK LLVM_BIN NEW_OUT [q4]" >&2; exit 2; }
case "$#" in
  3) modes="16 8" ;;
  4) [ "$4" = q4 ] || usage; modes="8 4" ;;
  *) usage ;;
esac
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for mode in $modes; do
 d="$out/native-$mode"; mkdir -p "$d"
 cp "$root/port/tests/xbox_vfs_bucket_growth_smoke.cpp" "$d/main.cpp"
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$d/xbox_pdclib_malloc.obj"
 flag="-DDUKEMP_VFS_BUCKET_QUANTUM=$mode"
 cat > "$d/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ zip\\ inode\\ $mode\\ probe
GEN_XISO = duke-vfs-bucket-growth.iso
SRCS = $d/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-microsoft-enum-forward-reference -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX=1 -I$root/port/include/xbox -I$root/port/platform -I$root/src/include $flag
LDFLAGS += $d/xbox_pdclib_malloc.obj -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
 make -C "$d" -j4
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$d/main.map"
 grep -i duke_bucket_growth_fixture "$d/main.map"
 sha256sum "$d/bin/default.xbe" "$d/duke-vfs-bucket-growth.iso"
done
