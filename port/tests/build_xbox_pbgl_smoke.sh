#!/usr/bin/env bash
set -euo pipefail
if (($# != 1)); then
  echo "usage: NXDK_DIR=/path/nxdk LLVM_BIN=/path/llvm/bin PBGL_DIR=/path/pbgl bash build_xbox_pbgl_smoke.sh /new/private/output" >&2
  exit 2
fi
: "${NXDK_DIR:?set NXDK_DIR}"
: "${LLVM_BIN:?set LLVM_BIN}"
: "${PBGL_DIR:?set PBGL_DIR to the pinned MIT checkout}"
NXDK_DIR="$(cd "$NXDK_DIR" && pwd)"
PBGL_DIR="$(cd "$PBGL_DIR" && pwd)"
test "$(git -C "$PBGL_DIR" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548
git -C "$PBGL_DIR" diff --quiet HEAD --
export NXDK_DIR PBGL_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
test ! -e "$1"
mkdir -p "$1/src"
O="$(cd "$1" && pwd)"
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cp "$R/tests/xbox_pbgl_smoke.cpp" "$O/src/main.cpp"
cp "$R/platform/"{port.h,xbox_pbgl_display.cpp,xbox_pbgl_display.h,xbox_system.cpp,xbox_system.h} "$O/src/"
cat > "$O/Makefile" <<MAKE
XBE_TITLE = DukeMP\\ PBGL\\ smoke
GEN_XISO = duke-pbgl-smoke.iso
SRCS = $O/src/main.cpp $O/src/xbox_pbgl_display.cpp $O/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror
LDFLAGS += -map:$O/main.map
include $NXDK_DIR/Makefile
include $PBGL_DIR/config_pbgl.make
CFLAGS += \$(PBGL_CFLAGS)
CXXFLAGS += \$(PBGL_CFLAGS)
main.exe: \$(PBGL_LIB)
MAKE
make -C "$O" -j2
echo "Synthetic native GPU XBE/XISO built. Native execution is still required."
