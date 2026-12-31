#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd); R="$root/port"
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
python3 -I "$R/tests/xbox_thumbnail_native/generate_reference.py" "$root/src/p3shared/hbmp.cpp" "$out/reference.cpp"
cat >> "$out/reference.cpp" <<'WRAP'
extern "C" void duke_checkpoint_thumbnail_identity(void *out, void *in)
{
    hbmp_t src, dst;
    src.x_size=128;src.y_size=64;src.type=RGB;src.surface=in;
    dst.x_size=128;dst.y_size=64;dst.type=RGB;dst.surface=out;
    hbmp_resample(&dst,&src);
}
WRAP
[ "$(sha256sum "$out/reference.cpp"|cut -d' ' -f1)" = f386bd452fb52479460cceafc80d6babe31b1f7936a2ce47a13fdbe2dd45f221 ] || exit 3
nxdk-cxx -std=gnu++98 -nostdinc++ -fms-extensions -DDUKEMP_XBOX=1 -fno-rtti -fno-threadsafe-statics -fno-strict-aliasing -fwrapv -fno-strict-enums -fno-delete-null-pointer-checks -Wno-everything -Werror=return-type-c-linkage -O2 \
    -I"$R/include/xbox" -I"$R/include" -I"$R/platform" -I"$root/src" -I"$root/src/include" -include "$R/include/prelude.h" -c "$out/reference.cpp" -o "$out/reference.obj"
[ -z "$("$LLVM_BIN/llvm-nm" --undefined-only "$out/reference.obj")" ] || exit 3
cp "$R/tests/xbox_checkpoint_image_identity.cpp" "$out/src/main.cpp"
cp "$R/platform/xbox_thumbnail_rgb.h" "$out/src/"
cat > "$out/Makefile" <<MAKE
XBE_TITLE = Duke\ checkpoint\ identity
GEN_XISO = duke-checkpoint-image-identity.iso
SRCS = $out/src/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-misleading-indentation -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $out/reference.obj -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
python3 -I - "$out/main.map" <<'PY'
import pathlib,sys
rows=[r.split() for r in pathlib.Path(sys.argv[1]).read_text().splitlines()]
for name,owner in {'_duke_checkpoint_image_identity':'main.obj','_duke_thumbnail_reference':'reference.obj','_duke_checkpoint_thumbnail_identity':'reference.obj'}.items():
 assert [r[-1] for r in rows if len(r)>=4 and r[1]==name]==[owner],name
print('PASS three exclusive checkpoint image identity owners')
PY
sha256sum "$out/bin/default.xbe" "$out/duke-checkpoint-image-identity.iso"
