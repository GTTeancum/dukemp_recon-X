#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ ! -e "$3" ] || exit 2
mkdir -p "$3"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for mode in balanced-off balanced-on skew-off skew-on; do
 d="$out/$mode";mkdir -p "$d"
 cp "$root/port/tests/xbox_vfs_inline_q4/main.cpp" "$d/main.cpp"
 python3 -I "$root/port/tests/xbox_vfs_inline_q4/prepare.py" "$root" "$d"
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$d/xbox_pdclib_malloc.obj"
 flag="-DDUKEMP_XBOX_COMPACT_DIR_INODE=1"; case "$mode" in skew-*) flag="$flag -DDUKEMP_INLINE_SKEW=1";; *) flag="$flag -DDUKEMP_INLINE_SKEW=0";; esac
 case "$mode" in *-on) flag="$flag -DDUKEMP_XBOX_VFS_INLINE_Q4=1";; esac
 cat > "$d/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ inline\\ $mode\\ probe
GEN_XISO = duke-inline-q4.iso
SRCS = $d/main.cpp $d/source_vfs.cpp $d/source_vfs_dir.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function -include $d/fixture_compat.h -Wno-sign-compare -Wno-missing-field-initializers -Wno-microsoft-enum-forward-reference -fms-extensions -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_COMPACT_ZIP_INODE=1 -DDUKEMP_XBOX_VFS_SMALL_BUCKETS=1 -DDUKEMP_XBOX_VFS_BUCKET_QUANTUM=4 -I$root/port/include/xbox -I$root/port/include -I$root/port/platform -I$root/src/include $flag
LDFLAGS += $d/xbox_pdclib_malloc.obj -map:$d/main.map
include $NXDK_DIR/Makefile
MAKE
 make -C "$d" -j4
 python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$d/main.map"
 grep -i duke_inline_q4_fixture "$d/main.map"
 sha256sum "$d/bin/default.xbe" "$d/duke-inline-q4.iso"
done
