#!/usr/bin/env python3
"""Verify the opt-in SDL Xbox joystick owner identities, not hardware behavior."""
import pathlib,subprocess,sys
if len(sys.argv) not in (4,5):
    raise SystemExit('usage: verify_xbox_sdl_y_owner.py LLVM_NM BASELINE_OBJ CANDIDATE_OBJ [MAIN_MAP]')
nm,base,new=sys.argv[1:4]
def sets(path):
    defs=set();imports=set();constants=set()
    for line in subprocess.check_output([nm,'-g',path],text=True).splitlines():
        w=line.split()
        if len(w)==3 and w[1] in ('T','B','D'):defs.add((w[1],w[2]))
        elif len(w)==3 and w[1]=='R':constants.add(w[2])
        elif len(w)==2 and w[0]=='U':imports.add(w[1])
    return defs,imports,constants
old=sets(base);candidate=sets(new)
if old!=candidate or tuple(map(len,candidate))!=(1,22,9) or candidate[0]!={('D','_SDL_XBOX_JoystickDriver')}:
    raise SystemExit('SDL joystick owner contract changed')
if len(sys.argv)==5:
    rows=[line.split() for line in pathlib.Path(sys.argv[4]).read_text().splitlines()]
    owner=pathlib.Path(new).name
    hits=[row[-1] for row in rows if len(row)>=4 and row[1]=='_SDL_XBOX_JoystickDriver']
    if hits!=[owner] or any(row and row[-1].split(':')[-1]=='SDL_xboxjoystick.obj' for row in rows):
        raise SystemExit('wrong linked Xbox joystick owner')
print('PASS one original joystick driver export,22 imports,9 constants unchanged')
