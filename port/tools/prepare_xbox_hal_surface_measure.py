#!/usr/bin/env python3
"""Insert read-only diagnostics in the exact previously verified D16 display owner.
No change to live/held state, draw/present order, GPU commands, ownership,
allocation, or synchronization; this optional diagnostic does not free memory.
"""
import hashlib, pathlib, sys
if len(sys.argv)!=3: raise SystemExit('usage: prepare_xbox_hal_surface_measure.py INPUT OUTPUT')
a,b=map(pathlib.Path,sys.argv[1:]); source=a.read_bytes()
assert hashlib.sha256(source).hexdigest()=='1c4a6373c2335b8e6b086bf9206a18fd2bf009896862d4323e04ae1c8f3953ac', 'requires exact checked D16 display owner'
def replace(old,new):
 global source
 assert source.count(old)==1,(old,source.count(old))
 source=source.replace(old,new,1)
replace(b'bool port_xbox_gl1_present(bool sync)\n{',b'#include "xbox_hal_surface_measure.inc"\n\nbool port_xbox_gl1_present(bool sync)\n{')
replace(b'    publish(3,GL_NO_ERROR,&submitted,&next,before,after);\n',b'    publish(3,GL_NO_ERROR,&submitted,&next,before,after);\n    hal_measure_present(submitted,next,mode_opens);\n')
replace(b'    if (!live) return;\n    if(!duke_pbgl_shutdown_checked())',b'    if (!live) return;\n    hal_measure_before_close();\n    if(!duke_pbgl_shutdown_checked())')
replace(b'    live = false;\n    port_xbox_frame_sync(0.0f, false);',b'    hal_measure_closed();\n    live = false;\n    port_xbox_frame_sync(0.0f, false);')
assert not b.exists(); b.write_bytes(source)
print('PASS exact optional HAL surface measurement insertion',hashlib.sha256(source).hexdigest())
