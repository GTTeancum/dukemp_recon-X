#!/usr/bin/env bash
set -euo pipefail
if (($# != 1)); then
  echo "usage: NXDK_DIR=/path/nxdk LLVM_BIN=/path/llvm/bin bash build.sh /new/private/output" >&2
  exit 2
fi
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
: "${DUKEMP_NXDK_COFF_OBJCOPY:=/usr/bin/objcopy}"
export DUKEMP_NXDK_COFF_OBJCOPY NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
test ! -e "$1"
mkdir -p "$1"
O="$(cd "$1" && pwd)"
S="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R="$(cd "$S/../../.." && pwd)"
for f in pmd_a pmd_b duke_a duke_b; do
  cp "$S/$f.cpp" "$O/"
  nxdk-cxx -O2 -fno-addrsig -fno-rtti -fno-threadsafe-statics -c "$O/$f.cpp" -o "$O/$f.obj"
done
printf '%s\n' "$O/pmd_a.obj" "$O/pmd_b.obj" >"$O/pmd.list"
printf '%s\n' "$O/duke_a.obj" "$O/duke_b.obj" >"$O/duke.list"
python3 -I "$R/port/tools/modules.py" isolate pmd "$O/pmd.a" "$LLVM_BIN" <"$O/pmd.list"
python3 -I "$R/port/tools/modules.py" isolate duke_base "$O/duke_base.a" "$LLVM_BIN" "$O/pmd.a" <"$O/duke.list"
python3 -I "$R/port/tools/modules.py" table "$O/modules_table.cpp" "$LLVM_BIN" "$O/pmd.a" "$O/duke_base.a"
cp "$S/main.c" "$S/fixture_check.cpp" "$R/port/engine/modules.cpp" "$O/"
cat >"$O/Makefile" <<MAKE
XBE_TITLE = Duke\ module\ smoke
SRCS = $O/main.c $O/fixture_check.cpp $O/modules.cpp $O/modules_table.cpp
CXXFLAGS += -I$R/port/platform -I$R/port/engine -fno-addrsig -fno-rtti -fno-threadsafe-statics -DDUKEMP_XBOX=1
LDFLAGS += -wholearchive:$O/pmd.a -wholearchive:$O/duke_base.a -opt:noref -opt:noicf
include $NXDK_DIR/Makefile
MAKE
make -C "$O" -j2
mkdir "$O/disc"
cp "$O/bin/default.xbe" "$O/disc/"
"$NXDK_DIR/tools/extract-xiso/build/extract-xiso" -c "$O/disc" "$O/module-smoke.iso"
echo "Synthetic module XBE and disc built. A real emulator run is still required."
