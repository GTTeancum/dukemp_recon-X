#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
"$LLVM_BIN/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
python3 -I "$root/port/tests/xbox_script_command_cleanup/generate.py" "$out/main.cpp"
cp "$root/port/tests/xbox_skmod_anim_flush/native_alloc.cpp" "$out/native_alloc.cpp"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ script\\ cleanup\\ fixture
GEN_XISO = duke-script-cleanup.iso
SRCS = $out/main.cpp $out/native_alloc.cpp
CXXFLAGS += -std=gnu++98 -O2 -Wall -Wextra -Werror -fms-extensions -fms-compatibility -Wno-microsoft-enum-forward-reference -Wno-ignored-attributes -Wno-parentheses -Wno-unused-function -fno-exceptions -fno-rtti -fno-threadsafe-statics -DNXDK=1 -DDUKEMP_XBOX=1 -I$root/port/include/xbox -I$root/port/platform -I$root/src/include
LDFLAGS += -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
"$LLVM_BIN/llvm-readobj" --file-headers "$out/main.obj" | grep IMAGE_FILE_MACHINE_I386
grep -i script_cleanup_receipt "$out/main.map"
sha256sum "$out/main.cpp" "$out/bin/default.xbe" "$out/duke-script-cleanup.iso"
