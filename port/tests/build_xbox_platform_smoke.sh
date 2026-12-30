#!/bin/sh
# Build only the synthetic Xbox platform entry diagnostic. No owner input/fetch/run.
set -eu
if [ "$#" != 3 ]; then
    echo "usage: $0 ABS_NXDK_ROOT ABS_LLVM_BIN FRESH_OUTPUT_DIR" >&2
    exit 2
fi
NXDK_DIR=$(realpath "$1")
llvm=$(realpath "$2")
out=$(realpath -m "$3")
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test -f "$NXDK_DIR/Makefile" && test -x "$NXDK_DIR/bin/nxdk-cxx" &&
    test -x "$llvm/clang" && test -x "$llvm/lld" || {
    echo "missing local pinned NXDK/LLVM tools" >&2
    exit 2
}
if [ -e "$out" ]; then
    echo "output directory must not already exist" >&2
    exit 2
fi
export NXDK_DIR
PATH="$llvm:$NXDK_DIR/bin:$PATH"
export PATH
mkdir -p "$out/src" "$out/bin/duke-platform-smoke-data"
for f in port.h xbox_files.cpp xbox_files.h xbox_paths.h xbox_memory.cpp xbox_memory.h \
         xbox_fd.cpp xbox_fd.h xbox_system.cpp xbox_system.h; do
    cp "$root/platform/$f" "$out/src/$f"
done
cp "$root/tests/xbox_platform_smoke.cpp" "$out/src/main.cpp"
printf 'DUKE-SYNTHETIC-SEED\n' > "$out/bin/duke-platform-smoke-data/seed.txt"
printf 'D\n' > "$out/bin/duke-platform-smoke-data/only-data.txt"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ platform\ receipt\ v3
GEN_XISO = duke-platform-receipt-v3.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_files.cpp $(CURDIR)/src/xbox_memory.cpp $(CURDIR)/src/xbox_fd.cpp $(CURDIR)/src/xbox_system.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
make -C "$out"
grep '_duke_platform_receipt' "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-platform-receipt-v3.iso"
