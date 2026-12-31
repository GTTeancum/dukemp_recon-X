#!/usr/bin/env python3
"""Numerical source camera spring characterization. No guest or game state."""
import hashlib,pathlib,subprocess,sys,tempfile
p=pathlib.Path(__file__).resolve().parent
root=p.parents[2]
s=(root/'src/duke_base/game_module.cpp').read_text()
a=s.index('void game_module_t::apply_camera_spring(');b=s.index('\n}\n',a)+3
body=s[a:b]
assert len(body)==519 and hashlib.sha256(body.encode()).hexdigest()=='369f1a26f6103e4c23f005293ccb6d9f68559d97432255503dc6e4ff94812d0e'
cxx=sys.argv[1] if len(sys.argv)==2 else 'clang++'
with tempfile.TemporaryDirectory(prefix='duke-camera-spring-') as d:
    t=pathlib.Path(d);src=t/'fixture.cpp';src.write_text((p/'prefix.cpp').read_text()+body+(p/'suffix.cpp').read_text())
    for o in ('0','2'):
        out=t/'fixture';subprocess.run([cxx,'-std=c++17','-O'+o,'-ffp-contract=off','-fno-fast-math',str(src),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
