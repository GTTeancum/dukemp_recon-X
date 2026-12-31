#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 3 ]]; then echo "usage: $0 NXDK LLVM_BIN NEW_OUT" >&2; exit 2; fi
NXDK_DIR="$(cd "$1" && pwd)"
LLVM_BIN="$(cd "$2" && pwd)"
OUT="$3"
[[ ! -e "$OUT" ]] || { echo "output already exists" >&2; exit 2; }
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
HERE="$(cd "$(dirname "$0")" && pwd)"
cp "$HERE"/{main.cpp,xbox_save_sha256.h,xbox_save_sha256_selftest.h} "$OUT/"
cat > "$OUT/Makefile" <<'MAKE'
XBE_TITLE = Duke\ Save\ metadata
GEN_XISO = duke-save-metadata.iso
SRCS = $(CURDIR)/main.cpp
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-macro-redefined -Wno-unused-function -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS += -map:$(CURDIR)/main.map
include $(NXDK_DIR)/Makefile
MAKE
export NXDK_DIR
export PATH="$LLVM_BIN:$NXDK_DIR/bin:$PATH"
make -C "$OUT" -j4
grep -F '_duke_test_save_metadata' "$OUT/main.map"
