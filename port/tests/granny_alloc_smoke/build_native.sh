#!/usr/bin/env bash
set -euo pipefail
if (($# != 2)); then
  echo "usage: NXDK_DIR=/path/nxdk LLVM_BIN=/path/llvm/bin bash build_native.sh /path/instrumented-core /new/output" >&2; exit 2
fi
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
B="$(cd "$1" && pwd)"
grep -qx 'DUKEMP_GRANNY_ALLOC_TEST:BOOL=ON' "$B/CMakeCache.txt"
grep -qx 'DUKEMP_XBOX_GRANNY_NOEXCEPT:BOOL=ON' "$B/CMakeCache.txt"
grep -qx 'DUKEMP_MODULES:STRING=granny' "$B/CMakeCache.txt"
test ! -e "$2"
mkdir "$2"
O="$(cd "$2" && pwd)"
S="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R="$(cd "$S/../.." && pwd)"
cp "$S/granny_alloc.cpp" "$S/native_main.cpp" "$O/"
cp "$R/platform/"{port.h,xbox_system.cpp,xbox_system.h,xbox_memory.cpp,xbox_memory.h,xbox_fd.cpp,xbox_fd.h,xbox_files.cpp,xbox_files.h,xbox_paths.h,xbox_optional.cpp,store.cpp,sort.cpp} "$O/"
cat >"$O/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ Granny\\ allocation\\ test
GEN_XISO = duke-granny-alloc.iso
SRCS = $O/native_main.cpp $O/granny_alloc.cpp $O/xbox_system.cpp $O/xbox_memory.cpp $O/xbox_fd.cpp $O/xbox_files.cpp $O/xbox_optional.cpp $O/store.cpp $O/sort.cpp
CXXFLAGS += -std=c++17 -O2 -fno-addrsig -DDUKEMP_XBOX=1 -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += -wholearchive:$B/modules/granny.a $B/CMakeFiles/xbox_core_table.dir/modules_table.cpp.obj $B/CMakeFiles/xbox_core_table.dir/engine/modules.cpp.obj $B/CMakeFiles/xbox_core_numeric.dir/platform/xbox_numeric.c.obj $B/CMakeFiles/xbox_core_calendar.dir/platform/xbox_calendar.c.obj -opt:noref -opt:noicf -map:$O/main.map
include $NXDK_DIR/Makefile
MAKE
make -C "$O" -j4
grep -i duke_granny_receipt "$O/main.map"
echo "Instrumented synthetic error-lifetime fixture only. Never distribute or use for gameplay."
