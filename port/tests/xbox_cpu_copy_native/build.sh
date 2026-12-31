#!/bin/sh
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
cp "$root/port/tests/xbox_cpu_copy_native/main.cpp" "$out/src/"
{ printf '#include <stdint.h>\n#include <string.h>\n'; sed -n '/^#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_CPU_COPY_BLOCKS) && DUKEMP_XBOX_CPU_COPY_BLOCKS$/,/^#endif$/p' "$root/port/functions/cpu.cpp"; printf 'extern "C" __attribute__((noinline)) void *DUKE_COPY_ENTRY(void *d,const void *s,unsigned n){return cpu_memcpy(d,s,n);}\n'; } > "$out/src/copy.cpp"
[ "$(sha256sum "$out/src/copy.cpp" | cut -d' ' -f1)" = c4234316de3eb47a57e81ae9db91b4f95b96c09e68fc51c905a6a7d7a1e7da54 ] || exit 3
for arm in old blocks; do
 f=0; [ "$arm" = old ] || f=1
 nxdk-cxx -Os -std=c++17 -fno-builtin -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_CPU_COPY_BLOCKS=$f -DDUKE_COPY_ENTRY=duke_copy_$arm -c "$out/src/copy.cpp" -o "$out/$arm.obj"
done
cat > "$out/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ CPU\\ copy
GEN_XISO = duke-cpu-copy-native.iso
SRCS = $out/src/main.cpp
CXXFLAGS += -std=c++17 -Os -Wall -Wextra -Werror -Wno-missing-field-initializers -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += $out/old.obj $out/blocks.obj -map:$out/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$out" -j4
python3 - "$LLVM_BIN/llvm-nm" "$out" <<'PY'
import pathlib,sys,subprocess
nm,root=sys.argv[1:];d=pathlib.Path(root)
def imp(p):return {r.split()[-1] for r in subprocess.check_output([nm,"-u",str(p)],text=True).splitlines() if r.strip()}
assert imp(d/"old.obj")=={"_memmove"} and not imp(d/"blocks.obj")
rows=[x.split() for x in (d/"main.map").read_text().splitlines()]
for sym,owner in (("_duke_copy_old","old.obj"),("_duke_copy_blocks","blocks.obj"),("_duke_cpu_copy_native","main.obj")):
    assert [v[-1] for v in rows if len(v)>=4 and v[1]==sym]==[owner],sym
print("PASS exact ordinary old memmove and bounded copy owners")
PY
sha256sum "$out/bin/default.xbe" "$out/duke-cpu-copy-native.iso"
