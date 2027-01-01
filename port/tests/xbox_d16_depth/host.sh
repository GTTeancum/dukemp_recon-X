#!/bin/bash
set -euo pipefail
[[ $# == 1 ]] || { echo "usage: $0 CLANG" >&2; exit 2; }
p=$(cd "$(dirname "$0")" && pwd);root=$(cd "$p/../../.." && pwd)
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
cat "$root/port/platform/duke_dx8_depth.h" "$p/host-suffix.c" > "$tmp/host.c"
for o in 0 2; do
 "$1" -std=c11 -O$o -fsanitize=address,undefined -fsanitize-trap=undefined -c "$tmp/host.c" -o "$tmp/host.o"
 "$1" -fsanitize=address "$tmp/host.o" -o "$tmp/host"
 ASAN_OPTIONS=detect_leaks=0 "$tmp/host"
done
