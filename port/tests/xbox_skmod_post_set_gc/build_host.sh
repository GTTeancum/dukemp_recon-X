#!/bin/sh
set -eu
[ "$#" -eq 2 ] || { echo "usage: $0 LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
llvm=$(CDPATH= cd -- "$1" && pwd)
"$llvm/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$2" ] || exit 2
mkdir -p "$2"; out=$(CDPATH= cd -- "$2" && pwd)
python3 -I "$root/port/tests/xbox_skmod_post_set_gc/generate.py" "$out/main.cpp"
for t in O0 O2 Os; do
 "$llvm/clang++" -std=gnu++98 -fms-extensions -Wall -Wextra -Werror -Wno-unused-parameter -Wno-parentheses -Wno-unused-variable -DTEST_FIXED=1 -I"$root/src/include" -"$t" "$out/main.cpp" -o "$out/$t"
 "$out/$t"
done
