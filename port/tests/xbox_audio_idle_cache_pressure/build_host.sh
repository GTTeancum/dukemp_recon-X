#!/bin/sh
set -eu
[ "$#" -eq 2 ] || { echo "usage: $0 LLVM_BIN NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
llvm=$(CDPATH= cd -- "$1" && pwd)
"$llvm/clang++" --version | grep -q 'clang version 20\.1\.8' || exit 3
[ ! -e "$2" ] || exit 2
mkdir -p "$2"; out=$(CDPATH= cd -- "$2" && pwd)
python3 -I "$root/port/tests/xbox_audio_idle_cache_pressure/generate.py" "$out/main.cpp"
for t in O0 O2; do
 "$llvm/clang++" -std=c++17 -"$t" -fsanitize=address,undefined -fsanitize-trap=undefined "$out/main.cpp" -o "$out/$t"
 ASAN_OPTIONS=detect_leaks=0 "$out/$t"
done
