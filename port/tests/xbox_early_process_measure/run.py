"""Exact extracted process_frame numeric progress markers, positive lifecycle."""
from pathlib import Path
import hashlib,json,os,subprocess,sys,tempfile
d=Path(__file__).resolve().parent;r=d.parents[2];name='src/prism3d/process.cpp'
def apply(s,p):
    j=json.loads((r/'port'/p).read_text())
    for c in j['changes']:
        if c.get('modern_gl_only'):continue
        for f,a,b,*n in c.get('edits',[]):
            if f==name:
                assert s.count(a)==(n or [1])[0],(f,a)
                s=s.replace(a,b)
    return s
base=apply((r/name).read_text(),'overlay.json')
assert hashlib.sha256(base.encode()).hexdigest()=='2528fd8c17866a4489354171d64aed3051bc08657c9921a3f92b79677091fe03'
prefix=(d/'prefix.cpp').read_bytes();stub=(d/'stub.cpp').read_bytes();suffix=(d/'suffix.cpp').read_bytes()
inc=(r/'port/include/xbox_early_process_measure.inc').read_bytes()
assert hashlib.sha256(inc).hexdigest()=='72408d3cbbe4c6c020e74be824a14cfb35227eb37544ee53bb410fb87d227933'
g=b'#if defined(DUKEMP_XBOX_EARLY_PROCESS_MEASURE) && DUKEMP_XBOX_EARLY_PROCESS_MEASURE\n'
fpm=b'#if defined(DUKEMP_XBOX_FRAME_PHASE_MEASURE) && DUKEMP_XBOX_FRAME_PHASE_MEASURE\n'
compiler=sys.argv[1] if len(sys.argv)>1 else 'clang++'
with tempfile.TemporaryDirectory() as t:
    for combined in (False,True):
        s=apply(base,'xbox_frame_phase_measure_overlay.json') if combined else base
        new=apply(s,'xbox_early_process_measure_overlay.json').encode()
        a=new.index(b'int process_frame()\n{\n');b=new.index(b'\nvoid process_run()',a)
        common=prefix+g+inc+b'#endif\n'
        if combined: common+=fpm+(r/'port/include/xbox_frame_phase_measure.inc').read_bytes()+b'#endif\n'
        full=common+stub+new[a:b]+suffix
        expected=(21633,'74cc4ffae44bd09ccf7449c5e7be4f473afa014d38cd77cb2ebe2a3f8c6b2cf0') if combined else (13261,'97d51559e715b7037609d45e8323af4dbd0b1dc80a763b5a4dc2b6e014098aeb')
        assert (len(full),hashlib.sha256(full).hexdigest())==expected,(len(full),hashlib.sha256(full).hexdigest())
        f=Path(t)/'fixture.cpp';f.write_bytes(full)
        for opt in ('-O0','-O2'):
            for arm in (0,1):
                exe=Path(t)/'test'
                subprocess.run([compiler,'-std=c++17',opt,'-fsanitize=address,undefined','-fsanitize-trap=undefined',f'-DDUKEMP_XBOX_EARLY_PROCESS_MEASURE={arm}',f'-DDUKEMP_XBOX_FRAME_PHASE_MEASURE={int(combined)}',str(f),'-o',str(exe)],check=True)
                # Stack-only numeric fixture under traced CI.
                for n in (80,9):subprocess.run([str(exe),str(n)],check=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'))
