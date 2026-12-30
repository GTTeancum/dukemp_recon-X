#!/bin/sh
# Build a game-free native window/controller receipt; actual devices only.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
cp "$root/port/tests/xbox_window_controller_smoke.cpp" "$out/src/main.cpp"
for name in xbox_pbgl_display xbox_pbgl_compat xbox_system xbox_gamepad; do
    cp "$root/port/platform/$name.cpp" "$root/port/platform/$name.h" "$out/src/"
done
cp "$root/port/platform/xbox_window.cpp" "$root/port/platform/port.h" "$root/port/platform/xbox_runtime_receipts.h" "$root/port/platform/xbox_gl1_resource_receipt.h" "$root/port/platform/xbox_gl1_pixel_math.h" "$out/src/"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ native\ window\ controller
GEN_XISO = duke-window-controller.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_system.cpp $(CURDIR)/src/xbox_pbgl_display.cpp $(CURDIR)/src/xbox_pbgl_compat.cpp $(CURDIR)/src/xbox_window.cpp $(CURDIR)/src/xbox_gamepad.cpp
NXDK_SDL = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
include $(PBGL_DIR)/config_pbgl.make
CFLAGS += $(PBGL_CFLAGS)
CXXFLAGS += $(PBGL_CFLAGS)
main.exe: $(PBGL_LIB)
MAKE
export NXDK_DIR PBGL_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
sha256sum "$out/bin/default.xbe" "$out/duke-window-controller.iso"
grep -i duke_window_controller_receipt "$out/main.map"
