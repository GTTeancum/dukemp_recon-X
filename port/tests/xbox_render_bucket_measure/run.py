"""Detached numeric fake-clock checks of the exact renderer timing observer."""
from pathlib import Path
import hashlib,os,subprocess,sys,tempfile
d=Path(__file__).resolve().parent;r=d.parents[2]
prefix=(d/'prefix.cpp').read_bytes();suffix=(d/'suffix.cpp').read_bytes()
inc=(r/'port/include/xbox_render_bucket_measure.inc').read_bytes()
assert hashlib.sha256(inc).hexdigest()=='1ac1f5e49dc0e16c7d38e117499ef368c95d9edd3bc15e669ed68e8ad7e0ce67'
g=b'#if defined(DUKEMP_XBOX_RENDER_BUCKET_MEASURE) && DUKEMP_XBOX_RENDER_BUCKET_MEASURE\n'
full=prefix+g+inc.replace(b'#include <windows.h>\n',b'')+b'#endif\n'+suffix
assert len(full)==11524 and hashlib.sha256(full).hexdigest()=='233fa7dc62c689d8ea8cb41ec8b6bca03d9737b35d289589a20d0c022e0145b2',(len(full),hashlib.sha256(full).hexdigest())
compiler=sys.argv[1] if len(sys.argv)>1 else 'clang++'
with tempfile.TemporaryDirectory() as t:
    f=Path(t)/'fixture.cpp';f.write_bytes(full)
    for opt in ('-O0','-O2'):
        for arm in (0,1):
            exe=Path(t)/'test'
            subprocess.run([compiler,'-std=c++17',opt,'-fsanitize=address,undefined','-fsanitize-trap=undefined',f'-DDUKEMP_XBOX_RENDER_BUCKET_MEASURE={arm}',str(f),'-o',str(exe)],check=True)
            # Numeric stack-only fixture; LSAN cannot run under traced CI.
            subprocess.run([str(exe)],check=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'))
