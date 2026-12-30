#!/bin/sh
# Build a game-free native HID/XID coexistence probe. No generated input.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
cp "$root/port/tests/xbox_usb_keyboard_smoke.cpp" "$out/src/main.cpp"
for name in xbox_keyboard xbox_gamepad; do
    cp "$root/port/platform/$name.cpp" "$root/port/platform/$name.h" "$out/src/"
done
cp "$root/port/platform/port.h" "$out/src/"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ USB\ keyboard\ probe
GEN_XISO = duke-usb-keyboard.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_keyboard.cpp $(CURDIR)/src/xbox_gamepad.cpp
NXDK_SDL = y
NXDK_USB_ENABLE_HID = y
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX_USB_KEYBOARD=1
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
sha256sum "$out/bin/default.xbe" "$out/duke-usb-keyboard.iso"
grep -iE 'duke_usb_keyboard_(smoke|receipt)' "$out/main.map"
