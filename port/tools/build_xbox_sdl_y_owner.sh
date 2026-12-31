#!/usr/bin/env bash
# Compile optional corrected Xbox joystick owner without changing SDK sources.
set -euo pipefail
if (($#!=3)); then echo 'usage: build_xbox_sdl_y_owner.sh NXDK LLVM_BIN NEW_DIR' >&2; exit 2; fi
sdk="$(cd "$1" && pwd)"; llvm="$(cd "$2" && pwd)"; out="$3"
R="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
test "$(git -C "$sdk" rev-parse HEAD)" = 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9
test ! -e "$out"; mkdir -p "$out"; out="$(cd "$out" && pwd)"
export NXDK_DIR="$sdk" PATH="$llvm:$sdk/bin:$PATH"
sdl="$sdk/lib/sdl/SDL2"; orig="$sdl/src/joystick/xbox/SDL_xboxjoystick.c"; old="${orig%.c}.obj"
python3 -I "$R/prepare_xbox_sdl_y_compare.py" "$sdk" "$out/SDL_xboxjoystick.c"
flags=(-I"$sdl/include" -I"$sdk/lib/usb/libusbohci/inc" -I"$sdk/lib/usb/libusbohci_xbox" '-DUSBH_USE_EXTERNAL_CONFIG="usbh_config_xbox.h"' -DXBOX -O0)
nxdk-cc "${flags[@]}" -c -o "$out/original-replay.obj" "$orig"
python3 - "$orig" "$out/SDL_xboxjoystick.c" <<'PY' | nxdk-cc "${flags[@]}" -iquote "$(dirname "$orig")" -x c - -c -o "$out/xbox_sdl_y_compare.obj"
import json,pathlib,sys
sys.stdout.buffer.write(('#line 1 '+json.dumps(sys.argv[1])+'\n').encode()+pathlib.Path(sys.argv[2]).read_bytes())
PY
python3 - "$old" "$out/original-replay.obj" "$out/xbox_sdl_y_compare.obj" <<'PY'
import pathlib,struct,sys
old,base,new=[pathlib.Path(p).read_bytes() for p in sys.argv[1:]]
norm=lambda b:b[:4]+b'\0'*4+b[8:]
assert norm(old)==norm(base) and len(old)==len(new)==8628,'unexpected pinned SDK owner compilation'
n=struct.unpack_from('<H',old,2)[0];assert n==14==struct.unpack_from('<H',new,2)[0]
changed=[]
for i in range(n):
    off=20+40*i;a=struct.unpack_from('<8s6I2HI',old,off);b=struct.unpack_from('<8s6I2HI',new,off);assert a==b
    size,raw,rel=a[3],a[4],a[5];nr=a[7];name=a[0].rstrip(b'\0')
    assert not nr or (rel and old[rel:rel+10*nr]==new[rel:rel+10*nr])
    if raw and old[raw:raw+size]!=new[raw:raw+size]:changed.append(name)
assert changed==[b'.text'],'unexpected corrected SDK object section change'
print('PASS exact SDK baseline replay; 14 sections/relocations unchanged except corrected code')
PY
python3 -I "$R/verify_xbox_sdl_y_owner.py" "$llvm/llvm-nm" "$old" "$out/xbox_sdl_y_compare.obj"
