#!/bin/sh
set -eu
[ "$#" -eq 2 ] || { echo "usage: $0 LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
llvm=$(CDPATH= cd -- "$1" && pwd)
"$llvm/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$2" ] || exit 2
mkdir -p "$2"; out=$(CDPATH= cd -- "$2" && pwd)
flags='-std=gnu++98 -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_SOURCE_SMALL_STORAGE=1'
"$llvm/clang++" $flags -O2 -I"$root/port/include" -c "$root/port/platform/xbox_source_cache_math.cpp" -o "$out/wrapper.o"
for t in O0 O2 Os; do
 "$llvm/clang++" $flags -"$t" -I"$root/port/include" "$root/port/tests/xbox_source_cache_math/test_xbox_source_cache_math.cpp" "$out/wrapper.o" -o "$out/$t"
 "$out/$t"
done
