#!/bin/sh
# Real same-device HID restart fixture; no input generation or game files.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || { echo "output already exists" >&2; exit 2; }
printf '%s  %s\n' '819aaa3c0e166e687dddcf9bb6faaaf4f7d668ec07c18bbdb6cdca434584437c' "$root/port/tests/xbox_usb_keyboard_restart.cpp" | sha256sum -c -
printf '%s  %s\n' 'c7313b6096066200163d68d1708e3935b983941032287b6eea59b3f73f9f99da' "$root/port/platform/xbox_keyboard.cpp" | sha256sum -c -
printf '%s  %s\n' '40c664f363c0219633e706ec1e98f20cf88a81c9cd9a00336a8c088a52ac7a5f' "$root/port/platform/xbox_gamepad.cpp" | sha256sum -c -
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
cp "$root/port/tests/xbox_usb_keyboard_restart.cpp" "$out/src/main.cpp"
for name in xbox_keyboard xbox_gamepad; do
    cp "$root/port/platform/$name.cpp" "$root/port/platform/$name.h" "$out/src/"
done
cp "$root/port/platform/port.h" "$out/src/"
python3 -I - "$out/src/xbox_keyboard.cpp" <<'PY'
import hashlib,pathlib,sys
p=pathlib.Path(sys.argv[1]);s=p.read_bytes()
assert hashlib.sha256(s).hexdigest()=='c7313b6096066200163d68d1708e3935b983941032287b6eea59b3f73f9f99da'
def A(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
A(b'#include "xbox_keyboard.h"\n',b'''#include "xbox_keyboard.h"
extern "C" volatile uint32_t duke_hid_test_starts,duke_hid_test_stops;
extern "C" volatile int32_t duke_hid_test_start_ret,duke_hid_test_stop_ret;
''')
A(b'            status=usbh_hid_start_int_read(d,0,input_report);', b'''            status=usbh_hid_start_int_read(d,0,input_report);
            __atomic_store_n(&duke_hid_test_start_ret,status,__ATOMIC_RELEASE);
            __atomic_add_fetch(&duke_hid_test_starts,1u,__ATOMIC_RELEASE);''')
A(b'    if(d)usbh_hid_stop_int_read(d,0);',b'''    if(d) {
        int32_t result=usbh_hid_stop_int_read(d,0);
        __atomic_store_n(&duke_hid_test_stop_ret,result,__ATOMIC_RELEASE);
        __atomic_add_fetch(&duke_hid_test_stops,1u,__ATOMIC_RELEASE);
    }''')
assert hashlib.sha256(s).hexdigest()=='9864a9b3d532a35deb46ad07d24eaad09a778aa5f09229522935b470d2df1d98'
p.write_bytes(s)  # new private build copy only
PY
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ USB\ restart\ probe
GEN_XISO = duke-usb-restart.iso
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
sha256sum "$out/src/xbox_keyboard.cpp" "$out/bin/default.xbe" "$out/duke-usb-restart.iso"
grep -iE 'duke_hid_restart_receipt|duke_usb_keyboard_receipt|duke_hid_test_(starts|stops|start_ret|stop_ret)' "$out/main.map"
