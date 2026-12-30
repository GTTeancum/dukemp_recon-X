#!/bin/sh
# No game inputs. Build actual XBE/XISO using separately supplied pinned SDKs.
set -eu
[ "$#" -eq 5 ] || { echo "usage: $0 NXDK PBGL LLVM_BIN NEW_OUT direct|compat|resource|sparse|sparse-fixed|allocsize|chunk" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
PBGL_DIR=$(CDPATH= cd -- "$2" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
fixed=
extra_cxx=
case "$5" in
direct)  sample=xbox_pbgl_smoke.cpp; compat_src='' ;;
compat)  sample=xbox_pbgl_compat_smoke.cpp; compat_src='$(CURDIR)/src/xbox_pbgl_compat.cpp' ;;
resource) sample=xbox_pbgl_resource_smoke.cpp; compat_src='$(CURDIR)/src/xbox_pbgl_compat.cpp' ;;
chunk) sample=xbox_gl1_chunk_smoke.cpp; compat_src='$(CURDIR)/src/xbox_pbgl_compat.cpp'; fixed=1; extra_cxx='-DDUKEMP_CHUNK_CANDIDATE=1 -Wno-misleading-indentation' ;;
sparse) sample=xbox_pbgl_sparse_smoke.cpp; compat_src='' ;;
sparse-fixed) sample=xbox_pbgl_sparse_smoke.cpp; compat_src=''; fixed=1 ;;
allocsize) sample=xbox_pbgl_allocsize_smoke.cpp; compat_src='' ;;
*) exit 2 ;;
esac
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$4/src"
out=$(CDPATH= cd -- "$4" && pwd)
cp "$root/port/tests/$sample" "$out/src/main.cpp"
for name in xbox_pbgl_display xbox_system xbox_pbgl_compat; do
    cp "$root/port/platform/$name.cpp" "$root/port/platform/$name.h" "$out/src/"
done
cp "$root/port/platform/port.h" "$root/port/platform/xbox_runtime_receipts.h" "$root/port/platform/xbox_gl1_resource_receipt.h" "$root/port/platform/xbox_gl1_pixel_math.h" "$out/src/"
export NXDK_DIR PBGL_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
owner=""
if [ -n "$fixed" ]; then
    python3 -I "$root/port/tools/prepare_xbox_pbgl_texture_lifetime.py" "$PBGL_DIR" "$out/src/texture.c"
    # Match exact original PBGL C compilation; original source is separately
    # compiled solely for symbol census, never linked as another owner.
    nxdk-cc -I"$PBGL_DIR/include" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 \
      -c -o "$out/src/baseline.obj" "$PBGL_DIR/src/texture.c"
    owner="$out/src/xbox_pbgl_texture_lifetime.obj"
    nxdk-cc -I"$PBGL_DIR/include" -I"$PBGL_DIR/src" -DXBOX -DPBGL_VERSION=0.1 -DPBGL_GL_VERSION=1.2 \
      -c -o "$owner" "$out/src/texture.c"
    python3 -I "$root/port/tools/verify_xbox_pbgl_texture_owner.py" "$LLVM_BIN/llvm-nm" "$out/src/baseline.obj" "$owner"
fi
cat > "$out/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ PBGL\\ $5
GEN_XISO = duke-pbgl-$5.iso
SRCS = \$(CURDIR)/src/main.cpp \$(CURDIR)/src/xbox_pbgl_display.cpp $compat_src \$(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics $extra_cxx
LDFLAGS += $owner -map:\$(CURDIR)/main.map
include \$(NXDK_DIR)/Makefile
include \$(PBGL_DIR)/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
export NXDK_DIR PBGL_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$out" -j4
if [ -n "$fixed" ]; then
    python3 -I "$root/port/tools/verify_xbox_pbgl_texture_owner.py" "$LLVM_BIN/llvm-nm" "$out/src/baseline.obj" "$owner" "$out/main.map"
fi
sha256sum "$out/bin/default.xbe" "$out/duke-pbgl-$5.iso"
grep -iE "duke_pbgl_|duke_gl_resource_smoke|duke_xbox_resource_receipt|duke_gl_sparse_smoke|duke_gl_chunk_smoke|duke_xbox_gl1_chunk_receipt" "$out/main.map"
