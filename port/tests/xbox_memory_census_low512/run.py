"""Exact existing source numeric census with synthetic checked OS/CRT ownership."""
from pathlib import Path
import hashlib,os,subprocess,sys,tempfile
d=Path(__file__).resolve().parent;r=d.parents[2]
z=(r/'port/platform/xbox_memory_census.inc').read_text()
assert len(z)==4593 and hashlib.sha256(z.encode()).hexdigest()=='db107f3fb189084c42bdb19d399ded7c36a6ae4baf60e4b4533c6315642a3aec'
fixture=(d/'prefix.cpp').read_text()+z.replace('size_t arena,ordblks','uint32_t arena,ordblks')+(d/'suffix.cpp').read_text()
assert len(fixture)==9661 and hashlib.sha256(fixture.encode()).hexdigest()=='2c93f9c8ea52f5fcaad0c08e1249ad6c0ef7aceba7cf1807d227cd90eefb4184',(len(fixture),hashlib.sha256(fixture.encode()).hexdigest())
cc=sys.argv[1] if len(sys.argv)>1 else 'clang++'
with tempfile.TemporaryDirectory() as tmp:
    for opt in ('0','2'):
        for arm in (0,1):
            p=Path(tmp)/f'fixture-{opt}-{arm}'
            subprocess.run([cc,'-std=c++17','-O'+opt,'-fsanitize=address,undefined','-fno-omit-frame-pointer',f'-DDUKEMP_XBOX_MEMORY_CENSUS_LOW512={arm}','-x','c++','-o',str(p),'-'],input=fixture,text=True,check=True)
            subprocess.run([str(p)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
