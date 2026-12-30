#!/bin/sh
# Detached actual file/VM smoke, fresh private synthetic HDD at execution.
set -eu
[ "$#" -eq 3 ] || { echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
NXDK_DIR=$(CDPATH= cd -- "$1" && pwd)
LLVM_BIN=$(CDPATH= cd -- "$2" && pwd)
[ "$(git -C "$NXDK_DIR" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ] || exit 3
[ ! -e "$3" ] || exit 2
mkdir -p "$3/src" "$3/bin/duke-store-smoke-data"
out=$(CDPATH= cd -- "$3" && pwd)
export NXDK_DIR PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
for f in port.h xbox_files.cpp xbox_files.h xbox_paths.h xbox_memory.cpp xbox_memory.h xbox_fd.cpp xbox_fd.h xbox_system.cpp xbox_system.h store.cpp; do cp "$root/port/platform/$f" "$out/src/";done
cp "$root/port/tests/xbox_lazy_store_smoke.cpp" "$out/src/main.cpp"
printf 'SYNTHETIC\n' > "$out/bin/duke-store-smoke-data/seed.txt"
ALLOCATOR_OBJ="$out/src/xbox_pdclib_malloc.obj";export ALLOCATOR_OBJ
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --nxdk "$NXDK_DIR" --llvm "$LLVM_BIN" --output "$ALLOCATOR_OBJ"
cat > "$out/Makefile" <<'MAKE'
XBE_TITLE = DukeMP\ lazy\ store\ receipt
GEN_XISO = duke-lazy-store.iso
SRCS = $(CURDIR)/src/main.cpp $(CURDIR)/src/xbox_files.cpp $(CURDIR)/src/xbox_memory.cpp $(CURDIR)/src/xbox_fd.cpp $(CURDIR)/src/xbox_system.cpp $(CURDIR)/src/store.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-misleading-indentation -DDUKEMP_XBOX=1
LDFLAGS += $(ALLOCATOR_OBJ) -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
make -C "$out" -j4
python3 -I "$root/port/tools/prepare_xbox_allocator.py" --map "$out/main.map"
grep -E 'duke_lazy_store_receipt' "$out/main.map"
sha256sum "$out/bin/default.xbe" "$out/duke-lazy-store.iso"
