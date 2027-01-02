#!/usr/bin/env python3
"""Reproduce the detached HD numeric/GPU tests from the exact existing tests."""
import hashlib, pathlib, subprocess, sys
if len(sys.argv)!=3 or sys.argv[1] not in ('numeric','gpu'):
    raise SystemExit('usage: generate.py numeric|gpu NEW_OUT')
kind=sys.argv[1]; out=pathlib.Path(sys.argv[2]); root=pathlib.Path(__file__).resolve().parents[3]; tests=root/'port/tests'
if out.exists(): raise SystemExit('new output required')
out.mkdir(parents=True);(out/'src').mkdir()
def expect(path,want):
    data=path.read_bytes(); assert hashlib.sha256(data).hexdigest()==want,path; return data.decode()
def change(text,old,new):
    assert text.count(old)==1,old;return text.replace(old,new)
subprocess.run([sys.executable,'-I',str(tests/'xbox_thumbnail_native/generate_reference.py'),str(root/'src/p3shared/hbmp.cpp'),str(out/'reference.orig.cpp')],check=True)
r=expect(out/'reference.orig.cpp','a92cee56bb16ae8e412a5b586c8951d0ed0377fe6daae8388d2c8ca0266e54e2')
r=change(r,'src.x_size=640;src.y_size=480;src.type=RGB;src.surface=in;','src.x_size=1280;src.y_size=720;src.type=RGB;src.surface=in;')
r=change(r,'hbmp_flip(RGB,640,480,in);','hbmp_flip(RGB,1280,720,in);')
if kind=='numeric':
    r+='''\nextern "C" void duke_checkpoint_thumbnail_identity(void *out, void *in)\n{\n hbmp_t src,dst; src.x_size=128;src.y_size=64;src.type=RGB;src.surface=in;\n dst.x_size=128;dst.y_size=64;dst.type=RGB;dst.surface=out; hbmp_resample(&dst,&src);\n}\n'''
    a=expect(tests/'xbox_checkpoint_image_identity.cpp','ae6cad7d679542796203887cadbfcd1a4a1812dec69ec79ccf7bc141d1ae5945')
    a=change(a,'W=640,H=480','W=1280,H=720');a=change(a,'(rows*15u)/2u','(rows*45u)/4u')
    pins=('029788765b2f934501f3a943d32076e95e89ec36653f7315e80e510f3427b4dd','9f4230a9f707214cdc847797a37b31b5b07738399c24d2ac017edafb70a219b6')
else:
    r=change(r,'hbmp_flip(RGB,640,1,line);','hbmp_flip(RGB,1280,1,line);')
    a=expect(tests/'xbox_thumbnail_native/main.cpp','d2c78a5e4df9c4be1f402e39564fea58d6292280ad8b2e2fd2c5e4ffb1e1881f')
    for old,new in [('W=640,H=480','W=1280,H=720'),('x*160','x*(W/4)'),('y*120','y*(H/4)'),('rr=l+160,t=b+120','rr=l+W/4,t=b+H/4'),('(c.rows*15u)/2u','(c.rows*45u)/4u')]:a=change(a,old,new)
    old='    if(!ck(port_xbox_gl1_open(W,H)))return false;'
    a=change(a,old,old+'\n    port_xbox_gl1_buffer_t before={},after={};\n    if(!ck(port_xbox_gl1_backbuffer(&before)&&before.width==W&&before.height==H&&before.pitch==W*4u&&before.address))return false;')
    old='    if(!compare(a,b,index,c))return false;'
    a=change(a,old,old+'\n    if(!ck(port_xbox_gl1_backbuffer(&after)&&after.address==before.address&&after.width==before.width&&after.height==before.height&&after.pitch==before.pitch))return false;')
    pins=('cb4c827d3d0969ed541d788be7e0881144f4cf147c89626b39ac6277bf5de7a4','4030caebf000e2aff521be645a73a33f53f5664448ed8b094f40f8f6a02cfab1')
for path,text,want in [(out/'reference.cpp',r,pins[0]),(out/'src/main.cpp',a,pins[1])]:
    assert hashlib.sha256(text.encode()).hexdigest()==want,path;path.write_text(text)
