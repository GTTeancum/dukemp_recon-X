#!/bin/sh
# Game-free shared vector and low-alignment scalar buffer test.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT HUP INT TERM
for opt in 0 2;do
    "${CXX:-c++}" -std=c++17 -O"$opt" -Wall -Wextra -Werror -fsanitize=undefined -I"$root/port/include" "$root/port/tests/xbox_vector_alignment_smoke.cpp" -o "$out/test"
    "$out/test"
done
