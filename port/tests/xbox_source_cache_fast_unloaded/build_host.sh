#!/bin/sh
set -eu
[ "$#" -eq 2 ] || { echo "usage: $0 LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
llvm=$(CDPATH= cd -- "$1" && pwd)
"$llvm/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$2" ] || exit 2
mkdir -p "$2"; out=$(CDPATH= cd -- "$2" && pwd)
for m in 0 1; do
 flag=""; if [ "$m" = 1 ]; then flag="-DDUKEMP_XBOX_SOURCE_SMALL_STORAGE=1"; fi
 for t in O0 O2; do
  "$llvm/clang++" -std=c++17 -"$t" -Wall -Wextra -Werror -DDUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED=1 $flag -I"$root/port/include" -fsanitize=address,undefined -fsanitize-trap=undefined "$root/port/tests/xbox_source_cache_fast_unloaded/test.cpp" -o "$out/$m-$t"
  ASAN_OPTIONS=detect_leaks=0 "$out/$m-$t"
 done
done
