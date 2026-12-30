#!/bin/sh
# Build the exact Xiph releases used by the existing port, without downloads,
# source modifications, user data, encoding tools or DEBUG_MALLOC helpers.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 NXDK XIPH_PARENT LLVM_BIN NEW_OUT" >&2; exit 2; }
SDK=$(CDPATH= cd -- "$1" && pwd)
XIPH=$(CDPATH= cd -- "$2" && pwd)
LLVM=$(CDPATH= cd -- "$3" && pwd)
[ "$(git -C "$SDK" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
OGG="$XIPH/libogg-1.1.3"
VORBIS="$XIPH/libvorbis-1.2.0"
[ "$(git -C "$OGG" rev-parse HEAD)" = 3daf430dd4186a450caaaa8bd19b3ef2942cfe40 ] || exit 3
[ "$(git -C "$VORBIS" rev-parse HEAD)" = aa7deae7d778550e5e9e16d6318c72a1f5f42a99 ] || exit 3
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$4"
out=$(CDPATH= cd -- "$4" && pwd)
# Official libogg and libvorbis/libvorbisfile Makefile.am production lists.
# misc.c is an optional DEBUG_MALLOC implementation and not linked.
for src in "$OGG/src/bitwise.c" "$OGG/src/framing.c" \
    "$VORBIS/lib/mdct.c" "$VORBIS/lib/smallft.c" "$VORBIS/lib/block.c" "$VORBIS/lib/envelope.c" \
    "$VORBIS/lib/window.c" "$VORBIS/lib/lsp.c" "$VORBIS/lib/lpc.c" "$VORBIS/lib/analysis.c" \
    "$VORBIS/lib/synthesis.c" "$VORBIS/lib/psy.c" "$VORBIS/lib/info.c" "$VORBIS/lib/floor1.c" \
    "$VORBIS/lib/floor0.c" "$VORBIS/lib/res0.c" "$VORBIS/lib/mapping0.c" "$VORBIS/lib/registry.c" \
    "$VORBIS/lib/codebook.c" "$VORBIS/lib/sharedbook.c" "$VORBIS/lib/lookup.c" "$VORBIS/lib/bitrate.c" \
    "$VORBIS/lib/vorbisfile.c"; do
    name=$(basename "$src" .c)
    "$LLVM/clang" --target=i386-pc-win32 -march=pentium3 -ffreestanding -nostdlib -fno-builtin \
      -Wno-builtin-macro-redefined -DNXDK -DXBOX=1 -D__STDC__=1 -U__STDC_NO_THREADS__ \
      -isystem "$SDK/lib" -isystem "$SDK/lib/xboxrt/libc_extensions" -isystem "$SDK/lib/pdclib/include" \
      -isystem "$SDK/lib/pdclib/platform/xbox/include" -isystem "$SDK/lib/winapi" -isystem "$SDK/lib/xboxrt/vcruntime" \
      -I"$OGG/include" -I"$VORBIS/include" -fms-extensions -O3 -ffast-math -w \
      -c "$src" -o "$out/$name.obj"
done
"$LLVM/llvm-ar" rcs "$out/xiph.lib" "$out/"*.obj
[ "$("$LLVM/llvm-ar" t "$out/xiph.lib" | wc -l)" -eq 23 ]
sha256sum "$out/xiph.lib"
