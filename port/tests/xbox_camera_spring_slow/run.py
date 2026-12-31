#!/usr/bin/env python3
"""Exact original camera spring vs bounded slow-step camera variant."""
import hashlib,pathlib,subprocess,sys,tempfile
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2]
prefix=(p.parent/'xbox_camera_spring/prefix.cpp').read_text().replace('float x[3];','float x[3]; const float *dp()const{return x;}',1)
s=(root/'src/duke_base/game_module.cpp').read_text();i=s.index('void game_module_t::apply_camera_spring(');f=s[i:s.index('\n}\n',i)+3]
assert hashlib.sha256(f.encode()).hexdigest()=='369f1a26f6103e4c23f005293ccb6d9f68559d97432255503dc6e4ff94812d0e'
c=f.replace('game_module_t::apply_camera_spring','candidate',1).replace('{\n','{\n\tif(dt>0.2f&&port_xbox_camera_spring_slow(result,pos,target,old_target,spring,damp,min_distance,dt))return;\n',1)
h=(root/'port/include/xbox_camera_spring.h').read_text();assert hashlib.sha256(h.encode()).hexdigest()=='9e1cc0096f5a0209379203f1e6232d1d8f494851a5ceb1d5ad6d1c091f41cc89'
source=prefix+f+h+c+(p/'suffix.cpp').read_text();cxx=sys.argv[1] if len(sys.argv)==2 else 'clang++'
with tempfile.TemporaryDirectory(prefix='duke-camera-slow-') as d:
    t=pathlib.Path(d);src=t/'test.cpp';src.write_text(source)
    for o in ('0','2'):
        exe=t/'test';subprocess.run([cxx,'-std=c++17','-O'+o,'-ffp-contract=off','-Wall','-Wextra','-Werror',str(src),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
