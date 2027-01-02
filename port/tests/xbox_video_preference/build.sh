#!/usr/bin/env bash
# Detached diagnostic only. Default is strictly read-only.
set -euo pipefail
[[ $# == 3 || ( $# == 4 && "$4" == --write-private-test-eeprom ) ]] || { echo 'usage: build.sh NXDK LLVM_BIN NEW_OUT [--write-private-test-eeprom]' >&2; exit 2; }
N=$(cd "$1" && pwd); L=$(cd "$2" && pwd); S=$(cd "$(dirname "$0")" && pwd)
[[ "$(git -C "$N" rev-parse HEAD)" == 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9 ]]
"$L/clang" --version | grep -Fx 'clang version 20.1.8 (https://github.com/llvm/llvm-project 87f0227cb60147a26a1eeb4fb06e3b505e9c7261)' >/dev/null
[[ ! -e "$3" ]]; mkdir -p "$3"; O=$(cd "$3" && pwd)
export NXDK_DIR="$N" PATH="$L:$N/bin:$PATH"
cp "$S/main.c" "$O/main.c"
flag=''; if [[ $# == 4 ]]; then flag='-DDUKE_TEST_ALLOW_PRIVATE_VIDEO_WRITE=1'; fi
cat >"$O/Makefile" <<MAKE
XBE_TITLE = Private\\ Video\\ Preference\\ Test
SRCS = main.c
CFLAGS += $flag
LDFLAGS += -map:$O/main.map
include $N/Makefile
MAKE
make -C "$O" -j4
"$N/tools/extract-xiso/build/extract-xiso" -c "$O/bin" "$O/fixture.iso"
grep '_duke_video_pref ' "$O/main.map"
sha256sum "$O/bin/default.xbe" "$O/fixture.iso"
