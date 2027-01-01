#!/bin/sh
set -eu
[ "$#" -eq 2 ] || { echo "usage: $0 LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
fixture=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
llvm=$(CDPATH= cd -- "$1" && pwd)
"$llvm/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$2" ] || exit 2
mkdir -p "$2"; out=$(CDPATH= cd -- "$2" && pwd)
python3 -I "$fixture/generate.py" "$out"
flags='-std=gnu++98 -Wall -Wextra -Werror -fno-fast-math -ffp-contract=off -fno-strict-aliasing -fsigned-char'
"$llvm/clang++" $flags -I"$root/src" -I"$root/port/include" -O0 -c "$out/base.cpp" -o "$out/base.o"
"$llvm/clang++" $flags -I"$root/src" -I"$root/port/include" -O2 -c "$fixture/harness.cpp" -o "$out/harness.o"
for t in O0 O2 Os; do
 "$llvm/clang++" $flags -I"$root/src" -I"$root/port/include" -"$t" -c "$out/fast.cpp" -o "$out/fast-$t.o"
 "$llvm/clang++" "$out/base.o" "$out/fast-$t.o" "$out/harness.o" -o "$out/$t"
 "$out/$t"
done
