#!/bin/sh
# Host source/byte parity; no game assets or GPU execution.
set -eu
[ "$#" -eq 2 ] || { echo "usage: $0 PBGL NEW_OUT" >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
pbgl=$(CDPATH= cd -- "$1" && pwd)
[ "$(git -C "$pbgl" rev-parse HEAD)" = 017ab17c4530bf3e2ad446a50de9b18ea6011548 ] || exit 3
[ "$(sha256sum "$pbgl/src/swizzle.c" | cut -d' ' -f1)" = cccf5057d049cdaa93267c8ac81a5b9d2d3146c68c8f9ceb341fb60196cb9e98 ] || exit 3
[ ! -e "$2" ] || exit 2
mkdir -p "$2"
out=$(CDPATH= cd -- "$2" && pwd)
for opt in 0 2; do
    "${CC:-gcc}" -std=c11 -O"$opt" -fsanitize=address,undefined -I"$pbgl/include" -c "$pbgl/src/swizzle.c" -o "$out/swizzle-$opt.o"
    "${CXX:-g++}" -std=c++17 -O"$opt" -fsanitize=address,undefined -I"$root/port/platform" -I"$pbgl/src" "$root/port/tests/xbox_gl1_pixel_swizzle.cpp" "$out/swizzle-$opt.o" -o "$out/pixel-test-$opt"
    ASAN_OPTIONS=detect_leaks=0 "$out/pixel-test-$opt"
done
