#!/usr/bin/env python3
"""Generate an independent opt-in pinned Xbox joystick Y-axis owner."""
import hashlib,pathlib,subprocess,sys
if len(sys.argv)!=3:raise SystemExit('usage: prepare_xbox_sdl_y_compare.py NXDK_ROOT NEW_C')
sdk=pathlib.Path(sys.argv[1]).resolve();out=pathlib.Path(sys.argv[2]);sdl=sdk/'lib/sdl/SDL2';p=sdl/'src/joystick/xbox/SDL_xboxjoystick.c'
if subprocess.check_output(['git','-C',str(sdl),'rev-parse','HEAD'],text=True).strip()!='6e358f7ae77c2df55541cf63a6b1c878764ee1f5':raise SystemExit('unexpected pinned SDL revision')
s=p.read_bytes()
if hashlib.sha256(s).hexdigest()!='7713cdcf1d52c81799367389498664514250ac15998fb7db3df78c1a9b3bc62f':raise SystemExit('unexpected pinned joystick source')
for field,idx in ((b'sThumbLY',b'1'),(b'sThumbRY',b'4')):
    old=b'        axis = xpad.'+field+b';\n        if (axis != joystick->axes['+idx+b'].value)\n            SDL_PrivateJoystickAxis(joystick, '+idx+b', ~axis);'
    new=b'        axis = (Sint16)~xpad.'+field+b';\n        if (axis != joystick->axes['+idx+b'].value)\n            SDL_PrivateJoystickAxis(joystick, '+idx+b', axis);'
    if s.count(old)!=1:raise SystemExit('nonunique pinned Y-axis seam')
    s=s.replace(old,new)
if hashlib.sha256(s).hexdigest()!='097ac6882921f899bedeb6c1259a6a8af263a49892471f993926c87ea12111b8':raise SystemExit('unexpected corrected SDL source')
with out.open('xb') as f:f.write(s)
