#!/bin/sh
# No game inputs. Build actual XBE/XISO using separately supplied pinned SDKs.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT direct|compat|resource|sparse" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
case "$5" in
direct)  sample=xbox_pbgl_smoke.cpp; compat_src='' ;;
compat)  sample=xbox_pbgl_compat_smoke.cpp; compat_src='$(CURDIR)/src/xbox_pbgl_compat.cpp' ;;
resource) sample=xbox_pbgl_resource_smoke.cpp; compat_src='$(CURDIR)/src/xbox_pbgl_compat.cpp' ;;
sparse) sample=xbox_pbgl_sparse_smoke.cpp; compat_src='' ;;
*) exit 2 ;;
esac
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
cp "$root/port/tests/$sample" "$out/src/main.cpp"
for name in xbox_pbgl_display xbox_system xbox_pbgl_compat; do
    cp "$root/port/platform/$name.cpp" "$root/port/platform/$name.h" "$out/src/"
done
cp "$root/port/platform/port.h" "$root/port/platform/xbox_runtime_receipts.h" "$root/port/platform/xbox_gl1_resource_receipt.h" "$out/src/"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ PBGL\\ $5
GEN_XISO = duke-pbgl-$5.iso
SRCS = \$(CURDIR)/src/main.cpp \$(CURDIR)/src/xbox_pbgl_display.cpp $compat_src \$(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += -map:\$(CURDIR)/main.map
include \$(NXDK_DIR)/Makefile
include \$(PBGL_DIR)/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
export NXDK_DIR PBGL_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
sha256sum "$out/bin/default.xbe" "$out/duke-pbgl-$5.iso"
grep -iE "duke_pbgl_|duke_gl_resource_smoke|duke_xbox_resource_receipt|duke_gl_sparse_smoke" "$out/main.map"
